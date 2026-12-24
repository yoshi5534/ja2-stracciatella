#include "SelfTest_Quotes.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Arms_Dealer_Init.h"
#include "Assignments.h"
#include "Auto_Resolve.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Faces.h"
#include "Facts.h"
#include "Finances.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameLoop.h"
#include "GameInstance.h"
#include "GameScreen.h"
#include "Handle_Items.h"
#include "Interface_Dialogue.h"
#include "Isometric_Utils.h"
#include "Items.h"
#include "JAScreens.h"
#include "Logger.h"
#include "LOS.h"
#include "Map_Information.h"
#include "Map_Screen_Interface.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Map_Screen_Interface_Map.h"
#include "MapScreen.h"
#include "Merc_Contract.h"
#include "Merc_Hiring.h"
#include "Message.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "OppList.h"
#include "Overhead.h"
#include "QArray.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "ShopKeeper_Interface.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Profile.h"
#include "Soldier_Tile.h"
#include "Squads.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "Timer_Control.h"
#include "UB_Campaign.h"
#include "UB_GameStart.h"
#include "UB_Items.h"
#include "UB_MainQuest.h"
#include "UB_Mercs.h"
#include "UB_Quotes.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <functional>
#include <set>
#include <utility>
#include <vector>

using namespace SelfTest;

namespace
{

/** The player's own character of HireMercs() in Unfinished Business */
constexpr ProfileID IMP = NUM_HIRED - 1;
/** A merc of A.I.M., without the quotes of Unfinished Business: Vicki, who
 * has the quote about something special (QuoteExp_GotGunOrUsedGun) */
constexpr ProfileID AIM = 4;
/** How long the test waits for the mercs to finish talking, in real time.
 * A skipped line still ends after 300 ms of real time, so a few lines in a
 * row take seconds, however fast the frames come. */
constexpr UINT32 MAX_MS_TALKING = 60000;
constexpr char SECTORS_KEY[] = "ub.quotes.sectors";
constexpr char GUNS_KEY[] = "ub.quotes.guns";
/** Raul, the dealer of Unfinished Business */
constexpr ProfileID RAUL = 74;

SGPSector const H7(7, 8);
SGPSector const H8 = UB::H8_SECTOR;
SGPSector const H9(9, 8);
SGPSector const H10(10, 8);
SGPSector const I9(9, 9);
SGPSector const I10(10, 9);
SGPSector const J12(12, 10);
SGPSector const J13 = UB::POWER_PLANT_SECTOR;
SGPSector const J13_1(13, 10, 1);


/** The quotes the mercs have said since the test began to listen */
std::vector<std::pair<ProfileID, UINT16>> gQuotes;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}

/** Who has said the quote */
std::vector<ProfileID> SaidBy(UINT16 const quote)
{
	std::vector<ProfileID> who;
	for (auto const& [merc, q] : gQuotes)
	{
		if (q == quote) who.push_back(merc);
	}
	return who;
}


/** A quote of event 80, in seconds from the moment it was found */
struct Delayed
{
	ProfileID merc;
	UINT16 quote;
	UINT32 in;

	bool operator==(Delayed const&) const = default;
};

ST::string Describe(std::vector<Delayed> const& quotes)
{
	ST::string s;
	for (Delayed const& d : quotes) s += ST::format(" {}:{}+{}", d.merc, d.quote, d.in);
	return s.empty() ? ST::string(" none") : s;
}


/** The delayed quotes still to come, which are taken out of the events so
 * that none comes later */
std::vector<Delayed> TakeDelayedQuotes()
{
	UINT32 const now = GetWorldTotalSeconds();
	std::vector<Delayed> quotes;
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID != EVENT_UB_DELAYED_MERC_QUOTE) continue;
		Check(e->uiTimeStamp >= now, ST::format("the delayed quote {#x} has not come yet", e->uiParam));
		quotes.push_back({ static_cast<ProfileID>(e->uiParam & 0xFFFF), static_cast<UINT16>(e->uiParam >> 16), e->uiTimeStamp - now });
	}
	DeleteAllStrategicEventsOfType(EVENT_UB_DELAYED_MERC_QUOTE);
	return quotes;
}


SOLDIERTYPE& Merc(ProfileID const id)
{
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(id);
	Check(s != nullptr, ST::format("merc {} is on the team", id));
	return *s;
}


UINT32 SectorBits()
{
	return g_gameStates.HasKey(SECTORS_KEY) ? static_cast<UINT32>(g_gameStates.Get<int32_t>(SECTORS_KEY)) : 0;
}

void ForgetSectorBit(UINT32 const bit)
{
	g_gameStates.Set(SECTORS_KEY, static_cast<int32_t>(SectorBits() & ~bit));
}


void ForgetQuoteFlag(UINT32 const flag)
{
	UB::MainQuestState state = UB::LoadMainQuestState();
	state.flags &= ~flag;
	UB::SaveMainQuestState(state);
}


void SetPassage(UB::FanPassage const passage)
{
	UB::MainQuestState state = UB::LoadMainQuestState();
	state.passage = passage;
	UB::SaveMainQuestState(state);
}


/** Puts the mercs into a squad of their own each, so each can go alone */
void SplitSquad()
{
	FOR_EACH_IN_TEAM(s, OUR_TEAM) AddCharacterToUniqueSquad(s);
}


/** Fails once a wait that began at since (0 until it begins) has lasted
 * MAX_MS_TALKING. */
void CheckInTime(UINT32& since, ST::string const& what)
{
	UINT32 const now = GetJA2Clock();
	if (since == 0) since = std::max(now, 1u);
	Check(now - since < MAX_MS_TALKING, what);
}


/** Returns true once nobody talks anymore */
bool Quiet(UINT32& since)
{
	// Without sound a line lasts 60 ms of real time per character. Skip it,
	// as the player can.
	if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
	if (!DialogueQueueIsEmptyAndNobodyIsTalking())
	{
		CheckInTime(since, ST::format("the mercs stop talking in {} (screen {}, face {}, queue empty {}, paused {}, talk menu {}, conversation {}, last quote {}:{})",
			gWorldSector, guiCurrentScreen, gpCurrentTalkingFace != nullptr, DialogueQueueIsEmpty(), GamePaused(), gfInTalkPanel, (gTacticalStatus.uiFlags & ENGAGED_IN_CONV) != 0,
			gTacticalStatus.ubLastQuoteProfileNUm, gTacticalStatus.ubLastQuoteSaid));
		return false;
	}
	since = 0;
	return true;
}


