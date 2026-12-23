#include "gtest/gtest.h"

#include "Dialogue_Control.h"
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
