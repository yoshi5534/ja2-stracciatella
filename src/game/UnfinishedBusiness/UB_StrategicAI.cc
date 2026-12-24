#include "UB_StrategicAI.h"

#include "Campaign_Types.h"
#include "Debug.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "GameSettings.h"
#include "Map_Information.h"
#include "OppList.h"
#include "Overhead.h"
#include "Player_Command.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "Random.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Strategic.h"
#include "Strategic_Movement.h"
#include "StrategicMap.h"
#include "UB_Campaign.h"
#include "UB_GameStart.h"
#include "UB_MainQuest.h"
#include "WorldMan.h"

#include <algorithm>
#include <iterator>

static char const CHANCE_KEY[]      = "ub.sai.chance";
static char const EN_ROUTE_KEY[]    = "ub.sai.en_route";
static char const LAST_BATTLE_KEY[] = "ub.sai.last_battle";
static char const LAST_CHECK_KEY[]  = "ub.sai.last_check";
static char const LAST_TARGET_KEY[] = "ub.sai.last_target";
static char const COUNTER_KEY[]     = "ub.sai.counter";
/** The sector whose enemies seek the mercs, -1 for none */
static char const SEEK_KEY[]        = "ub.sai.seek";
/** The tile the attackers arrive at, -1 for none */
static char const GRIDNO_KEY[]      = "ub.sai.gridno";

/** No attack within four hours after a battle */
static constexpr UINT32 MINUTES_AFTER_BATTLE = 4 * 60;

static constexpr UB::AttackRule ATTACK_RULES[] = {
	// base, random, increase, minimum
	{ {  7,  8    }, 2, 2,  3,  0 },
	{ {  8,  8    }, 2, 2,  3,  5 },
	{ {  9,  8    }, 4, 3,  1, 15 },
	{ {  9,  9    }, 2, 2,  7,  0 },
	{ { 10,  8    }, 2, 2,  7,  0 },
	{ { 10,  9    }, 2, 3, 10,  0 },
	{ { 11,  9    }, 0, 0,  0, 20 },
	{ { 11, 10    }, 3, 2,  3,  0 },
	{ { 12,  9    }, 3, 2,  3,  0 },
	{ { 12, 10    }, 3, 2,  3,  0 },
	{ { 13,  9    }, 2, 2,  1,  0 },
	{ { 13, 10    }, 4, 3,  1, 15 },
	{ { 13,  9, 1 }, 0, 0,  0,  0 },
	{ { 13, 10, 1 }, 0, 0,  0,  0 },
	{ { 14, 10, 1 }, 0, 0,  0,  0 },
	{ { 14, 11, 1 }, 0, 0,  0,  0 },
	{ { 15, 11    }, 6, 3,  2,  0 },
	{ { 15, 11, 1 }, 5, 3,  2,  0 },
	{ { 15, 11, 2 }, 6, 4,  2,  0 },
	{ { 15, 12, 2 }, 5, 3,  1,  0 },
	{ { 15, 12, 3 }, 0, 0,  0,  0 },
};
static_assert(std::size(ATTACK_RULES) == UB::NUM_ATTACK_RULES);


std::span<UB::AttackRule const> UB::AttackRules()
{
	return ATTACK_RULES;
}


UINT32 UB::MinutesBetweenChecks(UINT8 const difficulty)
{
	switch (difficulty)
	{
		case DIF_LEVEL_EASY:   return 5 * 60;
		case DIF_LEVEL_MEDIUM: return 3 * 60;
		default:               return 2 * 60;
	}
}


