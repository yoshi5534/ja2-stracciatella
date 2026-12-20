#include "SelfTest_Complex.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Animation_Control.h"
#include "Animation_Data.h"
#include "Campaign_Types.h"
#include "Dialogue_Control.h"
#include "Exit_Grids.h"
#include "Explosion_Control.h"
#include "Game_Clock.h"
#include "GridSquare.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Handle_Doors.h"
#include "Isometric_Utils.h"
#include "Item_Types.h"
#include "Items.h"
#include "Keys.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Overhead.h"
#include "PathAI.h"
#include "Player_Command.h"
#include "Queen_Command.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Tile.h"
#include "Strategic_Movement.h"
#include "Structure.h"
#include "StrategicMap.h"
#include "UB_Campaign.h"
#include "UB_MainQuest.h"
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <algorithm>
#include <map>
#include <span>
#include <stdexcept>
#include <vector>

using namespace SelfTest;

namespace
{

/** Frames until the mercs have said what they have to say */
constexpr int MAX_FRAMES_TALKING = 600;
/** Frames until an explosion or a switch is over */
constexpr int MAX_FRAMES_EXPLODING = 600;
/** The switch in K15 for the fortified door, frequency 60 */
constexpr GridNo FORTIFIED_DOOR_SWITCH_GRIDNO = 12439;
constexpr INT8 FORTIFIED_DOOR_FREQUENCY = 60;
/** The other tile of the fortified door */
constexpr GridNo FORTIFIED_DOOR_SECOND_GRIDNO = 11418;
/** The doors enemies keep out of while they are closed, as in the original */
constexpr GridNo TOWN_DOORS[] = { 6820, 6020, 6660, 5860 };
constexpr GridNo COMPLEX_DOORS[] = { 13378, 13379 };
constexpr GridNo FORTIFIED_DOORS[] = { FORTIFIED_DOOR_SECOND_GRIDNO, UB::FORTIFIED_DOOR_GRIDNO };

/** Enemies on these tiles of K15-1 go to those near the way in from K14-1 */
constexpr GridNo COMPLEX_FROM[] = { 13959, 13983, 12543 };
constexpr GridNo COMPLEX_TO[] = { 15705, 15712, 15233 };
/** Where the others go, until three have been moved */
constexpr GridNo COMPLEX_EXTRA[] = { 15706, 15713, 15234 };
/** The middle of K15-1 */
constexpr GridNo COMPLEX_CENTRE_GRIDNO = 13017;

SGPSector const J13(13, 10);
SGPSector const K15(15, 11);
SGPSector const I10(10, 9);


/** Takes the squad out of the loaded sector and into another one, one step
 * per frame. */
class Entry
{
public:
	/** Leave the loaded sector once nobody talks anymore. Quotes that began
	 * there do not end on the map. */
	void Leave()
	{
		phase = QUIET;
		frames = 0;
	}

	/** Returns true once the squad stands in the sector. */
	bool Step(SGPSector const& sector, SGPSector const& from)
	{
		switch (phase)
		{
			case QUIET:
				if (!DialogueQueueIsEmptyAndNobodyIsTalking())
				{
					Check(++frames < MAX_FRAMES_TALKING, ST::format("the mercs stop talking in {}", gWorldSector.AsLongString()));
					return false;
				}
				LeaveSector();
				phase = MAP;
				return false;

			case MAP:
				if (!IsSettledIn(MAP_SCREEN)) return false;
				SLOGI("Self test: entering {}", sector.AsLongString());
				Place(sector, from);
				frames = 0;
				phase = PLACED;
				return false;

			case PLACED:
				// The tactical view opens once nobody is talking anymore
				if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
				{
					Check(++frames < MAX_FRAMES_TALKING, ST::format("the squad can enter {}", sector.AsLongString()));
					return false;
				}
				RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
				phase = ENTERING;
				return false;

			case ENTERING:
				if (!IsSettledIn(GAME_SCREEN)) return false;
				CheckSquadIn(sector);
				phase = QUIET;
				return true;
		}
		return false;
	}

private:
	enum { QUIET, MAP, PLACED, ENTERING } phase = QUIET;
	int frames = 0;
};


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


void CheckNoUBState()
{
	Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
}


bool HasHeardNoise()
{
	return UB::LoadMainQuestState().flags & UB::MQF_NOISE_AT_TUNNEL_GATE;
}


/** Forget the noise, to find out whether the next action makes some */
void ForgetNoise()
{
	UB::MainQuestState state = UB::LoadMainQuestState();
	state.flags &= ~UINT32(UB::MQF_NOISE_AT_TUNNEL_GATE);
	UB::SaveMainQuestState(state);
}


bool IsExplosionOver()
{
	return gTacticalStatus.ubAttackBusyCount == 0 && gubElementsOnExplosionQueue == 0;
}


/** Wait for the explosion or the switch. Returns true once it is over. */
bool WaitForExplosion(int& frames)
{
	if (IsExplosionOver()) return true;
	Check(++frames < MAX_FRAMES_EXPLODING, "the explosion is over");
	return false;
}


/** Is there a structure on the tile other than a person or a corpse? */
bool HasStructure(GridNo const gridno)
{
	for (STRUCTURE const* s = gpWorldLevelData[gridno].pStructureHead; s; s = s->pNext)
	{
		if (!(s->fFlags & (STRUCTURE_PERSON | STRUCTURE_CORPSE))) return true;
	}
	return false;
}


/** A structure far from the mercs, and in J13 far from the fan. In the
 * tunnels it is a wall. */
GridNo FarStructure()
{
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		if (!GridNoOnVisibleWorldTile(g) || !HasStructure(g)) continue;
		if (gWorldSector == J13 && PythSpacesAway(g, UB::FAN_GRIDNO) < 20) continue;
		bool near = false;
		CFOR_EACH_IN_TEAM(s, OUR_TEAM)
		{
			if (s->bInSector && PythSpacesAway(g, s->sGridNo) < 12) near = true;
		}
		if (!near) return g;
	}
	throw std::runtime_error(ST::format("expected: a structure far from the mercs in {}", gWorldSector.AsLongString()).c_str());
}


