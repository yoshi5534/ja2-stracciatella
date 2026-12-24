#include "SelfTest_LaptopQuest.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Arms_Dealer.h"
#include "Arms_Dealer_Init.h"
#include "Auto_Resolve.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "EMail.h"
#include "Faces.h"
#include "Finances.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "ItemModel.h"
#include "Items.h"
#include "JAScreens.h"
#include "Laptop.h"
#include "LaptopSave.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Merc_Hiring.h"
#include "MercProfile.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "ScreenIDs.h"
#include "ShopKeeper_Interface.h"
#include "Soldier_Profile.h"
#include "Speck_Quotes.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "Tactical_Save.h"
#include "Text.h"
#include "UB_EMail.h"
#include "UB_GameStart.h"
#include "UB_Items.h"
#include "UB_Laptop.h"
#include "UB_Mercs.h"
#include "UB_QuestMails.h"
#include "UnfinishedBusiness.h"
#include "World_Items.h"

#include <string_theory/format>

#include <SDL3/SDL.h>

#include <algorithm>
#include <utility>
#include <vector>

using namespace SelfTest;

namespace
{

constexpr ProfileID BETTY = 73;
/** HireMercs() gives this one the kind of the player's own character, who
 * has the quotes of Unfinished Business */
constexpr ProfileID PLAYER_CHARACTER = NUM_HIRED - 1;
/** An A.I.M. merc of Unfinished Business who is not hired, as in the emails test */
constexpr ProfileID REPLYING_MERC = 39;
/** Another one, who dies on his job while the laptop is broken */
constexpr ProfileID DEAD_MERC = 38;
/** The sender of Barry's reply, the replies of the others follow */
constexpr UINT8 BARRY_MAIL = 6;
/** Frames to wait for a trade to finish */
constexpr int TRADE_FRAMES = 300;
/** How often the player opens Enrico's mail asking for contact */
constexpr int CONTACT_OPENINGS = 3;
/** Frames until the mercs have said what they have to say in a new sector */
constexpr int MAX_FRAMES_TALKING = 600;
/** Mercs of A.I.M. to hire before and after the laptop works */
constexpr ProfileID AIM_MERC_BEFORE = 37;
constexpr ProfileID AIM_MERC_AFTER  = 36;

/** The sectors that Miguel and Enrico write on, and where the squad comes from */
SGPSector const J11(11, 10);
SGPSector const I11(11, 9);
SGPSector const I12(12, 9);
SGPSector const J12(12, 10);
SGPSector const J13(13, 10);
SGPSector const J13_1(13, 10, 1);
SGPSector const J14_1(14, 10, 1);

std::vector<std::pair<UINT8, UINT16>> gQuotes;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}


/** Who has said that the laptop works */
std::vector<UINT8> LaptopFixedQuotes()
{
	std::vector<UINT8> speakers;
	for (auto const& [character, quote] : gQuotes)
	{
		if (quote == QUOTE_SPARE2) speakers.push_back(character);
	}
	return speakers;
}


bool HasMail(INT32 const offset, UINT8 const sender)
{
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		if (m->usOffset == offset && m->ubSender == sender) return true;
	}
	return false;
}


int CountMails(INT32 const offset, UINT8 const sender)
{
	int n = 0;
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		if (m->usOffset == offset && m->ubSender == sender) ++n;
	}
	return n;
}


int CountMails()
{
	int n = 0;
	for (Email const* m = pEmailList; m; m = m->Next) ++n;
	return n;
}


/** Where the mail is in the inbox, -1 if it isn't */
int MailPosition(INT32 const offset, UINT8 const sender)
{
	int i = 0;
	for (Email const* m = pEmailList; m; m = m->Next, ++i)
	{
		if (m->usOffset == offset && m->ubSender == sender) return i;
	}
	return -1;
}


/** The subject of the mail at the offset in the mail file of Unfinished
 * Business, read here and not taken from the game */
ST::string Subject(INT32 const offset)
{
	// MAIL_STRING_SIZE in EMail.cc
	constexpr UINT32 size = 320;
	return GCM->loadEncryptedString(BINARYDATADIR "/email25.edt", size * offset, size);
}


struct QuestMail
{
	UB::MailText text;
	UINT8 sender;
};

/** The mails of the fixed laptop, in the order of the original */
std::vector<QuestMail> QuestMails(bool const manuel)
{
	std::vector<QuestMail> mails = {
		{ UB::MAIL_PILOT_MISSING,    MAIL_ENRICO },
		{ UB::MAIL_MAKE_CONTACT,     MAIL_ENRICO },
		{ UB::MAIL_AIM_PROMOTION_1,  AIM_SITE },
		{ UB::MAIL_MERC_PROMOTION_1, SPECK_FROM_MERC },
		{ UB::MAIL_AIM_PROMOTION_2,  AIM_SITE },
	};
	if (manuel) mails.push_back({ UB::MAIL_MANUEL, MAIL_ENRICO });
	mails.push_back({ UB::MAIL_MIGUEL_HELLO, UB::MAIL_SENDER_MIGUEL });
	return mails;
}


/** The mails on the sectors, which wait for the laptop as well */
std::vector<QuestMail> const SECTOR_MAILS = {
	{ UB::MAIL_MIGUEL_SORRY,  UB::MAIL_SENDER_MIGUEL },
	{ UB::MAIL_MIGUEL_MANUEL, UB::MAIL_SENDER_MIGUEL },
	{ UB::MAIL_MIGUEL_SICK,   UB::MAIL_SENDER_MIGUEL },
	{ UB::MAIL_PILOT_FOUND,   MAIL_ENRICO },
};


bool HasAimReply(ProfileID const merc = REPLYING_MERC)
{
	return HasMail(UB::MAIL_AIM_REPLY_BARRY.offset + merc * UB::MAIL_AIM_REPLY_BARRY.length,
		static_cast<UINT8>(BARRY_MAIL + merc));
}


bool HasImpReminder()
{
	return HasMail(UB::MAIL_IMP_AGAIN.offset, CHAR_PROFILE_SITE);
}


