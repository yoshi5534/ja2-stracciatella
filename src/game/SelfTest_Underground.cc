#include "SelfTest_Underground.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Auto_Resolve.h"
#include "Campaign_Types.h"
#include "Dialogue_Control.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Isometric_Utils.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Bottom.h"
#include "MessageBoxScreen.h"
#include "Overhead.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "Soldier_Control.h"
#include "Strategic_Movement.h"
#include "StrategicMap.h"
#include "UB_Campaign.h"
#include "UB_GameStart.h"
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"

#include <string_theory/format>

#include <algorithm>
#include <stdexcept>

// Set by the autoresolve button of the prebattle interface
extern BOOLEAN gfEnterAutoResolveMode;

using namespace SelfTest;

namespace
{

/** Frames until a battle is over or the mercs have stopped talking */
constexpr int MAX_FRAMES_WAITING = 600;
/** The attackers come from below to the big door of K15-1 */
constexpr GridNo COMPLEX_ATTACK_GRIDNO = 11739;
/** How far from their tile the attackers may stand */
constexpr int MAX_DISTANCE = 10;

SGPSector const TIXA_BASEMENT(9, 10, 1);


/** One group of attackers in K15-1 */
struct Attack
{
	/** The tile of the attack: -1 for one nobody can stand on, NOWHERE for none */
	GridNo gridno;
	UINT8 troops;
};
constexpr GridNo UNSTANDABLE = -1;
constexpr Attack ATTACKS[] = {
	{ COMPLEX_ATTACK_GRIDNO, 4 },
	{ UNSTANDABLE, 3 },
	{ NOWHERE, 2 },
};


size_t IndexOf(SGPSector const& sector)
{
	auto const rules = UB::AttackRules();
	auto const i = std::find_if(rules.begin(), rules.end(), [&](UB::AttackRule const& r) { return r.sector == sector; });
	if (i == rules.end()) throw std::runtime_error(ST::format("{} is not in the campaign", sector).c_str());
	return i - rules.begin();
}


bool IsStandable(GridNo const gridno)
{
	return GridNoOnVisibleWorldTile(gridno) && IsLocationSittableExcludingPeople(gridno, FALSE);
}


/** A tile of the loaded map near the given one that nobody can stand on */
GridNo UnstandableGridNoNear(GridNo const gridno)
{
	for (int radius = 1; radius <= MAX_DISTANCE; ++radius)
	{
		for (GridNo g = 0; g < WORLD_MAX; ++g)
		{
			if (PythSpacesAway(gridno, g) == radius && GridNoOnVisibleWorldTile(g) && !IsStandable(g)) return g;
		}
	}
	throw std::runtime_error(ST::format("every tile near {} can be stood on", gridno).c_str());
}


std::vector<GROUP const*> EnemyGroupsIn(SGPSector const& sector)
{
	std::vector<GROUP const*> groups;
	CFOR_EACH_ENEMY_GROUP(g)
	{
		if (g->ubSector == sector) groups.push_back(g);
	}
	return groups;
}


bool IsOwned(SGPSector const& sector)
{
	auto const owned = UB::OwnedSectors();
	return std::find(owned.begin(), owned.end(), sector) != owned.end();
}


/** The attackers come to K15-1, where the squad stands, as the strategic AI
 * would send them. Returns the tile they should stand at. */
GridNo SendAttackers(Attack const& attack)
{
	GridNo gridno = attack.gridno;
	if (gridno == UNSTANDABLE)
	{
		Check(gfWorldLoaded && gWorldSector == UB::COMPLEX_SECTOR, "K15-1 is loaded");
		gridno = UnstandableGridNoNear(COMPLEX_ATTACK_GRIDNO);
		SLOGI("Self test: nobody can stand on tile {}", gridno);
	}
	UB::AttackState state = UB::LoadAttackState();
	state.last_target = IndexOf(UB::COMPLEX_SECTOR);
	state.gridno = gridno;
	state.seek = state.last_target;
	UB::SaveAttackState(state);

	GROUP& g = UB::CreateAttackersIn(UB::COMPLEX_SECTOR, attack.troops);
	Check(!g.fBetweenSectors && g.ubSector == UB::COMPLEX_SECTOR, "the attackers stand in K15-1");
	gubEnemyEncounterCode = ENEMY_INVASION_CODE;
	InitPreBattleInterface(&g, true);
	return gridno == NOWHERE ? gMapInformation.sCenterGridNo : gridno;
}


/** The prebattle interface has come up. Returns false while it is not there yet. */
bool IsFacingBattle(SGPSector const& sector)
{
	if (!gfPreBattleInterfaceActive || !IsSettledIn(MAP_SCREEN)) return false;
	Check(gubPBSector == sector, ST::format("the battle is in {}, not in {}", sector, gubPBSector));
	return true;
}


/** Can the battle in the prebattle interface be resolved automatically? */
bool CanAutoResolve()
{
	ActivatePreBattleAutoresolveAction();
	bool const can = gfEnterAutoResolveMode;
	// Only the check, the battle goes on
	gfEnterAutoResolveMode = FALSE;
	return can;
}


/** The attackers in the loaded K15-1 stand near the tile and seek the mercs. */
void CheckAttackers(UINT8 const troops, GridNo const gridno)
{
	Check(gWorldSector == UB::COMPLEX_SECTOR, ST::format("the battle is in K15-1, not in {}", gWorldSector));
	int n = 0;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (!s->bInSector || s->bLife <= 0) continue;
		++n;
		SLOGI("Self test: attacker on tile {}", s->sGridNo);
		Check(IsStandable(s->sGridNo), ST::format("somebody can stand on tile {}", s->sGridNo));
		Check(PythSpacesAway(s->sGridNo, gridno) <= MAX_DISTANCE,
			ST::format("the attacker on tile {} is near tile {}", s->sGridNo, gridno));
		Check(s->bOrders == SEEKENEMY, "the attackers seek the mercs");
	}
	Check(n == troops, ST::format("{} attackers on the map, not {}", troops, n));
	Check(UB::LoadAttackState().gridno == NOWHERE, "the tile of the attack is used up");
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


/** In Jagged Alliance 2 the basement of Tixa has its enemies, no group. */
void CheckTixaBasement()
{
	UNDERGROUND_SECTORINFO const* const u = FindUnderGroundSector(TIXA_BASEMENT);
	Check(u != nullptr, "Tixa has a basement");
	UINT8 const stationary = u->ubNumAdmins + u->ubNumTroops + u->ubNumElites;
	Check(stationary > 0, "there are enemies in the basement of Tixa");
	Check(EnemyGroupsIn(TIXA_BASEMENT).empty(), "no enemy group is underground");
	Check(NumEnemiesInAnySector(TIXA_BASEMENT) == stationary,
		ST::format("{} enemies in the basement of Tixa, not {}", stationary, NumEnemiesInAnySector(TIXA_BASEMENT)));
	int n = 0;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife > 0) ++n;
	}
	Check(n == stationary, ST::format("{} enemies on the map, not {}", stationary, n));
	Check(u->ubAdminsInBattle + u->ubTroopsInBattle + u->ubElitesInBattle == stationary, "all of them are in the battle");
}


