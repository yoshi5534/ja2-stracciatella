#include "gtest/gtest.h"

#include "UB_World.h"

TEST(UBWorld, crashSiteKeepsItsLoadingScreenUntilH8IsVisited)
{
	SGPSector const h7(7, 8);
	SGPSector const h8(8, 8);
	EXPECT_EQ(UB::LoadingScreenSector(h7, false), h7);
	EXPECT_EQ(UB::LoadingScreenSector(h7, true), h8);
}

TEST(UBWorld, otherSectorsHaveTheirOwnLoadingScreen)
{
	for (SGPSector const& sector : {SGPSector(8, 8), SGPSector(9, 8), SGPSector(15, 11, 2)})
	{
		EXPECT_EQ(UB::LoadingScreenSector(sector, false), sector);
		EXPECT_EQ(UB::LoadingScreenSector(sector, true), sector);
	}
}
