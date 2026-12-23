#include "UB_Quotes.h"

#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "JAScreens.h"
#include "Overhead.h"
#include "QArray.h"
#include "Quests.h"
#include "Queen_Command.h"
#include "Random.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "UB_Campaign.h"
#include "UB_Dialogue.h"
#include "UB_Items.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace
{

// UB::NEW_GUNS by name
constexpr UINT16 NEW_GUN_NAMES[] = {
	UB::BARRETT, UB::CALICO_960, UB::PSG1, UB::L85, UB::TAR21, UB::VAL_SILENT, UB::MICRO_UZI, UB::HAND_CANNON, UB::CALICO_950, UB::CALICO_900
};
static_assert(std::equal(std::begin(NEW_GUN_NAMES), std::end(NEW_GUN_NAMES), std::begin(UB::NEW_GUNS), std::end(UB::NEW_GUNS)));

char const SECTORS_KEY[] = "ub.quotes.sectors";
char const GUNS_KEY[] = "ub.quotes.guns";

SGPSector const H9(9, 8);
SGPSector const H10(10, 8);
SGPSector const I9(9, 9);
SGPSector const I10(10, 9);

struct SectorEntry
{
	SGPSector sector;
	UB::SectorQuote quote;
};

/** PlayerSectorDescQuote of the original, with a bit each for the saved game
 * state instead of SF_HAVE_SAID_PLAYER_QUOTE_NEW_SECTOR. I9 and H10, the
 * fields before the town, share one. */
constexpr SectorEntry SECTOR_QUOTES[] = {
	{ {  9,  8    }, { 0x01, QUOTE_HATE_MERC_1_ON_TEAM } },
	{ {  9,  9    }, { 0x02, QUOTE_LEARNED_TO_HATE_MERC_ON_TEAM } },
	{ { 10,  8    }, { 0x02, QUOTE_LEARNED_TO_HATE_MERC_ON_TEAM } },
	{ { 10,  9    }, { 0x04, QUOTE_HATE_MERC_2_ON_TEAM } },
	{ UB::POWER_PLANT_SECTOR, { 0x08, UB::QUOTE_ENTER_SECTOR_WITH_FAN_1 } },
	{ UB::TUNNEL_SECTOR,      { 0x10, 0 } },
};


UINT32 SaidSectorQuotes()
{
	return g_gameStates.HasKey(SECTORS_KEY) ? static_cast<UINT32>(g_gameStates.Get<int32_t>(SECTORS_KEY)) : 0;
}


void NoteSectorQuoteSaid(UINT32 const bit)
{
	g_gameStates.Set(SECTORS_KEY, static_cast<int32_t>(SaidSectorQuotes() | bit));
}


UINT32 CommentedGuns()
{
	return g_gameStates.HasKey(GUNS_KEY) ? static_cast<UINT32>(g_gameStates.Get<int32_t>(GUNS_KEY)) : 0;
}


void NoteGunCommentedOn(UINT8 const index)
{
	g_gameStates.Set(GUNS_KEY, static_cast<int32_t>(CommentedGuns() | 1u << index));
}


SOLDIERTYPE* Find(std::vector<SOLDIERTYPE*> const& mercs, UINT8 const profile)
{
	auto const i = std::find_if(mercs.begin(), mercs.end(), [=](SOLDIERTYPE const* s) { return s->ubProfile == profile; });
	return i != mercs.end() ? *i : nullptr;
}


/** J13: Manuel or else Biggens explain how the fan works, if in the sector.
 * Fixed: the original took Manuel from anywhere on the team, and noted that
 * the squad knows about the fan (fact 424) also when neither of them said
 * anything, which made the quotes of the alarm about the fan that need
 * fact 424 to be false unreachable. */
void SayFanQuotes(std::vector<SOLDIERTYPE*> const& mercs, UINT32 const when)
{
	if (Find(mercs, UB::MANUEL))
	{
		UB::DelayedMercQuote(UB::MANUEL, UB::QUOTE_ENTER_SECTOR_WITH_FAN_1, when);
		UB::DelayedMercQuote(UB::MANUEL, UB::QUOTE_ENTER_SECTOR_WITH_FAN_2, when);
	}
	else if (Find(mercs, UB::BIGGENS))
	{
		UB::DelayedMercQuote(UB::BIGGENS, UB::QUOTE_ENTER_SECTOR_WITH_FAN_1, when);
		UB::SetQuoteFlag(UB::MQF_BIGGENS_EXPLAINED_FAN);
	}
	else
	{
		return;
	}
	SetFactTrue(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING);
}


/** J14-1: HandlePlayerQuotesWhenEnteringFirstTunnelSector of the original */
void SayTunnelQuote(SGPSector const& sector, UINT32 const when)
{
	UINT32 in_sector = 0;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->sSector == sector && OkControllableMerc(s)) ++in_sector;
	}
	std::optional<UINT16> const quote = UB::TunnelEntryQuote(UB::LoadMainQuestState().passage, in_sector, NumberOfMercsOnPlayerTeam());
	if (!quote) return;
	// There is one, the caller has made sure
	SOLDIERTYPE const* const s = UB::RandomQualifiedMerc();
	UB::DelayedMercQuote(s->ubProfile, *quote, when);
}

}


