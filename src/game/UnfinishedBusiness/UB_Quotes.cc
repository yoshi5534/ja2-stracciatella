#include "UB_Quotes.h"

#include "ContentManager.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "Interface_Control.h"
#include "Items.h"
#include "JAScreens.h"
#include "Map_Information.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "Overhead.h"
#include "QArray.h"
#include "Quests.h"
#include "Queen_Command.h"
#include "Random.h"
#include "Render_Fun.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Soldier_Profile.h"
#include "Sound_Control.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "Tactical_Save.h"
#include "Timer_Control.h"
#include "UB_Campaign.h"
#include "UB_Dialogue.h"
#include "UB_Items.h"
#include "UB_Mercs.h"
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"
#include "WorldMan.h"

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
char const SOMEONE_BOX_KEY[] = "ub.quotes.someone_box";

SGPSector const H9(9, 8);
SGPSector const H10(10, 8);
SGPSector const I9(9, 9);
SGPSector const I10(10, 9);

/** HandleFanAlarm(): how often the alarm has rung since the fan stopped, and
 * when it rang last, by GetJA2Clock(). Not saved, as in the original. */
UINT32 g_alarm_rings = 0;
UINT32 g_alarm_last_ring = 0;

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


/** Manuel waits in the loaded sector to be recruited, which the player is
 * told after a battle there. The original first returns for the custom maps
 * of its editor (SECTORINFO::fCustomSector), which this game doesn't have. */
bool IsManuelInLoadedSector()
{
	MERCPROFILESTRUCT const& manuel = GetProfile(UB::MANUEL);
	return gfWorldLoaded && UB::ShouldTellOfSomeoneInSector(gWorldSector, manuel.sSector, manuel.ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED);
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

	// A merc who is being hired has no face yet: his gear goes into his
	// inventory before it. A line without a face never plays, and would
	// lock the pause on the map for good. A player hires on the laptop.
	if ((guiCurrentScreen != GAME_SCREEN && guiCurrentScreen != MAP_SCREEN) || !s.face)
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


bool SaysFanHint(UINT8 const profile, UINT8 const merc_type, bool const fan_stopped)
{
	return (fan_stopped && IsQualifiedMerc(profile, merc_type)) || IsQualifiedForSeeingPowerGenFan(profile);
}


void OnSeeingFan(GridNo const gridno)
{
	// HandleSeeingPowerGenFan of the original
	if (gWorldSector != POWER_PLANT_SECTOR || HasQuoteFlag(MQF_FAN_SEEN)) return;
	// Only the player's mercs set off action items. Not in the original,
	// which would also have let others say it.
	SOLDIERTYPE* const seer = WhoIsThere2(gridno, 0);
	if (!seer || seer->bTeam != OUR_TEAM) return;

	bool const stopped = LoadMainQuestState().fan == FanState::Stopped;
	SOLDIERTYPE* speaker = SaysFanHint(seer->ubProfile, seer->ubWhatKindOfMercAmI, stopped) ? seer : nullptr;
	if (!speaker)
	{
		// The first one near him who may say it, out in the open or on a roof
		FOR_EACH_IN_TEAM(s, OUR_TEAM)
		{
			if (!s->bInSector || s->bLife < CONSCIOUSNESS) continue;
			if (PythSpacesAway(seer->sGridNo, s->sGridNo) > FAN_HINT_DISTANCE) continue;
			if (GetRoom(s->sGridNo) != NO_ROOM && s->bLevel == 0) continue;
			if (!SaysFanHint(s->ubProfile, s->ubWhatKindOfMercAmI, stopped)) continue;
			speaker = s;
			break;
		}
	}
	// Until somebody has said it
	if (!speaker) return;
	TacticalCharacterDialogue(speaker, QUOTE_HATE_MERC_2_ON_TEAM_WONT_RENEW);
	SetQuoteFlag(MQF_FAN_SEEN);
}


void HandleFanAlarm()
{
	// HandlePowerGenAlarm of the original
	if (!gfWorldLoaded || gWorldSector != POWER_PLANT_SECTOR) return;
	if (LoadMainQuestState().fan != FanState::Stopped)
	{
		g_alarm_rings = 0;
		return;
	}

	UINT32 const now = GetJA2Clock();
	if (now - g_alarm_last_ring < ALARM_INTERVAL_MS) return;
	++g_alarm_rings;
	g_alarm_last_ring = now;
	PlayJA2SampleFromFile(ALARM_SOUND, MIDVOLUME, 1, MIDDLEPAN);

	if (g_alarm_rings != 2 || HasQuoteFlag(MQF_BIGGENS_EXPLAINED_FAN)) return;
	if (CheckFact(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING, 0))
	{
		if (SOLDIERTYPE const* const s = RandomQualifiedMerc()) TacticalCharacterDialogue(s, QUOTE_PERSONALITY_BIAS_WITH_MERC_2);
		return;
	}
	// The squad doesn't know about the fan: one who is not Biggens wonders
	ThreeSpeakers<SOLDIERTYPE*> const three = ThreeRandomQualifiedMercs(true);
	for (SOLDIERTYPE const* const s : { three.first, three.second, three.third })
	{
		if (!s || s->ubProfile == BIGGENS) continue;
		TacticalCharacterDialogue(s, QUOTE_PERSONALITY_BIAS_WITH_MERC_1);
		return;
	}
}


void SayFanBlownUp()
{
	// HandleDestructionOfPowerGenFan of the original
	if (SOLDIERTYPE const* const s = RandomQualifiedMerc())
	{
		DelayedMercQuote(s->ubProfile, QUOTE_ACCEPT_CONTRACT_RENEWAL, GetWorldTotalSeconds() + FAN_BLOWN_UP_QUOTE_DELAY);
	}
}


bool SayGateHint(SOLDIERTYPE const&, bool const once)
{
	// As in the original, any door of K14-1 counts
	if (gWorldSector != SECOND_TUNNEL_SECTOR || HasQuoteFlag(MQF_GATE_QUOTE_SAID)) return false;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!s->bInSector || s->bLife < CONSCIOUSNESS || IsMechanical(*s)) continue;
		// The squad can cut through the fence
		if (FindObj(s, WIRECUTTERS) != NO_SLOT) return false;
	}
	SOLDIERTYPE const* const speaker = RandomQualifiedMerc();
	if (!speaker) return false;
	TacticalCharacterDialogue(speaker, QUOTE_IMPATIENT_QUOTE);
	if (once) SetQuoteFlag(MQF_GATE_QUOTE_SAID);
	return true;
}


