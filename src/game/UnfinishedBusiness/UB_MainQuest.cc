#include "UB_MainQuest.h"

#include "GameSettings.h"
#include "Handle_Items.h"
#include "Items.h"
#include "Facts.h"
#include "Quests.h"
#include "SaveLoadGameStates.h"
#include "StrategicMap.h"

#include <algorithm>
#include <iterator>

// The numbers of the original
static_assert(QUEST_DESTROY_MISSLES == 23);
static_assert(FACT_FAN_STOPPPED == 422);

static char const FAN_KEY[]              = "ub.quest.fan";
static char const PASSAGE_KEY[]          = "ub.quest.passage";
static char const FAN_WAS_STOPPED_KEY[]  = "ub.quest.fan_was_stopped";
static char const TURN_FAN_STOPPED_KEY[] = "ub.quest.turn_fan_stopped";
static char const TURNS_KEY[]            = "ub.quest.turns";
static char const FLAGS_KEY[]            = "ub.quest.flags";

/** The tiles of the fan structure around FAN_GRIDNO */
static constexpr GridNo FAN_GRIDNOS[] = {
	10978, 10979, 10980,
	10818, 10819, 10820,
	10658, 10659, 10660,
};


UB::MainQuestState UB::LoadMainQuestState()
{
	auto const get = [](char const* const key) -> int32_t
	{
		return g_gameStates.HasKey(key) ? g_gameStates.Get<int32_t>(key) : 0;
	};
	MainQuestState state;
	int32_t const fan = get(FAN_KEY);
	if (0 <= fan && fan <= int32_t(FanState::BlownUp)) state.fan = FanState(fan);
	int32_t const passage = get(PASSAGE_KEY);
	if (0 <= passage && passage <= int32_t(FanPassage::Stopped)) state.passage = FanPassage(passage);
	state.fan_was_stopped  = g_gameStates.HasKey(FAN_WAS_STOPPED_KEY) && g_gameStates.Get<bool>(FAN_WAS_STOPPED_KEY);
	state.turn_fan_stopped = get(TURN_FAN_STOPPED_KEY);
	state.turns            = get(TURNS_KEY);
	state.flags            = UINT32(get(FLAGS_KEY));
	return state;
}


void UB::SaveMainQuestState(MainQuestState const& state)
{
	g_gameStates.Set(FAN_KEY, int32_t(state.fan));
	g_gameStates.Set(PASSAGE_KEY, int32_t(state.passage));
	g_gameStates.Set(FAN_WAS_STOPPED_KEY, state.fan_was_stopped);
	g_gameStates.Set(TURN_FAN_STOPPED_KEY, int32_t(state.turn_fan_stopped));
	g_gameStates.Set(TURNS_KEY, int32_t(state.turns));
	g_gameStates.Set(FLAGS_KEY, int32_t(state.flags));
}


UINT8 UB::TurnsFanStaysStopped(UINT8 const difficulty)
{
	return difficulty == DIF_LEVEL_HARD ? 1 : 2;
}


bool UB::IsFanGridNo(GridNo const gridno)
{
	return std::find(std::begin(FAN_GRIDNOS), std::end(FAN_GRIDNOS), gridno) != std::end(FAN_GRIDNOS);
}


void UB::StartMainQuest()
{
	StartQuest(QUEST_DESTROY_MISSLES, SGPSector(-1, -1));
}


/** The amount for the difficulty: easy, medium or hard */
static UINT32 ByDifficulty(UINT8 const difficulty, UINT32 const easy, UINT32 const medium, UINT32 const hard)
{
	switch (difficulty)
	{
		case DIF_LEVEL_EASY:   return easy;
		case DIF_LEVEL_MEDIUM: return medium;
		default:               return hard;
	}
}


std::vector<UB::MoneyPlacement> UB::TakeMoneyOfFirstEntry(MainQuestState& state, SGPSector const& sector, UINT8 const difficulty)
{
	// The guard post
	if (sector == SGPSector(9, 8) && !(state.flags & MQF_MONEY_IN_H9_PLACED))
	{
		state.flags |= MQF_MONEY_IN_H9_PLACED;
		return { { 9026, ByDifficulty(difficulty, 15000, 10000, 7000) } };
	}
	// The first sector of the town
	if (sector == SGPSector(10, 9) && !(state.flags & MQF_MONEY_IN_I10_PLACED))
	{
		state.flags |= MQF_MONEY_IN_I10_PLACED;
		return {
			{ 11894, ByDifficulty(difficulty,  8000, 4000, 3000) },
			{  7906, ByDifficulty(difficulty, 12000, 6000, 5000) },
		};
	}
	return {};
}


void UB::PlaceMoneyOfFirstEntry()
{
	MainQuestState state = LoadMainQuestState();
	auto const money = TakeMoneyOfFirstEntry(state, gWorldSector, gGameOptions.ubDifficultyLevel);
	if (money.empty()) return;
	for (MoneyPlacement const& m : money)
	{
		OBJECTTYPE o;
		CreateMoney(m.amount, &o);
		// As in the original, which passes FALSE
		AddItemToPool(m.gridno, &o, VISIBILITY_0, 0, 0, 0);
	}
	SaveMainQuestState(state);
}
