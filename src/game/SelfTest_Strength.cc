#include "SelfTest_Strength.h"
#include "SelfTest_Game.h"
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
#include "UB_EnemyStrength.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>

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
constexpr int MIN_ELITES = 15;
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


/** Only elites in H9, as many as there can be */
void FillH9WithElites()
{
	SECTORINFO& info = SectorInfo[H9.AsByte()];
	info.ubNumAdmins = 0;
	info.ubNumTroops = 0;
	info.ubNumElites = MAX_STRATEGIC_TEAM_SIZE;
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


/** Sums of the stats of a group of elites */
struct Sums
{
	int elites = 0;
	double scaled = 0;
	double unscaled = 0;
	double marksmanship = 0;

	void CheckRatio(char const* const group, Expected const& e, double const max_error) const
	{
		if (elites == 0) return;
		double const ratio = scaled / unscaled;
		SLOGI("Self test: {} elites with {} stats, marksmanship {.1f}, ratio {.3f}",
			elites, group, marksmanship / elites, ratio);
		if (elites < MIN_ELITES) return;
		Check(e.scale - max_error <= ratio && ratio <= e.scale + max_error,
			ST::format("the {} stats of the elites are {} times what they would be, not {.3f}", group, e.scale, ratio));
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
			++placed.elites;
			placed.scaled       += s->bMarksmanship;
			placed.unscaled     += dp->bMarksmanship;
			placed.marksmanship += s->bMarksmanship;
		}
		else
		{
			++random.elites;
			random.scaled       += (s->bMarksmanship + s->bAgility + s->bDexterity + s->bStrength + s->bWisdom + s->bLeadership + s->bLifeMax) / 7.0;
			random.unscaled     += (s->bMedical + s->bMechanical + s->bExplosive) / 3.0;
			random.marksmanship += s->bMarksmanship;
		}
	}
	placed.CheckRatio("placed", e, MAX_PLACED_RATIO_ERROR);
	random.CheckRatio("random", e, MAX_RANDOM_RATIO_ERROR);
	Check(std::max(placed.elites, random.elites) >= MIN_ELITES,
		ST::format("at least {} elites of one kind in H9, not {} and {}", MIN_ELITES, placed.elites, random.elites));
}

}


bool SelfTest::StrengthStep(int const difficulty)
{
	static enum { START, LANDING, MAP, PLACED, ENTERING } phase = START;
	static int frames = 0;
	bool const hard = difficulty == DIF_LEVEL_HARD;
	switch (phase)
	{
		case START:
			StartNewGame(difficulty);
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			// Omerta has enemies in Jagged Alliance 2. They would keep the squad from entering H9.
			gTacticalStatus.fEnemyInSector = FALSE;
			GoToMapScreenFromTactical();
			phase = MAP;
			return false;

		case MAP:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			SetMercLevels(hard ? 10 : 1);
			FillH9WithElites();
			PlaceGroupInSector(*GetGroup(FirstMerc().ubGroupID), H8, H9, false);
			ChangeSelectedMapSector(H9);
			frames = 0;
			phase = PLACED;
			return false;
		}

		case PLACED:
			// The tactical view opens once nobody is talking anymore
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter H9");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			phase = ENTERING;
			return false;

		case ENTERING:
		{
			if (guiCurrentScreen != GAME_SCREEN) return false;
			Check(gfWorldLoaded && gWorldSector == H9, ST::format("H9 is loaded, not {}", gWorldSector));
			bool const ub = UB::IsActive();
			CheckElites(ub ? (hard ? UB_HARD : UB_EASY) : (hard ? JA2_HARD : JA2_EASY));
			return true;
		}
	}
	return false;
}
