#include "gtest/gtest.h"

#include "Action_Items.h"


TEST(ActionItemsTest, UnfinishedBusinessValues)
{
	// The maps of Unfinished Business store these numbers
	EXPECT_EQ(ACTION_ITEM_BIGGENS_BOMBS, 25);
	EXPECT_EQ(ACTION_ITEM_BIGGENS_WARNING, 26);
	EXPECT_EQ(ACTION_ITEM_SEE_FORTIFIED_DOOR, 27);
	EXPECT_EQ(ACTION_ITEM_OPEN_FORTIFED_DOOR, 28);
	EXPECT_EQ(ACTION_ITEM_SEE_POWER_GEN_FAN, 29);
}
