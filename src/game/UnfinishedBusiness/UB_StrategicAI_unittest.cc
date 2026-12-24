#include "gtest/gtest.h"

#include "Game_Clock.h"
#include "GameSettings.h"
#include "SaveLoadGameStates.h"
#include "Strategic.h"
#include "Strategic_Movement.h"
#include "UB_Campaign.h"
#include "UB_StrategicAI.h"

#include <array>
#include <functional>
#include <vector>

using UB::AttackDecision;

static SGPSector const H7(7, 8);
static SGPSector const H8(8, 8);
static SGPSector const H9(9, 8);
static SGPSector const H11(11, 8);

static size_t IndexOf(SGPSector const& sector)
{
	auto const rules = UB::AttackRules();
	for (size_t i = 0; i < rules.size(); ++i)
	{
		if (rules[i].sector == sector) return i;
	}
	ADD_FAILURE() << "no rule for " << sector.AsShortString().c_str();
	return 0;
}

/** A roll of Random(120) that always gives n */
static std::function<UINT32()> Roll(UINT32 const n)
{
	return [n] { return n; };
}

TEST(UBStrategicAI, rulesAreThoseOfTheOriginal)
{
	struct { char const* sector; INT8 z; std::array<int, 4> numbers; } const expected[] = {
		// base, random, increase, minimum
		{ "H7",  0, { 2, 2,  3,  0 } },
		{ "H8",  0, { 2, 2,  3,  5 } },
		{ "H9",  0, { 4, 3,  1, 15 } },
		{ "I9",  0, { 2, 2,  7,  0 } },
		{ "H10", 0, { 2, 2,  7,  0 } },
		{ "I10", 0, { 2, 3, 10,  0 } },
		{ "I11", 0, { 0, 0,  0, 20 } },
		{ "J11", 0, { 3, 2,  3,  0 } },
		{ "I12", 0, { 3, 2,  3,  0 } },
		{ "J12", 0, { 3, 2,  3,  0 } },
		{ "I13", 0, { 2, 2,  1,  0 } },
		{ "J13", 0, { 4, 3,  1, 15 } },
		{ "I13", 1, { 0, 0,  0,  0 } },
		{ "J13", 1, { 0, 0,  0,  0 } },
		{ "J14", 1, { 0, 0,  0,  0 } },
		{ "K14", 1, { 0, 0,  0,  0 } },
		{ "K15", 0, { 6, 3,  2,  0 } },
		{ "K15", 1, { 5, 3,  2,  0 } },
		{ "K15", 2, { 6, 4,  2,  0 } },
		{ "L15", 2, { 5, 3,  1,  0 } },
		{ "L15", 3, { 0, 0,  0,  0 } },
	};
	auto const rules = UB::AttackRules();
	auto const order = UB::CampaignOrder();
	ASSERT_EQ(rules.size(), std::size(expected));
	ASSERT_EQ(rules.size(), order.size());
	for (size_t i = 0; i < rules.size(); ++i)
	{
		auto const& r = rules[i];
		EXPECT_EQ(r.sector, SGPSector::FromShortString(expected[i].sector, expected[i].z));
		EXPECT_EQ(r.sector, order[i]);
		std::array<int, 4> const numbers{ r.base, r.random, r.increase, r.minimum };
		EXPECT_EQ(numbers, expected[i].numbers) << expected[i].sector << "-" << int(expected[i].z);
	}
}

TEST(UBStrategicAI, checksComeSoonerOnHigherDifficulty)
{
	EXPECT_EQ(UB::MinutesBetweenChecks(1), 300u);
	EXPECT_EQ(UB::MinutesBetweenChecks(2), 180u);
	EXPECT_EQ(UB::MinutesBetweenChecks(3), 120u);
}