/** A sector on the surface without enemies, next to the start */
SGPSector SurfaceSector()
{
	return UB::IsActive() ? SGPSector(8, 8) : SGPSector(10, 1);
}

}


bool SelfTest::UndergroundGroupStep()
{
	static enum { START, LANDING, MAP, COMPLEX_PBI, COMPLEX_BATTLE, COMPLEX_OVER, TIXA_BASEMENT_PLACED,
		TIXA_BASEMENT_ENTERED, SURFACE_MAP,
		SURFACE_PBI } phase = START;
	static size_t attack = 0;
	static GridNo attack_gridno = NOWHERE;
	static UINT8 surface_k15 = 0;
	static UINT8 surface_l15 = 0;
	static int frames = 0;
	SGPSector const K15(15, 11);
	SGPSector const L15(15, 12);
	switch (phase)
	{
		case START:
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
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			if (!UB::IsActive())
			{
				// From the west, as Place() needs a step on the map
				Place(TIXA_BASEMENT, SGPSector(8, 10, 1));
				frames = 0;
				SELFTEST_PHASE(TIXA_BASEMENT_PLACED);
				return false;
			}
			// Only the attackers fight in K15-1
			UNDERGROUND_SECTORINFO* const u = FindUnderGroundSector(UB::COMPLEX_SECTOR);
			Check(u != nullptr, "K15-1 is underground");
			u->ubNumAdmins = u->ubNumTroops = u->ubNumElites = 0;
			Place(UB::COMPLEX_SECTOR, UB::SECOND_TUNNEL_SECTOR);
			// Another sector is loaded
			Check(gfWorldLoaded && gWorldSector == UB::CRASH_SITE_SECTOR, "the crash site is loaded");
			surface_k15 = NumEnemiesInAnySector(K15);
			surface_l15 = NumEnemiesInAnySector(L15);
			attack_gridno = SendAttackers(ATTACKS[attack]);
			SELFTEST_PHASE(COMPLEX_PBI);
			return false;
		}

		case COMPLEX_PBI:
		{
			if (!IsFacingBattle(UB::COMPLEX_SECTOR)) return false;
			UINT8 const troops = ATTACKS[attack].troops;
			Check(NumEnemiesInAnySector(UB::COMPLEX_SECTOR) == troops,
				ST::format("{} enemies in K15-1, not {}", troops, NumEnemiesInAnySector(UB::COMPLEX_SECTOR)));
			Check(NumEnemiesInAnySector(K15) == surface_k15 && NumEnemiesInAnySector(L15) == surface_l15,
				"the enemies on the surface stay the same");
			Check(!CanAutoResolve(), "no autoresolve underground");
			UINT8 const mercs = PlayerMercsInSector(UB::COMPLEX_SECTOR);
			Check(mercs > 0, "the squad is in K15-1");
			ActivatePreBattleRetreatAction();
			Check(gfPreBattleInterfaceActive && PlayerMercsInSector(UB::COMPLEX_SECTOR) == mercs,
				"the mercs cannot retreat underground");
			ActivatePreBattleEnterSectorAction();
			SELFTEST_PHASE(COMPLEX_BATTLE);
			return false;
		}

		case COMPLEX_BATTLE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(UB::COMPLEX_SECTOR);
			CheckAttackers(ATTACKS[attack].troops, attack_gridno);
			KillEnemies();
			frames = 0;
			SELFTEST_PHASE(COMPLEX_OVER);
			return false;

		case COMPLEX_OVER:
			if (!IsBattleOver(frames)) return false;
			Check(EnemyGroupsIn(UB::COMPLEX_SECTOR).empty(), "the group of the attackers is gone");
			Check(NumEnemiesInAnySector(UB::COMPLEX_SECTOR) == 0, "no enemies are left in K15-1");
			Check(IsOwned(UB::COMPLEX_SECTOR), "K15-1 belongs to the player");
			if (++attack < std::size(ATTACKS))
			{
				// Now the squad stands in the loaded K15-1
				attack_gridno = SendAttackers(ATTACKS[attack]);
				SELFTEST_PHASE(COMPLEX_PBI);
				return false;
			}
			LeaveSector();
			SELFTEST_PHASE(SURFACE_MAP);
			return false;

		case TIXA_BASEMENT_PLACED:
			// The tactical view opens once nobody is talking anymore
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_WAITING, "the squad can enter the basement of Tixa");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(TIXA_BASEMENT_ENTERED);
			return false;

		case TIXA_BASEMENT_ENTERED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(TIXA_BASEMENT);
			CheckTixaBasement();
			LeaveSector();
			SELFTEST_PHASE(SURFACE_MAP);
			return false;

		case SURFACE_MAP:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			SGPSector const sector = SurfaceSector();
			EliminateAllEnemies(sector);
			Place(sector, SGPSector(sector.x - 1, sector.y));
			GROUP& g = *CreateNewEnemyGroupDepartingFromSector(sector.AsByte(), 0, 3, 0);
			g.ubPrev = SGPSector(sector.x + 1, sector.y);
			InitPreBattleInterface(&g, true);
			SELFTEST_PHASE(SURFACE_PBI);
			return false;
		}

		case SURFACE_PBI:
		{
			SGPSector const sector = SurfaceSector();
			if (!IsFacingBattle(sector)) return false;
			Check(CanAutoResolve(), "autoresolve on the surface");
			ActivatePreBattleRetreatAction();
			Check(!gfPreBattleInterfaceActive && PlayerMercsInSector(sector) == 0, "the mercs can retreat on the surface");
			return true;
		}
	}
	return false;
}


