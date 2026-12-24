#include "SelfTest_Sectors.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "Campaign_Types.h"
#include "Dialogue_Control.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "Interface_Panels.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Map_Screen_Interface_Map.h"
#include "MapScreen.h"
#include "MessageBoxScreen.h"
#include "Overhead.h"
#include "Queen_Command.h"
#include "Soldier_Init_List.h"
#include "Soldier_Profile.h"
#include "Squads.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "Strategic_Pathing.h"
#include "UB_MainQuest.h"
#include "UnfinishedBusiness.h"
#include "World_Items.h"
#include "WorldDef.h"

#include <string_theory/format>

#include <algorithm>
#include <vector>

using SelfTest::Check;

namespace
{

struct Visit
{
	char const* sector;
	INT8 z;
	/** The neighbour the squad comes from. It decides where the squad enters the map. */
	char const* from;
};

/** All 23 sectors of Unfinished Business. H7 comes last, the squad lands there. */
constexpr Visit VISITS[] = {
	{ "H8",  0, "H7"  },
	{ "H9",  0, "H8"  },
	{ "H10", 0, "H9"  },
	{ "H11", 0, "I11" },
	{ "I9",  0, "H9"  },
	{ "I10", 0, "I9"  },
	{ "I11", 0, "I10" },
	{ "I12", 0, "I11" },
	{ "I13", 0, "I12" },
	{ "J11", 0, "I11" },
	{ "J12", 0, "J11" },
	{ "J13", 0, "J12" },
	{ "K15", 0, "K14" },
	{ "K16", 0, "K15" },
	{ "I13", 1, "I12" },
	{ "J13", 1, "J12" },
	{ "J14", 1, "J13" },
	{ "K14", 1, "K13" },
	{ "K15", 1, "K14" },
	{ "K15", 2, "K14" },
	{ "L15", 2, "K15" },
	{ "L15", 3, "L14" },
	{ "H7",  0, "H8"  },
};

/** Frames the squad spends in each sector */
constexpr int FRAMES_IN_SECTOR = 50;
/** Frames until the mercs have said what they have to say */
constexpr int MAX_FRAMES_TALKING = 600;


int CountEnemiesOnMap()
{
	int n = 0;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife > 0) ++n;
	}
	return n;
}


/** Places for enemies on the map that has been loaded */
int CountEnemyPlacements()
{
	int n = 0;
	CFOR_EACH_SOLDIERINITNODE(i)
	{
		if (i->pBasicPlacement->bTeam == ENEMY_TEAM) ++n;
	}
	return n;
}


/** The money that lies in H9 and I10 on the first entry is there, with the
 * amounts of the original for the difficulty. */
void CheckMoneyOfFirstEntry(SGPSector const& sector, int const difficulty)
{
	struct Money { char const* sector; GridNo gridno; UINT32 easy, medium, hard; };
	static constexpr Money FIRST_ENTRY_MONEY[] = {
		{ "H9",   9026, 15000, 10000, 7000 },
		{ "I10", 11894,  8000,  4000, 3000 },
		{ "I10",  7906, 12000,  6000, 5000 },
	};
	ST::string const name = sector.AsLongString();
	for (Money const& m : FIRST_ENTRY_MONEY)
	{
		if (SGPSector::FromShortString(m.sector) != sector) continue;
		UINT32 const amount = difficulty == DIF_LEVEL_EASY ? m.easy : difficulty == DIF_LEVEL_MEDIUM ? m.medium : m.hard;
		std::vector<UINT32> found;
		CFOR_EACH_WORLD_ITEM(wi)
		{
			if (wi.sGridNo == m.gridno && wi.o.usItem == MONEY) found.push_back(wi.o.uiMoneyAmount);
		}
		Check(found == std::vector<UINT32>{ amount }, ST::format("{} has {} dollars on tile {}, found {} piles of money",
			name, amount, m.gridno, found.size()));
	}
	UB::MainQuestState const state = UB::LoadMainQuestState();
	if (sector == SGPSector::FromShortString("H9"))
	{
		Check((state.flags & UB::MQF_MONEY_IN_H9_PLACED) != 0, "the money of H9 is marked as placed");
	}
	if (sector == SGPSector::FromShortString("I10"))
	{
		Check((state.flags & UB::MQF_MONEY_IN_I10_PLACED) != 0, "the money of I10 is marked as placed");
	}
}

}