/** None of the mails of the fixed laptop has come */
void CheckNoQuestMails(ST::string const& when)
{
	for (QuestMail const& q : QuestMails(true))
	{
		Check(!HasMail(q.text.offset, q.sender), ST::format("the mail at {} has not come {}", q.text.offset, when));
	}
	for (QuestMail const& q : SECTOR_MAILS)
	{
		Check(!HasMail(q.text.offset, q.sender), ST::format("the mail on a sector at {} has not come {}", q.text.offset, when));
	}
	Check(!HasMail(UB::MAIL_UNDERSTANDING.offset, MAIL_ENRICO), "Enrico's understanding has not come " + when);
	Check(!UB::HaveAimAndMercGifts(), "A.I.M. and M.E.R.C. give no gifts " + when);
}


/** The mails at the offset have the length and the subject of their
 * records in email25.edt */
void CheckText(UB::MailText const& text)
{
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		if (m->usOffset != text.offset) continue;
		Check(m->usLength == text.length, ST::format("the mail at {} has {} records, has {}", text.offset, text.length, m->usLength));
		ST::string const subject = Subject(text.offset);
		Check(!subject.empty() && m->pSubject == " " + subject,
			ST::format("the mail at {} has the subject \"{}\" of email25.edt, not \"{}\"", text.offset, subject, m->pSubject));
	}
}


/** The mails of the fixed laptop are in the inbox once each, in the order of
 * the original, with the subjects of their records in email25.edt, and
 * before the mails that waited for the laptop */
void CheckQuestMails(bool const manuel, ST::string const& when)
{
	int last = -1;
	for (QuestMail const& q : QuestMails(manuel))
	{
		INT32 const offset = q.text.offset;
		Check(CountMails(offset, q.sender) == 1, ST::format("the mail at {} from {} has come once {}, has come {} times",
			offset, q.sender, when, CountMails(offset, q.sender)));
		int const position = MailPosition(offset, q.sender);
		Check(position > last, ST::format("the mail at {} comes in its order {}", offset, when));
		last = position;
		CheckText(q.text);
	}
	if (!manuel) Check(!HasMail(UB::MAIL_MANUEL.offset, MAIL_ENRICO), "no mail on Manuel comes without him " + when);
	int const reply = MailPosition(UB::MAIL_AIM_REPLY_BARRY.offset + REPLYING_MERC * UB::MAIL_AIM_REPLY_BARRY.length,
		static_cast<UINT8>(BARRY_MAIL + REPLYING_MERC));
	int const reminder = MailPosition(UB::MAIL_IMP_AGAIN.offset, CHAR_PROFILE_SITE);
	Check(reply > last && reminder > reply, "the mails that waited for the laptop come after the ones of the fixed laptop " + when);
	Check(UB::HaveAimAndMercGifts(), "A.I.M. and M.E.R.C. give gifts " + when);
	Check(SenderName(UB::MAIL_SENDER_MIGUEL) == *GCM->getNewString(NS_UB_MAIL_SENDER_MIGUEL)
		&& !SenderName(UB::MAIL_SENDER_MIGUEL).empty(), "the mail program shows Miguel as the sender of his mails");
	Check(SenderName(MAIL_ENRICO) == pSenderNameList[MAIL_ENRICO], "the mail program shows Enrico as the sender of his mails");
}


INT32 SectorMailFlags()
{
	constexpr char key[] = "ub.mail.sector_flags";
	return g_gameStates.HasKey(key) ? g_gameStates.Get<int32_t>(key) : 0;
}


/** Miguel's mail on J11 or I12 without Manuel has come once, after all the
 * mails of the fixed laptop and the ones that waited for it */
void CheckMiguelSorry(ST::string const& when)
{
	Check(CountMails(UB::MAIL_MIGUEL_SORRY.offset, UB::MAIL_SENDER_MIGUEL) == 1, ST::format("Miguel is sorry once {}, is {} times",
		when, CountMails(UB::MAIL_MIGUEL_SORRY.offset, UB::MAIL_SENDER_MIGUEL)));
	Check(!HasMail(UB::MAIL_MIGUEL_MANUEL.offset, UB::MAIL_SENDER_MIGUEL), "Miguel does not write on Manuel without him " + when);
	CheckText(UB::MAIL_MIGUEL_SORRY);
	int const sorry = MailPosition(UB::MAIL_MIGUEL_SORRY.offset, UB::MAIL_SENDER_MIGUEL);
	for (QuestMail const& q : QuestMails(false))
	{
		Check(MailPosition(q.text.offset, q.sender) < sorry, ST::format("Miguel is sorry after the mail at {} {}", q.text.offset, when));
	}
	Check(MailPosition(UB::MAIL_IMP_AGAIN.offset, CHAR_PROFILE_SITE) < sorry, "Miguel is sorry after the I.M.P. reminder " + when);
	Check((SectorMailFlags() & UB::SECTOR_MAIL_J11_I12) != 0, "Miguel's mail on J11 is marked as sent " + when);
}


int UnderstandingEvents()
{
	int n = 0;
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID == EVENT_UB_SEND_ENRICO_UNDERSTANDING_EMAIL) ++n;
	}
	return n;
}


int Understandings()
{
	return CountMails(UB::MAIL_UNDERSTANDING.offset, MAIL_ENRICO);
}


bool HasLeftMessage()
{
	return (GetProfile(REPLYING_MERC).ubMiscFlags3 & PROFILE_MISC_FLAG3_PLAYER_LEFT_MSG_FOR_MERC_AT_AIM) != 0;
}


int TransmittersOfBetty()
{
	return gArmsDealersInventory[ARMS_DEALER_BETTY][UB::LAPTOP_TRANSMITTER].ubTotalItems;
}


/** The transmitter is with no merc and on no floor */
void CheckNobodyHasTransmitter(ST::string const& when)
{
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		Check(FindObj(s, UB::LAPTOP_TRANSMITTER) == NO_SLOT, ST::format("{} has no transmitter {}", s->name, when));
	}
	CFOR_EACH_WORLD_ITEM(wi)
	{
		Check(wi.o.usItem != UB::LAPTOP_TRANSMITTER, "no transmitter lies on the floor " + when);
	}
}