TEST(UBStrategicAI, attackersComeAsInTheOriginal)
{
	struct { char const* sector; UINT8 direction; GridNo gridno; } const expected[] = {
		{ "H7",  INSERTION_CODE_EAST,  17522 },
		{ "H8",  INSERTION_CODE_EAST,  17522 },
		{ "H9",  INSERTION_CODE_EAST,  17522 },
		{ "H10", INSERTION_CODE_SOUTH, NOWHERE },
		{ "I10", INSERTION_CODE_EAST,  17522 },
		{ "I13", INSERTION_CODE_SOUTH, NOWHERE },
		{ "J13", INSERTION_CODE_SOUTH, 20741 },
		{ "K15", INSERTION_CODE_EAST,  7277 },
	};
	for (auto const& e : expected)
	{
		SGPSector const sector = SGPSector::FromShortString(e.sector);
		UB::AttackApproach const approach = UB::ApproachOf(IndexOf(sector), {});
		EXPECT_EQ(approach.direction, e.direction) << e.sector;
		EXPECT_EQ(approach.gridno, e.gridno) << e.sector;
		// From the neighbour in that direction
		SGPSector const from = e.direction == INSERTION_CODE_SOUTH ?
			SGPSector(sector.x, sector.y + 1) : SGPSector(sector.x + 1, sector.y);
		EXPECT_EQ(approach.from, from) << e.sector;
	}
}

TEST(UBStrategicAI, attackersComeToATileUndergroundAsInTheOriginal)
{
	SGPSector const K15(15, 11);
	struct { SGPSector sector; GridNo gridno; SGPSector from; } const expected[] = {
		// From above while the player does not own K15
		{ SGPSector(15, 11, 1), 11443, SGPSector(15, 11, 2) },
		{ SGPSector(15, 11, 2), 19312, SGPSector(15, 12, 2) },
		{ SGPSector(15, 12, 2), 17522, SGPSector(15, 12, 3) },
	};
	for (auto const& e : expected)
	{
		UB::AttackApproach const approach = UB::ApproachOf(IndexOf(e.sector), { H7 });
		EXPECT_EQ(approach.direction, INSERTION_CODE_GRIDNO) << e.sector.AsShortString().c_str();
		EXPECT_EQ(approach.gridno, e.gridno) << e.sector.AsShortString().c_str();
		EXPECT_EQ(approach.from, e.from) << e.sector.AsShortString().c_str();
	}
	// From below to the big door once the player owns K15
	size_t const k15_1 = IndexOf(SGPSector(15, 11, 1));
	EXPECT_EQ(UB::ApproachOf(k15_1, { H7, K15 }).gridno, 11739);
	EXPECT_EQ(UB::ApproachOf(k15_1, { K15, SGPSector(15, 11, 1) }).gridno, 11739);
	EXPECT_EQ(UB::ApproachOf(k15_1, { SGPSector(15, 11, 1) }).gridno, 11443);
}

TEST(UBStrategicAI, theFurthestSectorOnTheSurfaceIsAttacked)
{
	EXPECT_EQ(UB::AttackTarget({}), std::nullopt);

	auto const order = UB::CampaignOrder();
	std::vector<SGPSector> owned;
	// H7 to J13 are on the surface
	for (size_t i = 0; i < 12; ++i)
	{
		owned.push_back(order[i]);
		EXPECT_EQ(UB::AttackTarget(owned), i) << order[i].AsShortString().c_str();
		// The order of the list doesn't matter
		EXPECT_EQ(UB::AttackTarget({ order[i], H7 }), i);
	}
	EXPECT_EQ(UB::AttackTarget({ H11 }), std::nullopt);
	EXPECT_EQ(UB::AttackTarget({ H7, H11 }), 0u);
}