/** An explosive goes off on a structure far from the mercs */
void BlowUpStructure()
{
	GridNo const g = FarStructure();
	SLOGI("Self test: explosion on tile {} in {}", g, gWorldSector.AsLongString());
	IgniteExplosion(nullptr, 0, g, TNT, 0);
}


/** The first merc tries to get through the door in the way the player tells him */
void UseDoor(GridNo const gridno, HandleDoor const how)
{
	STRUCTURE* const door = FindStructure(gridno, STRUCTURE_ANYDOOR);
	Check(door != nullptr, ST::format("there is a door on tile {}", gridno));
	SOLDIERTYPE& s = FirstMerc();
	s.ubDoorHandleCode = how;
	HandleOpenableStruct(&s, gridno, door);
}


/** The gate in K14-1 stays locked whatever the merc does */
DOOR& LockGate()
{
	DOOR* const gate = FindDoorInfoAtGridNo(UB::TUNNEL_GATE_GRIDNO);
	Check(gate != nullptr && gate->fLocked, ST::format("the gate on tile {} is locked", UB::TUNNEL_GATE_GRIDNO));
	Check(gate->ubTrapID == NO_TRAP, "the gate has no trap");
	gate->ubLockID = LOCK_UNOPENABLE;
	return *gate;
}


/** The mercs try to get through the gate in K14-1. Only the boots make noise,
 * whether the gate opens or not. */
void CheckGate()
{
	SOLDIERTYPE& s = FirstMerc();
	GridNo const near = FindGridNoFromSweetSpot(&s, UB::TUNNEL_GATE_GRIDNO, 3);
	Check(near != NOWHERE && TeleportSoldier(s, near, false), ST::format("{} can go to the gate", s.name));

	DOOR& gate = LockGate();
	UINT8 const lock = gate.ubLockID;
	UseDoor(UB::TUNNEL_GATE_GRIDNO, HANDLE_DOOR_LOCKPICK);
	Check(!HasHeardNoise(), "picking the lock of the gate makes no noise");
	CreateItem(CROWBAR, 100, &s.inv[HANDPOS]);
	UseDoor(UB::TUNNEL_GATE_GRIDNO, HANDLE_DOOR_CROWBAR);
	Check(!HasHeardNoise(), "the crowbar at the gate makes no noise");

	UseDoor(UB::TUNNEL_GATE_GRIDNO, HANDLE_DOOR_FORCE);
	Check(FindDoorInfoAtGridNo(UB::TUNNEL_GATE_GRIDNO) != nullptr, "the gate stays locked");
	Check(HasHeardNoise(), "kicking the gate in vain makes noise");
	ForgetNoise();

	// An unlocked gate opens at the first kick
	gate.ubLockID = lock;
	gate.fLocked = FALSE;
	UseDoor(UB::TUNNEL_GATE_GRIDNO, HANDLE_DOOR_FORCE);
	Check(FindDoorInfoAtGridNo(UB::TUNNEL_GATE_GRIDNO) == nullptr, "the kick breaks the lock of the gate");
	Check(HasHeardNoise(), "kicking the gate open makes noise");
	ForgetNoise();
}


/** A soldier of another team than the player's, an enemy if there is one */
SOLDIERTYPE* NonPlayerSoldier()
{
	SOLDIERTYPE* other = nullptr;
	FOR_EACH_SOLDIER(s)
	{
		if (s->bTeam == OUR_TEAM || !s->bInSector || s->bLife < OKLIFE || !IS_MERC_BODY_TYPE(s)) continue;
		if (s->bTeam == ENEMY_TEAM) return s;
		if (!other) other = s;
	}
	return other;
}


/** Steps of the soldier's path from where he stands, 0 for none */
INT32 PathSteps(SOLDIERTYPE& s, GridNo const to)
{
	return FindBestPath(&s, to, 0, WALKING, NO_COPYROUTE, PATH_THROUGH_PEOPLE);
}


/** A step through a door, from one tile to its neighbour */
struct DoorStep
{
	GridNo from;
	GridNo to;
};

/** The steps through the doors, found while they were closed */
std::map<GridNo, DoorStep> g_door_steps;


/** Find a step straight through the closed door: from a tile next to it in
 * a straight line onto a tile whose movement cost says that this step goes
 * through the door. Somebody must be able to stand there. */
DoorStep FindStepThroughDoor(GridNo const door)
{
	for (UINT8 dir = 0; dir != NUM_WORLD_DIRECTIONS; dir += 2)
	{
		for (UINT8 around = 0; around <= NUM_WORLD_DIRECTIONS; ++around)
		{
			GridNo const to = around == NUM_WORLD_DIRECTIONS ? door : NewGridNo(door, DirectionInc(around));
			UINT8 const cost = gubWorldMovementCosts[to][dir][0];
			if (!IS_TRAVELCOST_DOOR(cost)) continue;
			INT32 door1;
			INT32 door2;
			IsDoorObstacleIfClosed(cost, to, &door1, &door2);
			if (door1 != door || door2 != -1) continue;
			GridNo const from = NewGridNo(to, DirectionInc(OppositeDirection(dir)));
			if (from == to || !GridNoOnVisibleWorldTile(from) || !NewOKDestination(&FirstMerc(), from, TRUE, 0)) continue;
			return { from, to };
		}
	}
	throw std::runtime_error(ST::format("expected: a step through the door on tile {} in {}",
		door, gWorldSector.AsLongString()).c_str());
}


