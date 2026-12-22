#include "UB_QuestMails.h"

#include "ContentManager.h"
#include "EMail.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "GameInstance.h"
#include "NewStrings.h"
#include "Random.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Profile.h"
#include "Tactical_Save.h"
#include "Text.h"
#include "UB_EMail.h"
#include "UB_GameStart.h"
#include "UB_Laptop.h"
#include "UnfinishedBusiness.h"

namespace
{

/** The mails and gifts that follow quest 24 have come */
constexpr char QUEST_END_KEY[] = "ub.laptop.quest_end";
/** A.I.M. and M.E.R.C. give gifts, fHaveAimandMercOffferItems of the original */
constexpr char GIFTS_KEY[] = "ub.laptop.gifts";
/** Enrico's understanding is due, fSendEmail_10_NextSector of the original */
constexpr char UNDERSTANDING_DUE_KEY[] = "ub.mail.understanding_due";
/** The mails of sectors that have come, ubEmailFromSectorFlag of the original */
constexpr char SECTOR_FLAGS_KEY[] = "ub.mail.sector_flags";

static_assert(UB::MAIL_SENDER_MIGUEL == AIM_SITE + 1);

/** The sectors Miguel and Enrico write on */
constexpr SGPSector J11(11, 10);
constexpr SGPSector I12(12, 9);
constexpr SGPSector J13(13, 10);
constexpr SGPSector J14_TUNNEL(14, 10, 1);


bool Flag(char const* const key)
{
	return g_gameStates.HasKey(key) && g_gameStates.Get<bool>(key);
}


INT32 SentSectorMails()
{
	return g_gameStates.HasKey(SECTOR_FLAGS_KEY) ? g_gameStates.Get<int32_t>(SECTOR_FLAGS_KEY) : 0;
}


void Send(UB::MailText const& mail, UINT8 const sender)
{
	AddEmail(mail.offset, mail.length, sender, GetWorldTotalMin());
}

}


namespace UB
{

void SendQuestMailsOfFixedLaptop()
{
	if (Flag(QUEST_END_KEY)) return;
	g_gameStates.Set(QUEST_END_KEY, true);
	g_gameStates.Set(GIFTS_KEY, true);
	g_gameStates.Set(UNDERSTANDING_DUE_KEY, true);

	Send(MAIL_PILOT_MISSING, MAIL_ENRICO);
	Send(MAIL_MAKE_CONTACT, MAIL_ENRICO);
	Send(MAIL_AIM_PROMOTION_1, AIM_SITE);
	Send(MAIL_MERC_PROMOTION_1, SPECK_FROM_MERC);
	Send(MAIL_AIM_PROMOTION_2, AIM_SITE);
	if (FindSoldierByProfileIDOnPlayerTeam(MANUEL)) Send(MAIL_MANUEL, MAIL_ENRICO);
	// The original leaves it out if Miguel was dead in a game imported from
	// Jagged Alliance 2, which this game cannot do
	Send(MAIL_MIGUEL_HELLO, MAIL_SENDER_MIGUEL);
}


bool HaveAimAndMercGifts()
{
	return Flag(GIFTS_KEY);
}


void OnMailOpened(INT32 const offset)
{
	if (offset != MAIL_MAKE_CONTACT.offset || (SentSectorMails() & SECTOR_MAIL_UNDERSTANDING)) return;
	AddStrategicEvent(EVENT_UB_SEND_ENRICO_UNDERSTANDING_EMAIL, GetWorldTotalMin() + 2 * 60 + Random(120), 0);
}


void SendEnricosUnderstandingMail()
{
	if (!Flag(UNDERSTANDING_DUE_KEY)) return;
	Send(MAIL_UNDERSTANDING, MAIL_ENRICO);
	g_gameStates.Set(SECTOR_FLAGS_KEY, static_cast<int32_t>(SentSectorMails() | SECTOR_MAIL_UNDERSTANDING));
	g_gameStates.Set(UNDERSTANDING_DUE_KEY, false);
}


UINT8 SectorMailsDue(SGPSector const* const entered, bool const laptop_just_fixed,
	std::function<bool(SGPSector const&)> const& visited, UINT8 const sent)
{
	// Entered now, or before if the laptop has just been fixed
	auto const reached = [&](SGPSector const& sector)
	{
		return (entered && *entered == sector) || (laptop_just_fixed && visited(sector));
	};
	// The original reads (J11) || (I12 && z == 0), J11 counted on every level
	// there. Underground J11 has no map, but the bits say what is meant.
	INT32 due = 0;
	if (reached(J11) || reached(I12)) due |= SECTOR_MAIL_J11_I12;
	if (reached(J13))                 due |= SECTOR_MAIL_POWER_PLANT;
	if (reached(J14_TUNNEL))          due |= SECTOR_MAIL_TUNNEL;
	return static_cast<UINT8>(due & ~sent);
}


void SendSectorMails(SGPSector const* const entered, bool const laptop_just_fixed)
{
	// The mails wait for the laptop
	if (IsLaptopBroken() && !laptop_just_fixed) return;

	INT32 const sent = SentSectorMails();
	UINT8 const due = SectorMailsDue(entered, laptop_just_fixed,
		[](SGPSector const& s) { return GetSectorFlagStatus(s, SF_HAS_ENTERED_TACTICAL) != FALSE; }, static_cast<UINT8>(sent));
	if (due == 0) return;

	// The original leaves Miguel's mails out if he was dead in a game imported
	// from Jagged Alliance 2, which this game cannot do
	if (due & SECTOR_MAIL_J11_I12)
	{
		SOLDIERTYPE const* const manuel = FindSoldierByProfileIDOnPlayerTeam(MANUEL);
		bool const with_manuel = manuel && GetProfile(MANUEL).bMercStatus != MERC_IS_DEAD;
		Send(with_manuel ? MAIL_MIGUEL_MANUEL : MAIL_MIGUEL_SORRY, MAIL_SENDER_MIGUEL);
	}
	if (due & SECTOR_MAIL_POWER_PLANT) Send(MAIL_MIGUEL_SICK, MAIL_SENDER_MIGUEL);
	// Marked as reached even without the mail
	if ((due & SECTOR_MAIL_TUNNEL) && GetProfile(JERRY).bMercStatus != MERC_IS_DEAD) Send(MAIL_PILOT_FOUND, MAIL_ENRICO);

	g_gameStates.Set(SECTOR_FLAGS_KEY, static_cast<int32_t>(sent | due));
}


ST::string const& MailSenderName(UINT8 const sender)
{
	if (sender == MAIL_SENDER_MIGUEL) return *GCM->getNewString(NS_UB_MAIL_SENDER_MIGUEL);
	return pSenderNameList[sender];
}

}