TEST(UBStrategicAI, theFurthestSectorUndergroundIsAttacked)
{
	auto const order = UB::CampaignOrder();
	std::vector<SGPSector> owned;
	for (size_t i = 0; i < order.size(); ++i)
	{
		owned.push_back(order[i]);
		EXPECT_EQ(UB::AttackTarget(owned), i) << order[i].AsShortString().c_str();
	}
	// Owning a sector underground doesn't stop the attacks
	EXPECT_EQ(UB::AttackTarget({ H7, SGPSector(13, 9, 1) }), IndexOf(SGPSector(13, 9, 1)));
	EXPECT_EQ(UB::AttackTarget({ H7, SGPSector(15, 11) }), IndexOf(SGPSector(15, 11)));
	EXPECT_EQ(UB::AttackTarget({ SGPSector(15, 11), SGPSector(14, 11, 1) }), IndexOf(SGPSector(15, 11)));
	EXPECT_EQ(UB::AttackTarget({ H7, SGPSector(15, 11), SGPSector(15, 11, 1) }), IndexOf(SGPSector(15, 11, 1)));
	EXPECT_EQ(UB::AttackTarget({ SGPSector(15, 11, 2), SGPSector(15, 11, 1) }), IndexOf(SGPSector(15, 11, 2)));
	EXPECT_EQ(UB::AttackTarget({ H7, SGPSector(15, 12, 2) }), IndexOf(SGPSector(15, 12, 2)));
}

TEST(UBStrategicAI, theComplexIsAttackedAsInTheOriginal)
{
	struct { SGPSector sector; UINT8 base; UINT8 random; UINT8 increase; } const expected[] = {
		{ SGPSector(15, 11, 1), 5, 3, 2 },
		{ SGPSector(15, 11, 2), 6, 4, 2 },
		{ SGPSector(15, 12, 2), 5, 3, 1 },
	};
	for (auto const& e : expected)
	{
		size_t const i = IndexOf(e.sector);
		ASSERT_EQ(UB::AttackTarget({ H7, e.sector }), i);
		UB::AttackRule const& rule = UB::AttackRules()[i];
		EXPECT_EQ(rule.base, e.base);
		EXPECT_EQ(rule.random, e.random);
		EXPECT_EQ(rule.increase, e.increase);
		UB::AttackState state;
		UB::AttackDecision decision = AttackDecision::NotYet;
		for (int check = 0; check < 60 && decision == AttackDecision::NotYet; ++check)
		{
			decision = UB::RaiseAttackChance(state, i, Roll(0));
		}
		EXPECT_EQ(decision, AttackDecision::Attack) << e.sector.AsShortString().c_str();
	}
}

TEST(UBStrategicAI, theTunnelsAndTheLastLevelAreNeverAttacked)
{
	for (SGPSector const& sector : { SGPSector(14, 10, 1), SGPSector(14, 11, 1), SGPSector(15, 12, 3) })
	{
		size_t const i = IndexOf(sector);
		ASSERT_EQ(UB::AttackTarget({ H7, sector }), i);
		UB::AttackState state;
		for (int check = 0; check < 100; ++check)
		{
			EXPECT_EQ(UB::RaiseAttackChance(state, i, Roll(0)), AttackDecision::NotYet) << sector.AsShortString().c_str();
		}
	}
}

TEST(UBStrategicAI, theChanceGrowsUpToItsMaximum)
{
	size_t const i10 = IndexOf(SGPSector(10, 9));
	UB::AttackState state;
	for (int expected : { 10, 20, 30, 40, 50, 60, 60 })
	{
		EXPECT_EQ(UB::RaiseAttackChance(state, i10, Roll(119)), AttackDecision::NotYet);
		EXPECT_EQ(state.chance[i10], expected);
	}
	// Other sectors don't change
	EXPECT_EQ(state.chance[i10 - 1], 0);
}

TEST(UBStrategicAI, noAttackUntilTheChanceIsAboveTheMinimum)
{
	size_t const h9 = IndexOf(H9);
	UB::AttackState state;
	for (int chance = 1; chance <= 15; ++chance)
	{
		EXPECT_EQ(UB::RaiseAttackChance(state, h9, Roll(0)), AttackDecision::NotYet);
		EXPECT_EQ(state.chance[h9], chance);
	}
	EXPECT_EQ(UB::RaiseAttackChance(state, h9, Roll(0)), AttackDecision::Attack);
}

