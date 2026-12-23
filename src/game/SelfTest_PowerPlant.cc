#include "SelfTest_PowerPlant.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Animation_Control.h"
#include "Campaign_Types.h"
#include "Dialogue_Control.h"
#include "Exit_Grids.h"
#include "Explosion_Control.h"
#include "Facts.h"
#include "GameScreen.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "Item_Types.h"
#include "Logger.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Overhead.h"
#include "Queen_Command.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Add.h"
#include "Soldier_Ani.h"
#include "Soldier_Profile.h"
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
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"

#include <string_theory/format>

#include <algorithm>
#include <iterator>
#include <span>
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


/** Frames until the explosion is over */
constexpr int MAX_FRAMES_EXPLODING = 600;

/** Where the enemies wait in J14-1 when they came while mercs were there, as
 * in the original */
constexpr GridNo TUNNEL_ENTRANCE_GRIDNOS[] = {
	18200, 18360, 18520, 18199, 18359, 18519, 18198, 18358, 18518,
	18197, 18357, 18517, 18196, 18356, 18516, 18195, 18355, 18515,
	18194, 18354, 18514, 18193, 18353, 18513, 18035, 18034, 18033,
};

/** The same in K14-1, as in the original */
constexpr GridNo SECOND_TUNNEL_ENTRANCE_GRIDNOS[] = {
	4900, 4901, 4902, 4903, 4904, 5060, 5061, 5062, 5063, 5064,
	5220, 5221, 5222, 5223, 5224, 5380, 5381, 5382, 5383, 5384,
	5540, 5541, 5542, 5543, 5544, 5700, 5701, 5702, 5703, 5704,
};


/** The enemies the strategic map has for a sector underground */
UB::EnemyCounts EnemiesIn(SGPSector const& sector)
{
	UNDERGROUND_SECTORINFO const* const u = FindUnderGroundSector(sector);
	Check(u != nullptr, ST::format("{} is a sector underground", sector.AsLongString()));
	return { u->ubNumAdmins, u->ubNumTroops, u->ubNumElites };
}


ST::string ToString(UB::EnemyCounts const& n)
{
	return ST::format("{} admins, {} troops, {} elites", n.admins, n.troops, n.elites);
}


/** The enemies that come into J14-1 when the fan is blown up, from the original */
UB::EnemyCounts FirstTunnelEnemies(int const difficulty)
{
	switch (difficulty)
	{
		case DIF_LEVEL_EASY:   return { 0, 6, 0 };
		case DIF_LEVEL_MEDIUM: return { 0, 6, 1 };
		default:               return { 0, 4, 4 };
	}
}


/** The enemies that come into K14-1 when the fan is blown up: base + Random(n), from the original */
void CheckSecondTunnelEnemies(int const difficulty, ST::string const& when)
{
	UB::EnemyCounts const n = EnemiesIn(UB::SECOND_TUNNEL_SECTOR);
	auto const in = [](UINT8 const v, UINT8 const base, UINT8 const random) { return base <= v && v < base + random; };
	bool const ok =
		difficulty == DIF_LEVEL_EASY   ? n.admins == 0 && in(n.troops, 7, 2) && n.elites == 0 :
		difficulty == DIF_LEVEL_MEDIUM ? n.admins == 0 && in(n.troops, 6, 2) && in(n.elites, 2, 2) :
		n.admins == 0 && n.troops == 6 && in(n.elites, 4, 3);
	Check(ok, ST::format("K14-1 has the enemies of the original {}, not {}", when, ToString(n)));
}


/** An explosive goes off on the base tile of the fan */
void BlowUpFan()
{
	IgniteExplosion(nullptr, 0, UB::FAN_GRIDNO, TNT, 0);
}


bool IsExplosionOver()
{
	return gTacticalStatus.ubAttackBusyCount == 0 && gubElementsOnExplosionQueue == 0;
}


/** The explosion has destroyed the running fan and left its wreck */
void CheckFanWreck(ST::string const& when)
{
	UINT16 const sub = FanSubIndex();
	Check(sub != UB::FAN_RUNNING_SUBINDEX && sub != UB::FAN_STOPPED_SUBINDEX,
		ST::format("the wreck of the fan is on tile {} {}, not subtype {}", UB::FAN_GRIDNO, when, sub));
}