/** Does the soldier go straight through the door? Only a path of one step
 * from one side of the door to the other goes through it. */
bool GoesThroughDoor(SOLDIERTYPE& s, DoorStep const& step)
{
	// Only for the path, nobody sees him there
	GridNo const start = s.sGridNo;
	Check(NewOKDestination(&s, step.from, TRUE, 0), ST::format("{} can stand on tile {}", s.name, step.from));
	EVENT_SetSoldierPosition(&s, step.from, SSP_NONE);
	INT32 const steps = PathSteps(s, step.to);
	EVENT_SetSoldierPosition(&s, start, SSP_NONE);
	SLOGI("Self test: {} needs {} steps from tile {} to {} in {}", s.name, steps, step.from, step.to, gWorldSector.AsLongString());
	return steps == 1;
}


bool IsDoorOpen(GridNo const gridno)
{
	STRUCTURE const* const door = FindStructure(gridno, STRUCTURE_ANYDOOR);
	Check(door != nullptr, ST::format("there is a door on tile {} in {}", gridno, gWorldSector.AsLongString()));
	return door->fFlags & STRUCTURE_OPEN;
}


/** Enemies and civilians find a way only through the open doors. (The path
 * of a merc ends before any closed door, he opens it on his way.) */
void CheckDoorPaths(std::span<GridNo const> const doors)
{
	SOLDIERTYPE* const npc = NonPlayerSoldier();
	Check(npc != nullptr, ST::format("there is an enemy or civilian in {}", gWorldSector.AsLongString()));
	for (GridNo const door : doors)
	{
		if (IsDoorOpen(door))
		{
			auto const found = g_door_steps.find(door);
			Check(found != g_door_steps.end(), ST::format("the door on tile {} was closed before", door));
			Check(GoesThroughDoor(*npc, found->second), ST::format("{} goes through the open door on tile {}", npc->name, door));
		}
		else
		{
			DoorStep const step = FindStepThroughDoor(door);
			g_door_steps[door] = step;
			Check(!GoesThroughDoor(*npc, step), ST::format("{} does not go through the closed door on tile {}", npc->name, door));
		}
	}
}


void CheckFortifiedDoor(bool const open, ST::string const& when)
{
	for (GridNo const g : FORTIFIED_DOORS)
	{
		Check(IsDoorOpen(g) == open, ST::format("the fortified door on tile {} is {} {}", g, open ? "open" : "closed", when));
	}
	Check(UB::LoadMainQuestState().fortified_door_open == open,
		ST::format("the state has the fortified door {} {}", open ? "open" : "closed", when));
}



bool HaveEnemiesBeenMoved()
{
	return UB::LoadMainQuestState().flags & UB::MQF_MOVED_ENEMIES_IN_COMPLEX;
}


void SetQuestFlag(UINT32 const flag, bool const on)
{
	UB::MainQuestState state = UB::LoadMainQuestState();
	state.flags = on ? state.flags | flag : state.flags & ~flag;
	UB::SaveMainQuestState(state);
}


SOLDIERTYPE* EnemyOn(GridNo const gridno)
{
	SOLDIERTYPE* const s = WhoIsThere2(gridno, 0);
	return s && s->bTeam == ENEMY_TEAM ? s : nullptr;
}


std::vector<SOLDIERTYPE*> Enemies()
{
	std::vector<SOLDIERTYPE*> enemies;
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife != 0) enemies.push_back(s);
	}
	return enemies;
}


bool IsComplexTile(GridNo const g)
{
	for (auto const& tiles : { std::span<GridNo const>(COMPLEX_FROM), std::span<GridNo const>(COMPLEX_TO), std::span<GridNo const>(COMPLEX_EXTRA) })
	{
		if (std::find(tiles.begin(), tiles.end(), g) != tiles.end()) return true;
	}
	return false;
}


/** Nobody stands on the tiles the enemies are moved from or to */
void ClearComplexTiles()
{
	for (SOLDIERTYPE* const s : Enemies())
	{
		if (!IsComplexTile(s->sGridNo)) continue;
		GridNo const g = FindGridNoFromSweetSpot(s, COMPLEX_CENTRE_GRIDNO, 5);
		Check(g != NOWHERE && !IsComplexTile(g), ST::format("there is a free tile near {}", COMPLEX_CENTRE_GRIDNO));
		Check(TeleportSoldier(*s, g, false), ST::format("{} can go to tile {}", s->name, g));
	}
}


void PutEnemyOn(SOLDIERTYPE& s, GridNo const g)
{
	Check(TeleportSoldier(s, g, false), ST::format("{} can go to tile {}", s.name, g));
	Check(s.sGridNo == g, ST::format("{} stands on tile {}", s.name, g));
}


/** The enemies on the tiles near the way in after the squad entered K15-1
 * with noise: those from the three tiles of the original went to theirs,
 * others filled up to three by their number. Nobody is left on the tiles
 * they came from. */
void CheckEnemiesNearArrival()
{
	size_t moved = 0;
	for (GridNo const g : COMPLEX_TO) moved += EnemyOn(g) != nullptr;
	for (size_t i = 0; i != std::size(COMPLEX_EXTRA); ++i)
	{
		GridNo const g = COMPLEX_EXTRA[i];
		bool const expected = i >= moved;
		Check((EnemyOn(g) != nullptr) == expected,
			ST::format("{} enemy on tile {} when {} came from the tiles of the original", expected ? "an" : "no", g, moved));
	}
	for (GridNo const g : COMPLEX_FROM) Check(!EnemyOn(g), ST::format("no enemy is left on tile {}", g));
	SLOGI("Self test: {} enemies came from the tiles of the original", moved);
}


