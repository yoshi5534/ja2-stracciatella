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
#include "Text.h"
#include "UB_EMail.h"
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


bool Flag(char const* const key)
{
	return g_gameStates.HasKey(key) && g_gameStates.Get<bool>(key);
}


INT32 SectorFlags()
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
	if (offset != MAIL_MAKE_CONTACT.offset || (SectorFlags() & SECTOR_MAIL_UNDERSTANDING)) return;
	AddStrategicEvent(EVENT_UB_SEND_ENRICO_UNDERSTANDING_EMAIL, GetWorldTotalMin() + 2 * 60 + Random(120), 0);
}


void SendEnricosUnderstandingMail()
{
	if (!Flag(UNDERSTANDING_DUE_KEY)) return;
	Send(MAIL_UNDERSTANDING, MAIL_ENRICO);
	g_gameStates.Set(SECTOR_FLAGS_KEY, static_cast<int32_t>(SectorFlags() | SECTOR_MAIL_UNDERSTANDING));
	g_gameStates.Set(UNDERSTANDING_DUE_KEY, false);
}


ST::string const& MailSenderName(UINT8 const sender)
{
	if (sender == MAIL_SENDER_MIGUEL) return *GCM->getNewString(NS_UB_MAIL_SENDER_MIGUEL);
	return pSenderNameList[sender];
}

}