void CheckBroken(ST::string const& when)
{
	Check(gubQuest[QUEST_FIX_LAPTOP] == QUESTINPROGRESS && UB::IsLaptopBroken(), "the laptop is broken " + when);
	Check(!HasAimReply() && HasLeftMessage(), "the reply of the A.I.M. merc waits " + when);
	Check(!HasImpReminder() && !LaptopSaveInfo.fSentImpWarningAlready, "the I.M.P. reminder waits " + when);
	Check(TransmittersOfBetty() == 1, ST::format("Betty has a transmitter {}, has {}", when, TransmittersOfBetty()));
	CheckNoQuestMails(when);
}


void CheckFixed(ST::string const& when)
{
	Check(gubQuest[QUEST_FIX_LAPTOP] == QUESTDONE && !UB::IsLaptopBroken(), "the laptop works " + when);
	Check(HasAimReply() && !HasLeftMessage(), "the reply of the A.I.M. merc has come " + when);
	Check(!HasAimReply(DEAD_MERC), "no reply comes from the merc who died on his job " + when);
	Check(HasImpReminder() && LaptopSaveInfo.fSentImpWarningAlready, "the I.M.P. reminder has come " + when);
	Check(UB::HasLaptopFixedQuoteCome(), "the quote about the laptop has come " + when);
	CheckNobodyHasTransmitter(when);
}


/** Load the game and go to the tactical screen, as the load screen does */
void Load(ST::string const& name)
{
	LoadSavedGame(name);
	UnPauseGame();
	EnterTacticalScreen();
}


struct Site
{
	int bookmark;
	LaptopMode mode;
};


/** Visit the sites in the laptop, each one has to show its page. Returns
 * true after the last one. */
bool VisitSites(std::vector<Site> const& sites)
{
	static size_t current = 0;
	static bool loading = false;
	static int frames = 0;

	// The connection is slow when it rains
	if (guiCurrentScreen == MSG_BOX_SCREEN)
	{
		if (IsSettledIn(MSG_BOX_SCREEN)) PressKey(SDLK_RETURN);
		return false;
	}
	// The page is entered after loading it
	if (guiCurrentScreen != LAPTOP_SCREEN || fLoadPendingFlag || guiCurrentLaptopMode != guiPreviousLaptopMode)
	{
		frames = 0;
		return false;
	}
	if (++frames < 30) return false;
	frames = 0;

	Site const& site = sites[current];
	if (!loading)
	{
		GoToWebPage(site.bookmark);
		loading = true;
		return false;
	}
	loading = false;
	Check(guiCurrentLaptopMode == site.mode, ST::format("site {} shows page {}, not {}", site.bookmark,
		static_cast<int>(site.mode), static_cast<int>(guiCurrentLaptopMode)));
	if (++current < sites.size()) return false;
	current = 0;
	return true;
}


/** Leave the laptop for the map screen. Returns true once it is there. */
bool LeaveLaptop()
{
	if (guiCurrentScreen == LAPTOP_SCREEN)
	{
		if (IsSettledIn(LAPTOP_SCREEN)) PressKey(SDLK_ESCAPE);
		return false;
	}
	return IsSettledIn(MAP_SCREEN);
}


/** Take the squads from the map into the tactical view of the sector, as the
 * sectors test does, the enemies of a sector on the surface gone. Returns
 * true once it is there and nobody talks any more. */
bool EnterSector(SGPSector const& sector, SGPSector const& from)
{
	static enum { MAP, PLACED, ENTERING, QUIET } step = MAP;
	static int frames = 0;
	switch (step)
	{
		case MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Check(!GetSectorFlagStatus(sector, SF_HAS_ENTERED_TACTICAL), ST::format("{} has not been entered before", sector.AsLongString()));
			if (sector.z == 0) EliminateAllEnemies(sector);
			// Every squad, the player's own character is not in the first one
			Place(sector, from);
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (s->sSector != sector) PlaceGroupInSector(*GetGroup(s->ubGroupID), from, sector, false);
			}
			frames = 0;
			step = PLACED;
			return false;

		case PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, ST::format("the squad can enter {}", sector.AsLongString()));
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			step = ENTERING;
			return false;

		case ENTERING:
			if (guiCurrentScreen != GAME_SCREEN) return false;
			CheckSquadIn(sector);
			Check(GetSectorFlagStatus(sector, SF_HAS_ENTERED_TACTICAL), ST::format("{} counts as entered", sector.AsLongString()));
			frames = 0;
			step = QUIET;
			return false;

		case QUIET:
			if (!DialogueQueueIsEmptyAndNobodyIsTalking())
			{
				Check(++frames < MAX_FRAMES_TALKING, ST::format("the mercs stop talking in {}", sector.AsLongString()));
				return false;
			}
			step = MAP;
			return true;
	}
	return false;
}


/** Open the mail at the offset in the mail program of the laptop, as the
 * mail icon does with the latest unread mail. Returns true once it has been
 * open and is closed again. */
bool OpenMail(INT32 const offset)
{
	static enum { PROGRAM, OPEN, OPENED, CLOSED } step = PROGRAM;
	static int frames = 0;
	static Email* mail = nullptr;
	switch (step)
	{
		case PROGRAM:
			if (guiCurrentLaptopMode != LAPTOP_MODE_EMAIL)
			{
				if (!IsSettledIn(LAPTOP_SCREEN)) return false;
				guiCurrentLaptopMode = LAPTOP_MODE_EMAIL;
				frames = 0;
				return false;
			}
			if (guiCurrentScreen != LAPTOP_SCREEN || guiPreviousLaptopMode != LAPTOP_MODE_EMAIL || ++frames < 30) return false;
			step = OPEN;
			return false;

		case OPEN:
			mail = nullptr;
			for (Email* m = pEmailList; m; m = m->Next)
			{
				if (m->usOffset == offset) mail = m;
				m->fRead = TRUE;
			}
			Check(mail != nullptr, ST::format("the mail at {} is in the inbox", offset));
			mail->fRead = FALSE;
			fOpenMostRecentUnReadFlag = TRUE;
			frames = 0;
			step = OPENED;
			return false;

		case OPENED:
			if (!mail->fRead || ++frames < 10) return false;
			fDisplayMessageFlag = FALSE;
			frames = 0;
			step = CLOSED;
			return false;

		case CLOSED:
			if (++frames < 10) return false;
			step = PROGRAM;
			return true;
	}
	return false;
}