void SetEnemiesInComplex(UINT8 const troops)
{
	UNDERGROUND_SECTORINFO* const u = FindUnderGroundSector(UB::COMPLEX_SECTOR);
	Check(u != nullptr, "K15-1 is a sector underground");
	u->ubNumAdmins = 0;
	u->ubNumTroops = troops;
	u->ubNumElites = 0;
}


bool IsOwned(SGPSector const& sector)
{
	auto const owned = UB::OwnedSectors();
	return std::find(owned.begin(), owned.end(), sector) != owned.end();
}


/** The enemies in the loaded K15-1 are moved the way the original means it */
void CheckMovingEnemies()
{
	// Two on the tiles of the original: they go to theirs, one more fills up
	SetQuestFlag(UB::MQF_MOVED_ENEMIES_IN_COMPLEX, false);
	ClearComplexTiles();
	std::vector<SOLDIERTYPE*> enemies = Enemies();
	Check(enemies.size() >= 4, ST::format("K15-1 has at least four enemies, not {}", enemies.size()));
	SOLDIERTYPE& first = *enemies[0];
	SOLDIERTYPE& third = *enemies[1];
	PutEnemyOn(first, COMPLEX_FROM[0]);
	PutEnemyOn(third, COMPLEX_FROM[2]);
	UB::MoveComplexEnemiesNearArrival();
	Check(first.sGridNo == COMPLEX_TO[0], ST::format("{} went from tile {} to {}, not {}", first.name, COMPLEX_FROM[0], COMPLEX_TO[0], first.sGridNo));
	Check(third.sGridNo == COMPLEX_TO[2], ST::format("{} went from tile {} to {}, not {}", third.name, COMPLEX_FROM[2], COMPLEX_TO[2], third.sGridNo));
	Check(!EnemyOn(COMPLEX_TO[1]) && !EnemyOn(COMPLEX_EXTRA[0]) && !EnemyOn(COMPLEX_EXTRA[1]),
		"nobody goes to the tiles of the first two moved enemies");
	SOLDIERTYPE const* const extra = EnemyOn(COMPLEX_EXTRA[2]);
	Check(extra != nullptr && extra != &first && extra != &third,
		ST::format("another enemy went to tile {} as the third", COMPLEX_EXTRA[2]));
	Check(HaveEnemiesBeenMoved(), "the enemies have been moved");

	// Only once
	SOLDIERTYPE& second = *enemies[3];
	PutEnemyOn(second, COMPLEX_FROM[1]);
	UB::MoveComplexEnemiesNearArrival();
	Check(second.sGridNo == COMPLEX_FROM[1], "the enemies are moved only once");

	// Two enemies left: both go, and it ends (Review Focus 5)
	ClearComplexTiles();
	for (size_t i = 2; i != enemies.size(); ++i) TacticalRemoveSoldier(*enemies[i]);
	enemies = Enemies();
	Check(enemies.size() == 2, ST::format("two enemies are left in K15-1, not {}", enemies.size()));
	SetQuestFlag(UB::MQF_MOVED_ENEMIES_IN_COMPLEX, false);
	UB::MoveComplexEnemiesNearArrival();
	Check(EnemyOn(COMPLEX_EXTRA[0]) && EnemyOn(COMPLEX_EXTRA[1]) && !EnemyOn(COMPLEX_EXTRA[2]),
		ST::format("the two enemies went to tiles {} and {}", COMPLEX_EXTRA[0], COMPLEX_EXTRA[1]));
	Check(HaveEnemiesBeenMoved(), "the two enemies have been moved");
}


/** The squad takes K15-1: no enemies left */
void LiberateComplex()
{
	for (SOLDIERTYPE* const s : Enemies()) TacticalRemoveSoldier(*s);
	SetEnemiesInComplex(0);
	Check(!UB::WasSectorLiberated(UB::COMPLEX_SECTOR), "K15-1 has not been liberated yet");
	SetThisSectorAsPlayerControlled(UB::COMPLEX_SECTOR, FALSE);
	Check(IsOwned(UB::COMPLEX_SECTOR), "K15-1 belongs to the player");
	Check(UB::WasSectorLiberated(UB::COMPLEX_SECTOR), "K15-1 has been liberated");
}

}


bool SelfTest::GateStep()
{
	static enum { START, LANDING, IN_J13, EXPLODING_J13, IN_K14, EXPLODING_K14, IN_J14, EXPLODING_J14 } phase = START;
	static Entry entry;
	static int frames = 0;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			entry.Leave();
			phase = IN_J13;
			return false;

		case IN_J13:
			if (!entry.Step(J13, SGPSector(12, J13.y))) return false;
			if (!UB::IsActive())
			{
				// Kick a locked door, if the map has one
				for (DOOR const& d : DoorTable)
				{
					if (!d.fLocked || d.ubTrapID != NO_TRAP) continue;
					UseDoor(d.sGridNo, HANDLE_DOOR_FORCE);
					break;
				}
			}
			BlowUpStructure();
			frames = 0;
			phase = EXPLODING_J13;
			return false;

		case EXPLODING_J13:
			if (!WaitForExplosion(frames)) return false;
			if (!UB::IsActive())
			{
				CheckNoUBState();
				return true;
			}
			Check(!HasHeardNoise(), "the enemies in the complex don't hear an explosion in J13");
			entry.Leave();
			phase = IN_K14;
			return false;

		case IN_K14:
			if (!entry.Step(UB::SECOND_TUNNEL_SECTOR, SGPSector(13, 11, 1))) return false;
			Check(!HasHeardNoise(), "the enemies in the complex have heard nothing yet");
			CheckGate();
			BlowUpStructure();
			frames = 0;
			phase = EXPLODING_K14;
			return false;

		case EXPLODING_K14:
			if (!WaitForExplosion(frames)) return false;
			Check(HasHeardNoise(), "the enemies in the complex hear an explosion in K14-1");
			ForgetNoise();
			entry.Leave();
			phase = IN_J14;
			return false;

		case IN_J14:
			if (!entry.Step(UB::TUNNEL_SECTOR, SGPSector(13, 10, 1))) return false;
			Check(!HasHeardNoise(), "the enemies in the complex have heard nothing since");
			BlowUpStructure();
			frames = 0;
			phase = EXPLODING_J14;
			return false;

		case EXPLODING_J14:
			if (!WaitForExplosion(frames)) return false;
			Check(HasHeardNoise(), "the enemies in the complex hear an explosion in J14-1");
			return true;
	}
	return false;
}