namespace UB
{

std::optional<SectorQuote> SectorQuoteOf(SGPSector const& sector)
{
	for (SectorEntry const& e : SECTOR_QUOTES)
	{
		if (e.sector == sector) return e.quote;
	}
	return std::nullopt;
}


std::optional<UINT16> TunnelEntryQuote(FanPassage const passage, UINT32 const in_sector, UINT32 const on_team)
{
	if (passage != FanPassage::Stopped) return std::nullopt;
	if (in_sector < on_team) return QUOTE_CONTRACTS_OVER;
	if (in_sector == on_team) return QUOTE_CONTRACT_ACCEPTANCE;
	return std::nullopt;
}


void SayQuotesOnEnteringSector(SGPSector const& sector)
{
	std::optional<SectorQuote> const q = SectorQuoteOf(sector);
	if (!q || SaidSectorQuotes() & q->bit) return;

	// The quote waits for a merc to say it
	std::vector<SOLDIERTYPE*> const mercs = QualifiedMercsInSector();
	if (mercs.empty()) return;

	UINT32 const when = GetWorldTotalSeconds() + SECTOR_QUOTE_DELAY;
	if (sector == I10)
	{
		// Each of them, one second after the other
		UINT32 i = 0;
		for (SOLDIERTYPE const* const s : mercs) DelayedMercQuote(s->ubProfile, q->quote, when + i++);
	}
	else if (sector == POWER_PLANT_SECTOR)
	{
		SayFanQuotes(mercs, when);
	}
	else if (sector == TUNNEL_SECTOR)
	{
		SayTunnelQuote(sector, when);
	}
	else
	{
		DelayedMercQuote(RandomQualifiedMerc()->ubProfile, q->quote, when);
	}
	NoteSectorQuoteSaid(q->bit);
}


bool IsSeeEnemyQuoteSector(SGPSector const& sector)
{
	return sector == I9 || sector == H10;
}


void SaySeeEnemyQuote(SOLDIERTYPE& seer)
{
	// Fixed: the parenthesis of the original tested the flag
	// JA_GF__QUOTE_105_HAS_BEEN_SAID && fCampaignSector, that is bit 0x01,
	// JA_GF__POWER_GEN_FAN_HAS_BEEN_STOPPED, so the quote came again with
	// every first enemy until the fan had stopped.
	if (!IsSeeEnemyQuoteSector(gWorldSector) || HasQuoteFlag(MQF_SAID_QUOTE_105))
	{
		TacticalCharacterDialogue(&seer, QUOTE_SEE_ENEMY_VARIATION);
		return;
	}

	SOLDIERTYPE const* speaker = IsQualifiedInitialHire(seer.ubProfile, seer.ubWhatKindOfMercAmI) ? &seer : RandomQualifiedMerc();
	if (speaker)
	{
		TacticalCharacterDialogue(speaker, QUOTE_RENEWING_CAUSE_LEARNED_TO_LIKE_BUDDY_ON_TEAM);
	}
	else
	{
		TacticalCharacterDialogue(&seer, QUOTE_SEE_ENEMY_VARIATION);
	}
	SetQuoteFlag(MQF_SAID_QUOTE_105);
}


bool IsH8WarningSpeaker(UINT8 const profile, UINT8 const merc_type)
{
	return profile == GASTON || profile == STOGIE || merc_type == MERC_TYPE__PLAYER_CHARACTER;
}


void ScheduleH8Warning()
{
	AddStrategicEvent(EVENT_UB_SECTOR_H8_DONT_WAIT_IN_SECTOR, GetWorldTotalMin() + H8_WARNING_DELAY_MIN, 0);
}


void SayH8Warning()
{
	// HandleSayingDontStayToLongWarningInSectorH8 of the original
	std::vector<SGPSector> const owned = OwnedSectors();
	if (std::find(owned.begin(), owned.end(), H9) != owned.end()) return;
	if (NumEnemiesInSector(UB::H8_SECTOR) > 0) return;

	bool all_travelling = true;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!s->fBetweenSectors) all_travelling = false;
	}
	if (all_travelling) return;
	if (PlayerMercsInSector(UB::H8_SECTOR) == 0) return;

	// Fixed: the original kept the speakers in an array of three
	std::vector<SOLDIERTYPE const*> speakers;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->sSector != H8_SECTOR || s->bLife < OKLIFE || s->fBetweenSectors) continue;
		if (IsH8WarningSpeaker(s->ubProfile, s->ubWhatKindOfMercAmI)) speakers.push_back(s);
	}
	if (speakers.empty()) return;
	TacticalCharacterDialogue(speakers[Random(static_cast<UINT32>(speakers.size()))], QUOTE_LAME_REFUSAL);
}


