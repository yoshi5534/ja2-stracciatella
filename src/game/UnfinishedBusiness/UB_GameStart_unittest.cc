#include "gtest/gtest.h"

#include "UB_GameStart.h"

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