/** Back to the map once nobody talks anymore. Quotes that began in the
 * tactical view do not end on the map, and one on the map locks the pause
 * while it lasts. Returns true once the map is open. */
bool ToMap(UINT32& since)
{
	if (!Quiet(since)) return false;
	if (guiCurrentScreen == MAP_SCREEN) return true;
	LeaveSector();
	return true;
}


/** Takes the given mercs from the loaded sector into another one, one step
 * per frame, and finds the delayed quotes the entry has brought. */
class Enter
{
public:
	/** Returns true once the mercs stand in the sector. */
	bool Step(std::vector<ProfileID> const& who, SGPSector const& sector, SGPSector const& from)
	{
		switch (phase)
		{
			case QUIET:
				if (!ToMap(since)) return false;
				SELFTEST_PHASE(MAP);
				return false;

			case MAP:
			{
				if (!IsSettledIn(MAP_SCREEN)) return false;
				SLOGI("Self test: entering {}", sector);
				// The loaded sector would not be loaded again
				Check(sector != gWorldSector, ST::format("{} is not the loaded sector", sector));
				DeleteAllStrategicEventsOfType(EVENT_UB_DELAYED_MERC_QUOTE);
				EliminateAllEnemies(sector);
				if (sector.z == 0) SectorInfo[sector.AsByte()].bBloodCats = 0;
				std::set<UINT8> groups;
				for (ProfileID const id : who)
				{
					SOLDIERTYPE const& s = Merc(id);
					if (!groups.insert(s.ubGroupID).second) continue;
					PlaceGroupInSector(*GetGroup(s.ubGroupID), from, sector, false);
					Check(s.sSector == sector, ST::format("merc {} is in {}, not in {}", id, sector, s.sSector));
				}
				ChangeSelectedMapSector(sector);
				Check(sSelMap == sector, ST::format("{} is selected on the map", sector));
				since = 0;
				SELFTEST_PHASE(PLACED);
				return false;
			}

			case PLACED:
				if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
				{
					CheckInTime(since, ST::format("the squad can enter {} (dialogue queue empty {}, pause locked {} by {}, update box {}, last quote {}:{})",
						sector, DialogueQueueIsEmpty(), PauseStateLocked(), guiLockPauseStateLastReasonId, fShowUpdateBox, gTacticalStatus.ubLastQuoteProfileNUm, gTacticalStatus.ubLastQuoteSaid));
					return false;
				}
				RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
				SELFTEST_PHASE(ENTERING);
				return false;

			case ENTERING:
				if (guiCurrentScreen != GAME_SCREEN) return false;
				Check(gfWorldLoaded && gWorldSector == sector, ST::format("{} is loaded, not {}", sector, gWorldSector));
				// Before the first of them could come
				quotes = TakeDelayedQuotes();
				SLOGI("Self test: delayed quotes on entering {}:{}", sector, Describe(quotes));
				SELFTEST_PHASE(SETTLE);
				return false;

			case SETTLE:
				if (!IsSettledIn(GAME_SCREEN)) return false;
				for (ProfileID const id : who)
				{
					Check(Merc(id).bInSector, ST::format("merc {} stands on the map of {}", id, sector));
				}
				SELFTEST_PHASE(QUIET);
				since = 0;
				return true;
		}
		return false;
	}

	/** The delayed quotes of the last entry */
	std::vector<Delayed> quotes;

private:
	enum { QUIET, MAP, PLACED, ENTERING, SETTLE } phase = QUIET;
	/** When the current wait began, 0 if none */
	UINT32 since = 0;
};

Enter gEnter;


/** One merc says the quote of the sector in SECTOR_QUOTE_DELAY seconds, one
 * of those given */
void CheckOneSays(UINT16 const quote, std::vector<ProfileID> const& candidates, ST::string const& where)
{
	std::vector<Delayed> const& q = gEnter.quotes;
	Check(q.size() == 1 && q[0].quote == quote && q[0].in <= UB::SECTOR_QUOTE_DELAY && q[0].in + 1 >= UB::SECTOR_QUOTE_DELAY &&
		std::find(candidates.begin(), candidates.end(), q[0].merc) != candidates.end(),
		ST::format("one merc says quote {} in {} s {}, not{}", quote, UB::SECTOR_QUOTE_DELAY, where, Describe(q)));
}


void CheckNobodySays(ST::string const& where)
{
	Check(gEnter.quotes.empty(), ST::format("nobody says anything {}, not{}", where, Describe(gEnter.quotes)));
}


GridNo FarFrom(GridNo const from)
{
	for (GridNo g = 0; g < WORLD_MAX; ++g)
	{
		if (PythSpacesAway(from, g) < 40 || !GridNoOnVisibleWorldTile(g) || !IsLocationSittableExcludingPeople(g, FALSE)) continue;
		return g;
	}
	Check(false, "the sector has a tile far from the merc");
	return NOWHERE;
}


/** An enemy turns up in sight of the merc, the first one since the sector was
 * entered */
SOLDIERTYPE& EnemyInSightOf(SOLDIERTYPE& seer)
{
	Check(gTacticalStatus.fVirginSector, ST::format("no merc has seen an enemy in {} yet", gWorldSector));
	SECTORINFO& info = SectorInfo[gWorldSector.AsByte()];
	info.ubNumTroops = 1;
	info.ubTroopsInBattle = 1;
	SOLDIERTYPE* const enemy = TacticalCreateEnemySoldier(SOLDIER_CLASS_ARMY);
	Check(enemy != nullptr, "an enemy can be created");
	std::vector<GridNo> tiles;
	for (GridNo g = 0; g < WORLD_MAX; ++g)
	{
		INT16 const d = PythSpacesAway(seer.sGridNo, g);
		if (d < 2 || d > 5 || !GridNoOnVisibleWorldTile(g) || !IsLocationSittableExcludingPeople(g, FALSE)) continue;
		if (!SoldierTo3DLocationLineOfSightTest(&seer, g, 0, 3, 6, TRUE)) continue;
		tiles.push_back(g);
	}
	Check(!tiles.empty(), "there is a tile near the merc in his sight");
	enemy->sInsertionGridNo = tiles.front();
	enemy->bOrders = STATIONARY;
	gQuotes.clear();
	AddSoldierToSector(enemy);
	// Until he sees it, which the line of sight alone does not promise
	for (GridNo const tile : tiles)
	{
		TeleportSoldier(*enemy, tile, true);
		UINT16 const dir = static_cast<UINT16>(GetDirectionToGridNoFromGridNo(tile, seer.sGridNo));
		EVENT_SetSoldierDirection(&seer, dir);
		EVENT_SetSoldierDesiredDirection(&seer, dir);
		AllTeamsLookForAll(FALSE);
		if (seer.bOppList[enemy->ubID] == SEEN_CURRENTLY) break;
	}
	Check(seer.bOppList[enemy->ubID] == SEEN_CURRENTLY, ST::format("merc {} sees the enemy on one of {} tiles", seer.ubProfile, tiles.size()));
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) EnterCombatMode(OUR_TEAM);
	SLOGI("Self test: merc {} on {} sees an enemy on {}", seer.ubProfile, seer.sGridNo, enemy->sGridNo);
	return *enemy;
}