TEST(UBStrategicAI, noRollUntilTheChanceIsAboveTheMinimum)
{
	// SAI.c 2098-2107: the original rolls only after the minimum test
	int rolls = 0;
	auto const roll = [&] { ++rolls; return UINT32(0); };
	size_t const h9 = IndexOf(H9);
	UB::AttackState state;
	for (int chance = 1; chance <= 15; ++chance)
	{
		EXPECT_EQ(UB::RaiseAttackChance(state, h9, roll), AttackDecision::NotYet);
	}
	EXPECT_EQ(rolls, 0);
	EXPECT_EQ(UB::RaiseAttackChance(state, h9, roll), AttackDecision::Attack);
	EXPECT_EQ(rolls, 1);

	// Underground sectors without chance never roll
	size_t const k14_1 = IndexOf(SGPSector(14, 11, 1));
	for (int check = 0; check < 10; ++check)
	{
		EXPECT_EQ(UB::RaiseAttackChance(state, k14_1, roll), AttackDecision::NotYet);
	}
	EXPECT_EQ(rolls, 1);
}

TEST(UBStrategicAI, theRollMustBeBelowTheChance)
{
	size_t const i10 = IndexOf(SGPSector(10, 9));
	UB::AttackState state;
	EXPECT_EQ(UB::RaiseAttackChance(state, i10, Roll(10)), AttackDecision::NotYet);
	EXPECT_EQ(UB::RaiseAttackChance(state, i10, Roll(19)), AttackDecision::Attack);
	EXPECT_EQ(state.chance[i10], 0);
}

TEST(UBStrategicAI, sectorWithoutChanceIsNeverAttacked)
{
	size_t const i11 = IndexOf(SGPSector(11, 9));
	UB::AttackState state;
	for (int i = 0; i < 100; ++i)
	{
		EXPECT_EQ(UB::RaiseAttackChance(state, i11, Roll(0)), AttackDecision::NotYet);
	}
	EXPECT_EQ(state.chance[i11], 0);
}

TEST(UBStrategicAI, noSecondAttackWhileOneIsOnItsWay)
{
	size_t const h8 = IndexOf(H8);
	UB::AttackState state;
	state.chance[h8] = 30;
	state.en_route[h8] = true;
	state.counter = 4;
	EXPECT_EQ(UB::RaiseAttackChance(state, h8, Roll(0)), AttackDecision::NoAttack);
	EXPECT_EQ(state.chance[h8], 33);
	EXPECT_EQ(state.counter, 4u);
	EXPECT_EQ(state.last_target, 0u);
}

TEST(UBStrategicAI, attacksOnTheSameSectorCount)
{
	size_t const h8 = IndexOf(H8);
	UB::AttackState state;
	state.chance[h8] = 30;
	EXPECT_EQ(UB::RaiseAttackChance(state, h8, Roll(0)), AttackDecision::Attack);
	EXPECT_EQ(state.last_target, h8);
	EXPECT_EQ(state.counter, 0u);

	for (UINT32 expected : { 1, 2 })
	{
		state.chance[h8] = 30;
		EXPECT_EQ(UB::RaiseAttackChance(state, h8, Roll(0)), AttackDecision::Attack);
		EXPECT_EQ(state.counter, expected);
	}

	// The first target is H7
	UB::AttackState start;
	start.chance[0] = 30;
	EXPECT_EQ(UB::RaiseAttackChance(start, 0, Roll(0)), AttackDecision::Attack);
	EXPECT_EQ(start.counter, 1u);
}

TEST(UBStrategicAI, attacksGrowWithTheCounter)
{
	UB::AttackRule const& h9 = UB::AttackRules()[IndexOf(H9)];
	// 4 + Random(3)
	EXPECT_EQ(UB::AttackSize(h9, 0, 0), 4);
	EXPECT_EQ(UB::AttackSize(h9, 0, 2), 6);
	// 6 + Random(7)
	EXPECT_EQ(UB::AttackSize(h9, 2, 0), 6);
	EXPECT_EQ(UB::AttackSize(h9, 2, 6), 12);
	// Never more than a team
	EXPECT_EQ(UB::AttackSize(h9, 10, 30), 20);
}

class UBAttackState : public testing::Test
{
protected:
	void SetUp() override
	{
		g_gameStates.Clear();
		clock = guiGameClock;
	}
	void TearDown() override
	{
		g_gameStates.Clear();
		guiGameClock = clock;
	}
	UINT32 clock = 0;
};