UB::AttackState UB::LoadAttackState()
{
	AttackState state;
	if (g_gameStates.HasKey(CHANCE_KEY))
	{
		auto const chances = g_gameStates.GetVector<int32_t>(CHANCE_KEY);
		for (size_t i = 0; i < std::min(chances.size(), state.chance.size()); ++i)
		{
			state.chance[i] = UINT8(std::clamp<int32_t>(chances[i], 0, MAX_ATTACK_CHANCE));
		}
	}
	if (g_gameStates.HasKey(EN_ROUTE_KEY))
	{
		auto const en_route = g_gameStates.GetVector<bool>(EN_ROUTE_KEY);
		std::copy_n(en_route.begin(), std::min(en_route.size(), state.en_route.size()), state.en_route.begin());
	}
	auto const get = [](char const* const key) -> int32_t
	{
		return g_gameStates.HasKey(key) ? g_gameStates.Get<int32_t>(key) : 0;
	};
	state.last_battle = UINT32(get(LAST_BATTLE_KEY));
	state.last_check  = UINT32(get(LAST_CHECK_KEY));
	state.counter     = UINT32(get(COUNTER_KEY));
	int32_t const last_target = get(LAST_TARGET_KEY);
	if (0 <= last_target && size_t(last_target) < NUM_ATTACK_RULES) state.last_target = size_t(last_target);
	if (g_gameStates.HasKey(SEEK_KEY))
	{
		int32_t const seek = g_gameStates.Get<int32_t>(SEEK_KEY);
		if (0 <= seek && size_t(seek) < NUM_ATTACK_RULES) state.seek = size_t(seek);
	}
	int32_t const gridno = g_gameStates.HasKey(GRIDNO_KEY) ? g_gameStates.Get<int32_t>(GRIDNO_KEY) : -1;
	if (0 <= gridno && gridno < WORLD_MAX) state.gridno = GridNo(gridno);
	return state;
}


void UB::SaveAttackState(AttackState const& state)
{
	g_gameStates.SetVector(CHANCE_KEY, std::vector<int32_t>(state.chance.begin(), state.chance.end()));
	g_gameStates.SetVector(EN_ROUTE_KEY, std::vector<bool>(state.en_route.begin(), state.en_route.end()));
	g_gameStates.Set(LAST_BATTLE_KEY, int32_t(state.last_battle));
	g_gameStates.Set(LAST_CHECK_KEY, int32_t(state.last_check));
	g_gameStates.Set(LAST_TARGET_KEY, int32_t(state.last_target));
	g_gameStates.Set(COUNTER_KEY, int32_t(state.counter));
	g_gameStates.Set(SEEK_KEY, state.seek ? int32_t(*state.seek) : int32_t(-1));
	g_gameStates.Set(GRIDNO_KEY, state.gridno == NOWHERE ? int32_t(-1) : int32_t(state.gridno));
}


std::optional<size_t> UB::AttackTarget(std::vector<SGPSector> const& owned)
{
	for (size_t i = std::size(ATTACK_RULES); i-- != 0;)
	{
		SGPSector const& sector = ATTACK_RULES[i].sector;
		if (std::find(owned.begin(), owned.end(), sector) != owned.end()) return i;
	}
	return std::nullopt;
}


UB::AttackDecision UB::RaiseAttackChance(AttackState& state, size_t const target, std::function<UINT32()> const& roll)
{
	// SAI.c 2098-2107
	AttackRule const& rule = ATTACK_RULES[target];
	UINT8& chance = state.chance[target];
	chance = std::min<UINT8>(chance + rule.increase, MAX_ATTACK_CHANCE);
	if (rule.minimum >= chance || roll() >= chance) return AttackDecision::NotYet;

	if (state.en_route[target]) return AttackDecision::NoAttack;

	chance = 0;
	state.counter = target == state.last_target ? state.counter + 1 : 0;
	state.last_target = target;
	return AttackDecision::Attack;
}


UINT8 UB::AttackSize(AttackRule const& rule, UINT32 const counter, UINT32 const roll)
{
	return UINT8(std::min<UINT32>(rule.base + counter + roll, MAX_STRATEGIC_TEAM_SIZE));
}


void UB::InitAttackState()
{
	AttackState state;
	// The squad arrives in the morning of the first day
	state.last_battle = STARTING_TIME / 60 + FIRST_ARRIVAL_DELAY / 60;
	state.last_check = state.last_battle;
	SaveAttackState(state);
}


void UB::NoteOwnerChanged(SGPSector const& sector, bool const had_enemies)
{
	bool const in_campaign = std::any_of(std::begin(ATTACK_RULES), std::end(ATTACK_RULES),
		[&](AttackRule const& rule) { return rule.sector == sector; });
	if (in_campaign && had_enemies) return;

	AttackState state = LoadAttackState();
	state.last_battle = GetWorldTotalMin();
	state.last_check = state.last_battle;
	for (UINT8& chance : state.chance)
	{
		// Only after an attack the enemies keep half of their chance
		chance = state.seek ? chance / 2 : 0;
	}
	state.seek.reset();
	state.gridno = NOWHERE;
	SaveAttackState(state);
}