/** The fan is blown up and the way to the tunnel open for good. Any damage
 * counts, as in the original, the fan need not be destroyed. */
void CheckFanBlownUp(ST::string const& when)
{
	EXITGRID exit;
	Check(GetExitGrid(UB::FAN_EXIT_GRIDNO, &exit), ST::format("there is an exit on tile {} {}", UB::FAN_EXIT_GRIDNO, when));
	Check(exit.ubGotoSector == UB::TUNNEL_SECTOR && exit.usGridNo == UB::TUNNEL_ARRIVAL_GRIDNO,
		ST::format("the exit leads to J14-1 tile {} {}, not to {} tile {}",
		UB::TUNNEL_ARRIVAL_GRIDNO, when, exit.ubGotoSector.AsLongString(), exit.usGridNo));
	UB::MainQuestState const state = UB::LoadMainQuestState();
	Check(state.fan == UB::FanState::BlownUp, ST::format("the fan is blown up {}", when));
	Check(state.passage == UB::FanPassage::BlewUp, ST::format("the squad gets through by blowing up the fan {}", when));
	Check(state.flags & UB::MQF_NOISE_AT_TUNNEL_GATE, ST::format("the enemies at the tunnel gate have heard it {}", when));
}


/** The whole squad goes through the fan to J14-1 */
void SquadThroughFan()
{
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!s->bInSector) continue;
		// Close to the fan, where the player clicks on the exit
		GridNo const g = FindGridNoFromSweetSpot(s, UB::FAN_EXIT_GRIDNO + WORLD_COLS, 5);
		Check(g != NOWHERE && TeleportSoldier(*s, g, false), ST::format("{} can go to the fan", s->name));
	}
	SelectSoldier(&FirstMerc(), SELSOLDIER_FORCE_RESELECT);
	JumpIntoAdjacentSector(255, JUMP_ALL_LOAD_NEW, UB::FAN_EXIT_GRIDNO);
}


/** The enemies on the loaded map */
int EnemiesOnMap()
{
	int n = 0;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife > 0) ++n;
	}
	return n;
}


/** The enemies on the loaded map who stand at most 2 tiles from one of the tiles */
int EnemiesNear(std::span<GridNo const> const gridnos)
{
	int n = 0;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (!s->bInSector || s->bLife == 0) continue;
		if (std::any_of(gridnos.begin(), gridnos.end(), [&](GridNo const g) { return PythSpacesAway(s->sGridNo, g) <= 2; })) ++n;
	}
	return n;
}

}