void OnSeeingFortifiedDoor(GridNo const gridno)
{
	// HandleSeeingFortifiedDoor of the original: once, even without a speaker
	if (gWorldSector != COMPLEX_SECTOR || HasQuoteFlag(MQF_FORTIFIED_DOOR_SEEN)) return;
	SetQuoteFlag(MQF_FORTIFIED_DOOR_SEEN);
	SOLDIERTYPE* speaker = WhoIsThere2(gridno, 0);
	if (!speaker || speaker->bTeam != OUR_TEAM || !IsQualifiedMerc(*speaker)) speaker = RandomQualifiedMerc();
	if (speaker) TacticalCharacterDialogue(speaker, QUOTE_LENGTH_OF_CONTRACT);
}


void SayFortifiedDoorOpened()
{
	// HandleSwitchToOpenFortifiedDoor of the original
	if (SOLDIERTYPE const* const s = RandomQualifiedMerc()) TacticalCharacterDialogue(s, QUOTE_COMMENT_BEFORE_HANG_UP);
}


bool AreAllEnemiesDead(UINT32 const men, UINT32 const killed)
{
	if (men + killed == 0) return false;
	return 100 * (killed + 1) / (men + killed) >= 100;
}


void OnComplexTopDeath()
{
	// HandleWhenCertainPercentageOfEnemiesDie of the original
	if (gWorldSector != COMPLEX_TOP_SECTOR || HasQuoteFlag(MQF_COMPLEX_TOP_CLEARED)) return;
	UINT32 const men = static_cast<UINT32>(std::max<INT8>(gTacticalStatus.Team[ENEMY_TEAM].bMenInSector, 0));
	if (!AreAllEnemiesDead(men, gTacticalStatus.ubArmyGuysKilled)) return;
	if (SOLDIERTYPE const* const s = RandomQualifiedMerc())
	{
		DelayedMercQuote(s->ubProfile, QUOTE_WONT_RENEW_CONTRACT_LAME_REFUSAL, GetWorldTotalSeconds() + COMPLEX_TOP_QUOTE_DELAY);
	}
	// Also when nobody could say it
	SetQuoteFlag(MQF_COMPLEX_TOP_CLEARED);
}