UB::AttackApproach UB::ApproachOf(size_t const target, std::vector<SGPSector> const& owned)
{
	// SAI.c 1946-2030
	SGPSector const& sector = ATTACK_RULES[target].sector;
	SGPSector const south(sector.x, sector.y + 1);
	SGPSector const east(sector.x + 1, sector.y);
	if (sector == SGPSector(10,  8) || sector == SGPSector(13, 9)) return { INSERTION_CODE_SOUTH, NOWHERE, south };
	if (sector == SGPSector(13, 10)) return { INSERTION_CODE_SOUTH, 20741, south };
	// Through the door in the south west
	if (sector == SGPSector(15, 11)) return { INSERTION_CODE_EAST, 7277, east };
	// Underground the level they come from is that of
	// Ja25SAI_DetermineWhichLevelToAttackFrom(), SAI.c 2403-2436
	if (sector == COMPLEX_SECTOR)
	{
		bool const k15_owned = std::find(owned.begin(), owned.end(), SGPSector(15, 11)) != owned.end();
		// From above, or from below to the big door
		return { INSERTION_CODE_GRIDNO, GridNo(k15_owned ? 11739 : 11443), SGPSector(15, 11, 2) };
	}
	// From the edge in the south
	if (sector == SGPSector(15, 11, 2)) return { INSERTION_CODE_GRIDNO, 19312, SGPSector(15, 12, 2) };
	if (sector == SGPSector(15, 12, 2)) return { INSERTION_CODE_GRIDNO, 17522, SGPSector(15, 12, 3) };
	// The other sectors on the surface. The rules of the tunnels and of L15-3
	// never raise the chance of an attack (RaiseAttackChance(), increase 0),
	// so no sector underground ever gets here.
	return { INSERTION_CODE_EAST, 17522, east };
}


/** Are all mercs on their way between two sectors? Also if there are none. */
static bool AreAllMercsTravelling()
{
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		GROUP const* const g = GetGroup(s->ubGroupID);
		if (g && !g->fBetweenSectors) return false;
	}
	return true;
}


/** There are mercs in the sector on the surface: the attackers come from the
 * neighbour and arrive at once. SAI.c HandleAddingEnemiesToSector() */
static void SendAttackers(UB::AttackState& state, size_t const target, UINT8 const n)
{
	SGPSector const& sector = ATTACK_RULES[target].sector;
	UB::AttackApproach const approach = UB::ApproachOf(target, UB::OwnedSectors());

	GROUP& g = *CreateNewEnemyGroupDepartingFromSector(approach.from.AsByte(), 0, n, 0);
	g.ubNext = SGPSector(sector.x, sector.y);
	g.uiTraverseTime = 1;
	g.pEnemyGroup->ubIntention = ASSAULT;
	g.ubMoveType = ONE_WAY;
	g.fBetweenSectors = TRUE;
	g.setArrivalTime(GetWorldTotalMin() + 1);
	AddStrategicEvent(EVENT_GROUP_ARRIVAL, g.uiArrivalTime, g.ubGroupID);
	gubEnemyEncounterCode = ENEMY_INVASION_CODE;

	state.en_route[target] = true;
	state.gridno = approach.gridno;
	// Retreat stays forbidden also when AttackGridNo() later falls back to the
	// map edge (plan decision 2). The original does the same: it forbids
	// retreat whenever the rule names a tile.
	if (approach.gridno != NOWHERE) gfCantRetreatInPBI = TRUE;
}


GROUP& UB::CreateAttackersIn(SGPSector const& sector, UINT8 const troops)
{
	// SAI.c 2272-2311, the group is moved into the sector at once
	GROUP& g = *CreateNewEnemyGroupDepartingFromSector(sector.AsByte(), 0, troops, 0);
	g.ubSector = sector;
	g.ubPrev = sector;
	g.pEnemyGroup->ubIntention = ASSAULT;
	g.ubMoveType = ONE_WAY;
	return g;
}


/** There are mercs in the sector underground: the attackers stand in it at
 * once, and the mercs face them in the prebattle interface. Returns their group.
 * SAI.c HandleAddingEnemiesToSector() 2258-2319 */
static GROUP& SendAttackersUnderground(UB::AttackState& state, size_t const target, UINT8 const n)
{
	SGPSector const& sector = ATTACK_RULES[target].sector;
	UB::AttackApproach const approach = UB::ApproachOf(target, UB::OwnedSectors());
	SLOGD("{} enemies come from {} to tile {} in {}", n, approach.from, approach.gridno, sector);
	GROUP& g = UB::CreateAttackersIn(sector, n);
	gubEnemyEncounterCode = ENEMY_INVASION_CODE;
	state.gridno = approach.gridno;
	return g;
}


