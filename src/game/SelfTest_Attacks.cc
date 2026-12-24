#include "SelfTest_Attacks.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Animation_Control.h"
#include "Auto_Resolve.h"
#include "Campaign.h"
#include "Campaign_Types.h"
#include "Faces.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "Handle_Items.h"
#include "Handle_UI.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Interface_Dialogue.h"
#include "Interface_Panels.h"
#include "Isometric_Utils.h"
#include "Item_Types.h"
#include "JAScreens.h"
#include "Logger.h"
#include "LOS.h"
#include "Map_Edgepoints.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Map_Screen_Interface_Map.h"
#include "MapScreen.h"
#include "MessageBoxScreen.h"
#include "NPC.h"
#include "Options_Screen.h"
#include "Overhead.h"
#include "PathAI.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "ShopKeeper_Interface.h"
#include "Soldier.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Soldier_Tile.h"
#include "Strategic_Movement.h"
#include "Strategic_Pathing.h"
#include "StrategicMap.h"
#include "UB_Campaign.h"
#include "UB_Dealers.h"
#include "UB_GameStart.h"
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"

#include <string_theory/format>

#include <algorithm>
#include <set>
#include <vector>

using SelfTest::Check;

namespace
{

SGPSector const H7 = UB::CRASH_SITE_SECTOR;
SGPSector const H8(8, 8);
SGPSector const H9(9, 8);
SGPSector const I11(11, 9);

/** The tile in the original game where most attackers arrive */
constexpr GridNo ATTACK_GRIDNO = 17522;
/** Minutes that pass in each frame while the squad waits */
constexpr UINT32 STEP = 10;
/** No attack within this many minutes after a battle */
constexpr UINT32 QUIET_AFTER_BATTLE = 4 * 60;
/** Long enough for an attack on hard difficulty */
constexpr UINT32 MAX_WAIT = 10 * 24 * 60;
/** Frames until the mercs have said what they have to say, or a battle is over */
constexpr int MAX_FRAMES_WAITING = 600;
/** Each time an attack is forced it happens with a chance of one half */
constexpr int MAX_FORCED_CHECKS = 100;


size_t IndexOf(SGPSector const& sector)
{
	auto const rules = UB::AttackRules();
	for (size_t i = 0; i < rules.size(); ++i)
	{
		if (rules[i].sector == sector) return i;
	}
	throw std::runtime_error(ST::format("{} is not in the campaign", sector).c_str());
}


std::vector<GROUP*> EnemyGroups()
{
	std::vector<GROUP*> groups;
	FOR_EACH_ENEMY_GROUP(g) groups.push_back(g);
	return groups;
}


/** The groups of the mercs who stand in the sector */
std::vector<GROUP*> SquadsIn(SGPSector const& sector)
{
	std::vector<GROUP*> squads;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->sSector != sector || s->fBetweenSectors) continue;
		GROUP* const g = GetGroup(s->ubGroupID);
		if (g && std::find(squads.begin(), squads.end(), g) == squads.end()) squads.push_back(g);
	}
	return squads;
}


void CheckOwned(std::vector<SGPSector> const& expected)
{
	ST::string owned;
	for (SGPSector const& sector : UB::OwnedSectors()) owned += ST::format(" {}", sector);
	Check(UB::OwnedSectors() == expected, ST::format("the player owns {} sectors, not{}", expected.size(), owned));
}


/** Takes the whole team from the tactical view of one sector to that of another one. */
class Move
{
public:
	/** Called once per frame, returns true once the team stands on the map of the destination. */
	bool Step(SGPSector const& from, SGPSector const& to)
	{
		switch (phase)
		{
			case LEAVING:
				GoToMapScreenFromTactical();
				SELFTEST_PHASE(MAP);
				return false;

			case MAP:
				if (!SelfTest::IsSettledIn(MAP_SCREEN)) return false;
				for (GROUP* const g : SquadsIn(from)) PlaceGroupInSector(*g, from, to, false);
				Check(PlayerMercsInSector(to) == SelfTest::NUM_HIRED, ST::format("the team is in {}", to));
				ChangeSelectedMapSector(to);
				frames = 0;
				SELFTEST_PHASE(EXIT);
				return false;

			case EXIT:
				// The tactical view opens once nobody is talking anymore
				if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
				{
					Check(++frames < MAX_FRAMES_WAITING, ST::format("the team can enter {}", to));
					return false;
				}
				RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
				SELFTEST_PHASE(ENTERING);
				return false;

			case ENTERING:
				if (guiCurrentScreen != GAME_SCREEN) return false;
				Check(gWorldSector == to, ST::format("{} is loaded, not {}", to, gWorldSector));
				SELFTEST_PHASE(LEAVING);
				return true;
		}
		return false;
	}

private:
	enum { LEAVING, MAP, EXIT, ENTERING } phase = LEAVING;
	int frames = 0;
};


/** The squad of a new game has landed. The enemies of H8 are gone, so the
 * sector belongs to the player. Returns the time of that. */
UINT32 TakeH8()
{
	EliminateAllEnemies(H8);
	CheckOwned({ H7, H8 });
	UINT32 const now = GetWorldTotalMin();
	UB::AttackState const state = UB::LoadAttackState();
	Check(state.last_battle == now && state.last_check == now, "taking H8 counts as a battle");
	return now;
}


/** The group on its way to attack the sector, nullptr if there is none */
GROUP* AttackersOf(SGPSector const& target)
{
	for (GROUP* const g : EnemyGroups())
	{
		if (g->fBetweenSectors && g->ubNext.x == target.x && g->ubNext.y == target.y) return g;
	}
	return nullptr;
}


/** Make the next check for an attack on the sector come at once, with a chance
 * of one half. Returns the time. */
