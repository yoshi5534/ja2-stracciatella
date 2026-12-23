#include "gtest/gtest.h"

#include "Soldier_Control.h"
#include "UB_Items.h"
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


TEST(UBQuotes, newGunsAreThoseOfTheOriginalInItsOrder)
{
	using I = std::optional<UINT8>;
	EXPECT_EQ(UB::NewGunIndex(43), I(0));
	EXPECT_EQ(UB::NewGunIndex(44), I(1));
	EXPECT_EQ(UB::NewGunIndex(48), I(5));
	EXPECT_EQ(UB::NewGunIndex(57), I(6));
	EXPECT_EQ(UB::NewGunIndex(63), I(7));
	EXPECT_EQ(UB::NewGunIndex(66), I(8));
	EXPECT_EQ(UB::NewGunIndex(67), I(9));
	EXPECT_EQ(UB::NewGunIndex(UB::BARRETT), I(0));
	EXPECT_EQ(UB::NewGunIndex(UB::HAND_CANNON), I(7));
	for (UINT16 const item : { 0, 1, 42, 49, 56, 58, 68, 336 })
	{
		EXPECT_EQ(UB::NewGunIndex(item), std::nullopt) << item;
	}
}


TEST(UBQuotes, theMusketHasAQuoteOfItsOwn)
{
	EXPECT_EQ(UB::NewGunQuote(UB::HAND_CANNON), QUOTE_PRECEDENT_TO_REPEATING_ONESELF_RENEW);
	EXPECT_EQ(UB::NewGunQuote(UB::BARRETT), QUOTE_HATE_MERC_1_ON_TEAM_WONT_RENEW);
	EXPECT_EQ(UB::NewGunQuote(UB::TAR21), QUOTE_HATE_MERC_1_ON_TEAM_WONT_RENEW);
	EXPECT_EQ(UB::NewGunQuote(UB::CALICO_900), QUOTE_HATE_MERC_1_ON_TEAM_WONT_RENEW);
}


TEST(UBQuotes, fanHintComesFromQualifiedMercsAtTheStoppedFanAndFromSomeAlways)
{
	for (bool const stopped : { false, true })
	{
		EXPECT_TRUE(UB::SaysFanHint(UB::MANUEL, MERC_TYPE__NPC, stopped));
		// The I.M.P. voices 53, 55 and 57
		EXPECT_TRUE(UB::SaysFanHint(53, MERC_TYPE__PLAYER_CHARACTER, stopped));
		EXPECT_TRUE(UB::SaysFanHint(UB::IMP_VOICE_4, MERC_TYPE__PLAYER_CHARACTER, stopped));
		EXPECT_FALSE(UB::SaysFanHint(4, MERC_TYPE__AIM_MERC, stopped));
	}
	EXPECT_TRUE(UB::SaysFanHint(UB::GASTON, MERC_TYPE__MERC, true));
	EXPECT_FALSE(UB::SaysFanHint(UB::GASTON, MERC_TYPE__MERC, false));
	EXPECT_TRUE(UB::SaysFanHint(UB::BIGGENS, MERC_TYPE__NPC, true));
	EXPECT_FALSE(UB::SaysFanHint(UB::BIGGENS, MERC_TYPE__NPC, false));
	// Another voice of I.M.P.
	EXPECT_TRUE(UB::SaysFanHint(54, MERC_TYPE__PLAYER_CHARACTER, true));
	EXPECT_FALSE(UB::SaysFanHint(54, MERC_TYPE__PLAYER_CHARACTER, false));
}


TEST(UBQuotes, enemiesCountAsAllDeadAsTheOriginalCountsThem)
{
	// The last of four dies, he is still in the sector and already among the killed
	EXPECT_TRUE(UB::AreAllEnemiesDead(1, 4));
	EXPECT_FALSE(UB::AreAllEnemiesDead(2, 3));
	// The first of two, before the other one has left the sector
	EXPECT_FALSE(UB::AreAllEnemiesDead(2, 1));
	// A civilian dies after all enemies: the formula of the original says yes
	EXPECT_TRUE(UB::AreAllEnemiesDead(0, 4));
	// No enemies at all
	EXPECT_FALSE(UB::AreAllEnemiesDead(0, 0));
	EXPECT_FALSE(UB::AreAllEnemiesDead(3, 0));
}


TEST(UBQuotes, aMercWhoMayNotLeaveSaysWhy)
{
	// With the quotes of Unfinished Business
	EXPECT_EQ(UB::RefusalToLeaveQuote(UB::GASTON, MERC_TYPE__MERC), QUOTE_ANSWERING_MACHINE_MSG);
	EXPECT_EQ(UB::RefusalToLeaveQuote(UB::IMP_VOICE_4, MERC_TYPE__PLAYER_CHARACTER), QUOTE_ANSWERING_MACHINE_MSG);
	// Without them
	EXPECT_EQ(UB::RefusalToLeaveQuote(4, MERC_TYPE__AIM_MERC), QUOTE_REFUSING_ORDER);
}


TEST(UBQuotes, onlyManuelsSectorTellsOfSomeoneElseThere)
{
	EXPECT_TRUE(UB::ShouldTellOfSomeoneInSector(I9, I9, false));
	// Once he is on the team, or elsewhere
	EXPECT_FALSE(UB::ShouldTellOfSomeoneInSector(I9, I9, true));
	EXPECT_FALSE(UB::ShouldTellOfSomeoneInSector(SGPSector(7, 8), I9, false));
	EXPECT_FALSE(UB::ShouldTellOfSomeoneInSector(SGPSector(9, 9, 1), I9, false));
	// Not yet placed: his profile has no sector
	EXPECT_FALSE(UB::ShouldTellOfSomeoneInSector(I9, SGPSector(), false));
}
