#include "gtest/gtest.h"

#include "Soldier_Control.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"

#include <algorithm>
#include <vector>

namespace
{

constexpr UINT8 AIM    = MERC_TYPE__AIM_MERC;
constexpr UINT8 MERC   = MERC_TYPE__MERC;
constexpr UINT8 RPC    = MERC_TYPE__NPC;
constexpr UINT8 PLAYER = MERC_TYPE__PLAYER_CHARACTER;

// Profiles that Unfinished Business does not count: an A.I.M. merc, John
// Kulba (import only), Betty, Raul and Jerry
constexpr UINT8 OTHERS[] = { 0, 7, 62, 73, 74, 76 };

}

TEST(UBMercs, qualifiedMercsAreTheNewMercsAndThePlayersCharacters)
{
	for (UINT8 const p : { UB::GASTON, UB::STOGIE, UB::BIGGENS })
	{
		EXPECT_TRUE(UB::IsQualifiedMerc(p, MERC)) << int(p);
	}
	EXPECT_TRUE(UB::IsQualifiedMerc(UB::TEX, RPC));
	EXPECT_TRUE(UB::IsQualifiedMerc(UB::MANUEL, RPC));
	for (UINT8 const p : OTHERS)
	{
		EXPECT_FALSE(UB::IsQualifiedMerc(p, AIM)) << int(p);
		EXPECT_FALSE(UB::IsQualifiedMerc(p, RPC)) << int(p);
	}
	// Whatever profile the player's own character has
	for (UINT8 const p : { 0, 51, 57, 7 })
	{
		EXPECT_TRUE(UB::IsQualifiedMerc(p, PLAYER)) << int(p);
	}
}

TEST(UBMercs, gunCommentersLeaveOutBiggensAndManuel)
{
	EXPECT_TRUE(UB::IsQualifiedGunCommenter(UB::GASTON, MERC));
	EXPECT_TRUE(UB::IsQualifiedGunCommenter(UB::STOGIE, MERC));
	EXPECT_TRUE(UB::IsQualifiedGunCommenter(UB::TEX, RPC));
	EXPECT_TRUE(UB::IsQualifiedGunCommenter(3, PLAYER));
	EXPECT_FALSE(UB::IsQualifiedGunCommenter(UB::BIGGENS, MERC));
	EXPECT_FALSE(UB::IsQualifiedGunCommenter(UB::MANUEL, RPC));
	EXPECT_FALSE(UB::IsQualifiedGunCommenter(0, AIM));
}

TEST(UBMercs, initialHireIsGastonStogieAndThePlayersCharacters)
{
	EXPECT_TRUE(UB::IsQualifiedInitialHire(UB::GASTON, MERC));
	EXPECT_TRUE(UB::IsQualifiedInitialHire(UB::STOGIE, MERC));
	EXPECT_TRUE(UB::IsQualifiedInitialHire(3, PLAYER));
	for (UINT8 const p : { UB::TEX, UB::BIGGENS, UB::MANUEL, UINT8(0) })
	{
		EXPECT_FALSE(UB::IsQualifiedInitialHire(p, p == 0 ? AIM : RPC)) << int(p);
	}
}

TEST(UBMercs, manuelAndThreeIMPVoicesSeeTheFan)
{
	for (UINT8 const p : { UB::MANUEL, UINT8(53), UINT8(55), UINT8(57) })
	{
		EXPECT_TRUE(UB::IsQualifiedForSeeingPowerGenFan(p)) << int(p);
	}
	for (UINT8 const p : { UB::GASTON, UB::STOGIE, UB::TEX, UB::BIGGENS, UINT8(51), UINT8(52), UINT8(54), UINT8(56), UINT8(0) })
	{
		EXPECT_FALSE(UB::IsQualifiedForSeeingPowerGenFan(p)) << int(p);
	}
}

TEST(UBMercs, randomOrderKeepsEveryItemOnce)
{
	for (size_t n = 0; n <= 7; ++n)
	{
		std::vector<int> items;
		for (size_t i = 0; i < n; ++i) items.push_back(static_cast<int>(i) * 10);
		for (int round = 0; round < 20; ++round)
		{
			std::vector<int> order = UB::InRandomOrder(items);
			std::sort(order.begin(), order.end());
			EXPECT_EQ(order, items) << n;
		}
	}
}

TEST(UBMercs, threeSpeakersOfNone)
{
	UB::ThreeSpeakers<int> const s = UB::ThreeOf(std::vector<int>{}, true);
	EXPECT_EQ(s.different, 0);
	EXPECT_EQ(s.first, 0);
	EXPECT_EQ(s.second, 0);
	EXPECT_EQ(s.third, 0);
}

TEST(UBMercs, oneSpeakerSaysTheFirstAndTheSecondPart)
{
	UB::ThreeSpeakers<int> const s = UB::ThreeOf(std::vector<int>{ 5 }, true);
	EXPECT_EQ(s.different, 1);
	EXPECT_EQ(s.first, 5);
	EXPECT_EQ(s.second, 5);
	EXPECT_EQ(s.third, 0);
}

TEST(UBMercs, twoSpeakersShareTheThirdPart)
{
	bool first_says_third = false;
	bool second_says_third = false;
	for (int round = 0; round < 100; ++round)
	{
		UB::ThreeSpeakers<int> const s = UB::ThreeOf(std::vector<int>{ 5, 6 }, true);
		EXPECT_EQ(s.different, 2);
		EXPECT_EQ(s.first, 5);
		EXPECT_EQ(s.second, 6);
		ASSERT_TRUE(s.third == 5 || s.third == 6) << s.third;
		(s.third == 5 ? first_says_third : second_says_third) = true;
	}
	EXPECT_TRUE(first_says_third);
	EXPECT_TRUE(second_says_third);

	UB::ThreeSpeakers<int> const two = UB::ThreeOf(std::vector<int>{ 5, 6 }, false);
	EXPECT_EQ(two.different, 2);
	EXPECT_EQ(two.third, 0);
}

TEST(UBMercs, threeOrMoreSpeakersAreDifferent)
{
	UB::ThreeSpeakers<int> const s = UB::ThreeOf(std::vector<int>{ 5, 6, 7, 8 }, true);
	EXPECT_EQ(s.different, 3);
	EXPECT_EQ(s.first, 5);
	EXPECT_EQ(s.second, 6);
	EXPECT_EQ(s.third, 7);

	UB::ThreeSpeakers<int> const two = UB::ThreeOf(std::vector<int>{ 5, 6, 7 }, false);
	EXPECT_EQ(two.different, 2);
	EXPECT_EQ(two.third, 0);
}