/** The enemy of EnemyInSightOf() goes, and the player wins the battle */
void WinBattle(SOLDIERTYPE& enemy)
{
	TacticalRemoveSoldier(enemy);
	SECTORINFO& info = SectorInfo[gWorldSector.AsByte()];
	info.ubNumTroops = 0;
	info.ubTroopsInBattle = 0;
	Check(CheckForEndOfBattle(FALSE), "the battle is over");
}


/** As WinBattle(), without the box about Manuel's sector, which has steps
 * of its own */
void EndBattle(SOLDIERTYPE& enemy)
{
	WinBattle(enemy);
	DeleteAllStrategicEventsOfType(EVENT_UB_DELAY_SOMEONE_IN_SECTOR_MSGBOX);
}


constexpr char SOMEONE_BOX_KEY[] = "ub.quotes.someone_box";

bool SomeoneBoxDue()
{
	return g_gameStates.HasKey(SOMEONE_BOX_KEY) && g_gameStates.Get<bool>(SOMEONE_BOX_KEY);
}


/** The event that brings the box about someone in the sector, if any */
STRATEGICEVENT const* SomeoneInSectorEvent()
{
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID == EVENT_UB_DELAY_SOMEONE_IN_SECTOR_MSGBOX) return e;
	}
	return nullptr;
}


/** After a battle won in the sector nobody is told that someone else is
 * there, neither by Unfinished Business nor by Jagged Alliance 2 */
void CheckNoSomeoneInSector(ST::string const& where)
{
	Check(SomeoneInSectorEvent() == nullptr, "no box about someone in the sector comes later " + where);
	Check(gpCustomizableTimerCallback != HandleThePlayerBeNotifiedOfSomeoneElseInSector,
		"Jagged Alliance 2 tells of nobody in the sector " + where);
	Check(!SomeoneBoxDue(), "no box about someone in the sector is due " + where);
}


/** The message boxes since the test began to record them */
std::vector<ST::string> gBoxes;

void RecordBox(ST::string const& text)
{
	gBoxes.push_back(text);
}


/** The messages on the screen since the test began to record them */
std::vector<ST::string> gMessages;

void RecordMessage(ST::string const& text)
{
	gMessages.push_back(text);
}


/** Waits for the box about someone in the sector and closes it. Returns
 * true once it has come. */
bool SomeoneBoxComes(UINT32& since)
{
	CheckInTime(since, ST::format("the box about someone in {} comes (due {}, screen {}, dialogue {})",
		gWorldSector, SomeoneBoxDue(), guiCurrentScreen, DialogueActive()));
	if (gBoxes.empty() || !IsSettledIn(MSG_BOX_SCREEN)) return false;
	Check(gBoxes == std::vector<ST::string>{ *GCM->getNewString(NS_SOMEONE_ELSE_IN_SECTOR) },
		ST::format("the box tells of someone else in the sector, not of {} boxes", gBoxes.size()));
	Check(!SomeoneBoxDue(), "the box is no longer due once it is up");
	gBoxes.clear();
	PressKey(SDLK_RETURN);
	since = 0;
	return true;
}




/** The merc says what he says on seeing the first enemy, and nobody else
 * says quote 105 or the usual one */
void CheckSeeEnemyQuote(ProfileID const speaker, UINT16 const quote, ST::string const& where)
{
	UINT16 const other = quote == QUOTE_SEE_ENEMY_VARIATION ? QUOTE_RENEWING_CAUSE_LEARNED_TO_LIKE_BUDDY_ON_TEAM : QUOTE_SEE_ENEMY_VARIATION;
	std::vector<ProfileID> const said = SaidBy(quote);
	ST::string all;
	for (auto const& [merc, q] : gQuotes) all += ST::format(" {}:{}", merc, q);
	Check(said == std::vector<ProfileID>{ speaker }, ST::format("merc {} says quote {} on seeing the first enemy {}, said:{}",
		speaker, quote, where, all));
	Check(SaidBy(other).empty(), ST::format("nobody says quote {} {}", other, where));
}


bool Said105()
{
	return UB::LoadMainQuestState().flags & UB::MQF_SAID_QUOTE_105;
}


/** The warning event for H8, at the time it is due */
STRATEGICEVENT const* H8WarningEvent()
{
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID == EVENT_UB_SECTOR_H8_DONT_WAIT_IN_SECTOR) return e;
	}
	return nullptr;
}


void CheckNoH8Warning(ST::string const& when)
{
	gQuotes.clear();
	gTacticalStatus.ubLastQuoteProfileNUm = NO_PROFILE;
	UB::SayH8Warning();
	Check(SaidBy(QUOTE_LAME_REFUSAL).empty(), "nobody warns about H8 " + when);
}


/** Moves the merc on the map, without loading a sector */
void MoveOnMap(ProfileID const id, SGPSector const& to, SGPSector const& from)
{
	SOLDIERTYPE const& s = Merc(id);
	PlaceGroupInSector(*GetGroup(s.ubGroupID), from, to, false);
	Check(s.sSector == to && !s.fBetweenSectors, ST::format("merc {} is in {}", id, to));
}


/** ub.quotes.guns before the test picks up guns */
UINT32 gGunsBefore;

UINT32 GunBits()
{
	return g_gameStates.HasKey(GUNS_KEY) ? static_cast<UINT32>(g_gameStates.Get<int32_t>(GUNS_KEY)) : 0;
}


/** The bit of the new gun in ub.quotes.guns, its place in the list of the
 * original */
UINT32 GunBit(UINT16 const item)
{
	switch (item)
	{
		case UB::BARRETT:     return 1u << 0;
		case UB::TAR21:       return 1u << 4;
		case UB::HAND_CANNON: return 1u << 7;
	}
	Check(false, ST::format("item {} has a bit in the test", item));
	return 0;
}


ST::string DescribeQuotes()
{
	ST::string all;
	for (auto const& [merc, q] : gQuotes) all += ST::format(" {}:{}", merc, q);
	return all.empty() ? ST::string(" none") : all;
}


