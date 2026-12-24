#include "SelfTest_EMails.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "Assignments.h"
#include "Campaign.h"
#include "ContentManager.h"
#include "Directories.h"
#include "EMail.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameLoop.h"
#include "GameInstance.h"
#include "GamePolicy.h"
#include "IMPPolicy.h"
#include "JAScreens.h"
#include "Laptop.h"
#include "LaptopSave.h"
#include "Merc_Contract.h"
#include "Merc_Hiring.h"
#include "Overhead.h"
#include "SaveLoadGame.h"
#include "ScreenIDs.h"
#include "Soldier_Find.h"
#include "Soldier_Profile.h"
#include "Strategic.h"
#include "Strategic_Status.h"
#include "UB_EMail.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <iterator>
#include <vector>

using namespace SelfTest;

namespace {

/** Meltdown, the last merc of A.I.M., whose reply ends the replies */
constexpr ProfileID REPLYING_MERC = 39;
/** The mercs dismissed before they arrive, one of A.I.M., one of M.E.R.C. */
constexpr ProfileID REFUNDED_AIM_MERC = 1;
constexpr ProfileID REFUNDED_MERC_MERC = BIFF;

/** The mail file of the running campaign, named here and not taken from the
 * game, so that a game reading the wrong file fails the test */
ST::string MailFile()
{
	return UB::IsActive() ? BINARYDATADIR "/email25.edt" : BINARYDATADIR "/email.edt";
}


ST::string Record(INT32 const offset)
{
	// MAIL_STRING_SIZE in EMail.cc
	constexpr UINT32 size = 320;
	return GCM->loadEncryptedString(MailFile(), size * offset, size);
}


struct Expected
{
	INT32 offset;
	INT32 length;
	UINT8 sender;
	bool read;
};


ST::string Describe(INT32 const offset, INT32 const length, UINT8 const sender, bool const read)
{
	return ST::format("[{}+{} from {}{}]", offset, length, sender, read ? ", read" : "");
}


ST::string DescribeInbox()
{
	ST::string s;
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		s += Describe(m->usOffset, m->usLength, m->ubSender, m->fRead) + m->pSubject;
	}
	return s;
}


/** The mails in the inbox are the expected ones, in that order, and each has
 * the subject of its first record in the mail file of the campaign. */
void CheckInbox(std::vector<Expected> const& expected)
{
	ST::string want, got;
	for (Expected const& e : expected) want += Describe(e.offset, e.length, e.sender, e.read);
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		got += Describe(m->usOffset, m->usLength, m->ubSender, m->fRead);
		ST::string const subject = Record(m->usOffset);
		Check(!subject.empty(), ST::format("record {} of {} has text", m->usOffset, MailFile()));
		Check(m->pSubject == " " + subject,
			ST::format("the mail at {} has the subject \"{}\" of {}, not \"{}\"", m->usOffset, subject, MailFile(), m->pSubject));
	}
	Check(got == want, ST::format("the inbox holds {}, not {}", want, got));
}


Expected const START_UB[] = {
	{ UB::MAIL_START_GAME.offset,   UB::MAIL_START_GAME.length,   MAIL_ENRICO,       false },
	{ UB::MAIL_AIM_DISCOUNT.offset, UB::MAIL_AIM_DISCOUNT.length, AIM_SITE,          false },
	{ UB::MAIL_IMP_INTRO.offset,    UB::MAIL_IMP_INTRO.length,    CHAR_PROFILE_SITE, false },
};

Expected const START_JA2[] = {
	{ OLD_ENRICO_1,    OLD_ENRICO_1_LENGTH,    MAIL_ENRICO,       true },
	{ OLD_ENRICO_2,    OLD_ENRICO_2_LENGTH,    MAIL_ENRICO,       true },
	{ RIS_REPORT,      RIS_REPORT_LENGTH,      RIS_EMAIL,         true },
	{ OLD_ENRICO_3,    OLD_ENRICO_3_LENGTH,    MAIL_ENRICO,       true },
	{ IMP_EMAIL_INTRO, IMP_EMAIL_INTRO_LENGTH, CHAR_PROFILE_SITE, false },
};


std::vector<Expected> StartMails()
{
	if (UB::IsActive()) return { std::begin(START_UB), std::end(START_UB) };
	return { std::begin(START_JA2), std::end(START_JA2) };
}


/** The mails that come on the second day: the reply of the merc and the
 * reminder of I.M.P. */