UINT32 ForceCheck(SGPSector const& target)
{
	UB::AttackState state = UB::LoadAttackState();
	UINT32 const now = GetWorldTotalMin();
	size_t const i = IndexOf(target);
	// The check adds its increase and caps the chance at 60
	state.chance[i] = UB::MAX_ATTACK_CHANCE;
	state.last_battle = now - QUIET_AFTER_BATTLE;
	state.last_check = now - UB::MinutesBetweenChecks(gGameOptions.ubDifficultyLevel);
	// Then the counter of the same target says whether the enemies have decided
	state.last_target = IndexOf(H7);
	state.counter = 0;
	UB::SaveAttackState(state);
	return now;
}


/** After ForceCheck() at the given time: have the enemies decided to attack?
 * Throws if nothing was checked. */
bool HasDecided(SGPSector const& target, UINT32 const forced)
{
	UB::AttackState const state = UB::LoadAttackState();
	Check(state.last_check >= forced, "the enemies have checked for an attack");
	if (state.last_target != IndexOf(target)) return false;
	Check(state.chance[IndexOf(target)] == 0, "the chance starts again after an attack");
	return true;
}


/** The attackers on their way from one sector to the other are troops of the expected number. */
void CheckAttackers(GROUP const& g, SGPSector const& from, SGPSector const& target, UINT8 const min, UINT8 const max)
{
	ENEMYGROUP const& eg = *g.pEnemyGroup;
	SLOGI("Self test: {} enemies attack {} from {}", g.ubGroupSize, target, g.ubSector);
	Check(g.ubSector == from, ST::format("the attackers come from {}, not from {}", from, g.ubSector));
	Check(g.ubMoveType == ONE_WAY && eg.ubIntention == ASSAULT, "the attackers come to fight");
	Check(eg.ubNumAdmins == 0 && eg.ubNumElites == 0 && eg.ubNumTroops == g.ubGroupSize, "the attackers are troops");
	Check(min <= g.ubGroupSize && g.ubGroupSize <= max,
		ST::format("{} to {} attackers, not {}", min, max, g.ubGroupSize));

	UB::AttackState const state = UB::LoadAttackState();
	size_t const i = IndexOf(target);
	Check(state.en_route[i], "the attack is on its way");
	Check(state.seek == i, "the enemies will seek the mercs");
	Check(state.gridno == ATTACK_GRIDNO, ST::format("the attackers go for tile {}, not {}", ATTACK_GRIDNO, state.gridno));
	Check(gfCantRetreatInPBI, "the mercs will not be able to retreat");
}


/** The attackers arrive in the sector, and a battle begins. */
void LetArrive(UINT8 const group_id, SGPSector const& target)
{
	WarpGameTime(2 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
	GROUP const* const g = GetGroup(group_id);
	Check(g && g->ubSector == target && !g->fBetweenSectors, ST::format("the attackers have arrived in {}", target));
	Check(gubEnemyEncounterCode == ENEMY_INVASION_CODE,
		ST::format("the battle begins as an invasion, not as {}", gubEnemyEncounterCode));
	Check(!UB::LoadAttackState().en_route[IndexOf(target)], "the next attack may come");
}


/** The mercs face the attackers in the prebattle interface. They cannot
 * retreat, so they enter the sector. Returns true once that has happened. */
bool FaceAttack(SGPSector const& target)
{
	if (!gfPreBattleInterfaceActive || !SelfTest::IsSettledIn(MAP_SCREEN)) return false;
	Check(gubPBSector == target, ST::format("the battle is in {}, not in {}", target, gubPBSector));
	// As in the original, the prebattle interface calls it an encounter outside the towns
	Check(gubEnemyEncounterCode == ENEMY_ENCOUNTER_CODE,
		ST::format("the battle is an encounter, not {}", gubEnemyEncounterCode));
	ActivatePreBattleRetreatAction();
	Check(gfPreBattleInterfaceActive && PlayerMercsInSector(target) == SelfTest::NUM_HIRED, "the mercs cannot retreat");
	ActivatePreBattleEnterSectorAction();
	return true;
}


bool IsWalkable(GridNo const gridno)
{
	return GridNoOnVisibleWorldTile(gridno) && IsLocationSittableExcludingPeople(gridno, FALSE);
}


/** Distance from a tile to the nearest edgepoint in the east */
int DistanceToEastEdge(GridNo const gridno)
{
	int distance = WORLD_MAX;
	for (auto const* edge : { &gps1stEastEdgepointArray, &gps2ndEastEdgepointArray })
	{
		for (INT16 const point : *edge) distance = std::min<int>(distance, PythSpacesAway(gridno, point));
	}
	return distance;
}


/** The attackers stand around the tile of the attack, or at the eastern edge
 * if nobody can stand on it, and they seek the mercs. */
void CheckBattle(SGPSector const& target, UINT8 const attackers, GridNo const gridno = ATTACK_GRIDNO)
{
	Check(gWorldSector == target, ST::format("the battle is in {}, not in {}", target, gWorldSector));
	bool const on_tile = IsWalkable(gridno);
	SLOGI("Self test: tile {} is {}walkable in {}", gridno, on_tile ? "" : "not ", target);
	int n = 0;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (!s->bInSector || s->bLife <= 0) continue;
		++n;
		SLOGI("Self test: attacker on tile {}", s->sGridNo);
		Check(s->ubSoldierClass == SOLDIER_CLASS_ARMY, "the attackers are troops");
		Check(s->bOrders == SEEKENEMY && s->bHasKeys, "the attackers seek the mercs");
		if (on_tile)
		{
			Check(PythSpacesAway(s->sGridNo, gridno) <= 10,
				ST::format("the attacker on tile {} is near tile {}", s->sGridNo, gridno));
		}
		else
		{
			Check(DistanceToEastEdge(s->sGridNo) <= 5, ST::format("the attacker on tile {} is at the eastern edge", s->sGridNo));
		}
	}
	Check(n == attackers, ST::format("{} attackers on the map, not {}", attackers, n));

	UB::AttackState const state = UB::LoadAttackState();
	Check(!state.seek, "the enemies seek the mercs only once");
	Check(state.gridno == NOWHERE, "the tile of the attack is used up");
}