bool SelfTest::FanStep(int const difficulty)
{
	static enum { START, LANDING, MAP, PLACED, ENTERING, SHOCKED, ARRIVED, PASSING, LOADED_BEFORE_STOP,
		LOADED_STOPPED, LOADED_AFTER_STOP, LOADED_TO_END_BATTLE, PASSING_AFTER_BATTLE, LOADED_TO_GO_THROUGH, IN_TUNNEL,
		BACK_MAP, BACK_PLACED, BACK } phase = START;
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
			Check(!CheckFact(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED, 0), "the fan stops without Biggens on the team, fact 423 stays false");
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
			// This time Biggens is on the team when the fan stops
			Check(!CheckFact(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED, 0), "fact 423 is false before the fan stops");
			AddDealer(UB::BIGGENS);
			Check(RecruitRPC(UB::BIGGENS), "Biggens joins the team");
			// The greetings, which the test recruit checks
			EmptyDialogueQueue();
			StopFanByKilling();
			Check(CheckFact(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED, 0), "the fan stops with Biggens on the team, which sets fact 423");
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

			// Once more with the fan standing still. The battle ends while a merc walks to the exit.
			Load("stopped");
			phase = LOADED_TO_END_BATTLE;
			return false;

		case LOADED_TO_END_BATTLE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanStopped("after loading");
			passer = &OtherMerc(0);
			SendThroughFan(*passer);
			ExitCombatMode();
			CheckFanStopped(ST::format("while {} walks to the exit after the battle", passer->name));
			frames = 0;
			phase = PASSING_AFTER_BATTLE;
			return false;

		case PASSING_AFTER_BATTLE:
			if (gubWaitingForAllMercsToExitCode != 0)
			{
				Check(++frames < MAX_FRAMES_PASSING, ST::format("{} gets through the fan", passer->name));
				return false;
			}
			CheckThroughFan(*passer);
			// The others stay in J13 and see it run again
			CheckFanRuns(ST::format("after {} got through it after the battle", passer->name));

			// Once more with the fan standing still, and the whole squad goes through it
			Load("stopped");
			phase = LOADED_TO_GO_THROUGH;
			return false;

		case LOADED_TO_GO_THROUGH:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanStopped("after loading");
			Check(UB::LoadMainQuestState().passage == UB::FanPassage::NotYet, "the squad has not got through the fan yet");
			SquadThroughFan();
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
			Check(UB::LoadMainQuestState().passage == UB::FanPassage::Stopped, "the squad got through the stopped fan");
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



bool SelfTest::FanBlastStep(int const difficulty)
{
	static enum { START, LANDING, MAP, PLACED, ENTERING, BLASTING, LOADED_BLOWN, BACK_MAP, BACK_PLACED, BACK, IN_TUNNEL,
		LOADED_BEFORE_BLAST, PASSING, BLASTING_STOPPED, IN_TUNNEL_AGAIN, SECOND_MAP, SECOND_PLACED, IN_SECOND } phase = START;
	static int frames = 0;
	static SOLDIERTYPE* passer = nullptr;
	// The enemies came into K14-1 while mercs were there (plan decision 5)
	static bool added_to_second = false;
	SGPSector const j13 = UB::POWER_PLANT_SECTOR;
	UB::EnemyCounts const first = FirstTunnelEnemies(difficulty);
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
			if (UB::IsActive())
			{
				Check(EnemiesIn(UB::TUNNEL_SECTOR) == UB::EnemyCounts{}, "J14-1 has no enemies yet");
				Check(EnemiesIn(UB::SECOND_TUNNEL_SECTOR) == UB::EnemyCounts{}, "K14-1 has no enemies yet");
				Save("beforeblast");
			}
			BlowUpFan();
			frames = 0;
			phase = BLASTING;
			return false;

		case BLASTING:
			if (!IsExplosionOver())
			{
				Check(++frames < MAX_FRAMES_EXPLODING, "the explosion is over");
				return false;
			}
			if (!UB::IsActive())
			{
				Check(!ExitGridAtGridNo(UB::FAN_EXIT_GRIDNO), ST::format("there is no exit on tile {}", UB::FAN_EXIT_GRIDNO));
				Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
				return true;
			}
			CheckFanBlownUp("after the explosion");
			CheckFanWreck("after the explosion");
			Check(EnemiesIn(UB::TUNNEL_SECTOR) == first, ST::format("J14-1 has the enemies of the original, not {}", ToString(EnemiesIn(UB::TUNNEL_SECTOR))));
			CheckSecondTunnelEnemies(difficulty, "");
			Check(!(UB::LoadMainQuestState().flags & (UB::MQF_ENEMIES_ADDED_TO_TUNNEL_1 | UB::MQF_ENEMIES_ADDED_TO_TUNNEL_2)),
				"no enemies wait at the entrances, nobody was in the tunnels");
			Save("blown");
			Load("blown");
			phase = LOADED_BLOWN;
			return false;

		case LOADED_BLOWN:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanBlownUp("after loading");
			CheckFanWreck("after loading");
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
			CheckFanBlownUp("when the squad comes back");
			CheckFanWreck("when the squad comes back");
			SquadThroughFan();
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
			Check(UB::LoadMainQuestState().passage == UB::FanPassage::BlewUp, "the squad got through by blowing up the fan");
			Check(EnemiesOnMap() == first.Total(), ST::format("{} enemies are in J14-1, not {}", first.Total(), EnemiesOnMap()));

			// Once more: a merc goes through the stopped fan, then the others blow it up
			Load("beforeblast");
			phase = LOADED_BEFORE_BLAST;
			return false;

		case LOADED_BEFORE_BLAST:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			EnterCombat();
			StopFanByKilling();
			passer = &OtherMerc(0);
			SendThroughFan(*passer);
			frames = 0;
			phase = PASSING;
			return false;

		case PASSING:
			if (gubWaitingForAllMercsToExitCode != 0)
			{
				Check(++frames < MAX_FRAMES_PASSING, ST::format("{} gets through the fan", passer->name));
				return false;
			}
			CheckThroughFan(*passer);
			Check(UB::LoadMainQuestState().passage == UB::FanPassage::Stopped, "the merc got through the stopped fan");
			BlowUpFan();
			frames = 0;
			phase = BLASTING_STOPPED;
			return false;

		case BLASTING_STOPPED:
		{
			if (!IsExplosionOver())
			{
				Check(++frames < MAX_FRAMES_EXPLODING, "the explosion is over");
				return false;
			}
			// The same explosive only damages the stopped fan. That is enough, as in the original.
			CheckFanBlownUp("after the stopped fan has been blown up");
			// The enemies come into the tunnel the merc is in, all of them troops
			UB::EnemyCounts const in_first = EnemiesIn(UB::TUNNEL_SECTOR);
			Check(in_first == UB::EnemyCounts{ 0, first.Total(), 0 },
				ST::format("J14-1 has {} troops, not {}", first.Total(), ToString(in_first)));
			CheckSecondTunnelEnemies(difficulty, "when a merc is in J14-1");
			Check(UB::LoadMainQuestState().flags & UB::MQF_ENEMIES_ADDED_TO_TUNNEL_1, "the enemies in J14-1 will wait at the entrance");
			Check(UB::ShouldEnemiesSeek(UB::TUNNEL_SECTOR), "the enemies in J14-1 will seek the mercs");
			// The fan does not run again
			for (int i = 0; i != 3; ++i) EndTurn();
			CheckFanBlownUp("after 3 turns");
			SquadThroughFan();
			frames = 0;
			phase = IN_TUNNEL_AGAIN;
			return false;
		}

		case IN_TUNNEL_AGAIN:
			if (gWorldSector != UB::TUNNEL_SECTOR || !IsSettledIn(GAME_SCREEN))
			{
				Check(++frames < MAX_FRAMES_PASSING, "the squad gets through the fan");
				return false;
			}
			CheckSquadIn(UB::TUNNEL_SECTOR);
			Check(EnemiesOnMap() == first.Total(), ST::format("{} enemies are in J14-1, not {}", first.Total(), EnemiesOnMap()));
			CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
			{
				if (!s->bInSector || s->bLife == 0) continue;
				bool const near = std::any_of(std::begin(TUNNEL_ENTRANCE_GRIDNOS), std::end(TUNNEL_ENTRANCE_GRIDNOS),
					[&](GridNo const g) { return PythSpacesAway(s->sGridNo, g) <= 2; });
				Check(near, ST::format("the enemy on tile {} waits at the entrance of J14-1", s->sGridNo));
			}

			// Into K14-1. Only the flag of K14-1 moves its enemies to its entrance,
			// the original asks for the one of J14-1 (plan decision 5).
			LeaveSector();
			phase = SECOND_MAP;
			return false;

		case SECOND_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Check(Place(UB::SECOND_TUNNEL_SECTOR, UB::TUNNEL_SECTOR) != 0, "K14-1 has enemies");
			frames = 0;
			phase = SECOND_PLACED;
			return false;

		case SECOND_PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter K14-1");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			phase = IN_SECOND;
			return false;

		case IN_SECOND:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(UB::SECOND_TUNNEL_SECTOR);
			int const enemies = EnemiesOnMap();
			int const near = EnemiesNear(SECOND_TUNNEL_ENTRANCE_GRIDNOS);
			SLOGI("Self test: {} of {} enemies in K14-1 at the entrance", near, enemies);
			Check(enemies > 0, "there are enemies in K14-1");
			if (added_to_second)
			{
				Check(near == enemies, ST::format("all {} enemies wait at the entrance of K14-1, not {}", enemies, near));
				return true;
			}
			Check(near < enemies, "the flag of J14-1 does not move the enemies in K14-1 to the entrance");

			// Once more, as if the enemies had come into K14-1 while mercs were there
			UB::MainQuestState state = UB::LoadMainQuestState();
			state.flags &= ~UINT32(UB::MQF_ENEMIES_ADDED_TO_TUNNEL_1);
			state.flags |= UB::MQF_ENEMIES_ADDED_TO_TUNNEL_2;
			UB::SaveMainQuestState(state);
			added_to_second = true;
			LeaveSector();
			phase = SECOND_MAP;
			return false;
		}
	}
	return false;
}
