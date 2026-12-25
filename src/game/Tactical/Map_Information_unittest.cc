#include "gtest/gtest.h"

#include "Map_Information.h"


TEST(MapInformation, knowsTheMapVersionsOfJA2)
{
	EXPECT_EQ(ClassifyMapVersion(5.00f, 24, false), MapVersionKind::JA2);
	EXPECT_EQ(ClassifyMapVersion(5.00f, 25, false), MapVersionKind::JA2);
	EXPECT_EQ(ClassifyMapVersion(6.00f, 26, false), MapVersionKind::RussianJA2);
	EXPECT_EQ(ClassifyMapVersion(5.00f, 26, false), MapVersionKind::Wildfire);
	// the demo
	EXPECT_EQ(ClassifyMapVersion(3.13f, 0, false), MapVersionKind::Unexpected);
	EXPECT_EQ(NewestMinorMapVersion(false), 25);
}

TEST(MapInformation, takesTheMapsOfUnfinishedBusinessAsTheirOwn)
{
	// All 24 maps of Unfinished Business have version 5.00 with minor version 26
	EXPECT_EQ(ClassifyMapVersion(5.00f, 26, true), MapVersionKind::UnfinishedBusiness);
	EXPECT_EQ(NewestMinorMapVersion(true), 26);
	// Maps of Jagged Alliance 2 stay what they are
	EXPECT_EQ(ClassifyMapVersion(5.00f, 25, true), MapVersionKind::JA2);
	EXPECT_EQ(ClassifyMapVersion(6.00f, 26, true), MapVersionKind::RussianJA2);
	EXPECT_EQ(ClassifyMapVersion(3.13f, 0, true), MapVersionKind::Unexpected);
}
