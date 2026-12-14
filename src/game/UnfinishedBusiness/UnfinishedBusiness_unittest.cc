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

TEST(UnfinishedBusiness, savesStayInTheirCampaign)
{
	UB::ModList const ja2{{"generous-rebels", "1.0.0"}};
	UB::ModList const ub{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.1.0"}};

	EXPECT_TRUE(UB::CanLoadSave(ub, true));
	EXPECT_TRUE(UB::CanLoadSave(ja2, false));
	// Old saves have no mod list
	EXPECT_TRUE(UB::CanLoadSave({}, false));

	EXPECT_FALSE(UB::CanLoadSave({}, true));
	EXPECT_FALSE(UB::CanLoadSave(ja2, true));
	EXPECT_FALSE(UB::CanLoadSave(ub, false));
}
