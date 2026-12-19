#include "gtest/gtest.h"

#include "GameSettings.h"
#include "Soldier_Create.h"
#include "UB_EnemyStrength.h"

#include <vector>

using Levels = std::vector<UINT8>;

TEST(UBEnemyStrength, locationModifiersAreThoseOfTheOriginal)
{
	struct { char const* sector; INT8 z; int modifier; } const expected[] = {
		{ "H7",  0,  4 }, { "H8",  0,  8 }, { "H9",  0, 14 }, { "H10", 0, 12 },
		{ "I9",  0, 12 }, { "I10", 0, 16 }, { "I11", 0, 19 },
		// H11 has no value in the original, it is next to I11
		{ "H11", 0, 19 },
		{ "I12", 0, 22 }, { "J11", 0, 22 }, { "I13", 0, 22 }, { "I13", 1, 22 },
		{ "J12", 0, 22 }, { "J13", 0, 26 }, { "J13", 1, 15 },
		{ "J14", 1, 35 }, { "K14", 1, 35 },
		{ "K15", 0, 30 },
		// K16 has no value in the original, it is next to K15
		{ "K16", 0, 30 },
		{ "K15", 1, 28 }, { "K15", 2, 35 }, { "L15", 2, 40 }, { "L15", 3, 40 },
	};
	for (auto const& e : expected)
	{
		SGPSector const sector = SGPSector::FromShortString(e.sector, e.z);
		EXPECT_EQ(UB::LocationModifier(sector), e.modifier) << e.sector << "-" << int(e.z);
	}
}

TEST(UBEnemyStrength, locationModifierOutsideTheCampaignIsZero)
{
	EXPECT_EQ(UB::LocationModifier(SGPSector::FromShortString("A1")), 0);
	EXPECT_EQ(UB::LocationModifier(SGPSector::FromShortString("P3")), 0);
}

TEST(UBEnemyStrength, scaleStatRoundsHalfAwayFromZero)
{
	// 7.5 either way. The plan expected 68 on easy, but the original
	// subtracts 0.5 before it truncates -7.5 and gets 67.
	EXPECT_EQ(UB::ScaleStat(75, DIF_LEVEL_EASY), 67);
	EXPECT_EQ(UB::ScaleStat(75, DIF_LEVEL_MEDIUM), 75);
	EXPECT_EQ(UB::ScaleStat(75, DIF_LEVEL_HARD), 83);
	EXPECT_EQ(UB::ScaleStat(74, DIF_LEVEL_EASY), 67);
	EXPECT_EQ(UB::ScaleStat(74, DIF_LEVEL_HARD), 81);
	EXPECT_EQ(UB::ScaleStat(76, DIF_LEVEL_EASY), 68);
	EXPECT_EQ(UB::ScaleStat(76, DIF_LEVEL_HARD), 84);
}

TEST(UBEnemyStrength, scaleStatStaysBetweenZeroAndHundred)
{
	EXPECT_EQ(UB::ScaleStat(95, DIF_LEVEL_HARD), 100);
	EXPECT_EQ(UB::ScaleStat(100, DIF_LEVEL_HARD), 100);
	EXPECT_EQ(UB::ScaleStat(100, DIF_LEVEL_EASY), 90);
	EXPECT_EQ(UB::ScaleStat(0, DIF_LEVEL_EASY), 0);
	EXPECT_EQ(UB::ScaleStat(0, DIF_LEVEL_HARD), 0);
}

TEST(UBEnemyStrength, scaleStatsOnlyChangesTheStatsOfTheOriginal)
{
	SOLDIERCREATE_STRUCT pp{};
	pp.ubProfile     = NO_PROFILE;
	pp.bLifeMax      = 80;
	pp.bLife         = 60;
	pp.bAgility      = 70;
	pp.bDexterity    = 60;
	pp.bMarksmanship = 90;
	pp.bStrength     = 50;
	pp.bWisdom       = 40;
	pp.bLeadership   = 30;
	pp.bMedical      = 20;
	pp.bExpLevel     = 5;
	UB::ScaleStats(pp, DIF_LEVEL_HARD);
	EXPECT_EQ(pp.bLifeMax, 88);
	EXPECT_EQ(pp.bLife, 88);
	EXPECT_EQ(pp.bAgility, 77);
	EXPECT_EQ(pp.bDexterity, 66);
	EXPECT_EQ(pp.bMarksmanship, 99);
	EXPECT_EQ(pp.bStrength, 55);
	EXPECT_EQ(pp.bWisdom, 44);
	EXPECT_EQ(pp.bLeadership, 33);
	EXPECT_EQ(pp.bMedical, 20);
	EXPECT_EQ(pp.bExpLevel, 5);
}