std::vector<Expected> LaterMails()
{
	if (UB::IsActive())
	{
		return {
			{ UB::MAIL_AIM_REPLY_BARRY.offset + REPLYING_MERC * UB::MAIL_AIM_REPLY_BARRY.length,
				UB::MAIL_AIM_REPLY_BARRY.length, static_cast<UINT8>(BARRY_MAIL + REPLYING_MERC), false },
			{ UB::MAIL_IMP_AGAIN.offset, UB::MAIL_IMP_AGAIN.length, CHAR_PROFILE_SITE, false },
		};
	}
	return {
		{ AIM_REPLY_BARRY + REPLYING_MERC * AIM_REPLY_LENGTH_BARRY, AIM_REPLY_LENGTH_BARRY,
			static_cast<UINT8>(BARRY_MAIL + REPLYING_MERC), false },
		{ IMP_EMAIL_AGAIN, IMP_EMAIL_AGAIN_LENGTH, CHAR_PROFILE_SITE, false },
	};
}


/** In Unfinished Business A.I.M. and Speck write when they refund the fee
 * of a merc dismissed before the arrival */
std::vector<Expected> RefundMails()
{
	if (!UB::IsActive()) return {};
	return {
		{ UB::MAIL_AIM_REFUND.offset,  UB::MAIL_AIM_REFUND.length,  AIM_SITE,        false },
		{ UB::MAIL_MERC_REFUND.offset, UB::MAIL_MERC_REFUND.length, SPECK_FROM_MERC, false },
	};
}


std::vector<Expected> AllMails(bool const read)
{
	std::vector<Expected> all = StartMails();
	for (Expected const& e : LaterMails()) all.push_back(e);
	for (Expected const& e : RefundMails()) all.push_back(e);
	if (read)
	{
		for (Expected& e : all) e.read = true;
	}
	return all;
}


/** The site takes the code that the invitation names, and only that one */
void CheckActivationCode()
{
	ST::string const code  = UB::IsActive() ? "GP97SL" : "XEP624";
	ST::string const other = UB::IsActive() ? "XEP624" : "GP97SL";
	auto const& imp = *GCM->getIMPPolicy();
	Check(imp.isCodeAccepted(code), ST::format("the I.M.P. site takes the code {}", code));
	Check(!imp.isCodeAccepted(other), ST::format("the I.M.P. site doesn't take the code {}", other));

	Email const* intro = nullptr;
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		if (m->ubSender == CHAR_PROFILE_SITE) intro = m;
	}
	Check(intro != nullptr, "there is the invitation of I.M.P.");
	ST::string text;
	for (INT32 i = 0; i != intro->usLength; ++i) text += Record(intro->usOffset + i);
	Check(text.contains(code), ST::format("the invitation of I.M.P. names the code {}", code));

	Check(imp.sendsProfileResultsEmail() == !UB::IsActive(),
		ST::format("I.M.P. {} its results", UB::IsActive() ? "doesn't mail" : "mails"));
}


/** Hires the merc to arrive in a day and dismisses him before the arrival,
 * which only Unfinished Business allows the player */
void DismissBeforeArrival(ProfileID const id, INT8 const kind)
{
	MERCPROFILESTRUCT& p = GetProfile(id);
	p.bMercStatus           = MERC_OK;
	p.uiDayBecomesAvailable = 0;
	MERC_HIRE_STRUCT h{};
	h.ubProfileID               = id;
	h.sSector                   = g_merc_arrive_sector;
	h.iTotalContractLength      = 7;
	h.fCopyProfileItemsOver     = TRUE;
	h.uiTimeTillMercArrives     = GetWorldTotalMin() + 24 * 60;
	h.ubInsertionCode           = INSERTION_CODE_ARRIVING_GAME;
	h.fUseLandingZoneForArrival = TRUE;
	h.bWhatKindOfMerc           = kind;
	Check(HireMerc(h) == MERC_HIRE_OK, ST::format("profile {} can be hired", id));
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(id);
	Check(s != nullptr && s->bAssignment == IN_TRANSIT, ST::format("profile {} is on the way", id));
	StrategicRemoveMerc(*s);
}


/** The refunds name the merc, every other mail shows its records as they are
 * in the file. Meltdown's reply starts at the offset of an insurance mail of
 * Jagged Alliance 2, which names a merc as well. */
void CheckShownText(Email const& m)
{
	std::vector<ST::string> const shown = GetShownEmailText();
	Check(shown.size() == m.usLength, ST::format("the mail at {} shows {} records, not {}", m.usOffset, m.usLength, shown.size()));
	bool const refund = UB::IsActive() &&
		(m.usOffset == UB::MAIL_AIM_REFUND.offset || m.usOffset == UB::MAIL_MERC_REFUND.offset);
	ST::string all;
	for (size_t i = 0; i != shown.size(); ++i)
	{
		all += shown[i];
		if (refund) continue;
		Check(shown[i] == Record(m.usOffset + INT32(i)), ST::format("record {} of the mail at {} is shown as it is", i, m.usOffset));
	}
	if (!refund) return;
	ST::string const& name = GetProfile(static_cast<ProfileID>(m.uiSecondData)).zName;
	Check(!all.contains("$MERCNAME$") && all.contains(name), ST::format("the refund at {} names {}", m.usOffset, name));
}