/** The merc, with nothing else in his inventory, picks up a worn item (too
 * worn for the quote about something cool) from the ground at his feet. The
 * quotes are recorded from then on. */
void TakeFromGround(ProfileID const id, UINT16 const item)
{
	SOLDIERTYPE& s = Merc(id);
	for (OBJECTTYPE& o : s.inv) DeleteObj(&o);
	s.usQuoteSaidFlags &= ~SOLDIER_QUOTE_SAID_FOUND_SOMETHING_NICE;
	OBJECTTYPE o;
	CreateItem(item, 50, &o);
	INT32 const index = AddItemToPool(s.sGridNo, &o, VISIBLE, s.bLevel, 0, -1);
	gQuotes.clear();
	gOnCharacterDialogue = RecordQuote;
	SoldierGetItemFromWorld(&s, index, s.sGridNo, 0, nullptr);
	Check(FindObj(&s, item) != NO_SLOT, ST::format("merc {} has picked up item {}", id, item));
}


void CheckQuotes(std::vector<std::pair<ProfileID, UINT16>> const& expected, ST::string const& when)
{
	ST::string want;
	for (auto const& [merc, q] : expected) want += ST::format(" {}:{}", merc, q);
	Check(gQuotes == expected, ST::format("{} the mercs say{}, not{}", when, want.empty() ? ST::string(" nothing") : want, DescribeQuotes()));
}


/** The player wants to dismiss the merc in J14-1, where nobody may leave:
 * he says why and stays, nothing appears on the screen. With `again` he has
 * just said it and doesn't repeat himself: the message says it instead. */
void CheckRefusesToLeave(ProfileID const id, UINT16 const quote, bool const again = false)
{
	SOLDIERTYPE& s = Merc(id);
	SGPSector const home = s.sSector;
	s.sSector = UB::TUNNEL_SECTOR;
	gQuotes.clear();
	gMessages.clear();
	gOnCharacterDialogue = RecordQuote;
	gOnScreenMsg = RecordMessage;
	if (again)
	{
		// As once his line has played
		gTacticalStatus.ubLastQuoteProfileNUm = id;
		gTacticalStatus.ubLastQuoteSaid = quote;
	}
	else
	{
		gTacticalStatus.ubLastQuoteProfileNUm = NO_PROFILE;
	}
	// Without the question whether to dismiss him
	BOOLEAN const renewing = gfInContractMenuFromRenewSequence;
	gfInContractMenuFromRenewSequence = TRUE;
	DismissMercInContractMenu(s);
	gfInContractMenuFromRenewSequence = renewing;
	gOnScreenMsg = nullptr;
	gOnCharacterDialogue = nullptr;
	s.sSector = home;
	Check(FindSoldierByProfileIDOnPlayerTeam(id) == &s, ST::format("merc {} stays on the team", id));
	if (again)
	{
		CheckQuotes({}, ST::format("on dismissing merc {} in J14-1 once more", id));
		Check(gMessages == std::vector<ST::string>{ *GCM->getNewString(NS_MERC_WONT_LEAVE_THIS_FAR_EAST) },
			ST::format("the message tells why merc {} stays when he doesn't repeat himself", id));
		return;
	}
	CheckQuotes({ { id, quote } }, ST::format("on dismissing merc {} in J14-1", id));
	Check(gMessages.empty(), ST::format("nothing appears on the screen on dismissing merc {} in J14-1, not {} messages", id, gMessages.size()));
}


/** Gaston buys the new gun from Raul, who has nothing else for sale, and the
 * account pays. Returns true once the trade screen has closed again. */
bool BuyFromRaul(UINT16 const item)
{
	static enum { START, SHOP, OFFER, PAY, LEAVE } step = START;
	static int waited;
	constexpr int TRADE_FRAMES = 300;
	ArmsDealerID const slot = GetArmsDealerIDFromMercID(RAUL);
	switch (step)
	{
		case START:
		{
			SOLDIERTYPE& gaston = Merc(UB::GASTON);
			for (OBJECTTYPE& o : gaston.inv) DeleteObj(&o);
			SelectSoldier(&gaston, SELSOLDIER_FORCE_RESELECT);
			AddDealer(RAUL);
			for (UINT16 i = 0; i != MAXITEMS; ++i) gArmsDealersInventory[slot][i] = DEALER_ITEM_HEADER{};
			gArmsDealersInventory[slot][item].ubTotalItems = 1;
			gArmsDealersInventory[slot][item].ubPerfectItems = 1;
			AddTransactionToPlayersBook(ANONYMOUS_DEPOSIT, 0, GetWorldTotalMin(), 20000);
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			waited = 0;
			EnterShopKeeperInterfaceScreen(RAUL);
			step = SHOP;
			return false;
		}

		case SHOP:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			ClickFirstGoods();
			step = OFFER;
			return false;

		case OFFER:
			if (!ClickTransaction())
			{
				Check(++waited < TRADE_FRAMES, "the purchase from Raul can start");
				return false;
			}
			waited = 0;
			step = PAY;
			return false;

		case PAY:
			// The player pays the rest from his account
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				if (IsSettledIn(MSG_BOX_SCREEN)) PressKey(SDLK_RETURN);
				return false;
			}
			if (gArmsDealersInventory[slot][item].ubTotalItems != 0)
			{
				Check(++waited < TRADE_FRAMES, ST::format("the player buys item {} from Raul", item));
				return false;
			}
			waited = 0;
			step = LEAVE;
			return false;

		case LEAVE:
			if (!LeaveShop())
			{
				Check(++waited < TRADE_FRAMES, "the trade screen of Raul closes");
				return false;
			}
			step = START;
			return true;
	}
	return false;
}


/** The steps of the test with Unfinished Business, one after the other.
 * Each returns true once it is done. */