bool SelfTest::FortifiedDoorStep()
{
	static enum { START, LANDING, IN_COMPLEX_CLOSED, IN_TOWN, IN_K15, SWITCHING, LOADED_SWITCHED, IN_COMPLEX_OPEN,
		LOADED_OPEN, JA2_IN_K15, JA2_SWITCHING } phase = START;
	static Entry entry;
	static int frames = 0;
	SGPSector const from_tunnel = UB::SECOND_TUNNEL_SECTOR;
	SGPSector const K14(14, 11);
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			entry.Leave();
			phase = UB::IsActive() ? IN_COMPLEX_CLOSED : JA2_IN_K15;
			return false;

		case IN_COMPLEX_CLOSED:
			if (!entry.Step(UB::COMPLEX_SECTOR, from_tunnel)) return false;
			CheckFortifiedDoor(false, "before the switch is used");
			CheckDoorPaths(FORTIFIED_DOORS);
			entry.Leave();
			phase = IN_TOWN;
			return false;

		case IN_TOWN:
			if (!entry.Step(I10, SGPSector(9, 9))) return false;
			CheckDoorPaths(TOWN_DOORS);
			entry.Leave();
			phase = IN_K15;
			return false;

		case IN_K15:
			if (!entry.Step(K15, K14)) return false;
			CheckDoorPaths(COMPLEX_DOORS);
			Check(!UB::LoadMainQuestState().fortified_door_open, "the switch has not been used yet");
			ActivateSwitchInGridNo(&FirstMerc(), FORTIFIED_DOOR_SWITCH_GRIDNO);
			frames = 0;
			phase = SWITCHING;
			return false;

		case SWITCHING:
			if (!WaitForExplosion(frames)) return false;
			Check(UB::LoadMainQuestState().fortified_door_open, "the switch in K15 has opened the fortified door");
			// Not the door of K15
			Check(!IsDoorOpen(COMPLEX_DOORS[1]), ST::format("the door on tile {} in K15 stays closed", COMPLEX_DOORS[1]));
			Save("switched");
			Load("switched");
			phase = LOADED_SWITCHED;
			return false;

		case LOADED_SWITCHED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(UB::LoadMainQuestState().fortified_door_open, "the fortified door is open after loading");
			entry.Leave();
			phase = IN_COMPLEX_OPEN;
			return false;

		case IN_COMPLEX_OPEN:
			if (!entry.Step(UB::COMPLEX_SECTOR, from_tunnel)) return false;
			CheckFortifiedDoor(true, "when the squad enters K15-1 after the switch");
			CheckDoorPaths(FORTIFIED_DOORS);
			Save("open");
			Load("open");
			phase = LOADED_OPEN;
			return false;

		case LOADED_OPEN:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFortifiedDoor(true, "after loading in K15-1");
			CheckDoorPaths(FORTIFIED_DOORS);
			return true;

		case JA2_IN_K15:
			if (!entry.Step(K15, K14)) return false;
			// Jagged Alliance 2 has its own K15, the doors of the original are not there
			for (GridNo const g : COMPLEX_DOORS)
			{
				SLOGI("Self test: K15 of Jagged Alliance 2 has {} door on tile {}",
					FindStructure(g, STRUCTURE_ANYDOOR) ? "a" : "no", g);
			}
			SetOffBombsByFrequency(&FirstMerc(), FORTIFIED_DOOR_FREQUENCY);
			frames = 0;
			phase = JA2_SWITCHING;
			return false;

		case JA2_SWITCHING:
			if (!WaitForExplosion(frames)) return false;
			CheckNoUBState();
			return true;
	}
	return false;
}


