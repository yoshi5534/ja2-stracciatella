#include "gtest/gtest.h"

#include "Campaign_Types.h"
#include "Game_Clock.h"
#include "SaveLoadGameStates.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "UB_Campaign.h"
#include "UB_StrategicAI.h"

#include <array>
#include <vector>

static SGPSector const H7(7, 8);
static SGPSector const H8(8, 8);
static SGPSector const H10(10, 8);
static SGPSector const H11(11, 8);
static SGPSector const I9(9, 9);
static SGPSector const K15_1(15, 11, 1);
static SGPSector const L15_3(15, 12, 3);

TEST(UBCampaign, surfaceEnemiesAreThoseOfTheOriginal)
{
	struct Expected
	{
		char const* sector;
		/** Base and random for admins, troops and elites on easy, medium and hard */
		std::array<int, 18> numbers;
	};
	Expected const expected[] = {
		//          easy                  medium                hard
		{ "H7",  { 0, 0,  0, 0, 0, 0,   0, 0,  0, 0, 0, 0,   0, 0,  0, 0, 0, 0 } },
		{ "H8",  { 0, 0,  6, 4, 0, 0,   0, 0, 13, 3, 0, 0,   0, 0, 16, 6, 2, 2 } },
		{ "H9",  { 0, 0, 10, 5, 1, 0,   0, 0, 16, 4, 1, 0,   0, 0, 19, 4, 3, 2 } },
		{ "H10", { 0, 0,  6, 5, 0, 0,   0, 0,  9, 3, 0, 0,   0, 0, 10, 4, 2, 4 } },
		{ "H11", { 1, 2,  6, 3, 0, 0,   0, 0,  8, 3, 2, 2,   0, 0, 10, 4, 4, 3 } },
		{ "I9",  { 0, 0,  6, 5, 0, 0,   0, 0,  9, 4, 0, 0,   0, 0, 10, 4, 2, 4 } },
		{ "I10", { 0, 0, 13, 6, 0, 0,   0, 0, 16, 4, 1, 3,   0, 0, 14, 4, 5, 3 } },
		{ "I11", { 0, 0, 14, 7, 0, 0,   0, 0, 16, 5, 2, 2,   0, 0, 14, 4, 5, 4 } },
		{ "I12", { 0, 0,  8, 6, 0, 0,   0, 0, 12, 5, 2, 2,   0, 0, 12, 6, 3, 2 } },
		{ "I13", { 0, 0,  0, 0, 0, 0,   0, 0,  0, 0, 0, 0,   0, 0,  0, 0, 0, 0 } },
		{ "J11", { 0, 0, 10, 6, 0, 0,   0, 0, 10, 3, 3, 2,   0, 0, 11, 5, 6, 3 } },
		{ "J12", { 0, 0, 12, 4, 0, 0,   0, 0, 10, 4, 1, 2,   0, 0, 11, 3, 3, 2 } },
		{ "J13", { 0, 0, 15, 6, 1, 0,   0, 0, 16, 5, 5, 2,   0, 0, 18, 4, 6, 3 } },
		{ "K15", { 0, 0, 14, 5, 0, 0,   0, 0, 18, 3, 4, 2,   0, 0, 17, 3, 8, 2 } },
	};

	auto const enemies = UB::SurfaceEnemies();
	ASSERT_EQ(enemies.size(), std::size(expected));
	for (size_t i = 0; i < enemies.size(); ++i)
	{
		auto const& e = enemies[i];
		EXPECT_EQ(e.sector, SGPSector::FromShortString(expected[i].sector));
		std::array<int, 18> numbers;
		size_t n = 0;
		for (size_t d = 0; d < 3; ++d)
		{
			for (auto const& range : { e.admins[d], e.troops[d], e.elites[d] })
			{
				numbers[n++] = range.base;
				numbers[n++] = range.random;
			}
		}
		EXPECT_EQ(numbers, expected[i].numbers) << expected[i].sector;
	}
}