SOLDIERTYPE& SelfTest::FirstMerc()
{
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(0));
	Check(s != nullptr, "the merc is on the team");
	return *s;
}


void SelfTest::SwapIntoFirstSquad(ProfileID const id)
{
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(id);
	Check(s != nullptr, ST::format("merc {} is on the team", id));
	INT8 const first = FirstMerc().bAssignment;
	INT8 const other = s->bAssignment;
	if (other == first) return;
	SOLDIERTYPE* out = nullptr;
	FOR_EACH_IN_SQUAD(i, first) out = *i;
	Check(out != nullptr && out != &FirstMerc(), "the first squad has another merc");
	Check(AddCharacterToSquad(out, other), ST::format("{} can go into squad {}", out->name, other));
	Check(AddCharacterToSquad(s, first), ST::format("{} can go into squad {}", s->name, first));
}


void SelfTest::LeaveSector()
{
	if (gTacticalStatus.uiFlags & INCOMBAT) ExitCombatMode();
	gTacticalStatus.fEnemyInSector = FALSE;
	GoToMapScreenFromTactical();
}


UINT8 SelfTest::Place(SGPSector const& sector, SGPSector const& from)
{
	SOLDIERTYPE const& s = FirstMerc();
	PlaceGroupInSector(*GetGroup(s.ubGroupID), from, sector, false);
	Check(s.sSector == sector, ST::format("the squad is in {}, not in {}", sector.AsLongString(), s.sSector.AsLongString()));

	if (sector == SGPSector::FromShortString("K16"))
	{
		// The map does not let the player select K16, it has no way in
		sSelMap = sector;
	}
	else
	{
		ChangeSelectedMapSector(sector);
	}
	Check(sSelMap == sector, ST::format("{} is selected on the map", sector.AsLongString()));
	return NumEnemiesInAnySector(sector);
}


void SelfTest::CheckSquadIn(SGPSector const& sector)
{
	ST::string const name = sector.AsLongString();
	Check(gfWorldLoaded && gWorldSector == sector, ST::format("{} is loaded, not {}", name, gWorldSector.AsLongString()));
	UINT8 const group = FirstMerc().ubGroupID;
	int mercs = 0;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->ubGroupID != group) continue;
		++mercs;
		Check(s->sSector == sector, ST::format("{} is in {}, not in {}", s->name, name, s->sSector.AsLongString()));
		Check(s->bInSector && 0 <= s->sGridNo && s->sGridNo < WORLD_MAX, ST::format("{} stands on the map of {}", s->name, name));
	}
	Check(mercs > 0, ST::format("the squad has entered {}", name));
}


bool SelfTest::SectorsStep(int const difficulty)
{
	static enum { START, LANDING, MAP, PLACED, ENTERING, SECTOR, QUIET } phase = START;
	static size_t current = 0;
	static int frames = 0;
	static UINT8 strategic = 0;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			StartNewGame(difficulty);
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			LeaveSector();
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Visit const& v = VISITS[current];
			SGPSector const sector = SGPSector::FromShortString(v.sector, v.z);
			SLOGI("Self test: entering {}", sector.AsLongString());
			strategic = Place(sector, SGPSector::FromShortString(v.from, v.z));
			frames = 0;
			SELFTEST_PHASE(PLACED);
			return false;
		}

		case PLACED:
			// The tactical view opens once nobody is talking anymore
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, ST::format("the squad can enter {}", sSelMap.AsLongString()));
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(ENTERING);
			return false;

		case ENTERING:
		{
			if (guiCurrentScreen != GAME_SCREEN) return false;
			Visit const& v = VISITS[current];
			CheckSquadIn(SGPSector::FromShortString(v.sector, v.z));
			frames = 0;
			SELFTEST_PHASE(SECTOR);
			return false;
		}

		case SECTOR:
		{
			Visit const& v = VISITS[current];
			SGPSector const sector = SGPSector::FromShortString(v.sector, v.z);
			ST::string const name = sector.AsLongString();
			Check(guiCurrentScreen == GAME_SCREEN, ST::format("the tactical view of {} stays open, not screen {}",
				name, static_cast<int>(guiCurrentScreen)));
			if (++frames < FRAMES_IN_SECTOR) return false;

			CheckSquadIn(sector);
			// A battle holds as many enemies as the map has places for. That is never less than a full strategic group.
			int const placements = CountEnemyPlacements();
			int const enemies = CountEnemiesOnMap();
			SLOGI("Self test: {} has {} enemies on the map, {} on the strategic map, {} places for them",
				name, enemies, strategic, placements);
			Check(placements >= std::min<int>(strategic, MAX_STRATEGIC_TEAM_SIZE),
				ST::format("{} has places for {} enemies, not only {}", name, std::min<int>(strategic, MAX_STRATEGIC_TEAM_SIZE), placements));
			int const expected = std::min<int>(strategic, placements);
			Check(enemies == expected, ST::format("{} enemies in {}, not {}", expected, name, enemies));
			Check(NumEnemiesInAnySector(sector) == strategic,
				ST::format("the strategic map still has {} enemies in {}, not {}", strategic, name, NumEnemiesInAnySector(sector)));
			CheckMoneyOfFirstEntry(sector, difficulty);

			frames = 0;
			SELFTEST_PHASE(QUIET);
			return false;
		}

		case QUIET:
			// The squad leaves once nobody talks anymore. Quotes that began here did not end on the map.
			if (!DialogueQueueIsEmptyAndNobodyIsTalking())
			{
				Check(++frames < MAX_FRAMES_TALKING, ST::format("the mercs stop talking in {}", gWorldSector.AsLongString()));
				return false;
			}
			if (++current == std::size(VISITS)) return true;
			LeaveSector();
			SELFTEST_PHASE(MAP);
			return false;
	}
	return false;
}


