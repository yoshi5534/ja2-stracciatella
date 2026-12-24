#include "SelfTest_Strength.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "Campaign_Types.h"
#include "ContentManager.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GamePolicy.h"
#include "GameSettings.h"
#include "Interface_Panels.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Bottom.h"
#include "MapScreen.h"
#include "Overhead.h"
#include "Soldier_Create.h"
#include "Soldier_Init_List.h"
#include "Soldier_Profile.h"
#include "Strategic_Movement.h"
#include "StrategicMap.h"
#include "Tactical_Save.h"
#include "UB_EnemyStrength.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <array>
#include <vector>

using SelfTest::Check;

namespace
{

/** What the squad should meet in H9 */
struct Expected
{
	int modifier;
	/** Of the experience levels */
	INT8 shift;
	/** Of the stats */
	double scale;
};

/** Unfinished Business, H9 at the start of the game: the progress of 44%
 * gives 5 + 22, the location 14, the difficulty 0 or 10. The experience levels
 * go 2 down on easy, as the mercs have level 1, and 1 up on hard, as the best
 * merc has level 10. The stats are 10% lower or higher. */
Expected const UB_EASY{ 41, -2, 0.9 };
Expected const UB_HARD{ 51, +1, 1.1 };
/** Jagged Alliance 2 as it was before */
Expected const JA2_EASY{ 10, 0, 1.0 };
Expected const JA2_HARD{ 30, 0, 1.0 };

/** Fewer would make the means too random */
constexpr int MIN_SOLDIERS = 15;
/** The ratios of the means differ this much from the scale at most. Rounding
 * moves each placed stat by up to 0.5, the random stats differ more. */
constexpr double MAX_PLACED_RATIO_ERROR = 0.01;
constexpr double MAX_RANDOM_RATIO_ERROR = 0.05;
/** Frames until the mercs have said what they have to say */
constexpr int MAX_FRAMES_TALKING = 600;

SGPSector const H8(8, 8);
SGPSector const H9(9, 8);


SOLDIERTYPE& FirstMerc()
{
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(0));
	Check(s != nullptr, "the merc is on the team");
	return *s;
}


/** The best merc has the given level, all others level 1 */
void SetMercLevels(INT8 const best)
{
	FOR_EACH_IN_TEAM(s, OUR_TEAM) s->bExpLevel = 1;
	FirstMerc().bExpLevel = best;
}


/** Only elites in H9, as many as there can be. Patrols of Jagged Alliance 2
 * in H9 would join them, and the game would not keep them in the temp file. */
void FillH9WithElites()
{
	SECTORINFO& info = SectorInfo[H9.AsByte()];
	info.ubNumAdmins = 0;
	info.ubNumTroops = 0;
	info.ubNumElites = MAX_STRATEGIC_TEAM_SIZE;
	FOR_EACH_GROUP_SAFE(g)
	{
		if (!g->fPlayer && g->ubSector == H9) RemoveGroup(*g);
	}
}


/** The placement on the map a soldier comes from, if it has its own stats */
SOLDIERCREATE_STRUCT const* DetailedPlacementOf(SOLDIERTYPE const& s)
{
	CFOR_EACH_SOLDIERINITNODE(i)
	{
		if (i->pSoldier == &s) return i->pDetailedPlacement;
	}
	return nullptr;
}


/** Sums of the stats of a group of soldiers */
struct Sums
{
	int soldiers = 0;
	double scaled = 0;
	double unscaled = 0;
	double marksmanship = 0;

	/** Random stats: those that are scaled against those that are not,
	 * medical, mechanical and explosives */
	void AddRandom(SOLDIERTYPE const& s)
	{
		++soldiers;
		scaled       += (s.bMarksmanship + s.bAgility + s.bDexterity + s.bStrength + s.bWisdom + s.bLeadership + s.bLifeMax) / 7.0;
		unscaled     += (s.bMedical + s.bMechanical + s.bExplosive) / 3.0;
		marksmanship += s.bMarksmanship;
	}