TEST(UBCampaign, lastOwnedSectorDecidesTheProgress)
{
	EXPECT_EQ(UB::ProgressFor({}), 50);
	EXPECT_EQ(UB::ProgressFor({H7}), 44);
	// H10 comes after I9
	EXPECT_EQ(UB::ProgressFor({H7, H8, I9, H10}), 58);
	EXPECT_EQ(UB::ProgressFor({H10, I9, H8, H7}), 58);
	// H11 doesn't count
	EXPECT_EQ(UB::ProgressFor({H7, H11}), 44);
	EXPECT_EQ(UB::ProgressFor({H7, L15_3}), 100);
}

TEST(UBCampaign, everySectorOfTheCampaignHasItsProgress)
{
	struct { char const* sector; INT8 z; int progress; } const expected[] = {
		{ "H7",  0, 44 }, { "H8",  0, 45 }, { "H9",  0, 55 }, { "I9",  0, 60 }, { "H10", 0, 58 },
		{ "I10", 0, 63 }, { "I11", 0, 65 }, { "J11", 0, 70 }, { "I12", 0, 68 }, { "J12", 0, 70 },
		{ "I13", 0, 70 }, { "J13", 0, 75 }, { "I13", 1, 72 }, { "J13", 1, 75 }, { "J14", 1, 80 },
		{ "K14", 1, 82 }, { "K15", 0, 90 }, { "K15", 1, 85 }, { "K15", 2, 95 }, { "L15", 2, 98 },
		{ "L15", 3, 100 },
	};
	auto const order = UB::CampaignOrder();
	ASSERT_EQ(order.size(), std::size(expected));
	std::vector<SGPSector> owned;
	for (size_t i = 0; i < order.size(); ++i)
	{
		EXPECT_EQ(order[i], SGPSector::FromShortString(expected[i].sector, expected[i].z));
		owned.push_back(order[i]);
		EXPECT_EQ(UB::ProgressFor(owned), expected[i].progress) << expected[i].sector << "-" << int(expected[i].z);
	}
}

class UBOwnedSectors : public testing::Test
{
protected:
	void SetUp() override
	{
		g_gameStates.Clear();
		SectorInfo[H8.AsByte()] = SECTORINFO{};
	}
	void TearDown() override { SetUp(); }
};

TEST_F(UBOwnedSectors, areRememberedInTheGameStates)
{
	EXPECT_TRUE(UB::OwnedSectors().empty());
	EXPECT_EQ(UB::CampaignProgress(), 50);

	for (SGPSector const& sector : {K15_1, H7, H8, H8}) UB::SetSectorOwned(sector, true);
	EXPECT_EQ(UB::OwnedSectors(), (std::vector<SGPSector>{H7, H8, K15_1}));
	EXPECT_EQ(UB::CampaignProgress(), 85);

	ST::string const saved = g_gameStates.Serialize();
	g_gameStates.Clear();
	g_gameStates.Deserialize(saved);
	EXPECT_EQ(UB::OwnedSectors(), (std::vector<SGPSector>{H7, H8, K15_1}));

	UB::SetSectorOwned(K15_1, false);
	EXPECT_EQ(UB::OwnedSectors(), (std::vector<SGPSector>{H7, H8}));
	EXPECT_EQ(UB::CampaignProgress(), 45);
}

TEST_F(UBOwnedSectors, ignoreSectorsThatDoNotCount)
{
	UB::SetSectorOwned(H11, true);
	UB::SetSectorOwned(SGPSector(15, 11, 3), true);
	EXPECT_TRUE(UB::OwnedSectors().empty());
}

TEST_F(UBOwnedSectors, doNotChangeWhileThereAreEnemies)
{
	SECTORINFO& h8 = SectorInfo[H8.AsByte()];
	h8.ubNumTroops = 1;
	UB::SetSectorOwned(H8, true);
	EXPECT_TRUE(UB::OwnedSectors().empty());

	h8.ubNumTroops = 0;
	UB::SetSectorOwned(H8, true);
	h8.ubNumElites = 1;
	UB::SetSectorOwned(H8, false);
	EXPECT_EQ(UB::OwnedSectors(), (std::vector<SGPSector>{H8}));
}

