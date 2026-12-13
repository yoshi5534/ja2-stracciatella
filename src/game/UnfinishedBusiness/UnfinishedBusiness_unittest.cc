#include "gtest/gtest.h"

#include "UnfinishedBusiness.h"

TEST(UnfinishedBusiness, enabledOnlyWithItsMod)
{
	EXPECT_FALSE(UB::IsEnabledIn({}));
	EXPECT_FALSE(UB::IsEnabledIn({{"generous-rebels", "1.0.0"}}));
	EXPECT_TRUE(UB::IsEnabledIn({{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.1.0"}}));
}

TEST(UnfinishedBusiness, mapsComeFromTheCampaignFolder)
{
	EXPECT_EQ(UB::MapResourcePath("H7.dat"), "campaigns/unfinished business/H7.dat");
	EXPECT_EQ(UB::MapResourcePath("J13_b1.dat"), "campaigns/unfinished business/J13_b1.dat");
}
