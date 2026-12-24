#include "SelfTest_UndergroundAttacks.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Auto_Resolve.h"
#include "Campaign_Types.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Isometric_Utils.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Bottom.h"
#include "MessageBoxScreen.h"
#include "Options_Screen.h"
#include "Overhead.h"
#include "Player_Command.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Strategic_Movement.h"
#include "StrategicMap.h"
#include "UB_Campaign.h"
#include "UB_GameStart.h"
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"

#include <string_theory/format>

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace SelfTest;

namespace
{

SGPSector const K15(15, 11);
SGPSector const L15(15, 12);
SGPSector const K15_2(15, 11, 2);
SGPSector const L15_2(15, 12, 2);

/** Where the attackers of K15-1 come from: from above, or from below to the big door once the player owns K15 */
constexpr GridNo FROM_ABOVE_GRIDNO = 11443;
constexpr GridNo FROM_BELOW_GRIDNO = 11739;
/** Where the attackers of L15-2 come from the south */
constexpr GridNo L15_2_GRIDNO = 17522;
/** How far from their tile the attackers may stand */
constexpr int MAX_DISTANCE = 10;
/** Frames until a battle is over or the mercs have stopped talking */
constexpr int MAX_FRAMES_WAITING = 600;
/** Each check for an attack decides with a chance of one half */
constexpr int MAX_FORCED_CHECKS = 100;
/** No attack within this many minutes after a battle */
constexpr UINT32 QUIET_AFTER_BATTLE = 4 * 60;


size_t IndexOf(SGPSector const& sector)
{
	auto const rules = UB::AttackRules();
	auto const i = std::find_if(rules.begin(), rules.end(), [&](UB::AttackRule const& r) { return r.sector == sector; });
	if (i == rules.end()) throw std::runtime_error(ST::format("{} is not in the campaign", sector).c_str());
	return i - rules.begin();
}


std::vector<GROUP const*> EnemyGroups()
{
	std::vector<GROUP const*> groups;
	CFOR_EACH_ENEMY_GROUP(g) groups.push_back(g);
	return groups;
}


bool IsOwned(SGPSector const& sector)
{
	auto const owned = UB::OwnedSectors();
	return std::find(owned.begin(), owned.end(), sector) != owned.end();
}


bool IsStandable(GridNo const gridno)
{
	return GridNoOnVisibleWorldTile(gridno) && IsLocationSittableExcludingPeople(gridno, FALSE);
}


UNDERGROUND_SECTORINFO& Underground(SGPSector const& sector)
{
	UNDERGROUND_SECTORINFO* const u = FindUnderGroundSector(sector);
	Check(u != nullptr, ST::format("{} is a sector underground", sector));
	return *u;
}


void SetEnemiesUnderground(SGPSector const& sector, UINT8 const troops)
{
	UNDERGROUND_SECTORINFO& u = Underground(sector);
	u.ubNumAdmins = 0;
	u.ubNumTroops = troops;
	u.ubNumElites = 0;
}


/** The player takes the empty sector underground */
void Own(SGPSector const& sector)
{
	SetEnemiesUnderground(sector, 0);
	SetThisSectorAsPlayerControlled(sector, FALSE);
	Check(IsOwned(sector), ST::format("{} belongs to the player", sector));
}


/** The enemies of a sector, on the strategic map */
struct SectorEnemies
{
	UINT8 admins;
	UINT8 troops;
	UINT8 elites;

	explicit SectorEnemies(SGPSector const& sector)
	{
		if (sector.z == 0)
		{
			SECTORINFO const& info = SectorInfo[sector.AsByte()];
			admins = info.ubNumAdmins;
			troops = info.ubNumTroops;
			elites = info.ubNumElites;
		}
		else
		{
			UNDERGROUND_SECTORINFO const& u = Underground(sector);
			admins = u.ubNumAdmins;
			troops = u.ubNumTroops;
			elites = u.ubNumElites;
		}
	}

	bool operator==(SectorEnemies const&) const = default;
};


/** The sectors around the complex whose enemies an attack underground must not change */
struct Neighbours
{
	SectorEnemies k15{ K15 };
	SectorEnemies l15{ L15 };
	UINT8 k15_all = NumEnemiesInAnySector(K15);
	UINT8 l15_all = NumEnemiesInAnySector(L15);