TEST_F(UBAttackState, isSavedInTheGameStates)
{
	EXPECT_EQ(UB::LoadAttackState(), UB::AttackState{});

	UB::AttackState state;
	state.chance[3] = 17;
	state.chance[20] = 60;
	state.en_route[5] = true;
	state.last_battle = 2000;
	state.last_check = 2100;
	state.last_target = 7;
	state.counter = 3;
	state.seek = 11;
	state.gridno = 17522;
	UB::SaveAttackState(state);

	ST::string const saved = g_gameStates.Serialize();
	g_gameStates.Clear();
	g_gameStates.Deserialize(saved);
	EXPECT_EQ(UB::LoadAttackState(), state);

	state.seek.reset();
	UB::SaveAttackState(state);
	EXPECT_EQ(UB::LoadAttackState(), state);
}

TEST_F(UBAttackState, newGameWaitsForTheMorningOfTheFirstDay)
{
	UB::AttackState old;
	old.chance[1] = 20;
	old.counter = 2;
	UB::SaveAttackState(old);

	UB::InitAttackState();
	UB::AttackState expected;
	// Day 1, 7:00
	expected.last_battle = 1860;
	expected.last_check = 1860;
	EXPECT_EQ(UB::LoadAttackState(), expected);
}

TEST_F(UBAttackState, changeOfOwnerResetsTheChances)
{
	UB::AttackState state;
	state.chance[1] = 21;
	state.chance[2] = 7;
	state.last_battle = 100;
	state.last_check = 200;
	state.counter = 2;
	state.seek = 1;
	state.gridno = 17522;
	UB::SaveAttackState(state);

	guiGameClock = 3000 * 60;
	UB::NoteOwnerChanged(H8, false);
	UB::AttackState expected = state;
	// Halved while the enemies should seek the mercs
	expected.chance[1] = 10;
	expected.chance[2] = 3;
	expected.last_battle = 3000;
	expected.last_check = 3000;
	expected.seek.reset();
	expected.gridno = NOWHERE;
	EXPECT_EQ(UB::LoadAttackState(), expected);

	// Otherwise they start again
	guiGameClock = 3100 * 60;
	UB::NoteOwnerChanged(H8, false);
	expected.chance = {};
	expected.last_battle = 3100;
	expected.last_check = 3100;
	EXPECT_EQ(UB::LoadAttackState(), expected);
}

TEST_F(UBAttackState, sectorsOfTheCampaignWithEnemiesDoNotCount)
{
	UB::AttackState state;
	state.chance[1] = 21;
	state.last_battle = 100;
	state.last_check = 200;
	UB::SaveAttackState(state);

	guiGameClock = 3000 * 60;
	UB::NoteOwnerChanged(H8, true);
	EXPECT_EQ(UB::LoadAttackState(), state);

	// Other sectors always do
	UB::NoteOwnerChanged(H11, true);
	UB::AttackState expected;
	expected.last_battle = 3000;
	expected.last_check = 3000;
	EXPECT_EQ(UB::LoadAttackState(), expected);
}

TEST_F(UBAttackState, enemiesSeekOnlyInTheAttackedSector)
{
	EXPECT_FALSE(UB::ShouldEnemiesSeek(H8));

	UB::AttackState state;
	state.seek = IndexOf(H8);
	UB::SaveAttackState(state);
	EXPECT_TRUE(UB::ShouldEnemiesSeek(H8));
	EXPECT_FALSE(UB::ShouldEnemiesSeek(H9));
	EXPECT_FALSE(UB::ShouldEnemiesSeek(SGPSector(8, 8, 1)));
}

TEST_F(UBAttackState, arrivalAllowsTheNextAttack)
{
	UB::AttackState state;
	state.en_route[IndexOf(H8)] = true;
	state.en_route[IndexOf(H9)] = true;
	UB::SaveAttackState(state);

	GROUP group{};
	group.ubSector = H8;
	group.ubMoveType = ONE_WAY;
	UB::OnAttackersArrived(group);
	state.en_route[IndexOf(H8)] = false;
	EXPECT_EQ(UB::LoadAttackState(), state);

	// Mercs are no attackers
	group.ubSector = H9;
	group.fPlayer = TRUE;
	UB::OnAttackersArrived(group);
	EXPECT_EQ(UB::LoadAttackState(), state);
}