/** Unfinished Business lets no unhired merc die on another job */
void CheckNoUnhiredDeaths()
{
	for (int const deaths : { gamepolicy(unhired_merc_deaths_easy), gamepolicy(unhired_merc_deaths_medium), gamepolicy(unhired_merc_deaths_hard) })
	{
		Check((deaths == 0) == UB::IsActive(), ST::format("{} unhired mercs may die", deaths));
	}
	if (!UB::IsActive()) return;

	ProfileID const id = 10;
	MERCPROFILESTRUCT& p = GetProfile(id);
	p.ubMiscFlags3 |= PROFILE_MISC_FLAG3_PLAYER_HAD_CHANCE_TO_HIRE;
	p.bMercStatus   = MERC_WORKING_ELSEWHERE;
	for (int i = 0; i != 10000; ++i) HandleUnhiredMercDeaths(id);
	Check(p.bMercStatus != MERC_IS_DEAD && gStrategicStatus.ubUnhiredMercDeaths == 0, "the merc on another job lives");
	p.bMercStatus = MERC_OK;
}


/** Speck writes in Jagged Alliance 2 when a merc of M.E.R.C. goes up a level,
 * not in Unfinished Business. */
void CheckLevelUp()
{
	HireMercs(0, 1);
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(0));
	Check(s != nullptr, "the merc is hired");
	// As if he came from M.E.R.C.
	s->ubWhatKindOfMercAmI = MERC_TYPE__MERC;
	MERCPROFILESTRUCT& p = GetProfile(s->ubProfile);
	INT8 const level = p.bExpLevel;
	Check(level < MAXEXPLEVEL, "the merc can go up a level");
	p.sExpLevelGain = static_cast<INT16>(LEVEL_SUBPOINTS_TO_IMPROVE * level);
	StatChange(*s, EXPERAMT, 1, FROM_SUCCESS);
	Check(p.bExpLevel == level + 1, ST::format("the merc goes up from level {} to {}, not {}", level, level + 1, p.bExpLevel));

	bool scheduled = false;
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID == EVENT_MERC_MERC_WENT_UP_LEVEL_EMAIL_DELAY) scheduled = true;
	}
	Check(scheduled == !UB::IsActive(), ST::format("Speck {} about the new level", UB::IsActive() ? "doesn't write" : "writes"));
	DeleteAllStrategicEventsOfType(EVENT_MERC_MERC_WENT_UP_LEVEL_EMAIL_DELAY);
}


bool HasImpBookmark()
{
	auto const& list = LaptopSaveInfo.iBookMarkList;
	return std::find(std::begin(list), std::end(list), IMP_BOOKMARK) != std::end(list);
}


void RemoveImpBookmark()
{
	auto& list = LaptopSaveInfo.iBookMarkList;
	auto const end = std::remove(std::begin(list), std::end(list), IMP_BOOKMARK);
	std::fill(end, std::end(list), -1);
}


/** The unread mail that the mail program opens next, the oldest one */
Email* NextUnread()
{
	Email* next = nullptr;
	for (Email* m = pEmailList; m; m = m->Next)
	{
		if (!m->fRead && (!next || m->iDate < next->iDate)) next = m;
	}
	return next;
}

}


