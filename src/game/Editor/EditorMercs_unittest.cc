#include "gtest/gtest.h"
#include "EditorMercs.h"
#include "Soldier_Control.h"
#include "Soldier_Init_List.h"
#include <array>

namespace {

// A list of four placements: enemy, civilian, enemy, creature.
// All soldiers are visible unless a test hides them.
struct PlacementList
{
	std::array<SOLDIERTYPE, 4> soldiers{};
	std::array<SOLDIERINITNODE, 4> nodes{};

	PlacementList()
	{
		INT8 const teams[] = { ENEMY_TEAM, CIV_TEAM, ENEMY_TEAM, CREATURE_TEAM };
		for (size_t i = 0; i < nodes.size(); ++i)
		{
			soldiers[i].bTeam    = teams[i];
			soldiers[i].bVisible = 1;
			nodes[i].pSoldier    = &soldiers[i];
			nodes[i].prev        = i > 0 ? &nodes[i - 1] : nullptr;
			nodes[i].next        = i + 1 < nodes.size() ? &nodes[i + 1] : nullptr;
		}
	}

	SOLDIERINITNODE* head() { return &nodes[0]; }
	void hideAll() { for (auto& s : soldiers) s.bVisible = -1; }
};

}

TEST(EditorMercs, nextVisiblePlacement)
{
	PlacementList l;
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), nullptr, -1), &l.nodes[0]);
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[0], -1), &l.nodes[1]);
	// wraps around at the end of the list
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[3], -1), &l.nodes[0]);

	// skips invisible soldiers and placements without a soldier
	l.soldiers[1].bVisible = -1;
	l.nodes[2].pSoldier = nullptr;
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[0], -1), &l.nodes[3]);
}

TEST(EditorMercs, nextVisiblePlacementOfTeam)
{
	PlacementList l;
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), nullptr, ENEMY_TEAM), &l.nodes[0]);
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[0], ENEMY_TEAM), &l.nodes[2]);
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[2], ENEMY_TEAM), &l.nodes[0]);
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[1], CREATURE_TEAM), &l.nodes[3]);
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[3], MILITIA_TEAM), nullptr);
}

TEST(EditorMercs, nextVisiblePlacementKeepsTheOnlyMatch)
{
	PlacementList l;
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[3], CREATURE_TEAM), &l.nodes[3]);
	l.soldiers[0].bVisible = -1;
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[2], ENEMY_TEAM), &l.nodes[2]);
}

// #2515: no visible soldier is left (e.g. all enemies were deleted and the
// other teams are filtered out). There is nothing to select.
TEST(EditorMercs, nextVisiblePlacementWithoutVisibleSoldiers)
{
	PlacementList l;
	l.hideAll();
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), nullptr, -1), nullptr);
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[1], -1), nullptr);
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), nullptr, ENEMY_TEAM), nullptr);
	EXPECT_EQ(FindNextVisibleSoldierInitNode(l.head(), &l.nodes[0], ENEMY_TEAM), nullptr);
	EXPECT_EQ(FindNextVisibleSoldierInitNode(nullptr, nullptr, -1), nullptr);
}