bool SelfTest::ComplexStep()
{
	static enum { START, LANDING, QUIET, NOISE, LOADED, IN_J13, BLASTING } phase = START;
	static Entry entry;
	static int frames = 0;
	SGPSector const from_tunnel = UB::SECOND_TUNNEL_SECTOR;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			entry.Leave();
			phase = QUIET;
			return false;

		case QUIET:
		{
			if (!entry.Step(UB::COMPLEX_SECTOR, from_tunnel)) return false;
			// Without noise nothing happens
			Check(!HasHeardNoise() && !HaveEnemiesBeenMoved(), "the enemies have heard nothing and are not moved");
			ClearComplexTiles();
			std::vector<SOLDIERTYPE*> const enemies = Enemies();
			Check(!enemies.empty(), "there are enemies in K15-1");
			PutEnemyOn(*enemies[0], COMPLEX_FROM[0]);
			UB::MoveComplexEnemiesNearArrival();
			Check(enemies[0]->sGridNo == COMPLEX_FROM[0] && !HaveEnemiesBeenMoved(), "without noise no enemy is moved");

			SetQuestFlag(UB::MQF_NOISE_AT_TUNNEL_GATE, true);
			entry.Leave();
			phase = NOISE;
			return false;
		}

		case NOISE:
			if (!entry.Step(UB::COMPLEX_SECTOR, from_tunnel)) return false;
			Check(HaveEnemiesBeenMoved(), "the enemies have been moved when the squad entered K15-1 after the noise");
			CheckEnemiesNearArrival();
			CheckMovingEnemies();
			LiberateComplex();
			Save("complex");
			Load("complex");
			phase = LOADED;
			return false;

		case LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(HaveEnemiesBeenMoved(), "the enemies have been moved after loading");
			Check(UB::WasSectorLiberated(UB::COMPLEX_SECTOR), "K15-1 has been liberated after loading");
			entry.Leave();
			phase = IN_J13;
			return false;

		case IN_J13:
			if (!entry.Step(J13, SGPSector(12, J13.y))) return false;
			// The enemies take K15-1 back while nobody is there
			SetThisSectorAsEnemyControlled(UB::COMPLEX_SECTOR);
			Check(!IsOwned(UB::COMPLEX_SECTOR), "K15-1 belongs to the enemies again");
			Check(UB::WasSectorLiberated(UB::COMPLEX_SECTOR), "K15-1 stays liberated");
			IgniteExplosion(nullptr, 0, UB::FAN_GRIDNO, TNT, 0);
			frames = 0;
			phase = BLASTING;
			return false;

		case BLASTING:
		{
			if (!WaitForExplosion(frames)) return false;
			Check(UB::LoadMainQuestState().fan == UB::FanState::BlownUp, "the fan is blown up");
			for (SGPSector const& sector : { UB::TUNNEL_SECTOR, UB::SECOND_TUNNEL_SECTOR })
			{
				UNDERGROUND_SECTORINFO const* const u = FindUnderGroundSector(sector);
				Check(u != nullptr && u->ubNumAdmins + u->ubNumTroops + u->ubNumElites == 0,
					ST::format("no enemies come into {} after the squad was in the complex", sector.AsLongString()));
			}
			return true;
		}
	}
	return false;
}


namespace
{

/** Frames until the squad has walked off the map and the next one is loaded */
constexpr int MAX_FRAMES_WALKING = 900;
/** The levels of the complex below K15-1 */
SGPSector const COMPLEX_SECOND_LEVEL(15, 11, 2);
SGPSector const L15_2(15, 12, 2);
SGPSector const L15_3(15, 12, 3);
/** The sectors underground the squad goes through, from the tunnel to the last level */
SGPSector const WALK[] = { UB::TUNNEL_SECTOR, UB::SECOND_TUNNEL_SECTOR, UB::COMPLEX_SECTOR, COMPLEX_SECOND_LEVEL, L15_2, L15_3 };
/** Kicks at the gate until it gives in */
constexpr int MAX_KICKS = 100;


/** The squad meets nobody on its way: the strategic map has no enemies there. */
void RemoveEnemiesOnTheWay()
{
	for (SGPSector const& sector : WALK)
	{
		UNDERGROUND_SECTORINFO* const u = FindUnderGroundSector(sector);
		Check(u != nullptr, ST::format("{} is a sector underground", sector.AsLongString()));
		u->ubNumAdmins = 0;
		u->ubNumTroops = 0;
		u->ubNumElites = 0;
	}
	SECTORINFO& k15 = SectorInfo[K15.AsByte()];
	k15.ubNumAdmins = 0;
	k15.ubNumTroops = 0;
	k15.ubNumElites = 0;
}


/** The mercs of the squad on the loaded map */
std::vector<SOLDIERTYPE*> Squad()
{
	std::vector<SOLDIERTYPE*> squad;
	UINT8 const group = FirstMerc().ubGroupID;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->ubGroupID == group && s->bInSector) squad.push_back(s);
	}
	return squad;
}


/** The mercs go close to the tile, the first one leads */
void SquadTo(std::span<SOLDIERTYPE* const> const mercs, GridNo const near, INT8 const radius)
{
	for (SOLDIERTYPE* const s : mercs)
	{
		GridNo const g = FindGridNoFromSweetSpot(s, near, radius);
		Check(g != NOWHERE && TeleportSoldier(*s, g, false), ST::format("{} can go near tile {}", s->name, near));
	}
	SelectSoldier(&FirstMerc(), SELSOLDIER_FORCE_RESELECT);
}


/** The tile next to the given one (a door, a switch or an exit) the first
 * merc finds a way to from where he stands, NOWHERE for none. His path ends
 * at any closed door. */
GridNo FindWayTo(GridNo const to)
{
	SOLDIERTYPE& s = FirstMerc();
	GridNo best = NOWHERE;
	for (GridNo const g : GridSquare{ to, 2 })
	{
		if (g == to || !NewOKDestination(&s, g, TRUE, 0)) continue;
		if (best != NOWHERE && PythSpacesAway(to, g) >= PythSpacesAway(to, best)) continue;
		if (g != s.sGridNo && PathSteps(s, g) == 0) continue;
		best = g;
	}
	return best;
}


/** The tile next to the given one the first merc finds a way to */
GridNo WayTo(GridNo const to, ST::string const& what)
{
	SOLDIERTYPE const& s = FirstMerc();
	GridNo const best = FindWayTo(to);
	SLOGI("Self test: {} finds a way from tile {} to tile {} next to {} in {}", s.name, s.sGridNo, best, what, gWorldSector.AsLongString());
	Check(best != NOWHERE, ST::format("{} finds a way from tile {} to {} in {}", s.name, s.sGridNo, what, gWorldSector.AsLongString()));
	return best;
}


