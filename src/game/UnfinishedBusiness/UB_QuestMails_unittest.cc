#include "gtest/gtest.h"

#include "UB_QuestMails.h"

#include <vector>

namespace
{

SGPSector const J11(11, 10);
SGPSector const I12(12, 9);
SGPSector const J13(13, 10);
SGPSector const J14(14, 10);
SGPSector const J11_1(11, 10, 1);
SGPSector const I12_1(12, 9, 1);
SGPSector const J13_1(13, 10, 1);
SGPSector const J14_1(14, 10, 1);

bool NoneVisited(SGPSector const&)
{
	return false;
}

int Due(SGPSector const& entered, UINT8 const sent = 0)
{
	return UB::SectorMailsDue(&entered, false, NoneVisited, sent);
}

/** The visited sectors, for the laptop just fixed */
int DueAfterFix(std::vector<SGPSector> const& visited, UINT8 const sent = 0)
{
	return UB::SectorMailsDue(nullptr, true, [&](SGPSector const& s) {
		for (SGPSector const& v : visited)
		{
			if (v == s) return true;
		}
		return false;
	}, sent);
}

}

TEST(UBQuestMails, theBitsAreTheOriginalOnes)
{
	EXPECT_EQ(UB::SECTOR_MAIL_UNDERSTANDING, 0x01);
	EXPECT_EQ(UB::SECTOR_MAIL_J11_I12, 0x02);
	EXPECT_EQ(UB::SECTOR_MAIL_POWER_PLANT, 0x04);
	EXPECT_EQ(UB::SECTOR_MAIL_TUNNEL, 0x08);
}

TEST(UBQuestMails, miguelWritesOnJ11AndI12OnTheSurface)
{
	EXPECT_EQ(Due(J11), 0x02);
	EXPECT_EQ(Due(I12), 0x02);
	// J11 counted on every level in the original
	EXPECT_EQ(Due(J11_1), 0);
	EXPECT_EQ(Due(I12_1), 0);
}

TEST(UBQuestMails, theMailsOfThePowerPlantAndTheTunnel)
{
	EXPECT_EQ(Due(J13), 0x04);
	EXPECT_EQ(Due(J13_1), 0);
	EXPECT_EQ(Due(J14_1), 0x08);
	EXPECT_EQ(Due(J14), 0);
	EXPECT_EQ(Due(SGPSector(7, 8)), 0);
}

TEST(UBQuestMails, aMailComesOnce)
{
	EXPECT_EQ(Due(J11, 0x02), 0);
	EXPECT_EQ(Due(I12, 0x02 | 0x01), 0);
	EXPECT_EQ(Due(J13, 0x02), 0x04);
	EXPECT_EQ(Due(J14_1, 0x08), 0);
	// Enrico's understanding has nothing to do with the sectors
	EXPECT_EQ(Due(J11, 0x01), 0x02);
}

TEST(UBQuestMails, theFixedLaptopBringsTheMailsOfTheSectorsEnteredBefore)
{
	EXPECT_EQ(DueAfterFix({ I12, J14_1 }), 0x0A);
	EXPECT_EQ(DueAfterFix({ J11, J13, J14_1 }), 0x0E);
	EXPECT_EQ(DueAfterFix({ J11, I12 }, 0x02), 0);
	EXPECT_EQ(DueAfterFix({ J11_1, I12_1, J13_1, J14 }), 0);
	EXPECT_EQ(DueAfterFix({}), 0);
	// Nothing entered and the laptop not just fixed
	EXPECT_EQ(int{ UB::SectorMailsDue(nullptr, false, [](SGPSector const&) { return true; }, 0) }, 0);
}
