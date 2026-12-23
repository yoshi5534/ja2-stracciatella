#include "gtest/gtest.h"

#include "Dialogue_Control.h"
#include "Soldier_Control.h"
#include "UB_EndGame.h"
#include "UnfinishedBusiness.h"

#include <ostream>
#include <vector>

namespace UB
{

void PrintTo(GoodbyeLine const& l, std::ostream* const os)
{
	*os << int(l.profile) << ':' << l.quote;
}

}

namespace
{

constexpr UINT8 AIM    = MERC_TYPE__AIM_MERC;
constexpr UINT8 MERC   = MERC_TYPE__MERC;
constexpr UINT8 RPC    = MERC_TYPE__NPC;
constexpr UINT8 PLAYER = MERC_TYPE__PLAYER_CHARACTER;

/** A merc of A.I.M., who has no quotes of Unfinished Business */
constexpr UINT8 AIM_X = 1;

constexpr UINT16 BUDDY = QUOTE_RENEWING_CAUSE_BUDDY_2_ON_TEAM;
constexpr UINT16 END   = QUOTE_END_GAME_COMMENT;

}

TEST(UBEndGame, qualifiedMercsSayTheirLineFirstThenEveryoneInTeamOrder)
{
	std::vector<UB::GoodbyeLine> const expected{
		{ 0, BUDDY }, { UB::GASTON, BUDDY },
		{ 0, END }, { AIM_X, END }, { UB::GASTON, END },
	};
	EXPECT_EQ(UB::GoodbyeLines({ { 0, PLAYER }, { AIM_X, AIM }, { UB::GASTON, MERC } }), expected);
}

TEST(UBEndGame, mercsWithoutTheQuotesOfUnfinishedBusinessOnlySayTheEndComment)
{
	std::vector<UB::GoodbyeLine> const expected{ { AIM_X, END }, { 2, END } };
	EXPECT_EQ(UB::GoodbyeLines({ { AIM_X, AIM }, { 2, AIM } }), expected);
}

TEST(UBEndGame, nobodySaysGoodbyeWithoutSpeakers)
{
	EXPECT_TRUE(UB::GoodbyeLines({}).empty());
}

TEST(UBEndGame, theNewMercsOfUnfinishedBusinessSayBothLines)
{
	for (UB::GoodbyeSpeaker const s : {
		UB::GoodbyeSpeaker{ UB::MANUEL, RPC }, UB::GoodbyeSpeaker{ UB::BIGGENS, MERC },
		UB::GoodbyeSpeaker{ UB::TEX, RPC }, UB::GoodbyeSpeaker{ UB::STOGIE, MERC } })
	{
		std::vector<UB::GoodbyeLine> const expected{ { s.profile, BUDDY }, { s.profile, END } };
		EXPECT_EQ(UB::GoodbyeLines({ s }), expected) << int(s.profile);
	}
}
