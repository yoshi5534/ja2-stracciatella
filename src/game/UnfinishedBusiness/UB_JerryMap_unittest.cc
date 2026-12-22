#include "gtest/gtest.h"

#include "UB_JerryMap.h"

namespace
{

constexpr UINT32 Said(std::initializer_list<UB::MiloQuote> const quotes)
{
	UINT32 said = 0;
	for (UB::MiloQuote const q : quotes) said |= 1u << q;
	return said;
}

}

TEST(UBJerryMap, quoteNumbersAreTheOriginalOnes)
{
	EXPECT_EQ(UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS, 11);
	EXPECT_EQ(UB::MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS, 13);
	EXPECT_EQ(UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE, 21);
	EXPECT_EQ(UB::MILO_QUOTE__ALREADY_HAS_6_MERCS, 24);
	EXPECT_EQ(UB::MILO_QUOTE__PLAYER_HAS_NO_MERCS, 25);
}

TEST(UBJerryMap, theGreetingEndsWithAFullLoadForExactlySixMercs)
{
	UINT32 const greeted = Said({ UB::MILO_QUOTE__OPENING_GREETING_PART_1 });
	EXPECT_EQ(UB::GreetingPart2(6, greeted), UB::MILO_QUOTE__ALREADY_HAS_6_MERCS);
	for (UINT const mercs : { 0u, 1u, 5u, 7u, 12u })
	{
		EXPECT_EQ(UB::GreetingPart2(mercs, greeted), UB::MILO_QUOTE__OPENING_GREETING_PART_2) << mercs;
	}
	// Not twice, and not once he has asked whether that is all
	EXPECT_EQ(UB::GreetingPart2(6, greeted | Said({ UB::MILO_QUOTE__ALREADY_HAS_6_MERCS })), UB::MILO_QUOTE__OPENING_GREETING_PART_2);
	EXPECT_EQ(UB::GreetingPart2(6, greeted | Said({ UB::MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS })), UB::MILO_QUOTE__OPENING_GREETING_PART_2);
}

TEST(UBJerryMap, moreThanSixMercsAreRefusedForever)
{
	UINT32 said = Said({ UB::MILO_QUOTE__OPENING_GREETING_PART_1, UB::MILO_QUOTE__OPENING_GREETING_PART_2 });
	EXPECT_EQ(UB::JerrysAnswerToLeaving(7, said), UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS);
	said |= Said({ UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS });
	EXPECT_EQ(UB::JerrysAnswerToLeaving(7, said), UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS_2ND_TIME);
	said |= Said({ UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS_2ND_TIME });
	EXPECT_EQ(UB::JerrysAnswerToLeaving(7, said), UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS_2ND_TIME);
	EXPECT_EQ(UB::JerrysAnswerToLeaving(18, said), UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS_2ND_TIME);
}

TEST(UBJerryMap, fewerThanSixMercsAreAskedAboutOnce)
{
	UINT32 said = Said({ UB::MILO_QUOTE__OPENING_GREETING_PART_1, UB::MILO_QUOTE__OPENING_GREETING_PART_2 });
	EXPECT_EQ(UB::JerrysAnswerToLeaving(3, said), UB::MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS);
	said |= Said({ UB::MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS });
	EXPECT_EQ(UB::JerrysAnswerToLeaving(3, said), UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE);
	EXPECT_EQ(UB::JerrysAnswerToLeaving(1, said), UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE);
}

TEST(UBJerryMap, sixMercsGoAtOnce)
{
	UINT32 const said = Said({ UB::MILO_QUOTE__OPENING_GREETING_PART_1, UB::MILO_QUOTE__ALREADY_HAS_6_MERCS });
	EXPECT_EQ(UB::JerrysAnswerToLeaving(6, said), UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE);
	EXPECT_EQ(UB::JerrysAnswerToLeaving(6, 0), UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE);
	// Also after a refusal of more mercs: the player has dismissed some
	EXPECT_EQ(UB::JerrysAnswerToLeaving(6, said | Said({ UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS })),
		UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE);
}

TEST(UBJerryMap, theSquadGoesOnceHeHasHeadedOffWithAtMostSixMercs)
{
	UINT32 const greeted = Said({ UB::MILO_QUOTE__OPENING_GREETING_PART_1, UB::MILO_QUOTE__OPENING_GREETING_PART_2 });
	UINT32 const headed_off = greeted | Said({ UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE });
	for (UINT const mercs : { 0u, 1u, 6u, 7u })
	{
		EXPECT_FALSE(UB::DoesJerryLetTheSquadGo(mercs, greeted)) << mercs;
	}
	for (UINT const mercs : { 1u, 3u, 6u })
	{
		EXPECT_TRUE(UB::DoesJerryLetTheSquadGo(mercs, headed_off)) << mercs;
	}
	// Mercs hired after he headed off, while the map waited for him to
	// finish: he refuses again
	EXPECT_FALSE(UB::DoesJerryLetTheSquadGo(7, headed_off));
	EXPECT_FALSE(UB::DoesJerryLetTheSquadGo(12, headed_off));
	EXPECT_EQ(UB::JerrysAnswerToLeaving(7, headed_off), UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS);
}