	void CheckUnchanged() const
	{
		Check(SectorEnemies(K15) == k15 && NumEnemiesInAnySector(K15) == k15_all, "the enemies of K15 stay the same");
		Check(SectorEnemies(L15) == l15 && NumEnemiesInAnySector(L15) == l15_all, "the enemies of L15 stay the same");
	}
};


/** The enemies decide to attack the target at once: the check comes now, and
 * it is repeated until they attack. As SelfTest_Attacks.cc ForceCheck(). */
void ForceAttack(SGPSector const& target)
{
	size_t const i = IndexOf(target);
	for (int checks = 0;; ++checks)
	{
		Check(checks < MAX_FORCED_CHECKS, ST::format("the enemies decide to attack {}", target));
		UB::AttackState state = UB::LoadAttackState();
		UINT32 const now = GetWorldTotalMin();
		state.chance[i] = UB::MAX_ATTACK_CHANCE;
		state.last_battle = now - QUIET_AFTER_BATTLE;
		state.last_check = now - UB::MinutesBetweenChecks(gGameOptions.ubDifficultyLevel);
		// The first attack on the target, the last one was on H7
		state.last_target = IndexOf(UB::CRASH_SITE_SECTOR);
		state.counter = 0;
		UB::SaveAttackState(state);
		UB::UpdateStrategicAI();
		state = UB::LoadAttackState();
		Check(state.last_check == now, "the enemies have checked for an attack");
		if (state.last_target == i) return;
	}
}


/** The size of the first attack on the sector */
void CheckSize(SGPSector const& target, UINT8 const n)
{
	UB::AttackRule const& rule = UB::AttackRules()[IndexOf(target)];
	UINT8 const min = rule.base;
	UINT8 const max = rule.base + rule.random - 1;
	Check(min <= n && n <= max, ST::format("{} to {} attackers of {}, not {}", min, max, target, n));
}


/** The group of attackers that stands in the sector, where the mercs are */
GROUP const& CheckAttackGroup(SGPSector const& target, GridNo const gridno)
{
	std::vector<GROUP const*> const groups = EnemyGroups();
	Check(groups.size() == 1, ST::format("one enemy group, not {}", groups.size()));
	GROUP const& g = *groups.front();
	ENEMYGROUP const& eg = *g.pEnemyGroup;
	SLOGI("Self test: {} enemies attack {}", g.ubGroupSize, target);
	// A saved game keeps no level for the previous sector
	Check(g.ubSector == target && g.ubPrev.x == target.x && g.ubPrev.y == target.y && !g.fBetweenSectors,
		ST::format("the attackers stand in {}, not in {}", target, g.ubSector));
	Check(g.ubMoveType == ONE_WAY && eg.ubIntention == ASSAULT, "the attackers come to fight");
	Check(eg.ubNumAdmins == 0 && eg.ubNumElites == 0 && eg.ubNumTroops == g.ubGroupSize, "the attackers are troops");
	CheckSize(target, g.ubGroupSize);

	UB::AttackState const state = UB::LoadAttackState();
	size_t const i = IndexOf(target);
	Check(!state.en_route[i], "no attack is on its way, it is there");
	Check(state.seek == i, "the enemies will seek the mercs");
	Check(state.gridno == gridno, ST::format("the attackers come to tile {}, not {}", gridno, state.gridno));
	return g;
}


/** The prebattle interface has come up. Returns false while it is not there yet. */
bool IsFacingBattle(SGPSector const& sector, UINT8 const enemies)
{
	if (!gfPreBattleInterfaceActive || !IsSettledIn(MAP_SCREEN)) return false;
	Check(gubPBSector == sector, ST::format("the battle is in {}, not in {}", sector, gubPBSector));
	Check(gfPersistantPBI, "the enemies have begun the battle");
	Check(NumEnemiesInAnySector(sector) == enemies,
		ST::format("{} enemies in {}, not {}", enemies, sector, NumEnemiesInAnySector(sector)));
	return true;
}


/** The attackers of the group in the loaded sector stand near the tile and
 * seek the mercs. Returns how many other enemies there are. */
int CheckAttackersOnMap(UINT8 const group, UINT8 const n, GridNo const gridno)
{
	int attackers = 0;
	int others = 0;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (!s->bInSector || s->bLife <= 0) continue;
		if (s->ubGroupID != group)
		{
			++others;
			continue;
		}
		++attackers;
		SLOGI("Self test: attacker on tile {}", s->sGridNo);
		Check(IsStandable(s->sGridNo), ST::format("somebody can stand on tile {}", s->sGridNo));
		Check(PythSpacesAway(s->sGridNo, gridno) <= MAX_DISTANCE,
			ST::format("the attacker on tile {} is near tile {}", s->sGridNo, gridno));
		Check(s->bOrders == SEEKENEMY && s->bHasKeys, "the attackers seek the mercs");
	}
	Check(attackers == n, ST::format("{} attackers on the map, not {}", n, attackers));
	UB::AttackState const state = UB::LoadAttackState();
	Check(!state.seek, "the enemies seek the mercs only once");
	Check(state.gridno == NOWHERE, "the tile of the attack is used up");
	return others;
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
	if (guiCurrentScreen == MSG_BOX_SCREEN) PressKey(SDLK_RETURN);
	if (gTacticalStatus.fEnemyInSector || gTacticalStatus.uiFlags & INCOMBAT) return false;
	return IsSettledIn(GAME_SCREEN);
}