static void SetEnemiesUnderground(SGPSector const& sector, UB::EnemyCounts const& n)
{
	// Not SectorInfo, that is for the sectors on the surface
	UNDERGROUND_SECTORINFO* const u = FindUnderGroundSector(sector);
	if (!u) return;
	u->ubNumAdmins = n.admins;
	u->ubNumTroops = n.troops;
	u->ubNumElites = n.elites;
}


/** Nobody is in the sector: the attackers take the place of the enemies there.
 * SAI.c HandleAddEnemiesToSectorPlayerIsntIn() */
static void OccupySector(size_t const target, UINT8 const n)
{
	SGPSector const& sector = ATTACK_RULES[target].sector;
	gubEnemyEncounterCode = ENEMY_INVASION_CODE;
	if (sector.z != 0)
	{
		SetEnemiesUnderground(sector, { 0, n, 0 });
	}
	else
	{
		SECTORINFO& info = SectorInfo[sector.AsByte()];
		info.ubNumAdmins = 0;
		info.ubNumTroops = n;
		info.ubNumElites = 0;
	}
	// As in the original, the strategic AI goes on counting the sector as the
	// player's, because there are enemies in it now. See SetSectorOwned().
	SetThisSectorAsEnemyControlled(sector);
}


/** The group of attackers that stands underground with the mercs, but no
 * battle has begun: after a saved game has been loaded, or if a prebattle
 * interface was there already. nullptr if there is none. */
static GROUP* WaitingAttackers(UB::AttackState const& state)
{
	if (!state.seek) return nullptr;
	SGPSector const& sector = ATTACK_RULES[*state.seek].sector;
	if (sector.z == 0 || !PlayerMercsInSector(sector)) return nullptr;
	FOR_EACH_ENEMY_GROUP(g)
	{
		ENEMYGROUP const& eg = *g->pEnemyGroup;
		if (g->ubSector != sector || g->fVehicle) continue;
		if (eg.ubAdminsInBattle + eg.ubTroopsInBattle + eg.ubElitesInBattle != 0) continue;
		return g;
	}
	return nullptr;
}


void UB::UpdateStrategicAI()
{
	// SAI.c 2050-2188
	if (gTacticalStatus.uiFlags & INCOMBAT) return;
	AttackState state = LoadAttackState();

	// Unlike the original the mercs face the attackers underground again
	if (!gfPreBattleInterfaceActive && !gfEnteringMapScreenToEnterPreBattleInterface && !gfTacticalTraversal)
	{
		if (GROUP* const g = WaitingAttackers(state))
		{
			gubEnemyEncounterCode = ENEMY_INVASION_CODE;
			InitPreBattleInterface(g, true);
			return;
		}
	}

	UINT32 const now = GetWorldTotalMin();
	if (now < state.last_battle + MINUTES_AFTER_BATTLE) return;
	if (now < state.last_check + MinutesBetweenChecks(gGameOptions.ubDifficultyLevel)) return;

	std::optional<size_t> const target = AttackTarget(OwnedSectors());
	// No attack underground while the mercs go from one sector to another:
	// the prebattle interface would not come up. The check comes afterwards
	// (plan 3b, decision 2). Nor while another prebattle interface is coming
	// up or there already: the new one would take its place.
	if (target && ATTACK_RULES[*target].sector.z != 0 &&
		(gfTacticalTraversal || gfEnteringMapScreenToEnterPreBattleInterface || gfPreBattleInterfaceActive)) return;

	state.last_check = now;
	if (!target || RaiseAttackChance(state, *target, [] { return Random(120); }) != AttackDecision::Attack ||
		// The attack is used up
		AreAllMercsTravelling())
	{
		SaveAttackState(state);
		return;
	}

	AttackRule const& rule = ATTACK_RULES[*target];
	UINT8 const n = AttackSize(rule, state.counter, Random(rule.random + 2 * state.counter));
	GROUP* battle = nullptr;
	if (n != 0)
	{
		if (!PlayerMercsInSector(rule.sector))
		{
			OccupySector(*target, n);
		}
		else if (rule.sector.z == 0)
		{
			SendAttackers(state, *target, n);
		}
		else
		{
			battle = &SendAttackersUnderground(state, *target, n);
		}
		state.seek = *target;
	}
	SaveAttackState(state);
	// As in the original at once, after the state is saved
	if (battle) InitPreBattleInterface(battle, true);
}


