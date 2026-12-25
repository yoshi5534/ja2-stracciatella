#include "gtest/gtest.h"
#include "Random.h"
#include <algorithm>
#include <iterator>

namespace {

// Saves and restores the pregenerated numbers, so that the test doesn't
// change what the other tests see.
struct PreRandomBackup
{
	UINT32 index = guiPreRandomIndex;
	UINT32 nums[MAX_PREGENERATED_NUMS];
	PreRandomBackup() { std::copy(std::begin(guiPreRandomNums), std::end(guiPreRandomNums), nums); }
	~PreRandomBackup()
	{
		std::copy(std::begin(nums), std::end(nums), guiPreRandomNums);
		guiPreRandomIndex = index;
	}
};

}

// #2612: numbers from very old savegames are in [0,32767]
TEST(Random, renewsOldPreRandomNumbers)
{
	PreRandomBackup backup;
	for (UINT32 i = 0; i < MAX_PREGENERATED_NUMS; ++i)
	{
		guiPreRandomNums[i] = (i * 1237) % 0x8000;
	}
	guiPreRandomIndex = 17;

	RenewOldPreRandomNumbers();

	EXPECT_EQ(guiPreRandomIndex, 17u);
	EXPECT_GT(*std::max_element(std::begin(guiPreRandomNums), std::end(guiPreRandomNums)), 0x7FFFu);
	UINT32 n_zero = 0;
	for (UINT32 i = 0; i < MAX_PREGENERATED_NUMS; ++i)
	{
		if (PreRandom(100) == 0) ++n_zero;
	}
	EXPECT_LT(n_zero, MAX_PREGENERATED_NUMS / 4);
}

TEST(Random, keepsCurrentPreRandomNumbers)
{
	PreRandomBackup backup;
	for (UINT32 i = 0; i < MAX_PREGENERATED_NUMS; ++i)
	{
		guiPreRandomNums[i] = i * 16777259u;
	}
	UINT32 before[MAX_PREGENERATED_NUMS];
	std::copy(std::begin(guiPreRandomNums), std::end(guiPreRandomNums), before);

	RenewOldPreRandomNumbers();

	EXPECT_TRUE(std::equal(std::begin(before), std::end(before), std::begin(guiPreRandomNums)));
}
