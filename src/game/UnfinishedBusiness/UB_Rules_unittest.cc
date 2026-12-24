#include "gtest/gtest.h"

#include "Item_Types.h"
#include "Morale.h"
#include "Overhead_Types.h"
#include "UB_Rules.h"

using UB::MoraleCondition;
using UB::MoveTendency;

TEST(UBRules, killedCivilianCostsOneMorale)
{
	EXPECT_EQ(UB::MoraleChange(MORALE_KILLED_CIVILIAN, -5), -1);
}

TEST(UBRules, otherMoraleEventsKeepTheirChange)
{
	EXPECT_EQ(UB::MoraleChange(MORALE_BATTLE_WON, 4), 4);
	EXPECT_EQ(UB::MoraleChange(MORALE_TOWN_LOST, -5), -5);
}

TEST(UBRules, camouflageWearsOffByThreePerHour)
{
	EXPECT_EQ(UB::CAMO_DECAY_PER_HOUR, 3);
}

TEST(UBRules, notUnderFireRaisesTheMorale)
{
	EXPECT_EQ(UB::AdjustAIMorale(MORALE_NORMAL, MoraleCondition{ false, false, 50, 50 }), MORALE_CONFIDENT);
}

TEST(UBRules, shockLowersTheMorale)
{
	EXPECT_EQ(UB::AdjustAIMorale(MORALE_NORMAL, MoraleCondition{ true, true, 50, 50 }), MORALE_WORRIED);
}

TEST(UBRules, fullBreathAndLifeRaiseTheMorale)
{
	EXPECT_EQ(UB::AdjustAIMorale(MORALE_NORMAL, MoraleCondition{ true, false, 80, 80 }), MORALE_FEARLESS);
}

TEST(UBRules, lifeBelow28MakesWorriedAtBest)
{
	EXPECT_EQ(UB::AdjustAIMorale(MORALE_FEARLESS, MoraleCondition{ false, false, 80, 27 }), MORALE_WORRIED);
}

TEST(UBRules, lowBreathAndLifeGoBelowTheCategories)
{
	EXPECT_EQ(UB::AdjustAIMorale(MORALE_NORMAL, MoraleCondition{ true, false, 5, 27 }), MORALE_NORMAL - 2 - 2);
}

TEST(UBRules, hopelessSoldiersHideWithTwo)
{
	MoveTendency t{ 0, 0, 0, 0 };
	UB::ApplyRedMoraleTendency(MORALE_HOPELESS, t);
	EXPECT_EQ(t, (MoveTendency{ -99, -99, 2, -99 }));
}

TEST(UBRules, worriedSoldiersSeekLessAndHideMore)
{
	MoveTendency t{ 1, 1, 1, 1 };
	UB::ApplyRedMoraleTendency(MORALE_WORRIED, t);
	EXPECT_EQ(t, (MoveTendency{ -1, 1, 3, 2 }));
}

TEST(UBRules, otherMoraleTendenciesAreThoseOfJA2)
{
	MoveTendency t{ 1, 1, 1, 1 };
	UB::ApplyRedMoraleTendency(MORALE_NORMAL, t);
	EXPECT_EQ(t, (MoveTendency{ 1, 1, 1, 1 }));
	UB::ApplyRedMoraleTendency(MORALE_CONFIDENT, t);
	EXPECT_EQ(t, (MoveTendency{ 2, 1, 0, 1 }));
	UB::ApplyRedMoraleTendency(MORALE_FEARLESS, t);
	EXPECT_EQ(t, (MoveTendency{ 3, 1, -1, 1 }));
}

TEST(UBRules, bothRocksAreRocks)
{
	EXPECT_TRUE(UB::IsRock(ROCK));
	EXPECT_TRUE(UB::IsRock(ROCK2));
	EXPECT_FALSE(UB::IsRock(STUN_GRENADE));
}

TEST(UBRules, civiliansThrowRocksFromAfar)
{
	EXPECT_EQ(UB::CivRockThrowDamage(4), 10);
	EXPECT_EQ(UB::CivRockThrowDamage(5), 100);
}