void KillEnemies()
{
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (!s->bInSector || s->bLife <= 0) continue;
		EVENT_SoldierGotHit(s, STRUCTURE_EXPLOSION, 10000, 0, s->bDirection, 320, nullptr, FIRE_WEAPON_NO_SPECIAL, s->bAimShotLocation, NOWHERE);
	}
}


/** After KillEnemies(): returns true once the battle is over. */
bool IsBattleOver(int& frames)
{
	Check(++frames < MAX_FRAMES_WAITING, "the battle ends");
	if (guiCurrentScreen == MSG_BOX_SCREEN) SelfTest::PressKey(SDLK_RETURN);
	if (gTacticalStatus.fEnemyInSector || gTacticalStatus.uiFlags & INCOMBAT) return false;
	return SelfTest::IsSettledIn(GAME_SCREEN);
}


/** When the daily attack on the crash site comes next, in seconds. 0 if it is not scheduled. */
UINT32 StartSectorAttackTime()
{
	UINT32 time = 0;
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID != EVENT_UB_ATTACK_START_SECTOR) continue;
		Check(time == 0, "the attack on the crash site is scheduled once");
		time = e->uiTimeStamp;
	}
	return time;
}


/** 7:10 of today, in minutes */
UINT32 StartSectorAttackToday()
{
	return GetWorldDay() * 24 * 60 + UB::START_SECTOR_ATTACK_TIME;
}


/** The squad of a new game on easy difficulty arrives, and it is not yet 7:10. */
class Landing
{
public:
	/** Called once per frame, returns true once the squad has arrived. */
	bool Step()
	{
		switch (phase)
		{
			case START:
				SelfTest::StartNewGame(DIF_LEVEL_EASY);
				SelfTest::HireMercs(0, SelfTest::NUM_HIRED);
				SetPendingNewScreen(MAP_SCREEN);
				SELFTEST_PHASE(LANDING);
				return false;

			case LANDING:
				if (!SelfTest::Land()) return false;
				Check(GetWorldTotalMin() < StartSectorAttackToday(),
					ST::format("the squad has landed before 7:10, not at minute {}", GetWorldTotalMin()));
				h8 = SectorInfo[H8.AsByte()];
				return true;
		}
		return false;
	}

	/** The enemies of H8 after the landing */
	SECTORINFO h8{};

private:
	enum { START, LANDING } phase = START;
};


/** The enemies of H8 are the same as before */
void CheckH8Unchanged(SECTORINFO const& before)
{
	SECTORINFO const& now = SectorInfo[H8.AsByte()];
	Check(now.ubNumAdmins == before.ubNumAdmins && now.ubNumTroops == before.ubNumTroops && now.ubNumElites == before.ubNumElites,
		"the enemies of H8 are the same");
}


/** Jagged Alliance 2 knows no attack on the crash site. */
bool NoStartSectorAttackStep()
{
	static Landing landing;
	if (!landing.Step()) return false;
	Check(StartSectorAttackTime() == 0, "the attack on the crash site is not scheduled");
	return true;
}


/** Jagged Alliance 2: eight hours pass after the landing, the enemies of
 * Unfinished Business don't attack. */
