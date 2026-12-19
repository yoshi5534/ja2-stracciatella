#include "SelfTest_PowerPlant.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Animation_Control.h"
#include "Exit_Grids.h"
#include "Facts.h"
#include "GameScreen.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "Logger.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Add.h"
#include "Soldier_Ani.h"
#include "Soldier_Control.h"
#include "Soldier_Init_List.h"
#include "Soldier_Tile.h"
#include "Structure.h"
#include "Structure_Wrap.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "TileDat.h"
#include "TileDef.h"
#include "UB_MainQuest.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"

#include <string_theory/format>

#include <algorithm>
#include <iterator>
#include <stdexcept>

using namespace SelfTest;

namespace
{

/** Frames until the mercs have said what they have to say */
constexpr int MAX_FRAMES_TALKING = 600;
/** Frames until the shocked merc has recovered */
constexpr int MAX_FRAMES_SHOCKED = 300;
/** Frames until a merc has walked to the exit and left */
constexpr int MAX_FRAMES_PASSING = 600;


/** The subtype of the fan structure on its tile, 0 for none */
UINT16 FanSubIndex()
{
	for (LEVELNODE const* n = gpWorldLevelData[UB::FAN_GRIDNO].pStructHead; n; n = n->pNext)
	{
		if (n->usIndex < NUMBEROFTILES && GetTileType(n->usIndex) == FIFTHOSTRUCT)
		{
			return GetTypeSubIndexFromTileIndex(FIFTHOSTRUCT, n->usIndex);
		}
	}
	return 0;
}


/** The fan runs and there is no way through it. */
void CheckFanRuns(ST::string const& when)
{
	Check(FanSubIndex() == UB::FAN_RUNNING_SUBINDEX, ST::format("the running fan is on tile {} {}, not subtype {}",
		UB::FAN_GRIDNO, when, FanSubIndex()));
	Check(!ExitGridAtGridNo(UB::FAN_EXIT_GRIDNO), ST::format("there is no exit on tile {} {}", UB::FAN_EXIT_GRIDNO, when));
	Check(UB::LoadMainQuestState().fan == UB::FanState::Running, ST::format("the fan runs {}", when));
}


/** The fan stands still and opens the way to the tunnel. */
void CheckFanStopped(ST::string const& when)
{
	Check(FanSubIndex() == UB::FAN_STOPPED_SUBINDEX, ST::format("the stopped fan is on tile {} {}, not subtype {}",
		UB::FAN_GRIDNO, when, FanSubIndex()));
	EXITGRID exit;
	Check(GetExitGrid(UB::FAN_EXIT_GRIDNO, &exit), ST::format("there is an exit on tile {} {}", UB::FAN_EXIT_GRIDNO, when));
	Check(exit.ubGotoSector == UB::TUNNEL_SECTOR && exit.usGridNo == UB::TUNNEL_ARRIVAL_GRIDNO,
		ST::format("the exit leads to J14-1 tile {} {}, not to {} tile {}",
		UB::TUNNEL_ARRIVAL_GRIDNO, when, exit.ubGotoSector.AsLongString(), exit.usGridNo));
	Check(CheckFact(FACT_FAN_STOPPPED, 0), ST::format("fact 422 is set {}", when));
	UB::MainQuestState const state = UB::LoadMainQuestState();
	Check(state.fan == UB::FanState::Stopped && state.fan_was_stopped, ST::format("the fan is stopped {}", when));
}


/** The enemy who started on the tile and is still alive, or nullptr */
SOLDIERTYPE* GuardFrom(GridNo const start)
{
	CFOR_EACH_SOLDIERINITNODE(n)
	{
		if (n->pBasicPlacement->usStartingGridNo != start || !n->pSoldier) continue;
		if (n->pSoldier->bLife >= OKLIFE) return n->pSoldier;
	}
	return nullptr;
}


int CountGuards()
{
	return std::count_if(std::begin(UB::FAN_GUARD_GRIDNOS), std::end(UB::FAN_GUARD_GRIDNOS),
		[](GridNo const g) { return GuardFrom(g) != nullptr; });
}


bool IsGuard(SOLDIERTYPE const& s)
{
	return std::any_of(std::begin(UB::FAN_GUARD_GRIDNOS), std::end(UB::FAN_GUARD_GRIDNOS),
		[&](GridNo const g) { return GuardFrom(g) == &s; });
}


/** The soldier dies the way the game lets everybody die who has no life left. */
void Kill(SOLDIERTYPE& s)
{
	s.bLife = 0;
	BOOLEAN made_corpse;
	HandleSoldierDeath(&s, &made_corpse);
	Check(s.uiStatusFlags & SOLDIER_DEAD, ST::format("{} is dead", s.name));
}


/** An enemy on the map who is not one of the four marked ones */
SOLDIERTYPE* OtherEnemy()
{
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE && !IsGuard(*s)) return s;
	}
	return nullptr;
}