/** How many pockets of the merc hold the item */
int CountCarried(SOLDIERTYPE const& s, UINT16 const item)
{
	int n = 0;
	for (OBJECTTYPE const& o : s.inv)
	{
		if (o.usItem == item) ++n;
	}
	return n;
}


/** Hire the merc of the profile, without the gear of the profile, to arrive
 * the next day */
SOLDIERTYPE& Hire(ProfileID const id, INT8 const kind)
{
	MERCPROFILESTRUCT& p = GetProfile(id);
	p.bMercStatus           = MERC_OK;
	p.uiDayBecomesAvailable = 0;

	MERC_HIRE_STRUCT h{};
	h.ubProfileID               = id;
	h.sSector                   = g_merc_arrive_sector;
	h.iTotalContractLength      = 7;
	h.fCopyProfileItemsOver     = FALSE;
	h.uiTimeTillMercArrives     = GetWorldTotalMin() + 24 * 60;
	h.ubInsertionCode           = INSERTION_CODE_ARRIVING_GAME;
	h.fUseLandingZoneForArrival = TRUE;
	h.bWhatKindOfMerc           = kind;
	Check(HireMerc(h) == MERC_HIRE_OK, ST::format("profile {} can be hired", id));
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(id);
	Check(s != nullptr, ST::format("profile {} is on the team", id));
	return *s;
}


/** A profile of the player's own characters that is not on the team */
ProfileID FreeImpProfile()
{
	for (ProfileID id = 0; id != NUM_PROFILES; ++id)
	{
		if (MercProfile(id).isIMPMerc() && !FindSoldierByProfileIDOnPlayerTeam(id)) return id;
	}
	Check(false, "there is a free profile for an I.M.P. character");
	return NO_PROFILE;
}


/** What the merc carries of the gifts: the knife, the canteen and the
 * watch, each counted */
struct Gifts
{
	int knives;
	int canteens;
	int watches;
	bool operator==(Gifts const&) const = default;
};

Gifts GiftsOf(SOLDIERTYPE const& s)
{
	return { CountCarried(s, UB::SAM_GARVER_COMBAT_KNIFE), CountCarried(s, UB::CHE_GUEVARA_CANTEEN), CountCarried(s, UB::MERC_WRISTWATCH) };
}


void CheckGifts(SOLDIERTYPE const& s, Gifts const& expected, ST::string const& who)
{
	Gifts const g = GiftsOf(s);
	Check(g == expected, ST::format("{} carries {} knives, {} canteens and {} watches, not {}, {} and {}", who,
		expected.knives, expected.canteens, expected.watches, g.knives, g.canteens, g.watches));
}


/** The knife of the gifts is the one of the data of Unfinished Business */
void CheckKnife()
{
	ItemModel const* const knife = GCM->getItem(UB::SAM_GARVER_COMBAT_KNIFE);
	Check(knife->getInternalName() == "SAM_GARVER_COMBAT_KNIFE" && !knife->getName().empty(),
		ST::format("item {} is the combat knife of the gifts, not {} \"{}\"", UB::SAM_GARVER_COMBAT_KNIFE, knife->getInternalName(), knife->getName()));
	Check(GCM->getItem(UB::CHE_GUEVARA_CANTEEN)->getInternalName() == "CHE_GUEVARA_CANTEEN", "the canteen of the gifts is the one of the data");
	Check(GCM->getItem(UB::MERC_WRISTWATCH)->getInternalName() == "MERC_WRISTWATCH", "the watch of the gifts is the one of the data");
}


/** The quotes of Speck since the test began to listen */
std::vector<UINT16> SpeckQuotes()
{
	std::vector<UINT16> quotes;
	for (auto const& [character, quote] : gQuotes)
	{
		if (character == SPECK) quotes.push_back(quote);
	}
	return quotes;
}


ST::string Describe(std::vector<UINT16> const& quotes)
{
	ST::string s;
	for (UINT16 const q : quotes) s += ST::format(" {}", q);
	return s;
}


/** Go to the site of M.E.R.C. and wait until Speck has spoken and been quiet
 * for some frames. Without sound Speck talks as long as it takes to read
 * his text, the test reads faster. Returns the quotes once he is done. */
bool ListenToSpeck(std::vector<UINT16>& quotes)
{
	static bool going = false;
	static int frames = 0;
	FACETYPE* const f = gpCurrentTalkingFace;
	if (f && f->ubCharacterNum == SPECK && !f->fValidSpeech) f->uiTalkingDuration = 0;
	if (!going)
	{
		if (!IsSettledIn(LAPTOP_SCREEN)) return false;
		gQuotes.clear();
		GoToWebPage(MERC_BOOKMARK);
		going = true;
		frames = 0;
		return false;
	}
	quotes = SpeckQuotes();
	// The face of the video stays the talking face after the last quote
	if (quotes.empty() || !DialogueQueueIsEmpty() || (f && f->fTalking))
	{
		Check(++frames < 10 * MAX_FRAMES_TALKING, "Speck talks on the site of M.E.R.C.");
		return false;
	}
	if (++frames < 30) return false;
	Check(guiCurrentLaptopMode == LAPTOP_MODE_MERC, "the site of M.E.R.C. opens");
	going = false;
	return true;
}


std::vector<UINT16> const SECOND_GREETING = {
	SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_1, SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_2,
	SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_3, SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_4,
	SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_5, SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_6,
};


/** Speck greets the player as on any visit after the first, not with the
 * second greeting: Gaston is hired, so with the quote that knows of the hire */
void CheckUsualGreeting(std::vector<UINT16> const& quotes, ST::string const& when)
{
	Check(!quotes.empty() && quotes.front() == SPECK_QUOTE_DEFAULT_INTRO_HAVE_HIRED_MERCS
		&& std::find(quotes.begin(), quotes.end(), SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_1) == quotes.end(),
		ST::format("Speck greets the player as usual and knows of the hire {}, says{}", when, Describe(quotes)));
}


/** A merc with every place of the inventory taken gets no new item, and
 * nothing he carries is overwritten */