void UB::AttackStartSectorIfStillThere()
{
	// SAI.c ShouldEnemiesBeAddedToInitialSector() and AddEnemiesToInitialSectorH7()
	if (!gfWorldLoaded || gWorldSector != CRASH_SITE_SECTOR || !PlayerMercsInSector(CRASH_SITE_SECTOR)) return;

	// Some of the enemies of the guard post in H8 come over
	SGPSector const from(CRASH_SITE_SECTOR.x + 1, CRASH_SITE_SECTOR.y);
	SECTORINFO& info = SectorInfo[from.AsByte()];
	auto const leaving = [](UINT8 const n) { return UINT8(n > 1 ? n / 3 + Random(3) : 0); };
	UINT8 const admins = leaving(info.ubNumAdmins);
	UINT8 const troops = leaving(info.ubNumTroops);
	UINT8 const elites = leaving(info.ubNumElites);
	// Unlike the original no group without soldiers, see the plan
	if (admins + troops + elites == 0) return;
	info.ubNumAdmins -= admins;
	info.ubNumTroops -= troops;
	info.ubNumElites -= elites;

	GROUP& g = *CreateNewEnemyGroupDepartingFromSector(from.AsByte(), admins, troops, elites);
	g.ubNext = CRASH_SITE_SECTOR;
	g.uiTraverseTime = 10;
	g.pEnemyGroup->ubIntention = ASSAULT;
	g.ubMoveType = ONE_WAY;
	// As for the other attacks, see SendAttackers()
	g.fBetweenSectors = TRUE;
	g.setArrivalTime(GetWorldTotalMin() + 1);
	// They arrive one second later
	AddStrategicEventUsingSeconds(EVENT_GROUP_ARRIVAL, GetWorldTotalSeconds() + 1, g.ubGroupID);
}


void UB::OnAttackersArrived(GROUP const& group)
{
	// Strategic Movement.c 1945-1958
	if (group.fPlayer || !GroupAtFinalDestination(&group)) return;
	auto const rule = std::find_if(std::begin(ATTACK_RULES), std::end(ATTACK_RULES),
		[&](AttackRule const& r) { return r.sector == group.ubSector; });
	if (rule == std::end(ATTACK_RULES)) return;

	AttackState state = LoadAttackState();
	size_t const i = rule - std::begin(ATTACK_RULES);
	if (!state.en_route[i]) return;
	state.en_route[i] = false;
	SaveAttackState(state);
}


static bool IsStandable(GridNo const gridno)
{
	return GridNoOnVisibleWorldTile(gridno) && IsLocationSittableExcludingPeople(gridno, FALSE);
}


/** The tile nearest to the given one that somebody can stand on, NOWHERE if
 * there is none within MAX_RADIUS. */
static GridNo NearestStandableGridNo(GridNo const gridno)
{
	constexpr INT16 MAX_RADIUS = 20;
	INT16 x;
	INT16 y;
	ConvertGridNoToXY(gridno, &x, &y);
	GridNo nearest = NOWHERE;
	INT16 nearest_distance = 0;
	for (INT16 dy = -MAX_RADIUS; dy <= MAX_RADIUS; ++dy)
	{
		for (INT16 dx = -MAX_RADIUS; dx <= MAX_RADIUS; ++dx)
		{
			INT16 const tx = x + dx;
			INT16 const ty = y + dy;
			if (tx < 0 || WORLD_COLS <= tx || ty < 0 || WORLD_ROWS <= ty) continue;
			GridNo const g = FASTMAPROWCOLTOPOS(ty, tx);
			if (!IsStandable(g)) continue;
			INT16 const distance = PythSpacesAway(gridno, g);
			if (nearest != NOWHERE && distance >= nearest_distance) continue;
			nearest = g;
			nearest_distance = distance;
		}
	}
	return nearest;
}


GridNo UB::AttackGridNo()
{
	AttackState const state = LoadAttackState();
	if (state.gridno == NOWHERE || ATTACK_RULES[state.last_target].sector != gWorldSector) return NOWHERE;
	// Unlike the original only if somebody can stand on the tile there, see the plan
	if (IsStandable(state.gridno)) return state.gridno;
	// There is no edge underground: the tile next to it (plan 3b, decision 3)
	if (gWorldSector.z != 0) return NearestStandableGridNo(state.gridno);
	return NOWHERE;
}


