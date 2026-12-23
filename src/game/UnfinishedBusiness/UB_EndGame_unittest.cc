#include "gtest/gtest.h"

#include "Assignments.h"
#include "Dialogue_Control.h"
#include "Faces.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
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

void PrintTo(MailText const& m, std::ostream* const os)
{
	*os << '{' << m.offset << ", " << m.length << '}';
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


namespace
{

/** A merc of the team who can say goodbye, with the face given */
SOLDIERTYPE Speaker(FACETYPE& face)
{
	SOLDIERTYPE s{};
	s.ubProfile = AIM_X;
	s.bActive = TRUE;
	s.bLife = OKLIFE;
	s.face = &face;
	s.bAssignment = SQUAD_1;
	return s;
}

}

TEST(UBEndGame, aConsciousMercWithAFaceCanSayGoodbye)
{
	FACETYPE face{};
	EXPECT_TRUE(UB::CanSayGoodbye(Speaker(face)));
}

TEST(UBEndGame, mercsWhoCannotTalkSayNoGoodbye)
{
	FACETYPE face{};

	SOLDIERTYPE s = Speaker(face);
	s.bLife = OKLIFE - 1;
	EXPECT_FALSE(UB::CanSayGoodbye(s)) << "below OKLIFE";

	s = Speaker(face);
	s.face = nullptr;
	EXPECT_FALSE(UB::CanSayGoodbye(s)) << "no face";

	s = Speaker(face);
	s.uiStatusFlags |= SOLDIER_VEHICLE;
	EXPECT_FALSE(UB::CanSayGoodbye(s)) << "vehicle";

	s = Speaker(face);
	s.uiStatusFlags |= SOLDIER_ROBOT;
	EXPECT_FALSE(UB::CanSayGoodbye(s)) << "robot";

	for (INT8 const assignment : { IN_TRANSIT, ASSIGNMENT_POW, ASSIGNMENT_DEAD })
	{
		s = Speaker(face);
		s.bAssignment = assignment;
		EXPECT_FALSE(UB::CanSayGoodbye(s)) << "assignment " << int(assignment);
	}
	// On another assignment in another sector he says goodbye
	s = Speaker(face);
	s.bAssignment = DOCTOR;
	EXPECT_TRUE(UB::CanSayGoodbye(s)) << "doctor";
}

TEST(UBEndGame, anEscortSaysNoGoodbye)
{
	FACETYPE face{};
	MERCPROFILESTRUCT& p = GetProfile(AIM_X);
	UINT8 const flags = p.ubMiscFlags;
	p.ubMiscFlags |= PROFILE_MISC_FLAG_EPCACTIVE;
	EXPECT_FALSE(UB::CanSayGoodbye(Speaker(face)));
	p.ubMiscFlags = flags;
	EXPECT_TRUE(UB::CanSayGoodbye(Speaker(face)));
}

TEST(UBEndGame, endGameMailFollowsMiguelAndManuelAsInTheOriginal)
{
	// Miguel dead, Manuel never recruited, alive or dead (12a)
	EXPECT_EQ(UB::EndGameMail(false, true, false), UB::MAIL_CONGRATS);
	EXPECT_EQ(UB::EndGameMail(false, false, false), UB::MAIL_CONGRATS);
	// Miguel alive, Manuel never recruited, also if he died (12b)
	EXPECT_EQ(UB::EndGameMail(true, true, false), UB::MAIL_CONGRATS_MIGUEL_SICK);
	EXPECT_EQ(UB::EndGameMail(true, false, false), UB::MAIL_CONGRATS_MIGUEL_SICK);
	// Miguel alive, Manuel recruited and dead (12c) or alive (12d)
	EXPECT_EQ(UB::EndGameMail(true, false, true), UB::MAIL_CONGRATS_MIGUEL_MANUEL_DEAD);
	EXPECT_EQ(UB::EndGameMail(true, true, true), UB::MAIL_CONGRATS_MIGUEL_MANUEL_ALIVE);
	// Miguel dead, Manuel recruited and dead (12e) or alive (12f)
	EXPECT_EQ(UB::EndGameMail(false, false, true), UB::MAIL_CONGRATS_MANUEL_DEAD);
	EXPECT_EQ(UB::EndGameMail(false, true, true), UB::MAIL_CONGRATS_MANUEL_ALIVE);
}

TEST(UBEndGame, endGameMailsHaveTheOffsetsAndLengthsOfTheOriginal)
{
	EXPECT_EQ(UB::MAIL_CONGRATS.offset, 44);
	EXPECT_EQ(UB::MAIL_CONGRATS_MIGUEL_SICK.offset, 48);
	EXPECT_EQ(UB::MAIL_CONGRATS_MIGUEL_MANUEL_DEAD.offset, 53);
	EXPECT_EQ(UB::MAIL_CONGRATS_MIGUEL_MANUEL_ALIVE.offset, 59);
	EXPECT_EQ(UB::MAIL_CONGRATS_MANUEL_DEAD.offset, 65);
	EXPECT_EQ(UB::MAIL_CONGRATS_MANUEL_ALIVE.offset, 70);
	EXPECT_EQ(UB::MAIL_CONGRATS.length, 4);
	EXPECT_EQ(UB::MAIL_CONGRATS_MIGUEL_SICK.length, 5);
	EXPECT_EQ(UB::MAIL_CONGRATS_MIGUEL_MANUEL_DEAD.length, 6);
	EXPECT_EQ(UB::MAIL_CONGRATS_MIGUEL_MANUEL_ALIVE.length, 6);
	EXPECT_EQ(UB::MAIL_CONGRATS_MANUEL_DEAD.length, 5);
	EXPECT_EQ(UB::MAIL_CONGRATS_MANUEL_ALIVE.length, 5);
	// Each follows the one before, the offer of A.I.M. the last
	EXPECT_EQ(UB::MAIL_PILOT_FOUND.offset + UB::MAIL_PILOT_FOUND.length, UB::MAIL_CONGRATS.offset);
	EXPECT_EQ(UB::MAIL_CONGRATS_MANUEL_ALIVE.offset + UB::MAIL_CONGRATS_MANUEL_ALIVE.length, UB::MAIL_AIM_DISCOUNT.offset);
}

TEST(UBEndGame, creditsWithoutTheLaptopComeOnceAfterTheNote)
{
	EXPECT_FALSE(UB::TakeNoLaptopCredits());
	UB::NoteLaptopBrokenAtEnd();
	EXPECT_TRUE(UB::TakeNoLaptopCredits());
	EXPECT_FALSE(UB::TakeNoLaptopCredits());
}

TEST(UBEndGame, aNewOrLoadedGameForgetsTheCreditsWithoutTheLaptop)
{
	UB::NoteLaptopBrokenAtEnd();
	UB::ResetEnding();
	EXPECT_FALSE(UB::TakeNoLaptopCredits());
}