void CheckFullInventory(SOLDIERTYPE& s)
{
	std::vector<OBJECTTYPE> const saved(std::begin(s.inv), std::end(s.inv));
	for (OBJECTTYPE& o : s.inv) CreateItem(COMBAT_KNIFE, 100, &o);
	Check(!AddItemToMerc(s, UB::CHE_GUEVARA_CANTEEN), "a merc with a full inventory gets no gift");
	Check(std::all_of(std::begin(s.inv), std::end(s.inv), [](OBJECTTYPE const& o) { return o.usItem == COMBAT_KNIFE; }),
		"a gift overwrites nothing in a full inventory");
	std::copy(saved.begin(), saved.end(), std::begin(s.inv));
}


std::vector<Site> const BROKEN_SITES = {
	{ AIM_BOOKMARK,       LAPTOP_MODE_BROKEN_LINK },
	{ MERC_BOOKMARK,      LAPTOP_MODE_BROKEN_LINK },
	{ IMP_BOOKMARK,       LAPTOP_MODE_BROKEN_LINK },
	{ FUNERAL_BOOKMARK,   LAPTOP_MODE_BROKEN_LINK },
	{ FLORIST_BOOKMARK,   LAPTOP_MODE_BROKEN_LINK },
};
std::vector<Site> const WORKING_SITES = {
	{ AIM_BOOKMARK,     LAPTOP_MODE_AIM },
	{ FUNERAL_BOOKMARK, LAPTOP_MODE_FUNERAL },
};

}