void UB::ForgetAttackGridNo()
{
	AttackState state = LoadAttackState();
	state.gridno = NOWHERE;
	SaveAttackState(state);
}


bool UB::IsRetreatForbidden(SGPSector const& sector)
{
	// PBI.c ShouldRetreatButtonBeDisabled()
	return sector.z != 0 || sector == CRASH_SITE_SECTOR || sector == SGPSector(15, 11);
}


bool UB::IsAutoResolveForbidden(SGPSector const& sector, bool const player_attacks)
{
	// PBI.c ShouldAutoResolveButtonBeDisabled()
	return player_attacks || sector.z != 0 || sector == SGPSector(15, 11);
}


bool UB::ShouldEnemiesSeek(SGPSector const& sector)
{
	// SAI.c GetSectorEnemyIsToImmediatelySeekEnemyIn()
	AttackState const state = LoadAttackState();
	return state.seek && ATTACK_RULES[*state.seek].sector == sector;
}


/** Where the enemies go to find the mercs. SAI.c GetGridNoEnemyWillSeekWhenAttacking() */
static GridNo GridNoToSeek(SGPSector const& sector)
{
	// Where the squad comes into the tunnels
	if (sector == UB::TUNNEL_SECTOR) return UB::TUNNEL_ARRIVAL_GRIDNO;
	// The north entrance of K14-1
	if (sector == UB::SECOND_TUNNEL_SECTOR) return 5978;

	GridNo const center = gMapInformation.sCenterGridNo;
	if (center != -1 && center != 0) return center;

	// Ja25_Tactical.c RandomSoldierIdForAnyMercInSector()
	std::vector<SOLDIERTYPE const*> mercs;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && s->bLife >= CONSCIOUSNESS && !IsMechanical(*s))
		{
			mercs.push_back(s);
		}
	}
	return mercs.empty() ? NOWHERE : mercs[Random(UINT32(mercs.size()))]->sGridNo;
}


void UB::LetEnemiesSeek()
{
	// SAI.c SetEnemiesToFindThePlayerMercs()
	AttackState state = LoadAttackState();
	state.seek.reset();
	SaveAttackState(state);

	GridNo const gridno = GridNoToSeek(gWorldSector);
	if (gridno == NOWHERE) return;
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bLife < OKLIFE || !s->bInSector) continue;
		// Send them to the center of the map, roughly
		s->sNoiseGridno  = gridno;
		s->bNoiseLevel   = 0;
		s->ubNoiseVolume = MAX_MISC_NOISE_DURATION / 2;
		s->bAlertStatus  = STATUS_YELLOW;
		s->bHasKeys      = TRUE;
		s->bOrders       = SEEKENEMY;
	}
}


UB::EnemyCounts UB::TunnelEnemies(SGPSector const& tunnel, UINT8 const difficulty)
{
	// SAI.c NumEnemiesToAttackFirstTunnelSector() and NumEnemiesToAttackSecondTunnelSector()
	if (tunnel == TUNNEL_SECTOR)
	{
		switch (difficulty)
		{
			case DIF_LEVEL_EASY:   return { 0, 6, 0 };
			case DIF_LEVEL_MEDIUM: return { 0, 6, 1 };
			default:               return { 0, 4, 4 };
		}
	}
	switch (difficulty)
	{
		case DIF_LEVEL_EASY:   return { 0, UINT8(7 + Random(2)), 0 };
		case DIF_LEVEL_MEDIUM:
		{
			UINT8 const troops = UINT8(6 + Random(2));
			return { 0, troops, UINT8(2 + Random(2)) };
		}
		default:               return { 0, 6, UINT8(4 + Random(3)) };
	}
}


/** Have the mercs been in the complex? Then they are past the tunnels.
 * SAI.c HaveMercsEverBeenInComplex() */
static bool HaveMercsBeenInComplex()
{
	return UB::WasSectorLiberated(UB::COMPLEX_SECTOR) || PlayerMercsInSector(UB::COMPLEX_SECTOR) != 0;
}


/** Enemies come into the tunnel the mercs are in. They come when it is loaded
 * and seek the mercs. SAI.c HandleAddEnemiesToSectorPlayerIsntIn() */
