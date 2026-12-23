#include "gtest/gtest.h"

#include "Soldier_Control.h"
#include "UB_Quotes.h"
#include "UnfinishedBusiness.h"

#include <optional>

namespace
{

SGPSector const H8 = UB::H8_SECTOR;
SGPSector const H9(9, 8);
SGPSector const H10(10, 8);
SGPSector const I9(9, 9);
SGPSector const I10(10, 9);
SGPSector const J13 = UB::POWER_PLANT_SECTOR;
SGPSector const J14(14, 10);

}

TEST(UBQuotes, sectorQuotesAreThoseOfTheOriginal)
{
	using Q = std::optional<UB::SectorQuote>;
	EXPECT_EQ(UB::SectorQuoteOf(H9), Q(UB::SectorQuote{ 0x01, QUOTE_HATE_MERC_1_ON_TEAM }));
	// One bit for both fields before the town
	EXPECT_EQ(UB::SectorQuoteOf(I9), Q(UB::SectorQuote{ 0x02, QUOTE_LEARNED_TO_HATE_MERC_ON_TEAM }));
	EXPECT_EQ(UB::SectorQuoteOf(H10), Q(UB::SectorQuote{ 0x02, QUOTE_LEARNED_TO_HATE_MERC_ON_TEAM }));
	EXPECT_EQ(UB::SectorQuoteOf(I10), Q(UB::SectorQuote{ 0x04, QUOTE_HATE_MERC_2_ON_TEAM }));
	EXPECT_EQ(UB::SectorQuoteOf(J13), Q(UB::SectorQuote{ 0x08, UB::QUOTE_ENTER_SECTOR_WITH_FAN_1 }));
	Q const tunnel = UB::SectorQuoteOf(SGPSector(14, 10, 1));
	ASSERT_TRUE(tunnel.has_value());
	EXPECT_EQ(tunnel->bit, 0x10u);

	for (SGPSector const& s : { J14, SGPSector(13, 10, 1), H8, SGPSector(9, 8, 1), SGPSector(7, 8) })
	{
		EXPECT_EQ(UB::SectorQuoteOf(s), std::nullopt) << s.AsShortString().c_str();
	}
}


TEST(UBQuotes, tunnelEntryQuoteDependsOnTheWayThroughTheFan)
{
	EXPECT_EQ(UB::TunnelEntryQuote(UB::FanPassage::Stopped, 3, 4), std::optional<UINT16>(QUOTE_CONTRACTS_OVER));
	EXPECT_EQ(UB::TunnelEntryQuote(UB::FanPassage::Stopped, 4, 4), std::optional<UINT16>(QUOTE_CONTRACT_ACCEPTANCE));
	EXPECT_EQ(UB::TunnelEntryQuote(UB::FanPassage::BlewUp, 3, 4), std::nullopt);
	EXPECT_EQ(UB::TunnelEntryQuote(UB::FanPassage::BlewUp, 4, 4), std::nullopt);
	EXPECT_EQ(UB::TunnelEntryQuote(UB::FanPassage::NotYet, 4, 4), std::nullopt);
}


TEST(UBQuotes, seeEnemyQuoteComesInTheFieldsBeforeTheTown)
{
	EXPECT_TRUE(UB::IsSeeEnemyQuoteSector(I9));
	EXPECT_TRUE(UB::IsSeeEnemyQuoteSector(H10));
	EXPECT_FALSE(UB::IsSeeEnemyQuoteSector(SGPSector(9, 9, 1)));
	EXPECT_FALSE(UB::IsSeeEnemyQuoteSector(H9));
	EXPECT_FALSE(UB::IsSeeEnemyQuoteSector(I10));
}


TEST(UBQuotes, h8WarningComesFromGastonStogieAndThePlayersCharacters)
{
	EXPECT_TRUE(UB::IsH8WarningSpeaker(UB::GASTON, MERC_TYPE__MERC));
	EXPECT_TRUE(UB::IsH8WarningSpeaker(UB::STOGIE, MERC_TYPE__MERC));
	// Whatever profile the player's own character has
	EXPECT_TRUE(UB::IsH8WarningSpeaker(UB::IMP_VOICE_4, MERC_TYPE__PLAYER_CHARACTER));
	EXPECT_FALSE(UB::IsH8WarningSpeaker(UB::MANUEL, MERC_TYPE__NPC));
	EXPECT_FALSE(UB::IsH8WarningSpeaker(UB::BIGGENS, MERC_TYPE__MERC));
	EXPECT_FALSE(UB::IsH8WarningSpeaker(UB::TEX, MERC_TYPE__NPC));
	EXPECT_FALSE(UB::IsH8WarningSpeaker(0, MERC_TYPE__AIM_MERC));
}