TEST(UBStrategicAI, tunnelEnemiesAsInTheOriginal)
{
	using UB::EnemyCounts;
	SGPSector const j14(14, 10, 1);
	SGPSector const k14(14, 11, 1);
	for (int i = 0; i != 100; ++i)
	{
		// The first tunnel sector: admins, troops, elites
		EXPECT_EQ(UB::TunnelEnemies(j14, DIF_LEVEL_EASY),   (EnemyCounts{ 0, 6, 0 }));
		EXPECT_EQ(UB::TunnelEnemies(j14, DIF_LEVEL_MEDIUM), (EnemyCounts{ 0, 6, 1 }));
		EXPECT_EQ(UB::TunnelEnemies(j14, DIF_LEVEL_HARD),   (EnemyCounts{ 0, 4, 4 }));

		// The second one: base + Random(n)
		EnemyCounts const easy = UB::TunnelEnemies(k14, DIF_LEVEL_EASY);
		EXPECT_EQ(easy.admins, 0);
		EXPECT_TRUE(7 <= easy.troops && easy.troops < 9) << int(easy.troops);
		EXPECT_EQ(easy.elites, 0);
		EnemyCounts const medium = UB::TunnelEnemies(k14, DIF_LEVEL_MEDIUM);
		EXPECT_EQ(medium.admins, 0);
		EXPECT_TRUE(6 <= medium.troops && medium.troops < 8) << int(medium.troops);
		EXPECT_TRUE(2 <= medium.elites && medium.elites < 4) << int(medium.elites);
		EnemyCounts const hard = UB::TunnelEnemies(k14, DIF_LEVEL_HARD);
		EXPECT_EQ(hard.admins, 0);
		EXPECT_EQ(hard.troops, 6);
		EXPECT_TRUE(4 <= hard.elites && hard.elites < 7) << int(hard.elites);
	}
	EXPECT_EQ((EnemyCounts{ 1, 2, 3 }).Total(), 6);
}

TEST(UBStrategicAI, noAutoresolveWhereThePlayerAttacks)
{
	// PATCH108: the attacking group is the player's
	EXPECT_TRUE(UB::IsAutoResolveForbidden(H9, true));
	EXPECT_FALSE(UB::IsAutoResolveForbidden(H9, false));
	EXPECT_TRUE(UB::IsAutoResolveForbidden(SGPSector(15, 11), false));
	EXPECT_TRUE(UB::IsAutoResolveForbidden(SGPSector(15, 11, 1), false));
}

TEST(UBStrategicAI, noRetreatAndNoAutoresolveWhereTheOriginalForbidsThem)
{
	// PATCH109: underground and in K15 neither, in H7 no retreat
	SGPSector const k15(15, 11);
	for (SGPSector const& s : { SGPSector(15, 11, 1), SGPSector(15, 11, 2), SGPSector(15, 12, 2), SGPSector(14, 10, 1),
		SGPSector(9, 10, 1), k15 })
	{
		EXPECT_TRUE(UB::IsRetreatForbidden(s)) << s.AsShortString().c_str() << int(s.z);
		EXPECT_TRUE(UB::IsAutoResolveForbidden(s, false)) << s.AsShortString().c_str() << int(s.z);
	}
	EXPECT_TRUE(UB::IsRetreatForbidden(H7));
	EXPECT_FALSE(UB::IsAutoResolveForbidden(H7, false));
	for (SGPSector const& s : { H8, H9, H11, SGPSector(15, 12), SGPSector(14, 11) })
	{
		EXPECT_FALSE(UB::IsRetreatForbidden(s)) << s.AsShortString().c_str();
		EXPECT_FALSE(UB::IsAutoResolveForbidden(s, false)) << s.AsShortString().c_str();
	}
}