	void CheckRatio(char const* const group, double const scale, double const max_error) const
	{
		if (soldiers == 0) return;
		double const ratio = scaled / unscaled;
		SLOGI("Self test: {} {}, marksmanship {.1f}, ratio {.3f}",
			soldiers, group, marksmanship / soldiers, ratio);
		if (soldiers < MIN_SOLDIERS) return;
		Check(scale - max_error <= ratio && ratio <= scale + max_error,
			ST::format("the stats of the {} are {} times what they would be, not {.3f}", group, scale, ratio));
	}
};


/** Elites from placements with stats of their own are compared to the
 * placement. The others have random stats: those that are scaled are compared
 * to those that are not, medical, mechanical and explosives. */
void CheckElites(Expected const& e)
{
	int const modifier = CalcDifficultyModifier(SOLDIER_CLASS_ELITE);
	SLOGI("Self test: difficulty modifier in H9 {}", modifier);
	Check(modifier == e.modifier, ST::format("the difficulty modifier in H9 is {}, not {}", e.modifier, modifier));

	Sums placed;
	Sums random;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->ubSoldierClass != SOLDIER_CLASS_ELITE || s->ubProfile != NO_PROFILE) continue;
		SOLDIERCREATE_STRUCT const* const dp = DetailedPlacementOf(*s);
		ST::string const name = ST::format("elite {}", s->ubID);
		if (dp && dp->bExpLevel != -1)
		{
			UINT8 const expected = UB::ShiftedExpLevel(dp->bExpLevel, e.shift);
			Check(s->bExpLevel == expected, ST::format("{} has level {}, not {}", name, expected, s->bExpLevel));
		}
		else
		{
			// Without a level of their own elites have levels from the game policy
			UINT8 const lowest  = UB::ShiftedExpLevel(gamepolicy(enemy_elite_minimum_level), e.shift);
			UINT8 const highest = UB::ShiftedExpLevel(gamepolicy(enemy_elite_maximum_level), e.shift);
			Check(lowest <= s->bExpLevel && s->bExpLevel <= highest,
				ST::format("{} has a level from {} to {}, not {}", name, lowest, highest, s->bExpLevel));
		}

		if (dp && dp->bMarksmanship != -1)
		{
			++placed.soldiers;
			placed.scaled       += s->bMarksmanship;
			placed.unscaled     += dp->bMarksmanship;
			placed.marksmanship += s->bMarksmanship;
		}
		else
		{
			random.AddRandom(*s);
		}
	}
	placed.CheckRatio("elites with placed stats", e.scale, MAX_PLACED_RATIO_ERROR);
	random.CheckRatio("elites with random stats", e.scale, MAX_RANDOM_RATIO_ERROR);
	Check(std::max(placed.soldiers, random.soldiers) >= MIN_SOLDIERS,
		ST::format("at least {} elites of one kind in H9, not {} and {}", MIN_SOLDIERS, placed.soldiers, random.soldiers));
}


/** What can change about a soldier: the stats Unfinished Business scales and the level */
using Strength = std::array<int, 8>;

Strength StrengthOf(SOLDIERTYPE const& s)
{
	return { s.bExpLevel, s.bLifeMax, s.bAgility, s.bDexterity, s.bMarksmanship, s.bStrength, s.bWisdom, s.bLeadership };
}


/** The strength of all enemies in the sector who are alive */
std::vector<Strength> EnemyStrengths()
{
	std::vector<Strength> strengths;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife != 0) strengths.push_back(StrengthOf(*s));
	}
	return strengths;
}


/** The enemies who were in the sector before have come back from the temp
 * file as they were: scaled and shifted only once. The game may put some
 * new ones in place of a few of them. */
void CheckReturned(std::vector<Strength> survivors)
{
	int returned = 0;
	CFOR_EACH_SOLDIERINITNODE(i)
	{
		SOLDIERTYPE const* const s = i->pSoldier;
		if (!i->restored || !s || s->bTeam != ENEMY_TEAM || s->bLife == 0) continue;
		++returned;
		auto const it = std::find(survivors.begin(), survivors.end(), StrengthOf(*s));
		Check(it != survivors.end(), ST::format("enemy {} is back with the stats and the level he had", s->ubID));
		survivors.erase(it);
	}
	SLOGI("Self test: {} enemies are back in H9 as they were, {} did not come back", returned, survivors.size());
	Check(returned >= MIN_SOLDIERS, ST::format("at least {} enemies are back in H9, not {}", MIN_SOLDIERS, returned));
}


