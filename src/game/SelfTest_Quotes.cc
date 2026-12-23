#include "SelfTest_Quotes.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Auto_Resolve.h"
#include "Campaign_Types.h"
#include "Dialogue_Control.h"
#include "Faces.h"
#include "Facts.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Interface_Dialogue.h"
#include "Isometric_Utils.h"
#include "JAScreens.h"
#include "Logger.h"
#include "LOS.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Map_Screen_Interface_Map.h"
#include "MapScreen.h"
#include "Merc_Hiring.h"
#include "OppList.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Profile.h"
#include "Soldier_Tile.h"
#include "Squads.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "UB_Campaign.h"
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
/** A merc of A.I.M., without the quotes of Unfinished Business */
constexpr ProfileID AIM = 0;
/** Frames until the mercs have said what they have to say */
constexpr int MAX_FRAMES_TALKING = 600;
constexpr char SECTORS_KEY[] = "ub.quotes.sectors";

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


/** Back to the map once nobody talks anymore. Quotes that began in the
 * tactical view do not end on the map. Returns true once the map is open. */
bool ToMap(int& frames)
{
	if (guiCurrentScreen == MAP_SCREEN) return true;
	// Without sound a line lasts 60 ms of real time per character, much
	// longer than the frames count. Skip it, as the player can.
	if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
	if (!DialogueQueueIsEmptyAndNobodyIsTalking())
	{
		Check(++frames < MAX_FRAMES_TALKING, ST::format("the mercs stop talking in {} (talk menu {}, conversation {}, last quote {}:{})",
			gWorldSector, gfInTalkPanel, (gTacticalStatus.uiFlags & ENGAGED_IN_CONV) != 0,
			gTacticalStatus.ubLastQuoteProfileNUm, gTacticalStatus.ubLastQuoteSaid));
		return false;
	}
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
				if (!ToMap(frames)) return false;
				phase = MAP;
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
				frames = 0;
				phase = PLACED;
				return false;
			}

			case PLACED:
				if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
				{
					Check(++frames < MAX_FRAMES_TALKING, ST::format("the squad can enter {}", sector));
					return false;
				}
				RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
				phase = ENTERING;
				return false;

			case ENTERING:
				if (guiCurrentScreen != GAME_SCREEN) return false;
				Check(gfWorldLoaded && gWorldSector == sector, ST::format("{} is loaded, not {}", sector, gWorldSector));
				// Before the first of them could come
				quotes = TakeDelayedQuotes();
				SLOGI("Self test: delayed quotes on entering {}:{}", sector, Describe(quotes));
				phase = SETTLE;
				return false;

			case SETTLE:
				if (!IsSettledIn(GAME_SCREEN)) return false;
				for (ProfileID const id : who)
				{
					Check(Merc(id).bInSector, ST::format("merc {} stands on the map of {}", id, sector));
				}
				phase = QUIET;
				frames = 0;
				return true;
		}
		return false;
	}

	/** The delayed quotes of the last entry */
	std::vector<Delayed> quotes;

private:
	enum { QUIET, MAP, PLACED, ENTERING, SETTLE } phase = QUIET;
	int frames = 0;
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


/** The enemy of EnemyInSightOf() goes, and the battle ends */
void EndBattle(SOLDIERTYPE& enemy)
{
	TacticalRemoveSoldier(enemy);
	SECTORINFO& info = SectorInfo[gWorldSector.AsByte()];
	info.ubNumTroops = 0;
	info.ubTroopsInBattle = 0;
	Check(CheckForEndOfBattle(FALSE), "the battle is over");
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


/** The steps of the test with Unfinished Business, one after the other.
 * Each returns true once it is done. */
std::vector<std::function<bool()>> UBSteps()
{
	static int frames = 0;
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
				left = ToMap(frames);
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
	};
}


/** The steps without Unfinished Business */
std::vector<std::function<bool()>> JA2Steps()
{
	static int frames = 0;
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
			EndBattle(*enemy);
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