TEST(UBEnemyStrength, scaleStatsLeavesProfilesAlone)
{
	SOLDIERCREATE_STRUCT pp{};
	pp.ubProfile     = 64;
	pp.bLifeMax      = 80;
	pp.bMarksmanship = 90;
	UB::ScaleStats(pp, DIF_LEVEL_EASY);
	EXPECT_EQ(pp.bLifeMax, 80);
	EXPECT_EQ(pp.bMarksmanship, 90);
}

TEST(UBEnemyStrength, easyLowersTheEnemiesToTheSecondBestMerc)
{
	// Two mercs share the best level: it counts. The enemies' second best is 6.
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_EASY, Levels{ 5, 5, 2 }, Levels{ 7, 6, 3 }), -1);
	// One merc alone is best: one level below him counts, 4 - 6
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_EASY, Levels{ 5, 3, 2 }, Levels{ 7, 6, 3 }), -2);
	// Never more than two levels down
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_EASY, Levels{ 2, 2 }, Levels{ 7, 6, 3 }), -2);
	// More than two enemies at the best level: that one counts, 6 - 7
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_EASY, Levels{ 6, 6 }, Levels{ 7, 7, 7, 3 }), -1);
	// Two at the best level are not enough: the next lower one counts
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_EASY, Levels{ 6, 6 }, Levels{ 7, 7, 3 }), 0);
	// Nobody below the best one: the second best is 0
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_EASY, Levels{ 1 }, Levels{ 9 }), 0);
	// Never up on easy
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_EASY, Levels{ 9, 9 }, Levels{ 7, 6, 3 }), 0);
}

TEST(UBEnemyStrength, mediumLeavesTheEnemiesAlone)
{
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_MEDIUM, Levels{ 2, 2 }, Levels{ 7, 6, 3 }), 0);
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_MEDIUM, Levels{ 9, 9 }, Levels{ 7, 6, 3 }), 0);
}

TEST(UBEnemyStrength, hardRaisesTheEnemiesByOneBelowTheBestMerc)
{
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_HARD, Levels{ 9, 2 }, Levels{ 7, 6, 3 }), 1);
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_HARD, Levels{ 8, 2 }, Levels{ 7, 6, 3 }), 1);
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_HARD, Levels{ 7, 7 }, Levels{ 7, 6, 3 }), 0);
	// Never down on hard
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_HARD, Levels{ 2 }, Levels{ 7, 6, 3 }), 0);
}

TEST(UBEnemyStrength, noShiftWithoutEnemies)
{
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_EASY, Levels{ 1 }, Levels{}), 0);
	EXPECT_EQ(UB::ExpLevelShift(DIF_LEVEL_HARD, Levels{ 9 }, Levels{}), 0);
}

TEST(UBEnemyStrength, shiftedExpLevelKeepsItsBounds)
{
	EXPECT_EQ(UB::ShiftedExpLevel(5, -2), 3);
	EXPECT_EQ(UB::ShiftedExpLevel(5, 1), 6);
	EXPECT_EQ(UB::ShiftedExpLevel(10, 1), 10);
	EXPECT_EQ(UB::ShiftedExpLevel(9, 2), 10);
	EXPECT_EQ(UB::ShiftedExpLevel(1, -2), 1);
	EXPECT_EQ(UB::ShiftedExpLevel(2, -2), 1);
	// Who was above 2 stays at 2 at least
	EXPECT_EQ(UB::ShiftedExpLevel(3, -2), 2);
	EXPECT_EQ(UB::ShiftedExpLevel(4, -2), 2);
	EXPECT_EQ(UB::ShiftedExpLevel(2, -1), 1);
	EXPECT_EQ(UB::ShiftedExpLevel(3, -1), 2);
}