bool SelfTest::AutoresolveRetreatStep()
{
	static enum { START, LANDING, ATTACK_MAP, ATTACK_PBI, MAP, PBI, AUTORESOLVE } phase = START;
	SGPSector const H7(7, 8);
	SGPSector const H8(8, 8);
	SGPSector const H9(9, 8);
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			LeaveSector();
			SELFTEST_PHASE(ATTACK_MAP);
			return false;

		case ATTACK_MAP:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			// The squad attacks enemies in H9
			EliminateAllEnemies(H9);
			SectorInfo[H9.AsByte()].ubNumTroops = 3;
			GROUP& squad = *GetGroup(FirstMerc().ubGroupID);
			PlaceGroupInSector(squad, H8, H9, true);
			SELFTEST_PHASE(ATTACK_PBI);
			return false;
		}

		case ATTACK_PBI:
			if (!IsFacingBattle(H9)) return false;
			Check(gpBattleGroup && gpBattleGroup->fPlayer, "the squad attacks");
			SLOGI("Self test: the squad attacks H9, encounter code {}", gubEnemyEncounterCode);
			Check(CanAutoResolve() != UB::IsActive(), ST::format("the attack of the squad can{} be resolved automatically",
				UB::IsActive() ? "not" : ""));
			ActivatePreBattleRetreatAction();
			Check(!gfPreBattleInterfaceActive, "the squad can retreat from its attack");
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			EliminateAllEnemies(H7);
			Place(H7, H8);
			GROUP& g = *CreateNewEnemyGroupDepartingFromSector(H7.AsByte(), 0, 3, 0);
			g.ubPrev = H8;
			InitPreBattleInterface(&g, true);
			SELFTEST_PHASE(PBI);
			return false;
		}

		case PBI:
			if (!IsFacingBattle(H7)) return false;
			if (UB::IsActive())
			{
				UINT8 const mercs = PlayerMercsInSector(H7);
				ActivatePreBattleRetreatAction();
				Check(gfPreBattleInterfaceActive && PlayerMercsInSector(H7) == mercs,
					"the mercs cannot retreat from the crash site in the prebattle interface");
			}
			ActivatePreBattleAutoresolveAction();
			SELFTEST_PHASE(AUTORESOLVE);
			return false;

		case AUTORESOLVE:
		{
			// Early, before the battle may be over and the button gone
			static int frames = 0;
			if (guiCurrentScreen != AUTORESOLVE_SCREEN || ++frames < 3) return false;
			Check(IsAutoResolveActive(), "the battle is resolved automatically");
			Check(CanRetreatInAutoResolve() != UB::IsActive(), ST::format("the mercs can{} retreat from the crash site on the autoresolve screen",
				UB::IsActive() ? "not" : ""));
			return true;
		}
	}
	return false;
}