bool SelfTest::MarchStep()
{
	static char const* const ROUTE[] = { "H7", "H8", "H9", "I9", "I10", "I11", "I12", "J12", "J13" };
	/** Long enough for any step of the march, in minutes */
	constexpr UINT32 MAX_STEP_TIME = 24 * 60;
	static enum { START, LANDING, MAP, WALKING } phase = START;
	static size_t next = 1;
	static UINT32 departure = 0;
	/** The sectors in which the map has told the squad about somebody */
	static ST::string told;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			SGPSector const sector = SGPSector::FromShortString(ROUTE[next]);
			SECTORINFO& info = SectorInfo[sector.AsByte()];
			info.ubNumAdmins = info.ubNumTroops = info.ubNumElites = 0;
			Check(NumEnemiesInSector(sector) == 0, ST::format("there are no enemies in {}", sector));

			// What the map does once the player has chosen and confirmed the destination
			SOLDIERTYPE& s = FirstMerc();
			PlotPathForCharacter(s, sector, false);
			Check(GetLengthOfMercPath(&s) > 0, ST::format("the squad has a way to {}", sector));
			RebuildWayPointsForGroupPath(s.pMercPath, *GetGroup(s.ubGroupID));
			Check(s.fBetweenSectors, ST::format("the squad is on its way to {}", sector));
			departure = GetWorldTotalMin();
			SELFTEST_PHASE(WALKING);
			return false;
		}

		case WALKING:
		{
			SGPSector const sector = SGPSector::FromShortString(ROUTE[next]);
			SOLDIERTYPE const& s = FirstMerc();
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				// Somebody the squad has not met yet waits in a sector of the wilderness
				if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
				Check(gMsgBox.usFlags == MSG_BOX_FLAG_OK, "the squad has reached its destination, nobody asks whether to go on");
				told += ST::format(" {}", sector);
				PressKey(SDLK_RETURN);
				return false;
			}
			if (s.fBetweenSectors)
			{
				Check(GetWorldTotalMin() - departure < MAX_STEP_TIME, ST::format("the squad arrives in {}", sector));
				WarpGameTime(5 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			Check(s.sSector == sector, ST::format("the squad has arrived in {}, not in {}", sector, s.sSector));
			SLOGI("Self test: the squad has arrived in {} after {} minutes", sector, GetWorldTotalMin() - departure);
			if (++next == std::size(ROUTE))
			{
				// Manuel in I9 and Rudy in J13. Betty, Raul and Biggens wait in towns.
				Check(told == " I9 J13", ST::format("the squad has been told about somebody in I9 and J13, not in{}", told));
				return true;
			}
			SELFTEST_PHASE(MAP);
			return false;
		}
	}
	return false;
}
