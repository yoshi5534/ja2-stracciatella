#include "UB_StrategicAI.h"

#include "Game_Clock.h"
#include "GameSettings.h"
#include "SaveLoadGameStates.h"
#include "StrategicMap.h"
#include "UB_Campaign.h"

#include <algorithm>

static char const CHANCE_KEY[]      = "ub.sai.chance";
static char const EN_ROUTE_KEY[]    = "ub.sai.en_route";
static char const LAST_BATTLE_KEY[] = "ub.sai.last_battle";
static char const LAST_CHECK_KEY[]  = "ub.sai.last_check";
static char const LAST_TARGET_KEY[] = "ub.sai.last_target";
static char const COUNTER_KEY[]     = "ub.sai.counter";
/** The sector whose enemies seek the mercs, -1 for none */
static char const SEEK_KEY[]        = "ub.sai.seek";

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
}


std::optional<size_t> UB::AttackTarget(std::vector<SGPSector> const& owned)
{
	for (size_t i = std::size(ATTACK_RULES); i-- != 0;)
	{
		SGPSector const& sector = ATTACK_RULES[i].sector;
		if (std::find(owned.begin(), owned.end(), sector) == owned.end()) continue;
		// Attacks underground come with stage 3
		if (sector.z != 0) return std::nullopt;
		return i;
	}
	return std::nullopt;
}


UB::AttackDecision UB::RaiseAttackChance(AttackState& state, size_t const target, UINT32 const roll)
{
	AttackRule const& rule = ATTACK_RULES[target];
	UINT8& chance = state.chance[target];
	chance = std::min<UINT8>(chance + rule.increase, MAX_ATTACK_CHANCE);
	if (rule.minimum >= chance || roll >= chance) return AttackDecision::NotYet;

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
	SaveAttackState(state);
}