/** Troops that the strategic AI sends, to attack or as reinforcements, keep
 * their stats, as in the original. Administrators get scaled ones. The
 * enemies of the sector make room for them. */
void CheckCreatedSoldiers(Expected const& e)
{
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM) TacticalRemoveSoldier(*s);
	Sums troops;
	Sums admins;
	for (int i = 0; i < MIN_SOLDIERS; ++i)
	{
		SOLDIERTYPE* const troop = TacticalCreateEnemySoldier(SOLDIER_CLASS_ARMY);
		SOLDIERTYPE* const admin = TacticalCreateEnemySoldier(SOLDIER_CLASS_ADMINISTRATOR);
		Check(troop && admin, "the strategic AI can create soldiers");
		troops.AddRandom(*troop);
		admins.AddRandom(*admin);
	}
	troops.CheckRatio("created troops", 1.0, MAX_RANDOM_RATIO_ERROR);
	admins.CheckRatio("created administrators", e.scale, MAX_RANDOM_RATIO_ERROR);
}


/** Back to the map. A battle in the sector would keep the squad from entering
 * another one, so it ends here, as if the squad had slipped away. */
void LeaveSector()
{
	if (gTacticalStatus.uiFlags & INCOMBAT) ExitCombatMode();
	gTacticalStatus.fEnemyInSector = FALSE;
	GoToMapScreenFromTactical();
}

}


bool SelfTest::StrengthStep(int const difficulty)
{
	/** H9, H8 to let H9 go, and H9 again */
	static SGPSector const VISITS[] = { H9, H8, H9 };
	static enum { START, LANDING, MAP, PLACED, ENTERING } phase = START;
	static size_t visit = 0;
	static int frames = 0;
	static std::vector<Strength> survivors;
	bool const hard = difficulty == DIF_LEVEL_HARD;
	Expected const& e = UB::IsActive() ? (hard ? UB_HARD : UB_EASY) : (hard ? JA2_HARD : JA2_EASY);
	switch (phase)
	{
		case START:
			StartNewGame(difficulty);
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			// Omerta has enemies in Jagged Alliance 2. They would keep the squad from entering H9.
			LeaveSector();
			SetMercLevels(hard ? 10 : 1);
			FillH9WithElites();
			// Nobody in the way back
			SectorInfo[H8.AsByte()].ubNumAdmins = 0;
			SectorInfo[H8.AsByte()].ubNumTroops = 0;
			SectorInfo[H8.AsByte()].ubNumElites = 0;
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			SGPSector const& sector = VISITS[visit];
			PlaceGroupInSector(*GetGroup(FirstMerc().ubGroupID), sector == H9 ? H8 : H9, sector, false);
			// What the map does when the squad has left the loaded sector. With
			// enemies in it, that ends their battle and keeps them in a temp file.
			CheckAndHandleUnloadingOfCurrentWorld();
			ChangeSelectedMapSector(sector);
			frames = 0;
			SELFTEST_PHASE(PLACED);
			return false;
		}

		case PLACED:
			// The tactical view opens once nobody is talking anymore
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, ST::format("the squad can enter {}", VISITS[visit]));
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(ENTERING);
			return false;

		case ENTERING:
		{
			if (guiCurrentScreen != GAME_SCREEN) return false;
			SGPSector const& sector = VISITS[visit];
			Check(gfWorldLoaded && gWorldSector == sector, ST::format("{} is loaded, not {}", sector, gWorldSector));
			switch (visit)
			{
				case 0:
					CheckElites(e);
					survivors = EnemyStrengths();
					break;

				case 1:
					Check(GetSectorFlagStatus(H9, SF_ENEMY_PRESERVED_TEMP_FILE_EXISTS),
						"the enemies of H9 wait in the temp file");
					break;

				case 2:
				{
					CheckReturned(survivors);
					CheckCreatedSoldiers(e);
					return true;
				}
			}
			LeaveSector();
			++visit;
			SELFTEST_PHASE(MAP);
			return false;
		}
	}
	return false;
}