/** The battle is over, the attackers and their group are gone */
void CheckAttackersGone(SGPSector const& sector)
{
	Check(EnemyGroups().empty(), "the group of the attackers is gone");
	Check(NumEnemiesInAnySector(sector) == 0, ST::format("no enemies are left in {}", sector));
	Check(IsOwned(sector), ST::format("{} belongs to the player", sector));
}


/** A standable tile of the loaded map as far from the squad as it gets */
GridNo FarFromTheSquad()
{
	GridNo const squad = FirstMerc().sGridNo;
	GridNo tile = NOWHERE;
	INT16 distance = 0;
	for (GridNo g = 0; g < WORLD_MAX; ++g)
	{
		if (!IsStandable(g) || PythSpacesAway(squad, g) <= distance) continue;
		tile = g;
		distance = PythSpacesAway(squad, g);
	}
	Check(tile != NOWHERE, "the map has a tile to stand on");
	return tile;
}


/** An enemy of the sector who has not seen the mercs yet */
void AddEnemyFarAway(SGPSector const& sector)
{
	UNDERGROUND_SECTORINFO& u = Underground(sector);
	u.ubNumTroops = 1;
	u.ubTroopsInBattle = 1;
	SOLDIERTYPE* const s = TacticalCreateEnemySoldier(SOLDIER_CLASS_ARMY);
	Check(s != nullptr, "an enemy can be created");
	GridNo const gridno = FarFromTheSquad();
	s->sInsertionGridNo = gridno;
	s->bOrders = STATIONARY;
	AddSoldierToSector(s);
	SLOGI("Self test: an enemy on tile {}, the squad on {}", s->sGridNo, FirstMerc().sGridNo);
	Check(s->bInSector && PythSpacesAway(s->sGridNo, gridno) <= MAX_DISTANCE, ST::format("the enemy stands near tile {}", gridno));
}


/** A new game of Unfinished Business: the squad stands in the sector
 * underground, without its enemies, and the crash site is loaded. */
class SquadUnderground
{
public:
	/** Called once per frame, returns true once the squad is there. */
	bool Step(SGPSector const& sector, SGPSector const& from)
	{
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
				LeaveSector();
				SELFTEST_PHASE(MAP);
				return false;

			case MAP:
				if (!IsSettledIn(MAP_SCREEN)) return false;
				SetEnemiesUnderground(sector, 0);
				Place(sector, from);
				Check(gfWorldLoaded && gWorldSector == UB::CRASH_SITE_SECTOR, "the crash site is loaded");
				return true;
		}
		return false;
	}

private:
	enum { START, LANDING, MAP } phase = START;
};


/** Takes the squad from the map into the sector, once nobody talks anymore */
class Entry
{
public:
	/** Called once per frame, returns true once the squad stands in the sector. */
	bool Step(SGPSector const& sector)
	{
		switch (phase)
		{
			case EXIT:
				if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
				{
					Check(++frames < MAX_FRAMES_WAITING, ST::format("the squad can enter {}", sector));
					return false;
				}
				RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
				SELFTEST_PHASE(ENTERING);
				return false;

			case ENTERING:
				if (!IsSettledIn(GAME_SCREEN)) return false;
				CheckSquadIn(sector);
				SELFTEST_PHASE(EXIT);
				frames = 0;
				return true;
		}
		return false;
	}

private:
	enum { EXIT, ENTERING } phase = EXIT;
	int frames = 0;
};

}