static void SendEnemiesIntoTunnel(SGPSector const& sector, UINT8 const n)
{
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) gubEnemyEncounterCode = ENEMY_INVASION_CODE;
	SetEnemiesUnderground(sector, { 0, n, 0 });
	SetThisSectorAsEnemyControlled(sector);

	auto const rules = UB::AttackRules();
	auto const rule = std::find_if(rules.begin(), rules.end(), [&](UB::AttackRule const& r) { return r.sector == sector; });
	Assert(rule != rules.end());
	UB::AttackState state = UB::LoadAttackState();
	state.seek = size_t(rule - rules.begin());
	UB::SaveAttackState(state);
}


void UB::AddTunnelEnemies()
{
	// SAI.c HandleAddingEnemiesToTunnelMaps()
	if (HaveMercsBeenInComplex()) return;

	UINT8 const difficulty = gGameOptions.ubDifficultyLevel;
	bool const in_first  = PlayerMercsInSector(TUNNEL_SECTOR) != 0;
	bool const in_second = PlayerMercsInSector(SECOND_TUNNEL_SECTOR) != 0;
	MainQuestState state = LoadMainQuestState();
	if (!in_first && !in_second)
	{
		SetEnemiesUnderground(TUNNEL_SECTOR, TunnelEnemies(TUNNEL_SECTOR, difficulty));
		SetEnemiesUnderground(SECOND_TUNNEL_SECTOR, TunnelEnemies(SECOND_TUNNEL_SECTOR, difficulty));
	}
	else if (!in_second)
	{
		SendEnemiesIntoTunnel(TUNNEL_SECTOR, TunnelEnemies(TUNNEL_SECTOR, difficulty).Total());
		state.flags |= MQF_ENEMIES_ADDED_TO_TUNNEL_1;
		SetEnemiesUnderground(SECOND_TUNNEL_SECTOR, TunnelEnemies(SECOND_TUNNEL_SECTOR, difficulty));
	}
	else
	{
		SendEnemiesIntoTunnel(SECOND_TUNNEL_SECTOR, TunnelEnemies(SECOND_TUNNEL_SECTOR, difficulty).Total());
		state.flags |= MQF_ENEMIES_ADDED_TO_TUNNEL_2;
	}
	SaveMainQuestState(state);
}


/** Where the enemies wait at the entrance of J14-1 and K14-1, strategicmap.c */
static constexpr GridNo FIRST_TUNNEL_ENTRANCE[] = {
	18200, 18360, 18520,
	18199, 18359, 18519,
	18198, 18358, 18518,
	18197, 18357, 18517,
	18196, 18356, 18516,
	18195, 18355, 18515,
	18194, 18354, 18514,
	18193, 18353, 18513,
	18035, 18034, 18033,
};
static constexpr GridNo SECOND_TUNNEL_ENTRANCE[] = {
	4900, 4901, 4902, 4903, 4904,
	5060, 5061, 5062, 5063, 5064,
	5220, 5221, 5222, 5223, 5224,
	5380, 5381, 5382, 5383, 5384,
	5540, 5541, 5542, 5543, 5544,
	5700, 5701, 5702, 5703, 5704,
};


/** Put the enemies on the free tiles, one after the other */
static void MoveEnemiesTo(std::span<GridNo const> const gridnos)
{
	auto g = gridnos.begin();
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		while (g != gridnos.end() && WhoIsThere2(*g, 0)) ++g;
		if (g == gridnos.end()) return;
		EVENT_SetSoldierPosition(s, *g++, SSP_NONE);
	}
}


void UB::MoveTunnelEnemiesToEntrance()
{
	// strategicmap.c HandleMovingEnemiesCloseToEntranceIn...TunnelMap()
	UINT32 const flags = LoadMainQuestState().flags;
	if (gWorldSector == TUNNEL_SECTOR && flags & MQF_ENEMIES_ADDED_TO_TUNNEL_1)
	{
		MoveEnemiesTo(FIRST_TUNNEL_ENTRANCE);
	}
	// The original asks for the flag of J14-1 here, see plan decision 5
	else if (gWorldSector == SECOND_TUNNEL_SECTOR && flags & MQF_ENEMIES_ADDED_TO_TUNNEL_2)
	{
		MoveEnemiesTo(SECOND_TUNNEL_ENTRANCE);
	}
}