std::vector<std::function<bool()>> UBSteps()
{
	static UINT32 since = 0;
	static SOLDIERTYPE* enemy = nullptr;
	std::vector<ProfileID> const qualified{ IMP, UB::GASTON, UB::STOGIE };
	std::vector<ProfileID> const all{ IMP, AIM, UB::GASTON, UB::STOGIE };
	return {
		[] {
			StartNewGame();
			HireMercs(IMP, IMP + 1);
			HireMercs(AIM, AIM + 1);
			for (ProfileID const id : { UB::GASTON, UB::STOGIE })
			{
				MERCPROFILESTRUCT& p = GetProfile(id);
				p.bMercStatus           = MERC_OK;
				p.uiDayBecomesAvailable = 0;
				MERC_HIRE_STRUCT h{};
				h.ubProfileID               = id;
				h.sSector                   = g_merc_arrive_sector;
				h.iTotalContractLength      = 7;
				h.fCopyProfileItemsOver     = TRUE;
				h.uiTimeTillMercArrives     = GetMercArrivalTimeOfDay();
				h.ubInsertionCode           = INSERTION_CODE_ARRIVING_GAME;
				h.fUseLandingZoneForArrival = TRUE;
				h.bWhatKindOfMerc           = MERC_TYPE__MERC;
				Check(HireMerc(h) == MERC_HIRE_OK, ST::format("merc {} can be hired", id));
			}
			SetPendingNewScreen(MAP_SCREEN);
			return true;
		},
		[] {
			if (!Land(HeliCrashVideo::Broken, 4)) return false;
			SplitSquad();
			gOnCharacterDialogue = RecordQuote;
			return true;
		},

		// Sector quotes
		[] {
			if (!gEnter.Step({ AIM }, H9, H8)) return false;
			CheckNobodySays("in H9 with only a merc of A.I.M.");
			Check(!(SectorBits() & 0x01), "H9 waits for a merc with the quotes of Unfinished Business");
			return true;
		},
		[=] {
			if (!gEnter.Step(qualified, H8, H7)) return false;
			CheckNobodySays("in H8");
			return true;
		},
		[=] {
			if (!gEnter.Step(qualified, H9, H8)) return false;
			CheckOneSays(QUOTE_HATE_MERC_1_ON_TEAM, qualified, "on entering H9");
			Check(SectorBits() & 0x01, "the quote of H9 has been said");

			// A loaded game says nothing
			ForgetSectorBit(0x01);
			Check(SaveGame("quotes", "quotes"), "the game can be saved");
			LoadSavedGame("quotes");
			UnPauseGame();
			EnterTacticalScreen();
			Check(gWorldSector == H9, "H9 is loaded again");
			std::vector<Delayed> const after_load = TakeDelayedQuotes();
			Check(after_load.empty(), ST::format("nobody says anything after loading a game in H9, not{}", Describe(after_load)));
			g_gameStates.Set(SECTORS_KEY, static_cast<int32_t>(SectorBits() | 0x01));
			return true;
		},
		[=] {
			if (!gEnter.Step(all, I9, H9)) return false;
			CheckOneSays(QUOTE_LEARNED_TO_HATE_MERC_ON_TEAM, qualified, "on entering I9");
			Check(SectorBits() & 0x02, "the quote of I9 has been said");
			return true;
		},
		[=] {
			if (!gEnter.Step(all, H9, I9)) return false;
			CheckNobodySays("on entering H9 again");
			return true;
		},
		[=] {
			if (!gEnter.Step(all, H10, H9)) return false;
			CheckNobodySays("in H10 after I9");
			return true;
		},
		[=] {
			if (!gEnter.Step(all, I10, H10)) return false;
			// Each of them, in the order of the team, one second apart
			std::vector<Delayed> expected;
			UINT32 i = 0;
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (!UB::IsQualifiedMerc(*s)) continue;
				expected.push_back({ s->ubProfile, QUOTE_HATE_MERC_2_ON_TEAM, UB::SECTOR_QUOTE_DELAY + i++ });
			}
			Check(expected.size() == 3, "three mercs with the quotes of Unfinished Business");
			std::vector<Delayed> got = gEnter.quotes;
			// The world clock may have ticked a second between loading the
			// map and the first frame of the tactical view
			bool const late = !got.empty() && got[0].in + 1 == UB::SECTOR_QUOTE_DELAY;
			if (late) for (Delayed& d : got) ++d.in;
			Check(got == expected, ST::format("in I10 the mercs say quote {}:{}, not{}", QUOTE_HATE_MERC_2_ON_TEAM, Describe(expected), Describe(got)));
			Check(SectorBits() & 0x04, "the quote of I10 has been said");
			return true;
		},

		// Quote 105 on the first enemy in I9 and H10
		[] {
			if (!gEnter.Step({ UB::GASTON }, I9, I10)) return false;
			enemy = &EnemyInSightOf(Merc(UB::GASTON));
			CheckSeeEnemyQuote(UB::GASTON, QUOTE_RENEWING_CAUSE_LEARNED_TO_LIKE_BUDDY_ON_TEAM, "in I9");
			Check(Said105(), "quote 105 has been said");
			EndBattle(*enemy);
			return true;
		},
		[] {
			if (!gEnter.Step({ UB::GASTON }, H10, I9)) return false;
			enemy = &EnemyInSightOf(Merc(UB::GASTON));
			CheckSeeEnemyQuote(UB::GASTON, QUOTE_SEE_ENEMY_VARIATION, "in H10 after quote 105");
			EndBattle(*enemy);
			ForgetQuoteFlag(UB::MQF_SAID_QUOTE_105);
			return true;
		},
		[] {
			if (!gEnter.Step({ AIM, UB::STOGIE }, I9, I10)) return false;
			SOLDIERTYPE& aim = Merc(AIM);
			TeleportSoldier(Merc(UB::STOGIE), FarFrom(aim.sGridNo), true);
			enemy = &EnemyInSightOf(aim);
			CheckSeeEnemyQuote(UB::STOGIE, QUOTE_RENEWING_CAUSE_LEARNED_TO_LIKE_BUDDY_ON_TEAM, "in I9 by the merc of A.I.M. with Stogie");
			EndBattle(*enemy);
			ForgetQuoteFlag(UB::MQF_SAID_QUOTE_105);
			return true;
		},
		[] {
			// Gaston leaves H10
			return gEnter.Step({ UB::GASTON }, I10, H10);
		},
		[] {
			if (!gEnter.Step({ AIM }, H10, I9)) return false;
			enemy = &EnemyInSightOf(Merc(AIM));
			CheckSeeEnemyQuote(AIM, QUOTE_SEE_ENEMY_VARIATION, "in H10 by the merc of A.I.M. alone");
			Check(Said105(), "quote 105 counts as said without a merc to say it");
			EndBattle(*enemy);
			return true;
		},

		// The box about Manuel, not recruited, in I9 after a battle won
		[] {
			if (!gEnter.Step({ UB::GASTON }, I9, I10)) return false;
			MERCPROFILESTRUCT const& manuel = GetProfile(UB::MANUEL);
			Check(manuel.sSector == I9 && !(manuel.ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED), "Manuel waits in I9 to be recruited");
			CheckCharacterOnMap(UB::MANUEL, "Manuel");
			SOLDIERTYPE& gaston = Merc(UB::GASTON);
			enemy = &EnemyInSightOf(gaston);
			UINT32 const now = GetWorldTotalSeconds();
			WinBattle(*enemy);
			STRATEGICEVENT const* const e = SomeoneInSectorEvent();
			Check(e && e->uiTimeStamp == now + UB::SOMEONE_IN_SECTOR_DELAY,
				ST::format("the box about Manuel comes {} s after the battle", UB::SOMEONE_IN_SECTOR_DELAY));
			Check(gpCustomizableTimerCallback != HandleThePlayerBeNotifiedOfSomeoneElseInSector, "Jagged Alliance 2 does not tell of him itself");
			// The box waits while the mercs talk
			gTacticalStatus.ubLastQuoteProfileNUm = NO_PROFILE;
			TacticalCharacterDialogue(&gaston, QUOTE_LAME_REFUSAL);
			gBoxes.clear();
			gOnMessageBox = RecordBox;
			WarpGameTime(UB::SOMEONE_IN_SECTOR_DELAY, WARPTIME_PROCESS_EVENTS_NORMALLY);
			Check(SomeoneInSectorEvent() == nullptr, "the event about Manuel has come");
			Check(SomeoneBoxDue(), "the box about Manuel is due");
			Check(!DialogueQueueIsEmptyAndNobodyIsTalking(), "the merc talks when the box is due");
			return true;
		},
		[] {
			if (!DialogueQueueIsEmptyAndNobodyIsTalking())
			{
				Check(gBoxes.empty(), "no box while the merc talks");
				if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
				CheckInTime(since, "the merc stops talking in I9");
				return false;
			}
			since = 0;
			return true;
		},
		[] { return SomeoneBoxComes(since); },
		[] {
			if (!IsSettledIn(GAME_SCREEN)) return false;
			// Due in a saved game
			UB::NoteSomeoneInSector();
			Check(SomeoneBoxDue(), "the box about Manuel is due again");
			Check(SaveGame("quotes", "quotes"), "the game can be saved with the box due");
			LoadSavedGame("quotes");
			UnPauseGame();
			EnterTacticalScreen();
			Check(gWorldSector == I9, "I9 is loaded again");
			Check(SomeoneBoxDue(), "the box about Manuel is still due after loading");
			gBoxes.clear();
			return true;
		},
		[] { return SomeoneBoxComes(since); },
		[] {
			if (!IsSettledIn(GAME_SCREEN)) return false;
			gOnMessageBox = nullptr;
			return true;
		},

		// J13: Manuel or Biggens explain the fan
		[] {
			if (!gEnter.Step({ UB::GASTON }, J13, J12)) return false;
			CheckNobodySays("in J13 without Manuel and Biggens");
			Check(!CheckFact(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING, 0), "the squad knows nothing about the fan (fact 424)");
			Check(SectorBits() & 0x08, "J13 counts as entered");
			SOLDIERCREATE_STRUCT c{};
			c.bTeam            = CIV_TEAM;
			c.ubProfile        = UB::MANUEL;
			c.sSector          = gWorldSector;
			c.sInsertionGridNo = Merc(UB::GASTON).sGridNo;
			SOLDIERTYPE* const manuel = TacticalCreateSoldier(c);
			Check(manuel != nullptr, "Manuel can be created");
			AddSoldierToSector(manuel);
			Check(RecruitRPC(UB::MANUEL), "Manuel can be recruited");
			AddCharacterToUniqueSquad(&Merc(UB::MANUEL));
			return true;
		},
		[] {
			if (!gEnter.Step({ UB::MANUEL }, J12, J13)) return false;
			ForgetSectorBit(0x08);
			return true;
		},
		[] {
			if (!gEnter.Step({ UB::GASTON }, J13, J12)) return false;
			CheckNobodySays("in J13 while Manuel is in J12");
			Check(!CheckFact(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING, 0), "fact 424 stays false while Manuel is elsewhere");
			ForgetSectorBit(0x08);
			return true;
		},
		[] {
			// Gaston joins Manuel, so that J13 is loaded again
			return gEnter.Step({ UB::GASTON }, J12, J13);
		},
		[] {
			if (!gEnter.Step({ UB::MANUEL, UB::GASTON }, J13, J12)) return false;
			std::vector<Delayed> got = gEnter.quotes;
			// A second may have passed since the map was loaded, as in I10
			if (got.size() == 2 && got[0].in + 1 == UB::SECTOR_QUOTE_DELAY) for (Delayed& d : got) ++d.in;
			std::vector<Delayed> const expected{
				{ UB::MANUEL, UB::QUOTE_ENTER_SECTOR_WITH_FAN_1, UB::SECTOR_QUOTE_DELAY },
				{ UB::MANUEL, UB::QUOTE_ENTER_SECTOR_WITH_FAN_2, UB::SECTOR_QUOTE_DELAY } };
			Check(got == expected, ST::format("Manuel explains the fan in J13:{}, not{}", Describe(expected), Describe(got)));
			Check(CheckFact(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING, 0), "Manuel's quotes set fact 424");
			Check(!(UB::LoadMainQuestState().flags & UB::MQF_BIGGENS_EXPLAINED_FAN), "Biggens has not explained the fan");

			SOLDIERCREATE_STRUCT c{};
			c.bTeam            = CIV_TEAM;
			c.ubProfile        = UB::BIGGENS;
			c.sSector          = gWorldSector;
			c.sInsertionGridNo = Merc(UB::GASTON).sGridNo;
			SOLDIERTYPE* const biggens = TacticalCreateSoldier(c);
			Check(biggens != nullptr, "Biggens can be created");
			AddSoldierToSector(biggens);
			Check(RecruitRPC(UB::BIGGENS), "Biggens can be recruited");
			AddCharacterToUniqueSquad(&Merc(UB::BIGGENS));
			return true;
		},
		[] {
			if (!gEnter.Step({ UB::MANUEL }, J12, J13)) return false;
			ForgetSectorBit(0x08);
			SetFactFalse(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING);
			return true;
		},
		[] {
			if (!gEnter.Step({ UB::BIGGENS }, J13, J12)) return false;
			CheckOneSays(UB::QUOTE_ENTER_SECTOR_WITH_FAN_1, { UB::BIGGENS }, "by Biggens in J13 without Manuel");
			Check(UB::LoadMainQuestState().flags & UB::MQF_BIGGENS_EXPLAINED_FAN, "Biggens has explained the fan");
			Check(CheckFact(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING, 0), "Biggens' quote sets fact 424");
			return true;
		},

		// J14-1: the way through the stopped fan
		[] {
			SetPassage(UB::FanPassage::Stopped);
			if (!gEnter.Step({ IMP, AIM, UB::GASTON, UB::STOGIE, UB::MANUEL, UB::BIGGENS }, UB::TUNNEL_SECTOR, J13_1)) return false;
			CheckOneSays(QUOTE_CONTRACT_ACCEPTANCE, { IMP, UB::GASTON, UB::STOGIE, UB::MANUEL, UB::BIGGENS }, "in J14-1 with the whole team");
			Check(SectorBits() & 0x10, "the quote of J14-1 has been said");
			return true;
		},
		[] {
			if (!gEnter.Step({ AIM }, J13, UB::TUNNEL_SECTOR)) return false;
			ForgetSectorBit(0x10);
			return true;
		},
		[] {
			if (!gEnter.Step({ UB::GASTON }, UB::TUNNEL_SECTOR, J13_1)) return false;
			CheckOneSays(QUOTE_CONTRACTS_OVER, { IMP, UB::GASTON, UB::STOGIE, UB::MANUEL, UB::BIGGENS }, "in J14-1 without a merc of the team");
			ForgetSectorBit(0x10);
			SetPassage(UB::FanPassage::BlewUp);
			return true;
		},
		[] {
			return gEnter.Step({ UB::GASTON }, J13, UB::TUNNEL_SECTOR);
		},
		[] {
			if (!gEnter.Step({ UB::GASTON }, UB::TUNNEL_SECTOR, J13_1)) return false;
			CheckNobodySays("in J14-1 after blowing the fan up");
			Check(SectorBits() & 0x10, "J14-1 counts as entered");
			return true;
		},

		// H8: don't wait long
		[] {
			static bool left = false;
			if (!left)
			{
				left = ToMap(since);
				return false;
			}
			if (!IsSettledIn(MAP_SCREEN)) return false;
			for (SGPSector const& s : { H8, H9 })
			{
				SECTORINFO& info = SectorInfo[s.AsByte()];
				info.ubNumAdmins = info.ubNumTroops = info.ubNumElites = 0;
			}
			MoveOnMap(UB::GASTON, H8, H7);
			MoveOnMap(AIM, H8, H7);
			// Arriving in a sector without enemies may have taken it
			UB::SetSectorOwned(H9, false);
			DeleteAllStrategicEventsOfType(EVENT_UB_SECTOR_H8_DONT_WAIT_IN_SECTOR);

			// Not while enemies are left there
			SectorInfo[H8.AsByte()].ubNumTroops = 1;
			UB::SetSectorOwned(H8, true);
			Check(H8WarningEvent() == nullptr, "taking H8 with enemies left brings no warning");
			SectorInfo[H8.AsByte()].ubNumTroops = 0;

			UINT32 const now = GetWorldTotalMin();
			UB::SetSectorOwned(H8, true);
			STRATEGICEVENT const* const e = H8WarningEvent();
			Check(e && e->uiTimeStamp == (now + UB::H8_WARNING_DELAY_MIN) * 60,
				ST::format("the warning about H8 comes {} minutes after taking it", UB::H8_WARNING_DELAY_MIN));
			// Let it come now
			DeleteAllStrategicEventsOfType(EVENT_UB_SECTOR_H8_DONT_WAIT_IN_SECTOR);
			AddStrategicEventUsingSeconds(EVENT_UB_SECTOR_H8_DONT_WAIT_IN_SECTOR, GetWorldTotalSeconds() + 1, 0);
			gQuotes.clear();
			WarpGameTime(1, WARPTIME_PROCESS_EVENTS_NORMALLY);
			Check(SaidBy(QUOTE_LAME_REFUSAL) == std::vector<ProfileID>{ UB::GASTON }, "Gaston warns not to wait long in H8");

			SectorInfo[H8.AsByte()].ubNumTroops = 1;
			CheckNoH8Warning("with enemies in H8");
			SectorInfo[H8.AsByte()].ubNumTroops = 0;
			UB::SetSectorOwned(H9, true);
			CheckNoH8Warning("once the player has H9");
			UB::SetSectorOwned(H9, false);
			MoveOnMap(UB::GASTON, H9, H8);
			UB::SetSectorOwned(H9, false);
			CheckNoH8Warning("with only a merc of A.I.M. in H8");
			MoveOnMap(AIM, H9, H8);
			UB::SetSectorOwned(H9, false);
			CheckNoH8Warning("with nobody in H8");
			gOnCharacterDialogue = nullptr;
			return true;
		},

		// The new guns
		[=] {
			if (!gEnter.Step(all, H9, H8)) return false;
			// The mercs may have brought one along: in this game the Micro Uzi
			gGunsBefore = GunBits();
			Check(!(gGunsBefore & (GunBit(UB::BARRETT) | GunBit(UB::TAR21) | GunBit(UB::HAND_CANNON))),
				ST::format("none of the guns of the test has been commented on yet, not {#x}", gGunsBefore));
			// No quote about the gun, but the one that Jagged Alliance 2 keeps
			// for something cool, which the worn gun is not. Only the hook
			// after picking up from the ground brings it.
			Check(QuoteExpGotGunOrUsedGun(AIM) == QUOTE_FOUND_SOMETHING_SPECIAL, "the merc of A.I.M. has the quote about something special");
			TakeFromGround(AIM, UB::BARRETT);
			CheckQuotes({ { AIM, QUOTE_FOUND_SOMETHING_SPECIAL } }, "on the merc of A.I.M. picking up a Barrett from the ground");
			Check(!(GunBits() & GunBit(UB::BARRETT)), "the Barrett waits for a merc to comment on it");

			// He puts it down, Gaston picks it up
			SOLDIERTYPE& aim = Merc(AIM);
			DeleteObj(&aim.inv[FindObj(&aim, UB::BARRETT)]);
			TakeFromGround(UB::GASTON, UB::BARRETT);
			CheckQuotes({ { UB::GASTON, QUOTE_HATE_MERC_1_ON_TEAM_WONT_RENEW } }, "on Gaston picking up the Barrett");
			Check(GunBits() == (gGunsBefore | GunBit(UB::BARRETT)), "the Barrett has been commented on");

			TakeFromGround(UB::STOGIE, UB::BARRETT);
			CheckQuotes({}, "on Stogie picking up the Barrett after Gaston");
			return true;
		},
		[] {
			if (!Quiet(since)) return false;
			Check(SaveGame("quotes", "quotes"), "the game can be saved");
			LoadSavedGame("quotes");
			UnPauseGame();
			EnterTacticalScreen();
			Check(GunBits() == (gGunsBefore | GunBit(UB::BARRETT)), "the Barrett stays commented on in a loaded game");
			return true;
		},
		[] {
			if (!IsSettledIn(GAME_SCREEN)) return false;
			TakeFromGround(UB::STOGIE, UB::BARRETT);
			CheckQuotes({}, "on Stogie picking up a Barrett after loading");

			TakeFromGround(IMP, UB::HAND_CANNON);
			CheckQuotes({ { IMP, QUOTE_PRECEDENT_TO_REPEATING_ONESELF_RENEW } }, "on the player's character picking up the musket");
			Check(GunBits() == (gGunsBefore | GunBit(UB::BARRETT) | GunBit(UB::HAND_CANNON)), "the musket has been commented on");

			// Not a new gun
			UINT32 const bits = GunBits();
			for (ProfileID const id : { UB::GASTON, AIM })
			{
				TakeFromGround(id, BRASS_KNUCKLES);
				CheckQuotes({}, ST::format("on merc {} picking up item {}", id, BRASS_KNUCKLES));
			}
			Check(GunBits() == bits, "item 49 is no new gun");
			return true;
		},
		[] { return Quiet(since); },
		[] {
			if (!BuyFromRaul(UB::TAR21)) return false;
			Check(FindObj(&Merc(UB::GASTON), UB::TAR21) != NO_SLOT, "Gaston has the TAR21 he has bought");
			Check(SaidBy(QUOTE_HATE_MERC_1_ON_TEAM_WONT_RENEW).empty(), ST::format("nobody comments on the TAR21 in the trade screen, said:{}", DescribeQuotes()));
			Check(GunBits() == (gGunsBefore | GunBit(UB::BARRETT) | GunBit(UB::HAND_CANNON) | GunBit(UB::TAR21)),
				"the TAR21 bought in the trade screen counts as commented on");
			TakeFromGround(UB::STOGIE, UB::TAR21);
			CheckQuotes({}, "on Stogie picking up a TAR21 after the trade screen");
			gOnCharacterDialogue = nullptr;
			return true;
		},

		// The dismissal lock: the mercs say why they stay
		[] { return ToMap(since); },
		[] {
			if (!IsSettledIn(MAP_SCREEN)) return false;
			CheckRefusesToLeave(UB::GASTON, QUOTE_ANSWERING_MACHINE_MSG);
			CheckRefusesToLeave(UB::GASTON, QUOTE_ANSWERING_MACHINE_MSG, true);
			CheckRefusesToLeave(AIM, QUOTE_REFUSING_ORDER);
			return true;
		},
		[] {
			if (!Quiet(since)) return false;
			// Jerry belongs to the crash site, nobody has talked to him
			MERCPROFILESTRUCT& jerry = GetProfile(UB::JERRY);
			jerry.sSector = H7;
			jerry.ubLastDateSpokenTo = 0;
			return true;
		},

		// No box after a battle at the crash site, where Jerry belongs
		[] {
			if (!gEnter.Step({ UB::GASTON }, H7, H8)) return false;
			// Where Jagged Alliance 2 would tell of him
			Check(WildernessSectorWithAllProfiledNPCsNotSpokenWith(H7), "Jagged Alliance 2 would tell of Jerry in H7");
			enemy = &EnemyInSightOf(Merc(UB::GASTON));
			WinBattle(*enemy);
			CheckNoSomeoneInSector("in H7 of Jerry");
			return true;
		},
		// Nor after one in I9 once Manuel is on the team
		[] {
			if (!gEnter.Step({ UB::GASTON }, I9, H7)) return false;
			Check(GetProfile(UB::JERRY).sSector == SGPSector(), "Jerry has left H7 with the squad");
			MERCPROFILESTRUCT& manuel = GetProfile(UB::MANUEL);
			Check(manuel.ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED, "Manuel is on the team");
			SGPSector const home = manuel.sSector;
			manuel.sSector = I9;
			enemy = &EnemyInSightOf(Merc(UB::GASTON));
			WinBattle(*enemy);
			CheckNoSomeoneInSector("in I9 with Manuel on the team");
			manuel.sSector = home;
			return true;
		},
		[] { return Quiet(since); },
	};
}