bool NoCounterattackStep()
{
	static enum { START, LANDING, WAITING } phase = START;
	static UINT32 end;
	static std::set<UINT8> groups;
	static SECTORINFO h8;
	switch (phase)
	{
		case START:
			SelfTest::StartNewGame(DIF_LEVEL_HARD);
			SelfTest::HireMercs(0, SelfTest::NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!SelfTest::Land()) return false;
			for (GROUP const* const g : EnemyGroups()) groups.insert(g->ubGroupID);
			h8 = SectorInfo[H8.AsByte()];
			end = GetWorldTotalMin() + 8 * 60;
			SELFTEST_PHASE(WAITING);
			return false;

		case WAITING:
			if (GetWorldTotalMin() < end)
			{
				WarpGameTime(STEP * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			for (GROUP const* const g : EnemyGroups())
			{
				Check(groups.count(g->ubGroupID) != 0, ST::format("no new enemy group in {}", g->ubSector));
			}
			CheckH8Unchanged(h8);
			Check(!g_gameStates.HasKey("ub.sai.last_check"), "no state of the strategic AI of Unfinished Business");
			return true;
	}
	return false;
}


/** A new game on hard difficulty: the squad has landed, taken H8 and entered it. */
class SquadInH8
{
public:
	/** Called once per frame, returns true once the squad stands in H8. */
	bool Step()
	{
		switch (phase)
		{
			case START:
				Check(UB::IsActive(), "Unfinished Business is active");
				SelfTest::StartNewGame(DIF_LEVEL_HARD);
				SelfTest::HireMercs(0, SelfTest::NUM_HIRED);
				SetPendingNewScreen(MAP_SCREEN);
				SELFTEST_PHASE(LANDING);
				return false;

			case LANDING:
				if (!SelfTest::Land()) return false;
				taken = TakeH8();
				SELFTEST_PHASE(MOVING);
				return false;

			case MOVING:
				return move.Step(H7, H8);
		}
		return false;
	}

	/** When H8 was taken */
	UINT32 taken = 0;

private:
	enum { START, LANDING, MOVING } phase = START;
	Move move;
};


/** The enemies are made to attack H8, where the squad is. */
class ForcedAttack
{
public:
	/** Called once per frame, returns true once the attackers are on their way. */
	bool Step()
	{
		if (checks == 0 || !HasDecided(H8, forced))
		{
			Check(++checks < MAX_FORCED_CHECKS, "the enemies decide to attack");
			forced = ForceCheck(H8);
			return false;
		}
		GROUP const* const g = AttackersOf(H8);
		Check(g != nullptr, "the attackers are on their way");
		UB::AttackRule const& rule = UB::AttackRules()[IndexOf(H8)];
		// ForceCheck() makes it the first attack on H8
		CheckAttackers(*g, H9, H8, rule.base, rule.base + rule.random - 1);
		group = g->ubGroupID;
		size = g->ubGroupSize;
		return true;
	}

	UINT8 group = 0;
	UINT8 size = 0;

private:
	int checks = 0;
	UINT32 forced = 0;
};


/** The attackers arrive in H8. The mercs face them and go into battle. */
class Battle
{
public:
	/** Called once per frame, returns true once the battle has begun in the tactical view. */
	bool Step(UINT8 const group)
	{
		switch (phase)
		{
			case ARRIVING:
				LetArrive(group, H8);
				SELFTEST_PHASE(FACING);
				return false;

			case FACING:
				if (!FaceAttack(H8)) return false;
				SELFTEST_PHASE(ENTERING);
				return false;

			case ENTERING:
				if (!SelfTest::IsSettledIn(GAME_SCREEN)) return false;
				SELFTEST_PHASE(ARRIVING);
				return true;
		}
		return false;
	}

private:
	enum { ARRIVING, FACING, ENTERING } phase = ARRIVING;
};

}


bool SelfTest::CounterattackStep()
{
	if (!UB::IsActive()) return NoCounterattackStep();

	static enum { TAKING, WAITING, BATTLE, CLEARING, LEAVING, WAITING_AWAY, RETURNING } phase = TAKING;
	static SquadInH8 squad;
	static Battle battle;
	static Move move;
	static UINT32 taken;
	static UINT32 previous_check;
	static UINT8 attack;
	static UINT8 attackers;
	static UINT32 fought;
	static int frames;
	switch (phase)
	{
		case TAKING:
			if (!squad.Step()) return false;
			taken = squad.taken;
			previous_check = taken;
			SELFTEST_PHASE(WAITING);
			return false;

		case WAITING:
		{
			UINT32 const now = GetWorldTotalMin();
			UB::AttackState const state = UB::LoadAttackState();
			if (state.last_check != previous_check)
			{
				SLOGI("Self test: check for an attack at {}, chance {}", state.last_check, state.chance[IndexOf(H8)]);
				Check(state.last_check >= taken + QUIET_AFTER_BATTLE,
					ST::format("no check within 4 hours after the battle, not at {} after {}", state.last_check, taken));
				if (previous_check != taken)
				{
					UINT32 const interval = state.last_check - previous_check;
					Check(120 <= interval && interval < 120 + STEP, ST::format("120 minutes between checks, not {}", interval));
				}
				previous_check = state.last_check;
			}

			GROUP* const g = AttackersOf(H8);
			if (!g)
			{
				Check(EnemyGroups().empty(), "there is no other enemy group");
				Check(now < taken + MAX_WAIT, "the enemies attack");
				WarpGameTime(STEP * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			Check(now >= taken + QUIET_AFTER_BATTLE, "no attack within 4 hours after the battle");
			// The first attack on H8, the last one was on H7
			UB::AttackRule const& rule = UB::AttackRules()[IndexOf(H8)];
			CheckAttackers(*g, H9, H8, rule.base, rule.base + rule.random - 1);
			attack = g->ubGroupID;
			attackers = g->ubGroupSize;
			SELFTEST_PHASE(BATTLE);
			return false;
		}

		case BATTLE:
			if (!battle.Step(attack)) return false;
			CheckBattle(H8, attackers);
			fought = GetWorldTotalMin();
			KillEnemies();
			frames = 0;
			SELFTEST_PHASE(CLEARING);
			return false;

		case CLEARING:
			if (!IsBattleOver(frames)) return false;
			Check(NumEnemiesInAnySector(H8) == 0, "the attackers are gone");
			CheckOwned({ H7, H8 });
			taken = UB::LoadAttackState().last_battle;
			Check(taken >= fought, ST::format("the battle has ended after {}, not at {}", fought, taken));
			SELFTEST_PHASE(LEAVING);
			return false;

		case LEAVING:
			if (!move.Step(H8, H7)) return false;
			SELFTEST_PHASE(WAITING_AWAY);
			return false;

		case WAITING_AWAY:
		{
			SECTORINFO const& info = SectorInfo[H8.AsByte()];
			if (NumEnemiesInAnySector(H8) == 0)
			{
				Check(EnemyGroups().empty(), "no enemy group attacks the empty sector");
				Check(GetWorldTotalMin() < taken + MAX_WAIT, "the enemies take H8 back");
				WarpGameTime(STEP * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			Check(EnemyGroups().empty(), "the enemies are put into the sector");
			Check(GetWorldTotalMin() >= taken + QUIET_AFTER_BATTLE, "no attack within 4 hours after the battle");
			// The second attack on H8 in a row
			UB::AttackRule const& rule = UB::AttackRules()[IndexOf(H8)];
			UINT8 const min = rule.base + 1;
			UINT8 const max = rule.base + 1 + rule.random + 2 - 1;
			SLOGI("Self test: {} enemies take H8 back", info.ubNumTroops);
			Check(info.ubNumAdmins == 0 && info.ubNumElites == 0, "the enemies in H8 are troops");
			Check(min <= info.ubNumTroops && info.ubNumTroops <= max,
				ST::format("{} to {} enemies in H8, not {}", min, max, info.ubNumTroops));
			Check(StrategicMap[H8.AsStrategicIndex()].fEnemyControlled, "H8 belongs to the enemy");
			// As in the original, the strategic AI still counts it as the player's
			CheckOwned({ H7, H8 });
			CheckProgress(45);
			Check(UB::LoadAttackState().seek == IndexOf(H8), "the enemies will seek the mercs");
			attackers = info.ubNumTroops;
			SELFTEST_PHASE(RETURNING);
			return false;
		}

		case RETURNING:
		{
			if (!move.Step(H7, H8)) return false;
			int n = 0;
			CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
			{
				if (!s->bInSector || s->bLife <= 0) continue;
				++n;
				// Their alert status is up to their AI by now
				Check(s->bOrders == SEEKENEMY && s->bHasKeys,
					ST::format("the enemy on tile {} seeks the mercs, not orders {}, keys {}", s->sGridNo, s->bOrders, s->bHasKeys));
			}
			Check(n == attackers, ST::format("{} enemies in H8, not {}", attackers, n));
			Check(!UB::LoadAttackState().seek, "the enemies seek the mercs only once");
			return true;
		}
	}
	return false;
}


bool SelfTest::AttackWhileTravellingStep()
{
	static enum { START, LANDING, MAP, TRAVELLING } phase = START;
	static int checks = 0;
	static UINT32 forced;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			StartNewGame(DIF_LEVEL_HARD);
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			TakeH8();
			for (GROUP* const g : SquadsIn(H7)) PlaceGroupInSector(*g, H7, H8, false);
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			// The squads walk back to H7
			for (GROUP* const g : SquadsIn(H8))
			{
				SOLDIERTYPE& s = *g->pPlayerList->pSoldier;
				PlotPathForCharacter(s, H7, false);
				RebuildWayPointsForGroupPath(s.pMercPath, *g);
			}
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				Check(s->fBetweenSectors, ST::format("{} is on the way to H7", s->name));
			}
			forced = ForceCheck(H8);
			SELFTEST_PHASE(TRAVELLING);
			return false;

		case TRAVELLING:
			Check(EnemyGroups().empty(), "no enemy group is on its way");
			Check(NumEnemiesInAnySector(H8) == 0 && !StrategicMap[H8.AsStrategicIndex()].fEnemyControlled,
				"the enemies don't take the sector");
			Check(!gfPreBattleInterfaceActive, "there is no battle");
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				Check(s->fBetweenSectors, ST::format("{} is still on the way to H7", s->name));
			}
			if (!HasDecided(H8, forced))
			{
				Check(++checks < MAX_FORCED_CHECKS, "the enemies decide to attack");
				forced = ForceCheck(H8);
				return false;
			}
			{
				UB::AttackState const state = UB::LoadAttackState();
				Check(!state.en_route[IndexOf(H8)] && !state.seek && state.gridno == NOWHERE, "the attack is dropped");
			}
			return true;
	}
	return false;
}


bool SelfTest::AttackSaveLoadStep()
{
	static enum { TAKING, FORCING, LOADED, BATTLE } phase = TAKING;
	static SquadInH8 squad;
	static ForcedAttack attack;
	static Battle battle;
	static UB::AttackState expected;
	switch (phase)
	{
		case TAKING:
			if (!squad.Step()) return false;
			SELFTEST_PHASE(FORCING);
			return false;

		case FORCING:
			if (!attack.Step()) return false;
			expected = UB::LoadAttackState();
			guiPreviousOptionScreen = GAME_SCREEN;
			Check(SaveGame("selftest", "selftest"), "the game can be saved");
			g_gameStates.Clear();
			gfCantRetreatInPBI = FALSE;
			LoadSavedGame("selftest");
			// The load screen does the same at the end
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(LOADED);
			return false;

		case LOADED:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(UB::LoadAttackState() == expected, "the strategic AI is as before");
			Check(gfCantRetreatInPBI, "the mercs will not be able to retreat");
			GROUP const* const g = AttackersOf(H8);
			Check(g && g->ubGroupID == attack.group && g->ubGroupSize == attack.size, "the attackers are still on their way");
			SELFTEST_PHASE(BATTLE);
			return false;
		}

		case BATTLE:
			if (!battle.Step(attack.group)) return false;
			CheckBattle(H8, attack.size);
			return true;
	}
	return false;
}


bool SelfTest::AttackFromTheEdgeStep()
{
	/** In the corner, outside of the part of the map that can be seen */
	constexpr GridNo HIDDEN_GRIDNO = 0;
	static enum { TAKING, FORCING, BATTLE } phase = TAKING;
	static SquadInH8 squad;
	static ForcedAttack attack;
	static Battle battle;
	switch (phase)
	{
		case TAKING:
			if (!squad.Step()) return false;
			Check(!IsWalkable(HIDDEN_GRIDNO), ST::format("nobody can stand on tile {}", HIDDEN_GRIDNO));
			SELFTEST_PHASE(FORCING);
			return false;

		case FORCING:
		{
			if (!attack.Step()) return false;
			// As if nobody could stand on the tile of the attack in this sector
			UB::AttackState state = UB::LoadAttackState();
			state.gridno = HIDDEN_GRIDNO;
			UB::SaveAttackState(state);
			SELFTEST_PHASE(BATTLE);
			return false;
		}

		case BATTLE:
			if (!battle.Step(attack.group)) return false;
			CheckBattle(H8, attack.size, HIDDEN_GRIDNO);
			return true;
	}
	return false;
}


bool SelfTest::QuietFrontStep()
{
	static enum { START, LANDING, WAITING } phase = START;
	static UINT32 start;
	static ST::string owned;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			StartNewGame(DIF_LEVEL_HARD);
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
		{
			if (!Land()) return false;
			// The player has got as far as I11
			auto const order = UB::CampaignOrder();
			for (size_t i = 1; i <= IndexOf(I11); ++i) EliminateAllEnemies(order[i]);
			Check(UB::AttackTarget(UB::OwnedSectors()) == IndexOf(I11), "I11 is the target");
			start = GetWorldTotalMin();
			SELFTEST_PHASE(WAITING);
			return false;
		}

		case WAITING:
		{
			UB::AttackState const state = UB::LoadAttackState();
			for (size_t i = 0; i < state.chance.size(); ++i)
			{
				Check(state.chance[i] == 0, ST::format("the chance of an attack on {} stays 0", UB::AttackRules()[i].sector));
			}
			Check(EnemyGroups().empty(), "there is no enemy group");
			Check(UB::AttackTarget(UB::OwnedSectors()) == IndexOf(I11), "I11 stays the target");
			Check(NumEnemiesInAnySector(I11) == 0 && !StrategicMap[I11.AsStrategicIndex()].fEnemyControlled,
				"the enemies don't take I11");
			if (GetWorldTotalMin() < start + 4 * 24 * 60)
			{
				WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			Check(state.last_check > start + 3 * 24 * 60, "the enemies keep checking");
			return true;
		}
	}
	return false;
}


bool SelfTest::StartSectorAttackStep()
{
	if (!UB::IsActive()) return NoStartSectorAttackStep();

	static enum { LANDING, WAITING, ARRIVING, FACING, ENTERING, CLEARING, NO_BOX } phase = LANDING;
	static Landing landing;
	static UINT8 group;
	static UINT8 attackers;
	static int frames;
	static UINT32 cleared_at;
	switch (phase)
	{
		case LANDING:
			if (!landing.Step()) return false;
			Check(StartSectorAttackTime() == StartSectorAttackToday() * 60, "the attack on the crash site comes at 7:10");
			SELFTEST_PHASE(WAITING);
			return false;

		case WAITING:
		{
			std::vector<GROUP*> const groups = EnemyGroups();
			if (groups.empty())
			{
				Check(GetWorldTotalMin() < StartSectorAttackToday() + 2, "the enemies attack the crash site by 7:12");
				// To the next full minute: the attackers set out at 7:10:00
				// and arrive a second later, which the test is to see apart
				WarpGameTime(60 - GetWorldTotalSeconds() % 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			Check(GetWorldTotalMin() >= StartSectorAttackToday(), "no attack before 7:10");
			Check(groups.size() == 1, "one group attacks");
			GROUP const& g = *groups.front();
			ENEMYGROUP const& eg = *g.pEnemyGroup;
			SLOGI("Self test: {} admins, {} troops and {} elites of H8 attack the crash site", eg.ubNumAdmins, eg.ubNumTroops, eg.ubNumElites);
			Check(g.ubOriginalSector == H8.AsByte() && g.ubNext == H7 && g.ubMoveType == ONE_WAY && eg.ubIntention == ASSAULT,
				"the attackers come from H8 to fight at the crash site");
			// n/3 + Random(3) of each kind with more than one soldier in H8
			SECTORINFO const& before = landing.h8;
			SECTORINFO const& now = SectorInfo[H8.AsByte()];
			auto const check = [](char const* const kind, UINT8 const was, UINT8 const left, UINT8 const gone)
			{
				Check(was == left + gone, ST::format("{} {} of H8: {} stay and {} attack", was, kind, left, gone));
				UINT8 const min = was > 1 ? was / 3 : 0;
				UINT8 const max = was > 1 ? was / 3 + 2 : 0;
				Check(min <= gone && gone <= max, ST::format("{} to {} {} attack, not {}", min, max, kind, gone));
			};
			check("admins", before.ubNumAdmins, now.ubNumAdmins, eg.ubNumAdmins);
			check("troops", before.ubNumTroops, now.ubNumTroops, eg.ubNumTroops);
			check("elites", before.ubNumElites, now.ubNumElites, eg.ubNumElites);
			attackers = eg.ubNumAdmins + eg.ubNumTroops + eg.ubNumElites;
			Check(attackers != 0, "a group of attackers has soldiers");
			group = g.ubGroupID;
			SELFTEST_PHASE(ARRIVING);
			return false;
		}

		case ARRIVING:
		{
			// They arrive one second after they set off
			GROUP const* const g = GetGroup(group);
			Check(g != nullptr, "the attackers are there");
			if (g->fBetweenSectors)
			{
				Check(GetWorldTotalMin() < StartSectorAttackToday() + 2, "the attackers arrive by 7:12");
				WarpGameTime(60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			Check(g->ubSector == H7, ST::format("the attackers have arrived at the crash site, not in {}", g->ubSector));
			SELFTEST_PHASE(FACING);
			return false;
		}

		case FACING:
			if (!gfPreBattleInterfaceActive || !IsSettledIn(MAP_SCREEN)) return false;
			Check(gubPBSector == H7, ST::format("the battle is at the crash site, not in {}", gubPBSector));
			ActivatePreBattleEnterSectorAction();
			SELFTEST_PHASE(ENTERING);
			return false;

		case ENTERING:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gWorldSector == H7, ST::format("the battle is at the crash site, not in {}", gWorldSector));
			Check(gTacticalStatus.fEnemyInSector, "the battle has begun");
			int n = 0;
			CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
			{
				if (!s->bInSector || s->bLife <= 0) continue;
				++n;
				Check(DistanceToEastEdge(s->sGridNo) <= 5, ST::format("the attacker on tile {} has come from the east", s->sGridNo));
			}
			Check(n == attackers, ST::format("{} attackers at the crash site, not {}", attackers, n));
			KillEnemies();
			frames = 0;
			SELFTEST_PHASE(CLEARING);
			return false;
		}

		case CLEARING:
			if (!IsBattleOver(frames)) return false;
			Check(NumEnemiesInAnySector(H7) == 0 && EnemyGroups().empty(), "the attackers are gone");
			Check(!StrategicMap[H7.AsStrategicIndex()].fEnemyControlled, "the crash site belongs to the player");
			CheckOwned({ H7 });
			Check(StartSectorAttackTime() == (StartSectorAttackToday() + 24 * 60) * 60, "the next attack comes tomorrow at 7:10");
			SLOGI("Self test: Jerry {} at the crash site, last spoken to on day {}",
				FindSoldierByProfileID(UB::JERRY) ? "stands" : "doesn't stand", GetProfile(UB::JERRY).ubLastDateSpokenTo);
			// Only Manuel's sector tells of someone else there
			for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
			{
				Check(e->ubCallbackID != EVENT_UB_DELAY_SOMEONE_IN_SECTOR_MSGBOX, "no box about someone at the crash site comes later");
			}
			cleared_at = GetJA2Clock();
			SELFTEST_PHASE(NO_BOX);
			return false;

		case NO_BOX:
			// Longer than Jagged Alliance 2 waits before its box
			Check(guiCurrentScreen != MSG_BOX_SCREEN && guiPendingScreen != MSG_BOX_SCREEN,
				"nobody tells of someone else at the crash site after the battle");
			return GetJA2Clock() - cleared_at > 5000;
	}
	return false;
}


bool SelfTest::StartSectorAttackWhileTravellingStep()
{
	static enum { LANDING, MAP, TRAVELLING } phase = LANDING;
	static Landing landing;
	switch (phase)
	{
		case LANDING:
			Check(UB::IsActive(), "Unfinished Business is active");
			if (!landing.Step()) return false;
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			// The squads walk to H8
			for (GROUP* const g : SquadsIn(H7))
			{
				SOLDIERTYPE& s = *g->pPlayerList->pSoldier;
				PlotPathForCharacter(s, H8, false);
				RebuildWayPointsForGroupPath(s.pMercPath, *g);
			}
			Check(GetWorldTotalMin() < StartSectorAttackToday(), "the squad leaves before 7:10");
			SELFTEST_PHASE(TRAVELLING);
			return false;

		case TRAVELLING:
			// The map of the crash site is unloaded once the squad has left
			Check(!gfWorldLoaded, ST::format("no map is loaded, not that of {}", gWorldSector));
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				Check(s->fBetweenSectors, ST::format("{} is on the way to H8", s->name));
			}
			Check(EnemyGroups().empty(), "no enemy group attacks");
			CheckH8Unchanged(landing.h8);
			Check(!gfPreBattleInterfaceActive, "there is no battle");
			if (GetWorldTotalMin() < StartSectorAttackToday() + 2)
			{
				WarpGameTime(60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			Check(StartSectorAttackTime() == (StartSectorAttackToday() + 24 * 60) * 60, "the event at 7:10 has passed");
			return true;
	}
	return false;
}


namespace
{

/** Betty, the dealer of I10 */
constexpr ProfileID BETTY = 73;
/** Betty's answer to Buy/Sell on the first visit */
constexpr UINT8 BETTY_BUY_SELL = 14;
/** The entry Buy/Sell of the talk menu */
constexpr unsigned TALK_MENU_BUY_SELL = 4;

/** A tile for Betty, so far from the merc that he walks up to talk to her,
 * as when the player clicks her with the talk pointer, and near enough that
 * he gets there during the warning */
GridNo TileToWalkTo(SOLDIERTYPE const& merc)
{
	for (GridNo g = 0; g < WORLD_MAX; ++g)
	{
		INT16 const d = PythSpacesAway(merc.sGridNo, g);
		if (d < NPC_TALK_RADIUS + 1 || d > NPC_TALK_RADIUS + 2) continue;
		if (!GridNoOnVisibleWorldTile(g) || !IsLocationSittableExcludingPeople(g, FALSE)) continue;
		// In a straight line, so that he gets there before the warning ends
		if (!SoldierTo3DLocationLineOfSightTest(&merc, g, 0, 3, NPC_TALK_RADIUS + 3, TRUE)) continue;
		return g;
	}
	Check(false, "there is a tile a few steps from the merc");
	return NOWHERE;
}


/** The merc walks up to the character to talk, as HandleTalkInit() does
 * for a click with the talk pointer from further away */
void WalkUpToTalk(SOLDIERTYPE& merc, SOLDIERTYPE const& character)
{
	UINT8 direction;
	gfNPCCircularDistLimit = TRUE;
	GridNo const to = FindGridNoFromSweetSpotWithStructData(&merc, WALKING, character.sGridNo, NPC_TALK_RADIUS - 1, &direction, TRUE);
	gfNPCCircularDistLimit = FALSE;
	Check(to != NOWHERE, "the merc has a place next to the character to walk to");
	Soldier{&merc}.setPendingAction(MERC_TALK);
	merc.uiPendingActionData1 = character.ubID;
	EVENT_InternalGetNewSoldierPath(&merc, to, WALKING, TRUE, FALSE);
}

}


bool SelfTest::TradeBeforeBattleStep()
{
	static enum { LANDING, WAITING, GIVING, FACING } phase = LANDING;
	static Landing landing;
	static SOLDIERTYPE* merc;
	static SOLDIERTYPE* talker;
	static SOLDIERTYPE* betty;
	static INT8 slot;
	static UINT16 item;
	static UINT8 count;
	static int frames;
	static bool talk_menu_seen;
	static bool buy_sell_clicked;
	switch (phase)
	{
		case LANDING:
			Check(UB::IsActive(), "Unfinished Business is active");
			if (!landing.Step()) return false;
			merc = &FirstMerc();
			SelectSoldier(merc, SELSOLDIER_FORCE_RESELECT);
			AddDealer(UB::RAUL);
			slot = NO_SLOT;
			for (INT8 i = 0; i != NUM_INV_SLOTS; ++i)
			{
				if (merc->inv[i].usItem == NOTHING) continue;
				slot = i;
				break;
			}
			Check(slot != NO_SLOT, "the merc has something to give");
			item = merc->inv[slot].usItem;
			count = merc->inv[slot].ubNumberOfObjects;

			// Another merc is to walk up to Betty to talk during the warning
			talker = nullptr;
			FOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (s == merc || !s->bInSector || s->bLife < OKLIFE) continue;
				talker = s;
				break;
			}
			Check(talker != nullptr, "a second merc stands at the crash site");
			SelectSoldier(talker, SELSOLDIER_FORCE_RESELECT);
			AddDealer(BETTY);
			betty = FindSoldierByProfileID(BETTY);
			Check(betty != nullptr, "Betty is there");
			TeleportSoldier(*betty, TileToWalkTo(*talker), true);
			// A later visit: she has answered Buy/Sell before (record 14), so
			// the menu goes straight to her trade screen
			SetQuoteRecordAsUsed(BETTY, BETTY_BUY_SELL);
			Check(!NPCHasUnusedRecordWithGivenApproach(BETTY, APPROACH_BUYSELL), "Betty has no answer to Buy/Sell left");
			SelectSoldier(merc, SELSOLDIER_FORCE_RESELECT);
			talk_menu_seen = false;
			buy_sell_clicked = false;
			SELFTEST_PHASE(WAITING);
			return false;

		case WAITING:
			// Until the attackers of 7:10 have arrived and a merc is about to
			// tell the player
			if (!fDisableMapInterfaceDueToBattle)
			{
				Check(GetWorldTotalMin() < StartSectorAttackToday() + 2, "the attackers arrive by 7:12");
				// Minute by minute until they set out at 7:10, then by the
				// second, so that the give starts as soon as they are there
				WarpGameTime(EnemyGroups().empty() ? 60 - GetWorldTotalSeconds() % 60 : 1, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			Check(guiCurrentScreen == GAME_SCREEN, "the attackers arrive in the tactical screen");
			// The player has the merc hand something to Raul while the merc
			// warns of the enemies
			SoldierGiveItem(merc, FindSoldierByProfileID(UB::RAUL), &merc->inv[slot], slot);
			Check(merc->pTempObject != nullptr, "the merc sets out to give Raul the item");
			// and the other one walk up to Betty to talk
			WalkUpToTalk(*talker, *betty);
			Check(talker->ubPendingAction == MERC_TALK, "the other merc sets out to talk to Betty");
			frames = 0;
			SELFTEST_PHASE(GIVING);
			return false;

		case GIVING:
			Check(guiCurrentScreen != SHOPKEEPER_SCREEN && guiPendingScreen != SHOPKEEPER_SCREEN,
				"no trade screen opens while the prebattle interface is coming");
			if (gfInTalkPanel && !talk_menu_seen)
			{
				talk_menu_seen = true;
				SLOGI("Self test: the talk menu of Betty opens during the warning of the battle (prebattle interface {})", gfPreBattleInterfaceActive);
			}
			if (gfInTalkPanel && !buy_sell_clicked)
			{
				// The player skips Betty's greeting and asks to trade, which
				// the menu takes once she has stopped talking
				if (gTalkPanel.face->fTalking)
				{
					SkipLine();
				}
				else
				{
					SLOGI("Self test: Buy/Sell in the talk menu of Betty during the warning");
					ClickTalkMenu(TALK_MENU_BUY_SELL);
					buy_sell_clicked = true;
				}
			}
			if (gfPreBattleInterfaceActive)
			{
				// The give has run to its end, where the trade screen would open
				Check(merc->pTempObject == nullptr, "the merc has finished giving before the prebattle interface");
				SLOGI("Self test: walking up to Betty during the warning: talk menu {}, Buy/Sell clicked {}, merc still on his way {}",
					talk_menu_seen, buy_sell_clicked, talker->ubPendingAction == MERC_TALK);
				SELFTEST_PHASE(FACING);
				return false;
			}
			Check(++frames < 20 * 60, "the prebattle interface comes up");
			return false;

		case FACING:
			Check(guiCurrentScreen != SHOPKEEPER_SCREEN && guiPendingScreen != SHOPKEEPER_SCREEN,
				"no trade screen opens over the prebattle interface");
			if (!IsSettledIn(MAP_SCREEN)) return false;
			SLOGI("Self test: the prebattle interface is up, talk menu {}, Buy/Sell clicked {}", gfInTalkPanel, buy_sell_clicked);
			Check(gubPBSector == H7, ST::format("the battle is at the crash site, not in {}", gubPBSector));
			Check(talk_menu_seen, "the merc has reached Betty during the warning and her talk menu has opened");
			Check(buy_sell_clicked, "the player has asked Betty to trade during the warning");
			Check(!gfInTalkPanel, "the prebattle interface has closed the talk menu");
			Check(!(gTacticalStatus.uiFlags & ENGAGED_IN_CONV), "no conversation goes on behind the prebattle interface");
			Check(gCurrentUIMode != LOCKUI_MODE, "the interface is not locked");
			Check(talker->ubPendingAction == NO_PENDING_ACTION, "the merc who talked to Betty has nothing left to do");
			Check(merc->inv[slot].usItem == item && merc->inv[slot].ubNumberOfObjects == count,
				"the merc keeps what he was to give");
			{
				SOLDIERTYPE const* const raul = FindSoldierByProfileID(UB::RAUL);
				Check(raul != nullptr, "Raul is there");
				Check(!(merc->uiStatusFlags & SOLDIER_ENGAGEDINACTION) && !(raul->uiStatusFlags & SOLDIER_ENGAGEDINACTION),
					"the merc and Raul are free to act in the battle");
			}
			return true;
	}
	return false;
}