UINT16 RefusalToLeaveQuote(UINT8 const profile, UINT8 const merc_type)
{
	return IsQualifiedMerc(profile, merc_type) ? QUOTE_ANSWERING_MACHINE_MSG : QUOTE_REFUSING_ORDER;
}


bool ShouldTellOfSomeoneInSector(SGPSector const& loaded, SGPSector const& manuel_sector, bool const manuel_recruited)
{
	return loaded == manuel_sector && !manuel_recruited;
}


void OnBattleWon()
{
	if (!IsManuelInLoadedSector()) return;
	// Fixed: the original gave the absolute time 10 instead of "in 10 s",
	// so the event came at once
	AddStrategicEventUsingSeconds(EVENT_UB_DELAY_SOMEONE_IN_SECTOR_MSGBOX, GetWorldTotalSeconds() + SOMEONE_IN_SECTOR_DELAY, 0);
}


void NoteSomeoneInSector()
{
	// SetMsgBoxForPlayerBeNotifiedOfSomeoneElseInSector of the original
	if (!IsManuelInLoadedSector()) return;
	g_gameStates.Set(SOMEONE_BOX_KEY, true);
}


void ShowPendingSomeoneInSectorBox()
{
	// HandleThePlayerBeNotifiedOfSomeoneElseInSector of the original
	if (!g_gameStates.HasKey(SOMEONE_BOX_KEY) || !g_gameStates.Get<bool>(SOMEONE_BOX_KEY)) return;
	// Not in the original: also while a line waits in the queue, which would
	// start under the box
	if (gTacticalStatus.fAutoBandageMode || gTacticalStatus.fAutoBandagePending || !DialogueQueueIsEmptyAndNobodyIsTalking() ||
		guiPendingScreen == MSG_BOX_SCREEN || guiCurrentScreen == MSG_BOX_SCREEN || AreWeInAUIMenu())
	{
		return;
	}
	// DoMessageBox() shows no second box: wait until the one that is up closes
	if (gMsgBox.BackRegion.uiFlags & MSYS_REGION_EXISTS) return;

	g_gameStates.Set(SOMEONE_BOX_KEY, false);
	if (!IsManuelInLoadedSector()) return;
	DoMessageBox(MSG_BOX_BASIC_STYLE, *GCM->getNewString(NS_SOMEONE_ELSE_IN_SECTOR), GAME_SCREEN, MSG_BOX_FLAG_OK);
}


void NoteQuotesOfOldSave()
{
	auto const entered = [](SGPSector const& sector) { return GetSectorFlagStatus(sector, SF_HAS_ENTERED_TACTICAL) != 0; };
	std::vector<SGPSector> const owned = OwnedSectors();
	auto const is_owned = [&](SGPSector const& sector) { return std::find(owned.begin(), owned.end(), sector) != owned.end(); };

	for (SectorEntry const& e : SECTOR_QUOTES)
	{
		if (entered(e.sector)) NoteSectorQuoteSaid(e.quote.bit);
	}

	MainQuestState state = LoadMainQuestState();
	if (entered(I9) || entered(H10)) state.flags |= MQF_SAID_QUOTE_105;
	if (entered(POWER_PLANT_SECTOR) || CheckFact(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING, 0))
	{
		state.flags |= MQF_BIGGENS_EXPLAINED_FAN;
	}
	if (state.fan != FanState::Running || state.fan_was_stopped || state.passage != FanPassage::NotYet ||
		is_owned(POWER_PLANT_SECTOR))
	{
		state.flags |= MQF_FAN_SEEN;
	}
	bool const in_complex = entered(COMPLEX_SECTOR) || is_owned(COMPLEX_SECTOR);
	if (in_complex) state.flags |= MQF_GATE_QUOTE_SAID;
	if (in_complex || state.fortified_door_open) state.flags |= MQF_FORTIFIED_DOOR_SEEN;
	if (WasSectorLiberated(COMPLEX_TOP_SECTOR) || is_owned(COMPLEX_TOP_SECTOR)) state.flags |= MQF_COMPLEX_TOP_CLEARED;
	SaveMainQuestState(state);

	// The original only forgot them (guiSaveGameVersion < 1005)
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		CFOR_EACH_SOLDIER_INV_SLOT(o, *s)
		{
			if (std::optional<UINT8> const index = NewGunIndex(o->usItem)) NoteGunCommentedOn(*index);
		}
	}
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