bool SelfTest::AttackK15_1Step()
{
	static enum { SQUAD, ABOVE_PBI, ABOVE_BATTLE, ABOVE_OVER, BELOW_PBI, BELOW_BATTLE, BELOW_OVER } phase = SQUAD;
	static SquadUnderground squad;
	static std::optional<Neighbours> neighbours;
	static UINT8 group;
	static UINT8 size;
	static GridNo gridno;
	static int frames;
	switch (phase)
	{
		case SQUAD:
			if (!squad.Step(UB::COMPLEX_SECTOR, UB::SECOND_TUNNEL_SECTOR)) return false;
			Own(UB::COMPLEX_SECTOR);
			Check(!IsOwned(K15), "K15 belongs to the enemy");
			Check(UB::AttackTarget(UB::OwnedSectors()) == IndexOf(UB::COMPLEX_SECTOR), "K15-1 is the target");
			neighbours.emplace();
			// While the crash site is loaded (Review Focus 1)
			ForceAttack(UB::COMPLEX_SECTOR);
			{
				GROUP const& g = CheckAttackGroup(UB::COMPLEX_SECTOR, FROM_ABOVE_GRIDNO);
				group = g.ubGroupID;
				size = g.ubGroupSize;
			}
			neighbours->CheckUnchanged();
			SELFTEST_PHASE(ABOVE_PBI);
			return false;

		case ABOVE_PBI:
			if (!IsFacingBattle(UB::COMPLEX_SECTOR, size)) return false;
			ActivatePreBattleEnterSectorAction();
			SELFTEST_PHASE(ABOVE_BATTLE);
			return false;

		case ABOVE_BATTLE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(UB::COMPLEX_SECTOR);
			Check(CheckAttackersOnMap(group, size, FROM_ABOVE_GRIDNO) == 0, "only the attackers are in K15-1");
			neighbours->CheckUnchanged();
			KillEnemies();
			frames = 0;
			SELFTEST_PHASE(ABOVE_OVER);
			return false;

		case ABOVE_OVER:
			if (!IsBattleOver(frames)) return false;
			CheckAttackersGone(UB::COMPLEX_SECTOR);

			// Now they come from below, while the squad stands in the loaded
			// K15-1 and an enemy is there already (task 4 review)
			EliminateAllEnemies(K15);
			Check(IsOwned(K15), "K15 belongs to the player");
			Check(UB::AttackTarget(UB::OwnedSectors()) == IndexOf(UB::COMPLEX_SECTOR), "K15-1 stays the target");
			AddEnemyFarAway(UB::COMPLEX_SECTOR);
			Check(!(gTacticalStatus.uiFlags & INCOMBAT), "the enemy has not seen the mercs");
			Check(NumEnemyInSector() == 1, "an enemy is in K15-1");
			neighbours.emplace();
			ForceAttack(UB::COMPLEX_SECTOR);
			{
				GROUP const& g = CheckAttackGroup(UB::COMPLEX_SECTOR, FROM_BELOW_GRIDNO);
				group = g.ubGroupID;
				size = g.ubGroupSize;
			}
			// The tile may be taken by the squad
			gridno = UB::AttackGridNo();
			Check(gridno != NOWHERE, "the attackers have a tile near the big door");
			SELFTEST_PHASE(BELOW_PBI);
			return false;

		case BELOW_PBI:
			if (!IsFacingBattle(UB::COMPLEX_SECTOR, size + 1)) return false;
			ActivatePreBattleEnterSectorAction();
			SELFTEST_PHASE(BELOW_BATTLE);
			return false;

		case BELOW_BATTLE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(UB::COMPLEX_SECTOR);
			Check(CheckAttackersOnMap(group, size, gridno) == 1, "the enemy who was there stays");
			Check(PythSpacesAway(gridno, FROM_BELOW_GRIDNO) <= MAX_DISTANCE, ST::format("tile {} is near the big door", gridno));
			neighbours->CheckUnchanged();
			KillEnemies();
			frames = 0;
			SELFTEST_PHASE(BELOW_OVER);
			return false;

		case BELOW_OVER:
			if (!IsBattleOver(frames)) return false;
			CheckAttackersGone(UB::COMPLEX_SECTOR);
			return true;
	}
	return false;
}