/** Kill a marked enemy, if there is one left */
bool KillGuard()
{
	for (GridNo const g : UB::FAN_GUARD_GRIDNOS)
	{
		if (SOLDIERTYPE* const s = GuardFrom(g))
		{
			Kill(*s);
			return true;
		}
	}
	return false;
}


void EnterCombat()
{
	EnterCombatMode(OUR_TEAM);
	Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle is turn-based");
}


/** All teams have had their turn, the next one begins. The enemies know about
 * the squad and the squad has seen them, otherwise the battle would end. */
void EndTurn()
{
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE) s->bAlertStatus = STATUS_BLACK;
	}
	gTacticalStatus.bConsNumTurnsNotSeen = 0;
	BeginTeamTurn(LAST_TEAM + 1);
}


/** The enemies die one after the other, until the fan stops. While more than
 * 2 marked enemies are alive, the deaths of other enemies don't stop it. */
void StopFanByKilling()
{
	CheckFanRuns("before the battle");
	while (CountGuards() > 2)
	{
		SOLDIERTYPE* const other = OtherEnemy();
		Check(other != nullptr, "there are other enemies");
		Kill(*other);
		CheckFanRuns(ST::format("after the death of an enemy who is not marked, while {} marked enemies are alive", CountGuards()));
		Check(KillGuard(), "a marked enemy is alive");
	}
	if (UB::LoadMainQuestState().fan == UB::FanState::Running)
	{
		// At most 2 marked enemies were alive from the start, any death stops the fan
		SOLDIERTYPE* const other = OtherEnemy();
		if (other) Kill(*other); else Check(KillGuard(), "an enemy is alive");
	}
	CheckFanStopped(ST::format("when {} marked enemies are alive", CountGuards()));
}


/** The fan never stops again. */
void CheckFanStopsNoMore(ST::string const& when)
{
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) EnterCombat();
	while (KillGuard()) CheckFanRuns(ST::format("{} when {} marked enemies are alive", when, CountGuards()));
	if (SOLDIERTYPE* const other = OtherEnemy()) Kill(*other);
	CheckFanRuns(when);
}


/** The mercs of the squad on the map, other than the first one */
SOLDIERTYPE& OtherMerc(int const n)
{
	int i = 0;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE && s != &FirstMerc() && i++ == n) return *s;
	}
	throw std::runtime_error("expected: more mercs on the map");
}


/** The merc goes through the stopped fan alone, the way the player sends him:
 * he walks onto the exit in the fan and changes the sector once he is there. */
void SendThroughFan(SOLDIERTYPE& s)
{
	// Next to the fan, where the player clicks on the exit
	Check(TeleportSoldier(s, UB::FAN_EXIT_GRIDNO + WORLD_COLS, false), ST::format("{} can go to the fan", s.name));
	SelectSoldier(&s, SELSOLDIER_FORCE_RESELECT);
	JumpIntoAdjacentSector(255, JUMP_SINGLE_NO_LOAD, UB::FAN_EXIT_GRIDNO);
	Check(gubWaitingForAllMercsToExitCode == WAIT_FOR_MERCS_TO_WALK_TO_GRIDNO, ST::format("{} walks to the exit", s.name));
}


/** He has arrived in the tunnel where the exit leads, not stuck somewhere. */
void CheckThroughFan(SOLDIERTYPE const& s)
{
	Check(!s.bInSector, ST::format("{} has left J13", s.name));
	Check(s.sSector == UB::TUNNEL_SECTOR, ST::format("{} is in J14-1, not in {}", s.name, s.sSector.AsLongString()));
	Check(s.ubStrategicInsertionCode == INSERTION_CODE_GRIDNO && s.usStrategicInsertionData == UB::TUNNEL_ARRIVAL_GRIDNO,
		ST::format("{} arrives on tile {}, not {}", s.name, UB::TUNNEL_ARRIVAL_GRIDNO, s.usStrategicInsertionData));
}