bool SelfTest::LaptopQuestStep()
{
	static enum { START, LAND, BROKEN_LAPTOP, BROKEN_LEFT, BROKEN_J11, BROKEN_LOADED, LOST, LOST_LOADED, SHOP, OFFER, PAY, BOUGHT,
		SHOP_LEFT, SHOP_AGAIN, FIXED_LOADED, CONTACT, CONTACT_LEFT, CONTACT_AGAIN, FIXED_LAPTOP, FIXED_LEFT, FIXED_I12, FIXED_J13,
		J13_LOADED, TUNNEL, MANUEL_LOADED, INTRO, INTRO_LEFT, GREETING, GREETING_LEFT, USUAL, USUAL_LEFT, USUAL_LOADED, JA2_LAPTOP } phase = START;
	static int openings;
	static INT32 balance;
	static UINT32 cash;
	static int waited;
	static bool box_seen;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			Check(!UB::IsLaptopBroken() && gubQuest[QUEST_FIX_LAPTOP] == QUESTNOTSTARTED, "the laptop works before the flight");
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LAND);
			return false;

		case LAND:
		{
			if (!Land()) return false;
			if (!UB::IsActive())
			{
				Check(!UB::IsLaptopBroken() && gubQuest[QUEST_FIX_LAPTOP] == QUESTNOTSTARTED, "Jagged Alliance 2 has no broken laptop");
				SetPendingNewScreen(LAPTOP_SCREEN);
				SELFTEST_PHASE(JA2_LAPTOP);
				return false;
			}
			SOLDIERTYPE const* const pc = FindSoldierByProfileIDOnPlayerTeam(PLAYER_CHARACTER);
			Check(pc && UB::IsQualifiedMerc(*pc), "the player's own character has the quotes of Unfinished Business");

			// The merc comes back from a job on the next day and finds the
			// message the player left for him
			MERCPROFILESTRUCT& p = GetProfile(REPLYING_MERC);
			p.bMercStatus           = MERC_WORKING_ELSEWHERE;
			p.uiDayBecomesAvailable = 1;
			p.ubMiscFlags3         |= PROFILE_MISC_FLAG3_PLAYER_LEFT_MSG_FOR_MERC_AT_AIM;
			// The attacks of Unfinished Business have tests of their own, the
			// squad leaves H7 without a battle
			DeleteAllStrategicEventsOfType(EVENT_UB_ATTACK_START_SECTOR);
			UINT32 const day = GetWorldDay();
			while (GetWorldDay() == day) WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
			Check(p.bMercStatus == MERC_OK, "the A.I.M. merc is back");
			// Another merc with a message dies on his job, as
			// HandleUnhiredMercDeaths() leaves him
			MERCPROFILESTRUCT& dead = GetProfile(DEAD_MERC);
			dead.bMercStatus           = MERC_IS_DEAD;
			dead.uiDayBecomesAvailable = 0;
			dead.ubMiscFlags3         |= PROFILE_MISC_FLAG3_PLAYER_LEFT_MSG_FOR_MERC_AT_AIM;
			// Sent when the player leaves the laptop of a new game without an I.M.P. character
			HaventMadeImpMercEmailCallBack();
			CheckBroken("after the landing");
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(BROKEN_LAPTOP);
			return false;
		}

		case BROKEN_LAPTOP:
			if (!VisitSites(BROKEN_SITES)) return false;
			SELFTEST_PHASE(BROKEN_LEFT);
			return false;

		case BROKEN_LEFT:
			if (!LeaveLaptop()) return false;
			SELFTEST_PHASE(BROKEN_J11);
			return false;

		case BROKEN_J11:
			// Miguel's mail on J11 waits for the laptop
			if (!EnterSector(J11, I11)) return false;
			CheckBroken("in J11");
			Check((SectorMailFlags() & UB::SECTOR_MAIL_J11_I12) == 0, "Miguel's mail on J11 is not marked as sent while the laptop is broken");
			Check(SaveGame("laptopquest-j11", "laptopquest-j11"), "the game can be saved in J11");
			Load("laptopquest-j11");
			SELFTEST_PHASE(BROKEN_LOADED);
			return false;

		case BROKEN_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckBroken("after loading");
			UB::CheckWhetherPlayerHasLost();
			Check(UB::GetPlayerLostFrames() == 0, "the player has not lost with mercs alive");
			// Every merc dies
			FOR_EACH_IN_TEAM(s, OUR_TEAM) s->bLife = 0;
			UB::CheckWhetherPlayerHasLost();
			Check(UB::GetPlayerLostFrames() == 1, "the player has lost with all mercs dead and a broken laptop");
			SetPendingNewScreen(MAP_SCREEN);
			box_seen = false;
			waited = 0;
			SELFTEST_PHASE(LOST);
			return false;

		case LOST:
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
				Check(UB::GetPlayerLostFrames() == UB::PLAYER_LOST_FRAMES && gMsgBox.usFlags == MSG_BOX_FLAG_OK,
					"the map screen tells the player that nobody can be hired");
				box_seen = true;
				PressKey(SDLK_RETURN);
				return false;
			}
			if (!IsSettledIn(MAP_SCREEN)) return false;
			if (!box_seen)
			{
				Check(++waited < 2 * UB::PLAYER_LOST_FRAMES, "the message that nobody can be hired comes");
				return false;
			}
			Load("laptopquest-j11");
			SELFTEST_PHASE(LOST_LOADED);
			return false;

		case LOST_LOADED:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(UB::GetPlayerLostFrames() == 0, "the player has not lost in the game saved before");
			Check(gWorldSector == J11, "the game saved in J11 is loaded there");
			SelectSoldier(FindSoldierByProfileIDOnPlayerTeam(PLAYER_CHARACTER), SELSOLDIER_FORCE_RESELECT);
			AddDealer(BETTY);
			// Only the transmitter, on the first place of the trade screen
			for (UINT16 i = 1; i != MAXITEMS; ++i)
			{
				if (i != UB::LAPTOP_TRANSMITTER) gArmsDealersInventory[ARMS_DEALER_BETTY][i] = DEALER_ITEM_HEADER{};
			}
			if (LaptopSaveInfo.iCurrentBalance < 20000)
			{
				AddTransactionToPlayersBook(ANONYMOUS_DEPOSIT, 0, GetWorldTotalMin(), 20000);
			}
			balance = LaptopSaveInfo.iCurrentBalance;
			cash = gArmsDealerStatus[ARMS_DEALER_BETTY].uiArmsDealersCash;
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			EnterShopKeeperInterfaceScreen(BETTY);
			SELFTEST_PHASE(SHOP);
			return false;
		}

		case SHOP:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			ClickFirstGoods();
			SELFTEST_PHASE(OFFER);
			return false;

		case OFFER:
			if (!ClickTransaction()) return false;
			waited = 0;
			box_seen = false;
			SELFTEST_PHASE(PAY);
			return false;

		case PAY:
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
				if (UB::GetTransmitterMessage() == UB::TransmitterMessage::Shown)
				{
					Check(gMsgBox.usFlags == MSG_BOX_FLAG_OK, "the player is told that the transmitter goes into the laptop");
					Check(gubQuest[QUEST_FIX_LAPTOP] == QUESTINPROGRESS, "the quest still runs while the message is open");
					box_seen = true;
				}
				// Paying from the account, then the message
				PressKey(SDLK_RETURN);
				return false;
			}
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			if (!box_seen)
			{
				Check(++waited < TRADE_FRAMES, "the message about the transmitter comes");
				return false;
			}
			Check(gubQuest[QUEST_FIX_LAPTOP] == QUESTDONE && !UB::IsLaptopBroken(), "the laptop works after the purchase");
			Check(LaptopSaveInfo.iCurrentBalance < balance, "the player pays for the transmitter");
			Check(gArmsDealerStatus[ARMS_DEALER_BETTY].uiArmsDealersCash - cash == static_cast<UINT32>(balance - LaptopSaveInfo.iCurrentBalance),
				"Betty gets the money for the transmitter");
			Check(TransmittersOfBetty() == 0, "Betty has sold the transmitter");
			Check(HasAimReply() && HasImpReminder(), "the mails that waited come with the transmitter");
			CheckQuestMails(false, "after the purchase");
			CheckMiguelSorry("after the purchase");
			Check(LaptopFixedQuotes().empty(), "nobody talks about the laptop in the trade screen");
			SELFTEST_PHASE(BOUGHT);
			return false;

		case BOUGHT:
		{
			if (!LeaveShop()) return false;
			std::vector<UINT8> const speakers = LaptopFixedQuotes();
			Check(speakers.size() == 1, ST::format("one merc says that the laptop works, {} do", speakers.size()));
			SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(speakers[0]);
			Check(s && UB::IsQualifiedMerc(*s), "the merc who says that the laptop works has the quotes of Unfinished Business");
			CheckFixed("after the purchase");
			// Betty does not stock it again
			DailyUpdateOfArmsDealersInventory();
			Check(TransmittersOfBetty() == 0, "Betty gets no new transmitter");
			EnterShopKeeperInterfaceScreen(BETTY);
			SELFTEST_PHASE(SHOP_LEFT);
			return false;
		}

		case SHOP_LEFT:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			SELFTEST_PHASE(SHOP_AGAIN);
			return false;

		case SHOP_AGAIN:
			if (!LeaveShop()) return false;
			Check(LaptopFixedQuotes().size() == 1, "the quote about the laptop comes once");
			Check(SaveGame("laptopquest-fixed", "laptopquest-fixed"), "the game can be saved");
			Load("laptopquest-fixed");
			SELFTEST_PHASE(FIXED_LOADED);
			return false;

		case FIXED_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFixed("after loading");
			CheckQuestMails(false, "after loading");
			CheckMiguelSorry("after loading");
			Check(TransmittersOfBetty() == 0, "Betty has no transmitter after loading");
			Check(Understandings() == 0 && UnderstandingEvents() == 0, "Enrico's understanding waits for the player to open his mail");
			SetPendingNewScreen(LAPTOP_SCREEN);
			openings = 0;
			SELFTEST_PHASE(CONTACT);
			return false;

		case CONTACT:
			if (!OpenMail(UB::MAIL_MAKE_CONTACT.offset)) return false;
			if (++openings < CONTACT_OPENINGS) return false;
			SELFTEST_PHASE(CONTACT_LEFT);
			return false;

		case CONTACT_LEFT:
			if (!LeaveLaptop()) return false;
			Check(UnderstandingEvents() >= CONTACT_OPENINGS, ST::format("each opening plans Enrico's understanding, {} are planned",
				UnderstandingEvents()));
			Check(Understandings() == 0, "Enrico's understanding takes a while");
			// The attacks of Unfinished Business have tests of their own
			DeleteAllStrategicEventsOfType(EVENT_UB_ATTACK_START_SECTOR);
			for (int hour = 0; hour != 4; ++hour) WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
			Check(Understandings() == 1, ST::format("Enrico's understanding comes once, has come {} times", Understandings()));
			CheckText(UB::MAIL_UNDERSTANDING);
			Check(UnderstandingEvents() == 0, "no understanding is planned any more");
			Check((SectorMailFlags() & UB::SECTOR_MAIL_UNDERSTANDING) != 0, "the understanding is marked as sent");
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(CONTACT_AGAIN);
			return false;

		case CONTACT_AGAIN:
			if (!OpenMail(UB::MAIL_MAKE_CONTACT.offset)) return false;
			Check(UnderstandingEvents() == 0, "opening the mail again plans no understanding");
			SELFTEST_PHASE(FIXED_LAPTOP);
			return false;

		case FIXED_LAPTOP:
			if (!VisitSites(WORKING_SITES)) return false;
			SELFTEST_PHASE(FIXED_LEFT);
			return false;

		case FIXED_LEFT:
		{
			if (!LeaveLaptop()) return false;
			// Nothing is planned, and an event planned before would bring nothing
			Check(UnderstandingEvents() == 0, "no understanding is planned after opening the mail again");
			UB::SendEnricosUnderstandingMail();
			Check(Understandings() == 1, "Enrico's understanding does not come again");
			// The quest cannot end twice, nor its mails come twice
			int const mails = CountMails();
			EndQuest(QUEST_FIX_LAPTOP, SGPSector(-1, -1));
			UB::OnLaptopFixed();
			Check(CountMails() == mails, ST::format("no mail comes when the quest ends again, {} came", CountMails() - mails));
			CheckQuestMails(false, "after the quest ended again");
			CheckMiguelSorry("after the quest ended again");
			SELFTEST_PHASE(FIXED_I12);
			return false;
		}

		case FIXED_I12:
			if (!EnterSector(I12, I11)) return false;
			CheckMiguelSorry("after entering I12");
			LeaveSector();
			SELFTEST_PHASE(FIXED_J13);
			return false;

		case FIXED_J13:
		{
			if (!EnterSector(J13, J12)) return false;
			Check(CountMails(UB::MAIL_MIGUEL_SICK.offset, UB::MAIL_SENDER_MIGUEL) == 1, "Miguel is sick once after entering J13");
			CheckText(UB::MAIL_MIGUEL_SICK);
			Check((SectorMailFlags() & UB::SECTOR_MAIL_POWER_PLANT) != 0, "Miguel's mail on J13 is marked as sent");
			// A game saved in J13 as if the mail had not come yet: loading it is
			// no entering
			g_gameStates.Set("ub.mail.sector_flags", static_cast<int32_t>(SectorMailFlags() & ~UB::SECTOR_MAIL_POWER_PLANT));
			Check(SaveGame("laptopquest-j13", "laptopquest-j13"), "the game can be saved in J13");
			Load("laptopquest-j13");
			SELFTEST_PHASE(J13_LOADED);
			return false;
		}

		case J13_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gWorldSector == J13, "the game saved in J13 is loaded there");
			Check(CountMails(UB::MAIL_MIGUEL_SICK.offset, UB::MAIL_SENDER_MIGUEL) == 1
				&& (SectorMailFlags() & UB::SECTOR_MAIL_POWER_PLANT) == 0, "loading a game in J13 sends no mail");
			CheckMiguelSorry("after loading in J13");
			Check(GetProfile(UB::JERRY).bMercStatus != MERC_IS_DEAD, "Jerry lives before the squad reaches the tunnel");
			LeaveSector();
			SELFTEST_PHASE(TUNNEL);
			return false;

		case TUNNEL:
		{
			if (!EnterSector(J14_1, J13_1)) return false;
			Check(CountMails(UB::MAIL_PILOT_FOUND.offset, MAIL_ENRICO) == 1, ST::format("Enrico writes once on the pilot found, {} times",
				CountMails(UB::MAIL_PILOT_FOUND.offset, MAIL_ENRICO)));
			CheckText(UB::MAIL_PILOT_FOUND);
			Check((SectorMailFlags() & UB::SECTOR_MAIL_TUNNEL) != 0, "the tunnel is marked as reached");
			Check(CountMails(UB::MAIL_MIGUEL_SICK.offset, UB::MAIL_SENDER_MIGUEL) == 1, "Miguel is not sick twice");
			UB::SendSectorMails(&J14_1, false);
			Check(CountMails(UB::MAIL_PILOT_FOUND.offset, MAIL_ENRICO) == 1, "Enrico writes on the pilot found only once");
			// Without Jerry, Enrico has no pilot to write on, as if the squad
			// reached the tunnel for the first time
			MERCPROFILESTRUCT& jerry = GetProfile(UB::JERRY);
			INT8 const status = jerry.bMercStatus;
			jerry.bMercStatus = MERC_IS_DEAD;
			int const mails = CountMails();
			g_gameStates.Set("ub.mail.sector_flags", static_cast<int32_t>(SectorMailFlags() & ~UB::SECTOR_MAIL_TUNNEL));
			UB::SendSectorMails(&J14_1, false);
			Check(CountMails() == mails, "no mail on the pilot found comes with Jerry dead");
			Check((SectorMailFlags() & UB::SECTOR_MAIL_TUNNEL) != 0, "the tunnel is marked as reached with Jerry dead");
			jerry.bMercStatus = status;
			// Again, with Manuel on the team
			Load("laptopquest-j11");
			SELFTEST_PHASE(MANUEL_LOADED);
			return false;
		}

		case MANUEL_LOADED:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckBroken("after loading for Manuel");
			// No gifts while the laptop is broken
			CheckGifts(Hire(AIM_MERC_BEFORE, MERC_TYPE__AIM_MERC), {}, "the merc of A.I.M. hired before the laptop works");
			SelectSoldier(FindSoldierByProfileIDOnPlayerTeam(PLAYER_CHARACTER), SELSOLDIER_FORCE_RESELECT);
			AddDealer(UB::MANUEL);
			Check(RecruitRPC(UB::MANUEL) && FindSoldierByProfileIDOnPlayerTeam(UB::MANUEL), "Manuel is on the team");
			// Without the greetings of Manuel, which are in the test recruit
			// and would hold up Speck
			if (UB::IsActive()) EmptyDialogueQueue();
			EndQuest(QUEST_FIX_LAPTOP, SGPSector(-1, -1));
			// The gifts of A.I.M. and M.E.R.C. come with every merc hired from
			// them now, not with the player's own characters or the recruited
			CheckKnife();
			CheckGifts(*FindSoldierByProfileIDOnPlayerTeam(AIM_MERC_BEFORE), {}, "the merc of A.I.M. hired before the laptop works");
			CheckGifts(Hire(AIM_MERC_AFTER, MERC_TYPE__AIM_MERC), { 1, 0, 0 }, "the merc of A.I.M.");
			SOLDIERTYPE& gaston = Hire(UB::GASTON, MERC_TYPE__MERC);
			CheckGifts(gaston, { 1, 1, 1 }, "the merc of M.E.R.C.");
			Check(CountCarried(gaston, UB::MERC_UMBRELLA) == 1, "the merc of M.E.R.C. still brings an umbrella");
			CheckGifts(Hire(FreeImpProfile(), MERC_TYPE__PLAYER_CHARACTER), {}, "the player's own character");
			CheckGifts(*FindSoldierByProfileIDOnPlayerTeam(UB::MANUEL), {}, "Manuel");
			CheckFullInventory(gaston);
			CheckQuestMails(true, "with Manuel on the team");
			Check(CountMails(UB::MAIL_MIGUEL_MANUEL.offset, UB::MAIL_SENDER_MIGUEL) == 1
				&& MailPosition(UB::MAIL_MIGUEL_MANUEL.offset, UB::MAIL_SENDER_MIGUEL) > MailPosition(UB::MAIL_IMP_AGAIN.offset, CHAR_PROFILE_SITE),
				"Miguel writes on Manuel once, last, with Manuel on the team");
			CheckText(UB::MAIL_MIGUEL_MANUEL);
			Check(!HasMail(UB::MAIL_MIGUEL_SORRY.offset, UB::MAIL_SENDER_MIGUEL), "Miguel is not sorry with Manuel on the team");
			gOnCharacterDialogue = RecordQuote;
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(INTRO);
			return false;
		}

		case INTRO:
		{
			// The site of M.E.R.C. was down until now: Speck introduces
			// himself first, as in the original
			std::vector<UINT16> quotes;
			if (!ListenToSpeck(quotes)) return false;
			Check(!quotes.empty() && quotes.front() == SPECK_QUOTE_NEW_INTRO_1
				&& std::find(quotes.begin(), quotes.end(), SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_1) == quotes.end(),
				ST::format("Speck introduces himself on the first visit, says{}", Describe(quotes)));
			SELFTEST_PHASE(INTRO_LEFT);
			return false;
		}

		case INTRO_LEFT:
			if (!LeaveLaptop()) return false;
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(GREETING);
			return false;

		case GREETING:
		{
			// Speck greets the player a second time on the next visit after the laptop quest
			std::vector<UINT16> quotes;
			if (!ListenToSpeck(quotes)) return false;
			Check(quotes == SECOND_GREETING, ST::format("Speck greets the player a second time with{}, not{}", Describe(SECOND_GREETING), Describe(quotes)));
			SELFTEST_PHASE(GREETING_LEFT);
			return false;
		}

		case GREETING_LEFT:
			if (!LeaveLaptop()) return false;
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(USUAL);
			return false;

		case USUAL:
		{
			std::vector<UINT16> quotes;
			if (!ListenToSpeck(quotes)) return false;
			CheckUsualGreeting(quotes, "on the next visit");
			SELFTEST_PHASE(USUAL_LEFT);
			return false;
		}

		case USUAL_LEFT:
			if (!LeaveLaptop()) return false;
			Check(SaveGame("laptopquest-greeted", "laptopquest-greeted"), "the game can be saved after Speck's second greeting");
			Load("laptopquest-greeted");
			SELFTEST_PHASE(USUAL_LOADED);
			return false;

		case USUAL_LOADED:
		{
			static bool laptop = false;
			if (!laptop)
			{
				if (!IsSettledIn(GAME_SCREEN)) return false;
				SetPendingNewScreen(LAPTOP_SCREEN);
				laptop = true;
				return false;
			}
			std::vector<UINT16> quotes;
			if (!ListenToSpeck(quotes)) return false;
			CheckUsualGreeting(quotes, "after loading");
			laptop = false;
			return true;
		}

		case JA2_LAPTOP:
		{
			if (!VisitSites(WORKING_SITES)) return false;
			// Jagged Alliance 2 gives no gifts
			CheckGifts(Hire(AIM_MERC_AFTER, MERC_TYPE__AIM_MERC), {}, "the merc of A.I.M. in Jagged Alliance 2");
			CheckGifts(Hire(BIFF, MERC_TYPE__MERC), {}, "the merc of M.E.R.C. in Jagged Alliance 2");
			std::vector<QuestMail> ub_mails = QuestMails(true);
			ub_mails.insert(ub_mails.end(), SECTOR_MAILS.begin(), SECTOR_MAILS.end());
			ub_mails.push_back({ UB::MAIL_UNDERSTANDING, MAIL_ENRICO });
			// Enrico's mail asking for contact has the place of his
			// congratulations in Jagged Alliance 2
			static_assert(UB::MAIL_MAKE_CONTACT.offset == ENRICO_CONGRATS);
			std::erase_if(ub_mails, [](QuestMail const& q) { return q.text.offset == ENRICO_CONGRATS; });
			Check(CountMails() > 0, "Jagged Alliance 2 has its mails");
			Check(!g_gameStates.HasKey("ub.laptop.quest_end") && !g_gameStates.HasKey("ub.mail.sector_flags"),
				"Jagged Alliance 2 keeps no state of the mails of Unfinished Business");
			for (Email const* m = pEmailList; m; m = m->Next)
			{
				Check(m->ubSender != UB::MAIL_SENDER_MIGUEL, "Jagged Alliance 2 has no mail from Miguel");
				Check(SenderName(m->ubSender) == pSenderNameList[m->ubSender], ST::format("the sender of the mail at {} is shown as in Jagged Alliance 2", m->usOffset));
				for (QuestMail const& q : ub_mails)
				{
					Check(m->usOffset != q.text.offset || m->usLength != q.text.length || m->ubSender != q.sender,
						ST::format("Jagged Alliance 2 sends no mail of Unfinished Business, the mail at {} comes from {}", m->usOffset, m->ubSender));
				}
			}
			return true;
		}
	}
	return false;
}
