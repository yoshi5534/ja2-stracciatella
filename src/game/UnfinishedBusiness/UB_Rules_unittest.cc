#include "gtest/gtest.h"

#include "Item_Types.h"
#include "Morale.h"
#include "Overhead_Types.h"
#include "UB_MainQuest.h"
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

TEST(UBRules, civiliansHaveFourBodiesAndNoKids)
{
	EXPECT_EQ(UB::RandomCivBodyType(0), FATCIV);
	EXPECT_EQ(UB::RandomCivBodyType(19), FATCIV);
	EXPECT_EQ(UB::RandomCivBodyType(20), MANCIV);
	EXPECT_EQ(UB::RandomCivBodyType(59), MANCIV);
	EXPECT_EQ(UB::RandomCivBodyType(60), MINICIV);
	EXPECT_EQ(UB::RandomCivBodyType(79), MINICIV);
	EXPECT_EQ(UB::RandomCivBodyType(80), DRESSCIV);
	EXPECT_EQ(UB::RandomCivBodyType(99), DRESSCIV);
}

TEST(UBRules, neutralCiviliansAreNoEnemies)
{
	EXPECT_EQ(UB::CivQuoteForCivilian(true, REGMALE, true), UB::CIV_QUOTE_NOT_ENEMY);
	EXPECT_EQ(UB::CIV_QUOTE_NOT_ENEMY, 43);
}

TEST(UBRules, hostileCiviliansWithASoldiersBodyCanFight)
{
	EXPECT_EQ(UB::CivQuoteForCivilian(false, REGMALE, false), UB::CIV_QUOTE_ENEMY_CAN_FIGHT);
	EXPECT_EQ(UB::CivQuoteForCivilian(false, BIGMALE, true), UB::CIV_QUOTE_ENEMY_CAN_FIGHT);
	EXPECT_EQ(UB::CIV_QUOTE_ENEMY_CAN_FIGHT, 40);
}

TEST(UBRules, otherHostileCiviliansAreHurtOrHostile)
{
	EXPECT_EQ(UB::CivQuoteForCivilian(false, MANCIV, true), UB::CIV_QUOTE_HURT);
	EXPECT_EQ(UB::CivQuoteForCivilian(false, FATCIV, false), UB::CIV_QUOTE_ENEMY_GENERIC);
	EXPECT_EQ(UB::CIV_QUOTE_HURT, 42);
	EXPECT_EQ(UB::CIV_QUOTE_ENEMY_GENERIC, 41);
}

TEST(UBRules, quotesOfTheCiviliansHaveFourteenEntries)
{
	EXPECT_EQ(UB::CivQuoteEntries(40, 3), 14);
	EXPECT_EQ(UB::CivQuoteEntries(43, 3), 14);
	EXPECT_EQ(UB::CivQuoteEntries(39, 3), 3);
}

TEST(UBRules, fanSoundsWhereItRuns)
{
	EXPECT_EQ(UB::FanSoundGridNo({ 13, 10, 0 }, UB::FanState::Running), std::optional<GridNo>(10979));
	EXPECT_EQ(UB::FanSoundGridNo({ 14, 10, 1 }, UB::FanState::Running), std::optional<GridNo>(19749));
	// The fan in J13 runs again once nobody is there, as in the original
	EXPECT_EQ(UB::FanSoundGridNo({ 14, 10, 1 }, UB::FanState::Stopped), std::optional<GridNo>(19749));
}

TEST(UBRules, fanIsSilentWhenStoppedInJ13OrBlownUpAndElsewhere)
{
	EXPECT_EQ(UB::FanSoundGridNo({ 13, 10, 0 }, UB::FanState::Stopped), std::nullopt);
	EXPECT_EQ(UB::FanSoundGridNo({ 13, 10, 0 }, UB::FanState::BlownUp), std::nullopt);
	EXPECT_EQ(UB::FanSoundGridNo({ 14, 10, 1 }, UB::FanState::BlownUp), std::nullopt);
	EXPECT_EQ(UB::FanSoundGridNo({ 7, 8, 0 }, UB::FanState::Running), std::nullopt);
	EXPECT_EQ(UB::FanSoundGridNo({ 13, 10, 1 }, UB::FanState::Running), std::nullopt);
}