/** A cuttable fence next to a tile where a merc can stand */
GridNo FindFence(GridNo& stand, UINT8& direction)
{
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		if (!IsCuttableWireFenceAtGridNo(g)) continue;
		for (UINT8 d = 0; d != NUM_WORLD_DIRECTIONS; d += 2)
		{
			GridNo const next = NewGridNo(g, DirectionInc(OppositeDirection(d)));
			if (next == g || !IsLocationSittable(next, 0)) continue;
			stand = next;
			direction = d;
			return g;
		}
	}
	return NOWHERE;
}


/** The merc who cuts the fence of the power plant gets a shock, the fence
 * stays. In Jagged Alliance 2 he would start to cut. */
void CheckFence()
{
	GridNo stand;
	UINT8 direction;
	GridNo const fence = FindFence(stand, direction);
	// J13 of Jagged Alliance 2 has no fence
	if (fence == NOWHERE && !UB::IsActive()) return;
	Check(fence != NOWHERE, "there is a fence to cut");
	SOLDIERTYPE& s = FirstMerc();
	Check(TeleportSoldier(s, stand, false), ST::format("{} can go to the fence", s.name));
	INT8 const life = s.bLife;
	EVENT_SoldierBeginCutFence(&s, fence, direction);
	if (!UB::IsActive())
	{
		Check(s.usAnimState == CUTTING_FENCE, ST::format("{} cuts the fence", s.name));
		return;
	}
	Check(s.usAnimState != CUTTING_FENCE, ST::format("{} does not cut the fence", s.name));
	Check(20 <= life - s.bLife && life - s.bLife < 40, ST::format("{} loses 20 to 39 life, not {}", s.name, life - s.bLife));
	Check(IsCuttableWireFenceAtGridNo(fence), ST::format("the fence on tile {} is still there", fence));
}


/** Load a saved game and go on in tactical, as the load screen does */
void Load(ST::string const& name)
{
	LoadSavedGame(name);
	UnPauseGame();
	EnterTacticalScreen();
}


void Save(ST::string const& name)
{
	Check(SaveGame(name, name), ST::format("the game can be saved as {}", name));
}

}