/** The squad opens every door of the loaded map that a merc can open, by
 * hand or by force, as the player does on his way, except the given one.
 * Doors that open only by a switch, such as the fortified one, stay closed. */
void OpenDoors(GridNo const except = NOWHERE)
{
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		STRUCTURE const* const door = FindStructure(g, STRUCTURE_ANYDOOR);
		if (g == except || !door || !(door->fFlags & STRUCTURE_BASE_TILE) || door->fFlags & STRUCTURE_OPEN) continue;
		if (!(door->fFlags & STRUCTURE_OPENABLE)) continue;
		if (DOOR const* const lock = FindDoorInfoAtGridNo(g); lock && lock->fLocked)
		{
			LOCK const& l = LockTable[lock->ubLockID];
			Check(lock->ubLockID != LOCK_UNOPENABLE &&
				(l.ubPickDifficulty != OPENING_NOT_POSSIBLE || l.ubSmashDifficulty != OPENING_NOT_POSSIBLE),
				ST::format("a merc can force the lock {} of the door on tile {} in {}", lock->ubLockID, g, gWorldSector.AsLongString()));
			SLOGI("Self test: the squad forces the lock {} of the door on tile {}", lock->ubLockID, g);
			RemoveDoorInfoFromTable(g);
		}
		ModifyDoorStatus(g, TRUE, TRUE);
	}
	UpdateDoorGraphicsFromStatus();
}


/** The exit of the loaded map nearest to the first merc that leads to the sector */
GridNo ExitTo(SGPSector const& sector)
{
	GridNo const from = FirstMerc().sGridNo;
	GridNo exit = NOWHERE;
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		EXITGRID e;
		if (!GetExitGrid(g, &e) || e.ubGotoSector != sector) continue;
		if (exit == NOWHERE || PythSpacesAway(from, g) < PythSpacesAway(from, exit)) exit = g;
	}
	Check(exit != NOWHERE, ST::format("{} has an exit to {}", gWorldSector.AsLongString(), sector.AsLongString()));
	return exit;
}


/** Does the first merc find a way to the exit to the sector? */
bool IsExitReachable(SGPSector const& sector)
{
	return FindWayTo(ExitTo(sector)) != NOWHERE;
}


/** The squad takes the exit to the next sector, the way the player sends it */
void TakeExit(SGPSector const& sector)
{
	OpenDoors();
	GridNo const exit = ExitTo(sector);
	GridNo const near = WayTo(exit, ST::format("the exit to {}", sector.AsLongString()));
	std::vector<SOLDIERTYPE*> const squad = Squad();
	SquadTo(squad, near, 3);
	Check(OKForSectorExit(-1, exit) == 2, ST::format("the whole squad can take the exit on tile {} to {}", exit, sector.AsLongString()));
	SLOGI("Self test: the squad takes the exit on tile {} to {}", exit, sector.AsLongString());
	JumpIntoAdjacentSector(255, JUMP_ALL_LOAD_NEW, exit);
}


/** The edge entry point of the loaded map */
GridNo SouthEdge()
{
	GridNo const g = gMapInformation.sSouthGridNo;
	Check(g != NOWHERE && g != -1, ST::format("{} has a way out to the south", gWorldSector.AsLongString()));
	return g;
}


/** The tile of the loaded map farthest up on the screen where somebody can
 * stand, as far from the south edge as it gets */
GridNo FarFromSouthEdge()
{
	GridNo far = NOWHERE;
	INT16 far_y = 0;
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		if (!GridNoOnVisibleWorldTile(g) || !IsLocationSittableExcludingPeople(g, 0)) continue;
		INT16 x;
		INT16 y;
		GetAbsoluteScreenXYFromMapPos(g, &x, &y);
		if (far != NOWHERE && y >= far_y) continue;
		far = g;
		far_y = y;
	}
	Check(far != NOWHERE, ST::format("somebody can stand in {}", gWorldSector.AsLongString()));
	return far;
}


/** What the game says when the selected merc stands at the south edge alone
 * and the others of his squad are far from it */
BOOLEAN OKForExitAlone()
{
	GridNo const away = FarFromSouthEdge();
	std::vector<SOLDIERTYPE*> const squad = Squad();
	Check(squad.size() > 1, "the squad has more than one merc");
	SquadTo(std::span<SOLDIERTYPE* const>(squad).subspan(1), away, 5);
	BOOLEAN const ok = OKForSectorExit(SOUTH_STRATEGIC_MOVE, 0);
	SLOGI("Self test: in {} OKForSectorExit says {} (invalid traversal {}) for {} alone at the south edge, the others near tile {}",
		gWorldSector.AsLongString(), ok, gfInvalidTraversal, FirstMerc().name, away);
	return ok;
}


/** The whole squad goes to the south edge, where it may leave the sector */
void SquadToSouthEdge()
{
	std::vector<SOLDIERTYPE*> const squad = Squad();
	SquadTo(squad, SouthEdge(), 3);
	UINT32 minutes = TRAVERSE_TIME_IMPOSSIBLE;
	Check(OKForSectorExit(SOUTH_STRATEGIC_MOVE, 0, &minutes) == 2,
		ST::format("the whole squad can leave {} at the south edge", gWorldSector.AsLongString()));
	Check(minutes == 0, ST::format("underground the next sector is right there, not {} minutes away", minutes));
}


/** The squad leaves by the south edge, the way the player sends it */
void LeaveSouth()
{
	SquadToSouthEdge();
	SLOGI("Self test: the squad leaves {} to the south", gWorldSector.AsLongString());
	JumpIntoAdjacentSector(SOUTH, JUMP_ALL_LOAD_NEW, 0);
}


