#include "gtest/gtest.h"

#include "UB_GameStart.h"

#include <algorithm>
#include <vector>

TEST(UBGameStart, crashSiteUsesEachTileOnce)
{
	std::vector<INT16> taken;
	for (INT16 const expected : {14947, 15584, 15754, 16232, 16067, 16230})
	{
		EXPECT_EQ(UB::PickCrashGridNo(taken), expected);
		taken.push_back(expected);
	}
	EXPECT_EQ(UB::PickCrashGridNo(taken), 16233);
}

TEST(UBGameStart, freedTileIsUsedAgain)
{
	EXPECT_EQ(UB::PickCrashGridNo({14947, 15754}), 15584);
}

TEST(UBGameStart, getUpDelaysOfTheOriginal)
{
	for (int run = 0; run < 20; ++run)
	{
		std::vector<UINT32> delays = UB::PickGetUpDelays(8);
		ASSERT_EQ(delays.size(), 8u);
		// Everybody after the sixth merc
		for (size_t i = 6; i < 8; ++i)
		{
			EXPECT_GE(delays[i], 1000u);
			EXPECT_LT(delays[i], 3000u);
		}
		// The first six get the delays of the original, each once, but not Jerry's
		delays.resize(6);
		std::sort(delays.begin(), delays.end());
		EXPECT_EQ(delays, (std::vector<UINT32>{1300, 2000, 2750, 3400, 4160, 4700}));
	}
	EXPECT_TRUE(UB::PickGetUpDelays(0).empty());
	EXPECT_EQ(UB::PickGetUpDelays(1).size(), 1u);
}