std::optional<UINT8> NewGunIndex(UINT16 const item)
{
	for (UINT8 i = 0; i != std::size(NEW_GUNS); ++i)
	{
		if (NEW_GUNS[i] == item) return i;
	}
	return std::nullopt;
}


UINT16 NewGunQuote(UINT16 const item)
{
	return item == HAND_CANNON ? QUOTE_PRECEDENT_TO_REPEATING_ONESELF_RENEW : QUOTE_HATE_MERC_1_ON_TEAM_WONT_RENEW;
}


void OnGunTaken(SOLDIERTYPE& s, UINT16 const item, bool const from_ground)
{
	std::optional<UINT8> const gun = NewGunIndex(item);
	if (!gun || CommentedGuns() & 1u << *gun) return;
	// Not in the original, which also let a character of another team, as a
	// civilian with a gun in his profile, say it or use it up
	if (s.bTeam != OUR_TEAM) return;

	if (guiCurrentScreen != GAME_SCREEN && guiCurrentScreen != MAP_SCREEN)
	{
		// As in a trade screen: only remember that the gun has been there
		NoteGunCommentedOn(*gun);
		return;
	}

	if (!IsQualifiedGunCommenter(s.ubProfile, s.ubWhatKindOfMercAmI))
	{
		if (from_ground && !(s.usQuoteSaidFlags & SOLDIER_QUOTE_SAID_FOUND_SOMETHING_NICE) &&
			QuoteExpGotGunOrUsedGun(s.ubProfile) == QUOTE_FOUND_SOMETHING_SPECIAL)
		{
			TacticalCharacterDialogue(&s, QUOTE_FOUND_SOMETHING_SPECIAL);
			s.usQuoteSaidFlags |= SOLDIER_QUOTE_SAID_FOUND_SOMETHING_NICE;
		}
		return;
	}

	TacticalCharacterDialogue(&s, NewGunQuote(item));
	NoteGunCommentedOn(*gun);
}


void SetQuoteFlag(UINT32 const flag)
{
	MainQuestState state = LoadMainQuestState();
	state.flags |= flag;
	SaveMainQuestState(state);
}


bool HasQuoteFlag(UINT32 const flag)
{
	return (LoadMainQuestState().flags & flag) != 0;
}

}