/** The steps without Unfinished Business */
std::vector<std::function<bool()>> JA2Steps()
{
	static int frames = 0;
	static UINT32 since = 0;
	static SOLDIERTYPE* enemy = nullptr;
	return {
		[] {
			StartNewGame();
			HireMercs(0, 2);
			SetPendingNewScreen(MAP_SCREEN);
			return true;
		},
		[] { return Land(HeliCrashVideo::Broken, 2); },
		[] { return SelectMerc(0, frames); },
		[] {
			// The helicopter leaves, which ends the pause of its drop
			if (PauseStateLocked() || GamePaused()) return false;
			gOnCharacterDialogue = RecordQuote;
			return true;
		},
		[] {
			if (!gEnter.Step({ 0, 1 }, H9, H8)) return false;
			CheckNobodySays("in H9 of Jagged Alliance 2");
			return true;
		},
		[] {
			if (!gEnter.Step({ 0, 1 }, I9, H9)) return false;
			CheckNobodySays("in I9 of Jagged Alliance 2");
			enemy = &EnemyInSightOf(Merc(0));
			Check(!SaidBy(QUOTE_SEE_ENEMY_VARIATION).empty() && SaidBy(QUOTE_RENEWING_CAUSE_LEARNED_TO_LIKE_BUDDY_ON_TEAM).empty(),
				"the first enemy in I9 of Jagged Alliance 2 brings the usual quote");
			WinBattle(*enemy);
			Check(gpCustomizableTimerCallback == HandleThePlayerBeNotifiedOfSomeoneElseInSector,
				"Jagged Alliance 2 looks for someone in the sector after the battle");
			Check(SomeoneInSectorEvent() == nullptr, "Jagged Alliance 2 has no event 81");
			gOnCharacterDialogue = nullptr;
			return true;
		},
		[] {
			if (!Quiet(since)) return false;
			// The number of the Barrett in Unfinished Business
			TakeFromGround(0, 43);
			CheckQuotes({}, "in Jagged Alliance 2 on picking up a worn item 43");
			Check(!g_gameStates.HasKey(GUNS_KEY), "Jagged Alliance 2 keeps no new guns");
			gOnCharacterDialogue = nullptr;
			return true;
		},
	};
}

}


bool SelfTest::QuotesStep()
{
	static std::vector<std::function<bool()>> const steps = UB::IsActive() ? UBSteps() : JA2Steps();
	static size_t current = 0;
	if (!steps[current]()) return false;
	return ++current == steps.size();
}