bool SelfTest::AttackL15_2Step()
{
	static enum { SQUAD, PBI, BATTLE, OVER } phase = SQUAD;
	static SquadUnderground squad;
	static UINT8 group;
	static UINT8 size;
	static int frames;
	switch (phase)
	{
		case SQUAD:
		{
			if (!squad.Step(L15_2, K15_2)) return false;
			Own(L15_2);
			Check(UB::AttackTarget(UB::OwnedSectors()) == IndexOf(L15_2), "L15-2 is the target");

			// The mercs go from one sector to another (plan 3b, decision 2)
			UB::AttackState state = UB::LoadAttackState();
			UINT32 const now = GetWorldTotalMin();
			state.chance[IndexOf(L15_2)] = UB::MAX_ATTACK_CHANCE;
			state.last_battle = now - QUIET_AFTER_BATTLE;
			state.last_check = now - UB::MinutesBetweenChecks(gGameOptions.ubDifficultyLevel);
			state.last_target = IndexOf(UB::CRASH_SITE_SECTOR);
			state.counter = 0;
			UB::SaveAttackState(state);
			gfTacticalTraversal = TRUE;
			UB::UpdateStrategicAI();
			gfTacticalTraversal = FALSE;
			Check(UB::LoadAttackState() == state, "no check while the mercs go from one sector to another");
			Check(EnemyGroups().empty() && !gfPreBattleInterfaceActive, "no attack while the mercs go from one sector to another");
			// Nor while another prebattle interface is coming up or there already
			// (final review 3b, finding 3)
			for (BOOLEAN* const pbi : { &gfEnteringMapScreenToEnterPreBattleInterface, &gfPreBattleInterfaceActive })
			{
				*pbi = TRUE;
				UB::UpdateStrategicAI();
				*pbi = FALSE;
				Check(UB::LoadAttackState() == state, "no check while another prebattle interface is pending");
				Check(EnemyGroups().empty(), "no attack while another prebattle interface is pending");
			}
			// Afterwards
			UB::UpdateStrategicAI();
			Check(UB::LoadAttackState().last_check == now, "the check comes afterwards");

			if (UB::LoadAttackState().last_target != IndexOf(L15_2)) ForceAttack(L15_2);
			GROUP const& g = CheckAttackGroup(L15_2, L15_2_GRIDNO);
			group = g.ubGroupID;
			size = g.ubGroupSize;
			SELFTEST_PHASE(PBI);
			return false;
		}

		case PBI:
			if (!IsFacingBattle(L15_2, size)) return false;
			ActivatePreBattleEnterSectorAction();
			SELFTEST_PHASE(BATTLE);
			return false;

		case BATTLE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(L15_2);
			Check(CheckAttackersOnMap(group, size, L15_2_GRIDNO) == 0, "only the attackers are in L15-2");
			KillEnemies();
			frames = 0;
			SELFTEST_PHASE(OVER);
			return false;

		case OVER:
			if (!IsBattleOver(frames)) return false;
			CheckAttackersGone(L15_2);
			return true;
	}
	return false;
}


