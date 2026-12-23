#include "gtest/gtest.h"

#include "Dialogue_Control.h"
#include "SaveLoadGameStates.h"
#include "SaveLoadMap.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "UB_Companions.h"
#include "UnfinishedBusiness.h"

#include <vector>

TEST(UBCompanions, theCompanionsHaveAQuoteForTheirRecruiting)
{
	EXPECT_EQ(UB::HireQuoteOf(UB::MANUEL), std::optional<UINT16>(QUOTE_PRECEDENT_TO_REPEATING_ONESELF));
	EXPECT_EQ(UB::HireQuoteOf(UB::BIGGENS), std::optional<UINT16>(QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS));
	EXPECT_EQ(UB::HireQuoteOf(UB::TEX), std::optional<UINT16>(QUOTE_DEATH_RATE_RENEWAL));
	// John Kulba (62) only comes with the import of a Jagged Alliance 2 save
	EXPECT_FALSE(UB::HireQuoteOf(62).has_value());
	EXPECT_FALSE(UB::HireQuoteOf(UB::GASTON).has_value());
}


TEST(UBCompanions, gastonAndTheRecruitedComeLast)
{
	using V = std::vector<UINT8>;
	EXPECT_EQ(UB::HireQuoteOrder(V{ 51, UB::GASTON, UB::STOGIE, UB::MANUEL }, UB::MANUEL),
		(V{ 51, UB::STOGIE, UB::GASTON, UB::MANUEL }));
	EXPECT_EQ(UB::HireQuoteOrder(V{ UB::STOGIE }, UB::MANUEL), (V{ UB::STOGIE, UB::MANUEL }));
	EXPECT_EQ(UB::HireQuoteOrder(V{}, UB::MANUEL), (V{ UB::MANUEL }));
}


TEST(UBCompanions, manuelAndTexComeToTheSectorsEnteredFirst)
{
	SGPSector const H10(10, 8), I9(9, 9), I10(10, 9);
	EXPECT_EQ(UB::CompanionsToPlace(H10, 0, true), UB::PLACED_MANUEL);
	EXPECT_EQ(UB::CompanionsToPlace(I9, 0, true), UB::PLACED_MANUEL);
	EXPECT_EQ(UB::CompanionsToPlace(I9, UB::PLACED_MANUEL, true), 0);
	EXPECT_EQ(UB::CompanionsToPlace(SGPSector(10, 8, 1), 0, true), 0);
	EXPECT_EQ(UB::CompanionsToPlace(I10, 0, true), UB::PLACED_TEX);
	EXPECT_EQ(UB::CompanionsToPlace(I10, 0, false), 0);
	EXPECT_EQ(UB::CompanionsToPlace(I10, UB::PLACED_TEX, true), 0);
	EXPECT_EQ(UB::CompanionsToPlace(SGPSector(7, 8), 0, true), 0);
}


TEST(UBCompanions, texGetsHisSecondTraitBackWhenHeLeaves)
{
	g_gameStates.Clear();
	MERCPROFILESTRUCT& tex = GetProfile(UB::TEX);
	INT8 const data_trait = tex.bSkillTrait2;
	SOLDIERTYPE s{};
	s.ubProfile = UB::TEX;

	tex.bSkillTrait2 = LOCKPICKING;
	UB::BeforeRPCRecruited(UB::TEX);
	EXPECT_EQ(tex.bSkillTrait2, CAMOUFLAGED);
	EXPECT_TRUE(UB::HasCamouflagedFace(UB::TEX));
	// The camouflage again keeps the trait from before it
	UB::BeforeRPCRecruited(UB::TEX);
	UB::OnMercRemoved(s);
	EXPECT_EQ(tex.bSkillTrait2, LOCKPICKING);
	EXPECT_FALSE(UB::HasCamouflagedFace(UB::TEX));
	// Hired again
	UB::BeforeRPCRecruited(UB::TEX);
	UB::OnMercRemoved(s);
	EXPECT_EQ(tex.bSkillTrait2, LOCKPICKING);

	// Without the state key, the original takes the camouflage away
	g_gameStates.Clear();
	tex.bSkillTrait2 = CAMOUFLAGED;
	UB::OnMercRemoved(s);
	EXPECT_EQ(tex.bSkillTrait2, NO_SKILLTRAIT);

	// Nobody else wears it
	MERCPROFILESTRUCT& manuel = GetProfile(UB::MANUEL);
	INT8 const manuel_trait = manuel.bSkillTrait2;
	manuel.bSkillTrait2 = CAMOUFLAGED;
	EXPECT_FALSE(UB::HasCamouflagedFace(UB::MANUEL));
	UB::BeforeRPCRecruited(UB::MANUEL);
	s.ubProfile = UB::MANUEL;
	UB::OnMercRemoved(s);
	EXPECT_EQ(manuel.bSkillTrait2, CAMOUFLAGED);
	manuel.bSkillTrait2 = manuel_trait;

	tex.bSkillTrait2 = data_trait;
	g_gameStates.Clear();
}


TEST(UBCompanions, theBombsBlockBothExitsIntoTheMine)
{
	using UB::MINE_SECTOR;
	EXPECT_TRUE(UB::IsMineExitBlocked(MINE_SECTOR, 12422, false, false));
	// Fixed: the original only blocked 12422
	EXPECT_TRUE(UB::IsMineExitBlocked(MINE_SECTOR, 12423, false, false));
	for (GridNo const exit : UB::MINE_EXIT_GRIDNOS)
	{
		EXPECT_FALSE(UB::IsMineExitBlocked(MINE_SECTOR, exit, true, false));
		EXPECT_FALSE(UB::IsMineExitBlocked(MINE_SECTOR, exit, false, true));
		EXPECT_FALSE(UB::IsMineExitBlocked(UB::MINE_LEVEL, exit, false, false));
		EXPECT_FALSE(UB::IsMineExitBlocked(SGPSector(13, 10, 0), exit, false, false));
		EXPECT_FALSE(UB::IsMineExitBlocked(SGPSector(12, 9, 0), exit, false, false));
	}
	EXPECT_FALSE(UB::IsMineExitBlocked(MINE_SECTOR, 12424, false, false));
	EXPECT_FALSE(UB::IsMineExitBlocked(MINE_SECTOR, 12421, false, false));
}


TEST(UBCompanions, theRemovedExitHasTheTypeOfTheOriginal)
{
	// Map temp files keep the number, as in TileEngine/SaveLoadMap.h of the original
	EXPECT_EQ(SLM_REMOVE_EXIT_GRID, 22);
}