/** Wait until the squad stands in the sector. Returns true once it does. */
bool HasArrived(SGPSector const& sector, int& frames)
{
	if (gWorldSector != sector || !IsSettledIn(GAME_SCREEN))
	{
		Check(++frames < MAX_FRAMES_WALKING, ST::format("the squad gets to {}", sector.AsLongString()));
		return false;
	}
	CheckSquadIn(sector);
	Check(!(gTacticalStatus.uiFlags & INCOMBAT) && !gTacticalStatus.fEnemyInSector,
		ST::format("nobody fights in {}", sector.AsLongString()));
	SLOGI("Self test: the squad has arrived in {}, {} stands on tile {}", sector.AsLongString(), FirstMerc().name, FirstMerc().sGridNo);
	frames = 0;
	return true;
}

}


bool SelfTest::ComplexWalkStep()
{
	static enum { START, LANDING, IN_J14, TO_K14, KICKING, TO_K15_1, TO_K15, SWITCHING, BACK_TO_K15_1, TO_K15_2, TO_L15_2,
		TO_L15_3 } phase = START;
	static Entry entry;
	static int frames = 0;
	static int kicks = 0;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			RemoveEnemiesOnTheWay();
			entry.Leave();
			phase = IN_J14;
			return false;

		case IN_J14:
		{
			// The way through the fan has its own test (fanblast)
			if (!entry.Step(UB::TUNNEL_SECTOR, SGPSector(13, 10, 1))) return false;
			// Only the selected merc at the edge: one level down the game
			// lets nobody go, as in the original (it asks for z > 1)
			SquadToSouthEdge();
			Check(!OKForExitAlone() && gfInvalidTraversal,
				"in J14-1 a merc cannot leave by the edge without his whole squad");
			LeaveSouth();
			phase = TO_K14;
			return false;
		}

		case TO_K14:
			if (!HasArrived(UB::SECOND_TUNNEL_SECTOR, frames)) return false;
			Check(!HasHeardNoise(), "the enemies in the complex have heard nothing yet");
			OpenDoors(UB::TUNNEL_GATE_GRIDNO);
			Check(!IsExitReachable(UB::COMPLEX_SECTOR), "the closed gate keeps the squad from the way to K15-1");
			SquadTo(Squad(), WayTo(UB::TUNNEL_GATE_GRIDNO, "the gate"), 3);
			kicks = 0;
			phase = KICKING;
			return false;

		case KICKING:
			// One kick a frame, until the lock gives in
			if (FindDoorInfoAtGridNo(UB::TUNNEL_GATE_GRIDNO))
			{
				Check(++kicks <= MAX_KICKS, ST::format("the gate gives in after at most {} kicks", MAX_KICKS));
				UseDoor(UB::TUNNEL_GATE_GRIDNO, HANDLE_DOOR_FORCE);
				return false;
			}
			if (!IsDoorOpen(UB::TUNNEL_GATE_GRIDNO))
			{
				Check(++frames < MAX_FRAMES_EXPLODING, "the gate opens");
				return false;
			}
			SLOGI("Self test: the gate gave in after {} kicks", kicks);
			Check(HasHeardNoise(), "the enemies in the complex have heard the kicks");
			frames = 0;
			TakeExit(UB::COMPLEX_SECTOR);
			phase = TO_K15_1;
			return false;

		case TO_K15_1:
			if (!HasArrived(UB::COMPLEX_SECTOR, frames)) return false;
			Check(HaveEnemiesBeenMoved(), "the noise has reached the complex");
			// The fortified door is between the squad and the way down to
			// K15-2. Only the switch in K15 opens it.
			CheckFortifiedDoor(false, "when the squad comes from the tunnel");
			OpenDoors();
			Check(!IsExitReachable(COMPLEX_SECOND_LEVEL), "the closed fortified door keeps the squad from the way down to K15-2");
			TakeExit(K15);
			phase = TO_K15;
			return false;

		case TO_K15:
			if (!HasArrived(K15, frames)) return false;
			OpenDoors();
			SquadTo(Squad(), WayTo(FORTIFIED_DOOR_SWITCH_GRIDNO, "the switch of the fortified door"), 3);
			ActivateSwitchInGridNo(&FirstMerc(), FORTIFIED_DOOR_SWITCH_GRIDNO);
			phase = SWITCHING;
			return false;

		case SWITCHING:
			if (!WaitForExplosion(frames)) return false;
			Check(UB::LoadMainQuestState().fortified_door_open, "the switch in K15 has opened the fortified door");
			frames = 0;
			TakeExit(UB::COMPLEX_SECTOR);
			phase = BACK_TO_K15_1;
			return false;

		case BACK_TO_K15_1:
			if (!HasArrived(UB::COMPLEX_SECTOR, frames)) return false;
			CheckFortifiedDoor(true, "when the squad comes back from K15");
			TakeExit(COMPLEX_SECOND_LEVEL);
			phase = TO_K15_2;
			return false;

		case TO_K15_2:
			if (!HasArrived(COMPLEX_SECOND_LEVEL, frames)) return false;
			// Two levels down a merc may go alone
			SquadToSouthEdge();
			Check(OKForExitAlone() == 1, "in K15-2 the selected merc can leave by the edge alone");
			LeaveSouth();
			phase = TO_L15_2;
			return false;

		case TO_L15_2:
			if (!HasArrived(L15_2, frames)) return false;
			TakeExit(L15_3);
			phase = TO_L15_3;
			return false;

		case TO_L15_3:
			return HasArrived(L15_3, frames);
	}
	return false;
}