TEST_F(UBOwnedSectors, liberatedSectorsStayLiberated)
{
	EXPECT_FALSE(UB::WasSectorLiberated(K15_1));

	UB::SetSectorOwned(K15_1, true);
	UB::SetSectorOwned(K15_1, false);
	EXPECT_TRUE(UB::OwnedSectors().empty());
	EXPECT_TRUE(UB::WasSectorLiberated(K15_1));
	EXPECT_FALSE(UB::WasSectorLiberated(SGPSector(15, 11)));

	ST::string const saved = g_gameStates.Serialize();
	g_gameStates.Clear();
	g_gameStates.Deserialize(saved);
	EXPECT_TRUE(UB::WasSectorLiberated(K15_1));

	// Taken again, it stays in the list once
	UB::SetSectorOwned(K15_1, true);
	EXPECT_EQ(g_gameStates.GetVector<ST::string>("ub.liberated").size(), 1u);
}

TEST_F(UBOwnedSectors, onlySectorsTakenWithoutEnemiesAreLiberated)
{
	// Lost before it was ever taken
	UB::SetSectorOwned(H8, false);
	EXPECT_FALSE(UB::WasSectorLiberated(H8));

	SectorInfo[H8.AsByte()].ubNumTroops = 1;
	UB::SetSectorOwned(H8, true);
	EXPECT_FALSE(UB::WasSectorLiberated(H8));

	// As in the original only the sectors of the campaign
	UB::SetSectorOwned(H11, true);
	EXPECT_FALSE(UB::WasSectorLiberated(H11));
}

TEST_F(UBOwnedSectors, resetTheAttacksAsInTheOriginal)
{
	UINT32 const clock = guiGameClock;
	UB::AttackState state;
	state.chance[1] = 20;
	UB::SaveAttackState(state);
	guiGameClock = 3000 * 60;

	// Enemies in a sector of the campaign: no change at all
	SectorInfo[H8.AsByte()].ubNumTroops = 1;
	UB::SetSectorOwned(H8, true);
	EXPECT_EQ(UB::LoadAttackState(), state);

	// Sectors outside the campaign always count, even with enemies
	SECTORINFO const h11_info = SectorInfo[H11.AsByte()];
	SectorInfo[H11.AsByte()].ubNumTroops = 1;
	UB::SetSectorOwned(H11, true);
	SectorInfo[H11.AsByte()] = h11_info;
	UB::AttackState expected;
	expected.last_battle = 3000;
	expected.last_check = 3000;
	EXPECT_EQ(UB::LoadAttackState(), expected);

	UB::SaveAttackState(state);
	SectorInfo[H8.AsByte()].ubNumTroops = 0;
	UB::SetSectorOwned(H8, true);
	EXPECT_EQ(UB::LoadAttackState(), expected);
	EXPECT_EQ(UB::OwnedSectors(), (std::vector<SGPSector>{H8}));

	guiGameClock = clock;
}

TEST(UBCampaign, mercsArriveOnlyInPassableSectorsOfThePlayer)
{
	SECTORINFO const h8_info = SectorInfo[H8.AsByte()];
	StrategicMapElement const h8_map = StrategicMap[H8.AsStrategicIndex()];
	SECTORINFO& info = SectorInfo[H8.AsByte()];
	StrategicMapElement& map = StrategicMap[H8.AsStrategicIndex()];

	info.ubTraversability[THROUGH_STRATEGIC_MOVE] = PLAINS;
	map.fEnemyControlled = FALSE;
	// Not even the airspace counts
	map.fEnemyAirControlled = TRUE;
	EXPECT_TRUE(UB::CanArriveIn(H8));
	EXPECT_FALSE(UB::CanArriveIn(SGPSector(8, 8, 1)));
	EXPECT_FALSE(UB::CanArriveIn(SGPSector()));

	map.fEnemyControlled = TRUE;
	EXPECT_FALSE(UB::CanArriveIn(H8));

	map.fEnemyControlled = FALSE;
	for (UINT8 const blocked : { GROUNDBARRIER, EDGEOFWORLD })
	{
		info.ubTraversability[THROUGH_STRATEGIC_MOVE] = blocked;
		EXPECT_FALSE(UB::CanArriveIn(H8));
	}

	info = h8_info;
	map = h8_map;
}