bool SelfTest::FanStep(int const difficulty)
{
	static enum { START, LANDING, MAP, PLACED, ENTERING, SHOCKED, ARRIVED, PASSING, LOADED_BEFORE_STOP,
		LOADED_STOPPED, LOADED_AFTER_STOP, LOADED_TO_GO_THROUGH, IN_TUNNEL, BACK_MAP, BACK_PLACED, BACK } phase = START;
	static int frames = 0;
	static SOLDIERTYPE* passer = nullptr;
	SGPSector const j13 = UB::POWER_PLANT_SECTOR;
	// Turns the stopped fan stands still, as in the original
	int const turns = difficulty == DIF_LEVEL_HARD ? 1 : 2;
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
			LeaveSector();
			phase = MAP;
			return false;

		case MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Place(j13, SGPSector(12, j13.y));
			frames = 0;
			phase = PLACED;
			return false;

		case PLACED:
			// The tactical view opens once nobody is talking anymore
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter J13");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			phase = ENTERING;
			return false;

		case ENTERING:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(j13);
			CheckFence();
			frames = 0;
			phase = SHOCKED;
			return false;

		case SHOCKED:
			// The shock is over when the merc can act again
			if (gTacticalStatus.ubAttackBusyCount != 0)
			{
				Check(++frames < MAX_FRAMES_SHOCKED, "the shock is over");
				return false;
			}
			phase = ARRIVED;
			return false;

		case ARRIVED:
		{
			if (!UB::IsActive())
			{
				// Everybody dies and the turns go by, but nothing happens to the fan
				if (NumCapableEnemyInSector() != 0) EnterCombat();
				FOR_EACH_SOLDIER(s)
				{
					if (s->bTeam != OUR_TEAM && s->bInSector && s->bLife > 0) Kill(*s);
				}
				for (int i = 0; i != 3; ++i) EndTurn();
				Check(!CheckFact(FACT_FAN_STOPPPED, 0), "Jagged Alliance 2 has not set fact 422");
				Check(!ExitGridAtGridNo(UB::FAN_EXIT_GRIDNO), ST::format("there is no exit on tile {}", UB::FAN_EXIT_GRIDNO));
				Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
				return true;
			}

			// Without turn-based combat the fan does not stop
			Check(!(gTacticalStatus.uiFlags & INCOMBAT), "there is no battle yet");
			// The map has more places for enemies than there are enemies. Some of
			// the marked places may stay empty.
			SLOGI("Self test: {} marked enemies in J13", CountGuards());
			Check(OtherEnemy() != nullptr, "there are other enemies");
			Kill(*OtherEnemy());
			CheckFanRuns("after a death outside of turn-based combat");
			EnterCombat();
			Save("beforestop");

			// The fan stops and the turns go by
			StopFanByKilling();
			for (int i = 1; i < turns; ++i)
			{
				EndTurn();
				CheckFanStopped(ST::format("after {} turns", i));
			}
			// It waits for a merc on his way through it
			passer = &OtherMerc(0);
			SendThroughFan(*passer);
			EndTurn();
			CheckFanStopped(ST::format("after {} turns while {} walks to the exit", turns, passer->name));
			frames = 0;
			phase = PASSING;
			return false;
		}

		case PASSING:
		{
			if (gubWaitingForAllMercsToExitCode != 0)
			{
				Check(++frames < MAX_FRAMES_PASSING, ST::format("{} gets through the fan", passer->name));
				return false;
			}
			CheckThroughFan(*passer);

			// Another one stays on the exit, inside the fan. It runs again and he has to leave it.
			SOLDIERTYPE& stayer = OtherMerc(0);
			Check(TeleportSoldier(stayer, UB::FAN_EXIT_GRIDNO, true), ST::format("{} can stand on the exit", stayer.name));
			EndTurn();
			CheckFanRuns(ST::format("after {} turns", turns + 1));
			Check(!UB::IsFanGridNo(stayer.sGridNo) && PythSpacesAway(stayer.sGridNo, UB::FAN_EXIT_GRIDNO) <= 2,
				ST::format("{} stands next to the fan, not on tile {}", stayer.name, stayer.sGridNo));
			CheckFanStopsNoMore("after it has run again");

			// Back to before the fan stopped
			Load("beforestop");
			phase = LOADED_BEFORE_STOP;
			return false;
		}

		case LOADED_BEFORE_STOP:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle goes on after loading");
			StopFanByKilling();
			Save("stopped");
			Load("stopped");
			phase = LOADED_STOPPED;
			return false;

		case LOADED_STOPPED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle goes on after loading");
			CheckFanStopped("after loading");
			// The battle ends
			ExitCombatMode();
			CheckFanRuns("after the battle");
			Save("afterstop");
			Load("afterstop");
			phase = LOADED_AFTER_STOP;
			return false;

		case LOADED_AFTER_STOP:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanRuns("after loading");
			CheckFanStopsNoMore("after loading");

			// Once more with the fan standing still, and the whole squad goes through it
			Load("stopped");
			phase = LOADED_TO_GO_THROUGH;
			return false;

		case LOADED_TO_GO_THROUGH:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanStopped("after loading");
			FOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (!s->bInSector) continue;
				// Close to the fan, where the player clicks on the exit
				GridNo const g = FindGridNoFromSweetSpot(s, UB::FAN_EXIT_GRIDNO + WORLD_COLS, 5);
				Check(g != NOWHERE && TeleportSoldier(*s, g, false), ST::format("{} can go to the fan", s->name));
			}
			SelectSoldier(&FirstMerc(), SELSOLDIER_FORCE_RESELECT);
			JumpIntoAdjacentSector(255, JUMP_ALL_LOAD_NEW, UB::FAN_EXIT_GRIDNO);
			frames = 0;
			phase = IN_TUNNEL;
			return false;

		case IN_TUNNEL:
			if (gWorldSector != UB::TUNNEL_SECTOR || !IsSettledIn(GAME_SCREEN))
			{
				Check(++frames < MAX_FRAMES_PASSING, "the squad gets through the fan");
				return false;
			}
			CheckSquadIn(UB::TUNNEL_SECTOR);
			Check(PythSpacesAway(FirstMerc().sGridNo, UB::TUNNEL_ARRIVAL_GRIDNO) <= 5,
				ST::format("the squad arrives near tile {}, not on {}", UB::TUNNEL_ARRIVAL_GRIDNO, FirstMerc().sGridNo));
			// Nobody was left in J13 to see the fan run again
			Check(UB::LoadMainQuestState().fan == UB::FanState::Stopped, "the fan in J13 still stands still");
			LeaveSector();
			phase = BACK_MAP;
			return false;

		case BACK_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Place(j13, SGPSector(12, j13.y));
			frames = 0;
			phase = BACK_PLACED;
			return false;

		case BACK_PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter J13 again");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			phase = BACK;
			return false;

		case BACK:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(j13);
			CheckFanRuns("when the squad comes back");
			return true;
	}
	return false;
}