bool SelfTest::AttackUndergroundEmptyStep()
{
	static enum { SQUAD, ENTERING } phase = SQUAD;
	static SquadUnderground squad;
	static Entry entry;
	static UINT8 n;
	switch (phase)
	{
		case SQUAD:
		{
			if (!squad.Step(UB::COMPLEX_SECTOR, UB::SECOND_TUNNEL_SECTOR)) return false;
			Own(UB::COMPLEX_SECTOR);
			Own(K15_2);
			Check(UB::AttackTarget(UB::OwnedSectors()) == IndexOf(K15_2), "K15-2 is the target");
			Neighbours const neighbours;
			SectorEnemies const k15_1(UB::COMPLEX_SECTOR);
			SectorEnemies const l15_2(L15_2);

			ForceAttack(K15_2);
			Check(EnemyGroups().empty(), "no enemy group comes");
			Check(!gfPreBattleInterfaceActive, "there is no battle");
			SectorEnemies const k15_2(K15_2);
			n = k15_2.troops;
			SLOGI("Self test: {} enemies take K15-2 back", n);
			Check(k15_2.admins == 0 && k15_2.elites == 0, "the enemies in K15-2 are troops");
			CheckSize(K15_2, n);
			Check(NumEnemiesInAnySector(K15_2) == n, ST::format("{} enemies in K15-2", n));
			// Review Focus 3
			neighbours.CheckUnchanged();
			Check(SectorEnemies(UB::COMPLEX_SECTOR) == k15_1 && SectorEnemies(L15_2) == l15_2, "the other levels keep their enemies");
			UB::AttackState const state = UB::LoadAttackState();
			Check(state.seek == IndexOf(K15_2), "the enemies will seek the mercs");
			Check(state.gridno == NOWHERE && !state.en_route[IndexOf(K15_2)], "no attackers are on their way");

			Place(K15_2, L15_2);
			SELFTEST_PHASE(ENTERING);
			return false;
		}

		case ENTERING:
		{
			if (!entry.Step(K15_2)) return false;
			int enemies = 0;
			CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
			{
				if (!s->bInSector || s->bLife <= 0) continue;
				++enemies;
				Check(s->bOrders == SEEKENEMY && s->bHasKeys,
					ST::format("the enemy on tile {} seeks the mercs, not orders {}", s->sGridNo, s->bOrders));
			}
			Check(enemies == n, ST::format("{} enemies in K15-2, not {}", n, enemies));
			Check(!UB::LoadAttackState().seek, "the enemies seek the mercs only once");
			return true;
		}
	}
	return false;
}


bool SelfTest::AttackUndergroundSaveLoadStep()
{
	static enum { SQUAD, PBI, LOADED, BATTLE, OVER } phase = SQUAD;
	static SquadUnderground squad;
	static UINT8 group;
	static UINT8 size;
	static UB::AttackState expected;
	static int frames;
	switch (phase)
	{
		case SQUAD:
		{
			if (!squad.Step(UB::COMPLEX_SECTOR, UB::SECOND_TUNNEL_SECTOR)) return false;
			Own(UB::COMPLEX_SECTOR);
			ForceAttack(UB::COMPLEX_SECTOR);
			GROUP const& g = CheckAttackGroup(UB::COMPLEX_SECTOR, FROM_ABOVE_GRIDNO);
			group = g.ubGroupID;
			size = g.ubGroupSize;
			SELFTEST_PHASE(PBI);
			return false;
		}

		case PBI:
			if (!IsFacingBattle(UB::COMPLEX_SECTOR, size)) return false;
			expected = UB::LoadAttackState();
			guiPreviousOptionScreen = MAP_SCREEN;
			Check(SaveGame("selftest", "selftest"), "the game can be saved");
			// As when the map screen is left for the load screen
			KillPreBattleInterface();
			Check(!gfPreBattleInterfaceActive, "the prebattle interface is gone");
			g_gameStates.Clear();
			LoadSavedGame("selftest");
			// The load screen does the same at the end
			UnPauseGame();
			SetPendingNewScreen(guiScreenToGotoAfterLoadingSavedGame);
			SELFTEST_PHASE(LOADED);
			frames = 0;
			return false;

		case LOADED:
		{
			Check(++frames < MAX_FRAMES_WAITING, "the prebattle interface comes up again");
			if (!IsFacingBattle(UB::COMPLEX_SECTOR, size)) return false;
			Check(UB::LoadAttackState() == expected, "the strategic AI is as before");
			GROUP const& g = CheckAttackGroup(UB::COMPLEX_SECTOR, FROM_ABOVE_GRIDNO);
			Check(g.ubGroupID == group && g.ubGroupSize == size, "the attackers are the same");
			ActivatePreBattleEnterSectorAction();
			SELFTEST_PHASE(BATTLE);
			return false;
		}

		case BATTLE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(UB::COMPLEX_SECTOR);
			Check(CheckAttackersOnMap(group, size, FROM_ABOVE_GRIDNO) == 0, "only the attackers are in K15-1");
			KillEnemies();
			frames = 0;
			SELFTEST_PHASE(OVER);
			return false;

		case OVER:
			if (!IsBattleOver(frames)) return false;
			CheckAttackersGone(UB::COMPLEX_SECTOR);
			return true;
	}
	return false;
}