bool SelfTest::EMailsStep()
{
	static enum { START, LAPTOP, MAIL_PROGRAM, OPEN, OPENED, CLOSED } phase = START;
	static Email* opening;
	static bool imp_bookmark_before;
	static int frames;
	switch (phase)
	{
		case START:
		{
			StartNewGame();
			CheckInbox(StartMails());
			CheckActivationCode();
			CheckNoUnhiredDeaths();
			Check(!HasImpBookmark(), "I.M.P. is not in the bookmarks at the start");

			// The merc comes back from a job on the second day and finds the
			// message the player left for him
			MERCPROFILESTRUCT& p = GetProfile(REPLYING_MERC);
			p.bMercStatus           = MERC_WORKING_ELSEWHERE;
			p.uiDayBecomesAvailable = 1;
			p.ubMiscFlags3         |= PROFILE_MISC_FLAG3_PLAYER_LEFT_MSG_FOR_MERC_AT_AIM;
			while (GetWorldDay() < 2) WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
			// Sent when the player leaves the laptop of a new game without an I.M.P. character
			WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
			HaventMadeImpMercEmailCallBack();
			if (UB::IsActive())
			{
				DismissBeforeArrival(REFUNDED_AIM_MERC, MERC_TYPE__AIM_MERC);
				DismissBeforeArrival(REFUNDED_MERC_MERC, MERC_TYPE__MERC);
			}
			CheckInbox(AllMails(false));

			ST::string const before = DescribeInbox();
			Check(SaveGame("emails", "emails"), "the game can be saved");
			LoadSavedGame("emails");
			Check(DescribeInbox() == before, ST::format("after loading the inbox holds {}, not {}", before, DescribeInbox()));

			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(LAPTOP);
			return false;
		}

		case LAPTOP:
			if (!IsSettledIn(LAPTOP_SCREEN)) return false;
			guiCurrentLaptopMode = LAPTOP_MODE_EMAIL;
			frames = 0;
			SELFTEST_PHASE(MAIL_PROGRAM);
			return false;

		case MAIL_PROGRAM:
			if (guiCurrentLaptopMode != LAPTOP_MODE_EMAIL || guiPreviousLaptopMode != LAPTOP_MODE_EMAIL) return false;
			if (++frames < 30) return false;
			SELFTEST_PHASE(OPEN);
			return false;

		case OPEN:
			opening = NextUnread();
			if (!opening)
			{
				CheckInbox(AllMails(true));
				CheckLevelUp();
				return true;
			}
			// The bookmark has to come from the reminder itself
			if (opening->ubSender == CHAR_PROFILE_SITE) RemoveImpBookmark();
			imp_bookmark_before = HasImpBookmark();
			fOpenMostRecentUnReadFlag = TRUE;
			frames = 0;
			SELFTEST_PHASE(OPENED);
			return false;

		case OPENED:
		{
			if (!opening->fRead || ++frames < 10) return false;
			bool const expected = imp_bookmark_before || opening->ubSender == CHAR_PROFILE_SITE;
			Check(HasImpBookmark() == expected, ST::format("I.M.P. is {}in the bookmarks after opening the mail at {}",
				expected ? "" : "not ", opening->usOffset));
			CheckShownText(*opening);
			fDisplayMessageFlag = FALSE;
			frames = 0;
			SELFTEST_PHASE(CLOSED);
			return false;
		}

		case CLOSED:
			if (++frames < 10) return false;
			SELFTEST_PHASE(OPEN);
			return false;
	}
	return false;
}


bool SelfTest::FilesStep()
{
	static enum { START, LAPTOP, FILES_PROGRAM } phase = START;
	static int frames;
	switch (phase)
	{
		case START:
			StartNewGame();
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(LAPTOP);
			return false;

		case LAPTOP:
			if (!IsSettledIn(LAPTOP_SCREEN)) return false;
			// Enrico's file is unread and opens with the program
			guiCurrentLaptopMode = LAPTOP_MODE_FILES;
			frames = 0;
			SELFTEST_PHASE(FILES_PROGRAM);
			return false;

		case FILES_PROGRAM:
		{
			if (guiCurrentLaptopMode != LAPTOP_MODE_FILES || guiPreviousLaptopMode != LAPTOP_MODE_FILES) return false;
			if (++frames < 30) return false;

			bool const ub = UB::IsActive();
			UB::EnricoFile const file = UB::EnricoBackgroundFile(ub);
			Check(file.clauses == (ub ? 39u : 68u), ST::format("Enrico's file has {} clauses", file.clauses));
			UINT32 constexpr CLAUSE_SIZE = 400;
			for (UINT32 i = 0; i < file.clauses; ++i)
			{
				Check(!GCM->loadEncryptedString(file.text, CLAUSE_SIZE * i, CLAUSE_SIZE).empty(),
					ST::format("clause {} of {} has a text", i, file.text));
			}
			Check(GCM->doesGameResExists(file.map), ST::format("the map {} of Enrico's file exists", file.map));
			if (ub)
			{
				// The heading is the same, the requested information is about Tracona
				UINT32 different = 0;
				for (UINT32 i = 0; i < file.clauses; ++i)
				{
					if (GCM->loadEncryptedString(file.text, CLAUSE_SIZE * i, CLAUSE_SIZE) !=
						GCM->loadEncryptedString(BINARYDATADIR "/ris.edt", CLAUSE_SIZE * i, CLAUSE_SIZE)) ++different;
				}
				Check(different != 0, "Enrico's file in Unfinished Business is not the one of Jagged Alliance 2");
			}
			return true;
		}
	}
	return false;
}
