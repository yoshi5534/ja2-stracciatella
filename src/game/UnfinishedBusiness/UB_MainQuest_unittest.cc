#include "gtest/gtest.h"

#include "GameSettings.h"
#include "SaveLoadGameStates.h"
#include "UB_MainQuest.h"

#include <vector>

using UB::FanPassage;
using UB::FanState;
using UB::MainQuestState;

TEST(UBMainQuest, fanStaysStoppedShorterOnHard)
{
	EXPECT_EQ(UB::TurnsFanStaysStopped(DIF_LEVEL_EASY), 2);
	EXPECT_EQ(UB::TurnsFanStaysStopped(DIF_LEVEL_MEDIUM), 2);
	EXPECT_EQ(UB::TurnsFanStaysStopped(DIF_LEVEL_HARD), 1);
}

TEST(UBMainQuest, fanCoversNineTiles)
{
	for (GridNo const g : {10978, 10979, 10980, 10818, 10819, 10820, 10658, 10659, 10660})
	{
		EXPECT_TRUE(UB::IsFanGridNo(g)) << g;
	}
	// The neighbours in each direction
	for (GridNo const g : {10977, 10981, 10817, 10821, 10657, 10661, 10498, 10499, 10500, 11138, 11139, 11140})
	{
		EXPECT_FALSE(UB::IsFanGridNo(g)) << g;
	}
}

TEST(UBMainQuest, newGameHasARunningFan)
{
	g_gameStates.Clear();
	MainQuestState const state = UB::LoadMainQuestState();
	EXPECT_EQ(state, MainQuestState{});
	EXPECT_EQ(state.fan, FanState::Running);
	EXPECT_EQ(state.passage, FanPassage::NotYet);
	EXPECT_FALSE(state.fan_was_stopped);
	EXPECT_EQ(state.flags, 0u);
}

TEST(UBMainQuest, stateSurvivesSaveAndLoad)
{
	MainQuestState state;
	state.fan = FanState::BlownUp;
	state.passage = FanPassage::BlewUp;
	state.fan_was_stopped = true;
	state.turn_fan_stopped = 7;
	state.turns = 12;
	state.flags = UB::MQF_NOISE_AT_TUNNEL_GATE | UB::MQF_ENEMIES_ADDED_TO_TUNNEL_2;

	g_gameStates.Clear();
	UB::SaveMainQuestState(state);
	ST::string const saved = g_gameStates.Serialize();
	g_gameStates.Clear();
	g_gameStates.Deserialize(saved);
	EXPECT_EQ(UB::LoadMainQuestState(), state);

	state.fan = FanState::Stopped;
	state.passage = FanPassage::Stopped;
	UB::SaveMainQuestState(state);
	EXPECT_EQ(UB::LoadMainQuestState(), state);
	g_gameStates.Clear();
}

TEST(UBMainQuest, stateIsKeptUnderTheQuestPrefix)
{
	g_gameStates.Clear();
	UB::SaveMainQuestState(MainQuestState{});
	ST::string const saved = g_gameStates.Serialize();
	EXPECT_NE(saved.find("ub.quest."), -1) << saved.c_str();
	g_gameStates.Clear();
}

TEST(UBMainQuest, moneyLiesInH9AndI10Once)
{
	SGPSector const H9(9, 8);
	SGPSector const I10(10, 9);
	struct { UINT8 difficulty; UINT32 h9; UINT32 i10_first; UINT32 i10_second; } const expected[] = {
		{ DIF_LEVEL_EASY,   15000, 8000, 12000 },
		{ DIF_LEVEL_MEDIUM, 10000, 4000,  6000 },
		{ DIF_LEVEL_HARD,    7000, 3000,  5000 },
	};
	for (auto const& e : expected)
	{
		MainQuestState state;
		EXPECT_EQ(UB::TakeMoneyOfFirstEntry(state, H9, e.difficulty),
			(std::vector<UB::MoneyPlacement>{ { 9026, e.h9 } })) << int(e.difficulty);
		EXPECT_EQ(state.flags, UINT32(UB::MQF_MONEY_IN_H9_PLACED));
		EXPECT_TRUE(UB::TakeMoneyOfFirstEntry(state, H9, e.difficulty).empty());

		EXPECT_EQ(UB::TakeMoneyOfFirstEntry(state, I10, e.difficulty),
			(std::vector<UB::MoneyPlacement>{ { 11894, e.i10_first }, { 7906, e.i10_second } })) << int(e.difficulty);
		EXPECT_EQ(state.flags, UINT32(UB::MQF_MONEY_IN_H9_PLACED | UB::MQF_MONEY_IN_I10_PLACED));
		EXPECT_TRUE(UB::TakeMoneyOfFirstEntry(state, I10, e.difficulty).empty());
	}
}

TEST(UBMainQuest, noMoneyElsewhere)
{
	MainQuestState state;
	for (SGPSector const& sector : { SGPSector(7, 8), SGPSector(9, 8, 1), SGPSector(10, 9, 1), SGPSector(13, 10) })
	{
		EXPECT_TRUE(UB::TakeMoneyOfFirstEntry(state, sector, DIF_LEVEL_EASY).empty()) << sector.AsShortString().c_str();
	}
	EXPECT_EQ(state.flags, 0u);
}
