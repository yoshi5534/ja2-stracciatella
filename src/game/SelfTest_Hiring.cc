#include "SelfTest_Hiring.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "AIM.h"
#include "AIMListingModel.h"
#include "AIMMembers.h"
#include "AIMPolicies.h"
#include "Assignments.h"
#include "Button_System.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "EDT.h"
#include "EMail.h"
#include "Faces.h"
#include "FileMan.h"
#include "Finances.h"
#include "Font.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameLoop.h"
#include "GameInstance.h"
#include "GameScreen.h"
#include "JAScreens.h"
#include "Laptop.h"
#include "LaptopSave.h"
#include "Logger.h"
#include "Map_Information.h"
#include "MapScreen.h"
#include "MERCListingModel.h"
#include "MercPortrait.h"
#include "MercProfile.h"
#include "Mercs.h"
#include "Mercs_Files.h"
#include "Merc_Contract.h"
#include "Merc_Hiring.h"
#include "Message.h"
#include "MessageBoxScreen.h"
#include "MouseSystem.h"
#include "NewStrings.h"
#include "Overhead.h"
#include "Personnel.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "ScreenIDs.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Find.h"
#include "Soldier_Profile.h"
#include "Speck_Quotes.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Tactical_Save.h"
#include "Text.h"
#include "Timer_Control.h"
#include "UILayout.h"
#include "UB_EMail.h"
#include "UB_GameStart.h"
#include "UB_Items.h"
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"
#include "VObject.h"
#include "WorldDef.h"
#include "World_Items.h"

#include <string_theory/format>
#include <string_theory/string>

#include <algorithm>
#include <exception>
#include <initializer_list>
#include <set>
#include <vector>

extern UINT8 gbCurrentIndex;
extern BOOLEAN gfTacticalDoHeliRun;

using namespace SelfTest;

namespace
{

/** The merc hired on the M.E.R.C. site */
ProfileID gMercHired = NO_PROFILE;
/** The merc hired on the A.I.M. site */
ProfileID gHired = NO_PROFILE;
/** The mercs hired after the landing */
std::vector<ProfileID> gLaterHires;
/** The balance before the transfer of the funds */
INT32 gBalance = 0;
/** What the gear of the merc costs, before the hiring sets it to nothing */
INT32 gGearCost = 0;
/** What the profile of the merc carries */
std::multiset<UINT16> gGear;


ST::string const& NewString(size_t const id)
{
	return *GCM->getNewString(id);
}


ST::string ButtonText(GUI_BUTTON const& b)
{
	return ST::string::from_utf32(b.codepoints.data(), b.codepoints.size());
}


/** The button that shows the given text, if there is one. */
GUI_BUTTON* FindButton(ST::string const& text)
{
	for (GUI_BUTTON* const b : ButtonList)
	{
		if (b && ButtonText(*b) == text) return b;
	}
	return nullptr;
}


int CountButtons(std::initializer_list<ST::string> const texts)
{
	int n = 0;
	for (GUI_BUTTON const* const b : ButtonList)
	{
		if (!b) continue;
		ST::string const text = ButtonText(*b);
		n += std::count(texts.begin(), texts.end(), text);
	}
	return n;
}


/** Clicks the button that shows the given text as soon as it is there and
 * enabled. Returns whether it did. */
bool Click(ST::string const& text)
{
	GUI_BUTTON* const b = FindButton(text);
	if (!b || !b->Enabled()) return false;
	b->ClickCallback(b, MSYS_CALLBACK_REASON_POINTER_UP);
	return true;
}


/** Has the laptop shown the given page for some frames? Confirms the message
 * boxes on the way, the connection is slow when it rains. */
bool IsOnPage(LaptopMode const page)
{
	if (guiCurrentScreen == MSG_BOX_SCREEN) PressKey(SDLK_RETURN);
	static int frames = 0;
	if (guiCurrentScreen != LAPTOP_SCREEN || fLoadPendingFlag ||
			guiCurrentLaptopMode != page || guiPreviousLaptopMode != page)
	{
		frames = 0;
		return false;
	}
	if (++frames < 30) return false;
	frames = 0;
	return true;
}


/** The cheapest merc of A.I.M. that HireMercs() leaves alone */
ProfileID ChooseAimMerc()
{
	ProfileID chosen = NO_PROFILE;
	for (auto const* const listing : *GCM->aimListings())
	{
		ProfileID const id = listing->profileID;
		if (id < NUM_HIRED - 1) continue;
		if (chosen == NO_PROFILE || GetProfile(id).uiWeeklySalary < GetProfile(chosen).uiWeeklySalary) chosen = id;
	}
	Check(chosen != NO_PROFILE, "A.I.M. has a merc to hire");
	return chosen;
}


/** Unfinished Business reads its own policies, which have three paragraphs
 * more. Each section still has its title. */
void CheckPolicies()
{
	std::vector<ST::string> const titles = GetAimPolicyTitles();
	Check(titles.size() == 9, ST::format("the policies have 9 sections, not {}", titles.size()));
	for (size_t i = 0; i != titles.size(); ++i)
	{
		ST::string const number = ST::format("{}.0", i + 1);
		Check(titles[i].starts_with(number), ST::format("section {} has its title, not \"{}\"", number, titles[i]));
	}
	if (!UB::IsActive()) return;
	// The last paragraph of aimpol25.edt, the policies of Jagged Alliance 2 end three paragraphs earlier
	ST::string last;
	try { last = EDTFile(EDTFile::AIM_POLICIES).at(48); } catch (std::exception const&) {}
	Check(!last.empty(), "the policies of Unfinished Business have 49 paragraphs");
}


void CheckAds()
{
	bool const ub = UB::IsActive();
	LaptopSaveInfo.fBobbyRSiteCanBeAccessed = TRUE;
	Check(AimAdvertisesBobbyRay() != ub, ST::format("A.I.M. {} Bobby Ray's", ub ? "doesn't advertise" : "advertises"));
	LaptopSaveInfo.fBobbyRSiteCanBeAccessed = FALSE;
}


/** Only mercs of A.I.M. and M.E.R.C. start the game on another assignment,
 * and Gaston is always there in Unfinished Business. At a level of 40 every
 * other merc would surely be away. Changes the profiles, a new game follows. */
void CheckOnAssignment()
{
	// Unfinished Business walks the profiles up to Gaston, and skips the dead
	auto const& listings = *GCM->aimListings();
	auto const listing = std::find_if(listings.begin(), listings.end(), [](AIMListingModel const* const l)
		{ return l->profileID < UB::GASTON && GetProfile(l->profileID).bMercStatus != MERC_IS_DEAD; });
	Check(listing != listings.end(), "A.I.M. lists a living merc before Gaston");
	ProfileID const aim_merc = (*listing)->profileID;
	GetProfile(aim_merc).bExpLevel = 40;
	GetProfile(UB::GASTON).bExpLevel = 40;
	StartSomeMercsOnAssignment();

	for (auto const* const profile : GCM->listMercProfiles())
	{
		if (profile->isAIMMerc() || profile->isMERCMerc()) continue;
		Check(profile->getStruct().bMercStatus != MERC_WORKING_ELSEWHERE,
			ST::format("profile {} is not away", profile->getID()));
	}
	Check(GetProfile(aim_merc).bMercStatus == MERC_WORKING_ELSEWHERE, "a merc of A.I.M. at level 40 is away");
	if (!UB::IsActive()) return;
	MERCPROFILESTRUCT const& gaston = GetProfile(UB::GASTON);
	Check(gaston.bMercStatus == MERC_OK && gaston.uiDayBecomesAvailable == 0, "Gaston is there from the start");
}


/** The mercs of M.E.R.C. in the order of the site. Larry is one listing,
 * sober or not, as in Jagged Alliance 2 of Stracciatella; the original has
 * both Larrys in the list, 13 in all. */
std::vector<ProfileID> MercListing()
{
	std::vector<ProfileID> ids;
	for (MERCListingModel const* const m : GCM->getMERCListings()) ids.push_back(m->profileID);
	return ids;
}


bool HasBookmark(INT32 const id)
{
	return std::find(std::begin(LaptopSaveInfo.iBookMarkList), std::end(LaptopSaveInfo.iBookMarkList), id) != std::end(LaptopSaveInfo.iBookMarkList);
}


/** Unfinished Business gives Gaston and Stogie quotes of their own */
void CheckNewMercQuotes()
{
	struct Expected { ProfileID id; UINT16 advertise; UINT16 dead; UINT16 cross_sell; ProfileID plugged; };
	for (Expected const& e : { Expected{ UB::GASTON, SPECK_QUOTE_ADVERTISE_GASTON, SPECK_QUOTE_GASTON_DEAD, SPECK_QUOTE_PLAYER_HIRES_GASTON, FLO },
		Expected{ UB::STOGIE, SPECK_QUOTE_ADVERTISE_STOGIE, SPECK_QUOTE_STOGIE_DEAD, SPECK_QUOTE_PLAYER_HIRES_STOGIE, BIFF } })
	{
		auto const& listings = GCM->getMERCListings();
		auto const it = std::find_if(listings.begin(), listings.end(), [&](MERCListingModel const* const l) { return l->profileID == e.id; });
		Check(it != listings.end(), ST::format("M.E.R.C. lists profile {}", e.id));
		auto const one = [&](SpeckQuoteType const type) -> SpeckQuote
		{
			auto const quotes = (*it)->getQuotesByType(type);
			Check(quotes.size() == 1, ST::format("profile {} has one quote of type {}, not {}", e.id, int(type), quotes.size()));
			return quotes[0];
		};
		Check(one(SpeckQuoteType::ADVERTISE)->quoteID == e.advertise, ST::format("Speck advertises profile {} with quote {}", e.id, e.advertise));
		Check(one(SpeckQuoteType::MERC_DEAD)->quoteID == e.dead, ST::format("Speck mourns profile {} with quote {}", e.id, e.dead));
		SpeckQuote const cross = one(SpeckQuoteType::CROSS_SELL);
		Check(cross->quoteID == e.cross_sell && cross->relatedMercID == e.plugged,
			ST::format("hiring profile {} makes Speck plug profile {} with quote {}", e.id, e.plugged, e.cross_sell));
	}
}


/** After the hire of Larry Speck plugs Biff: quote 68 in Unfinished Business
 * as in the original, 63 in the data of Jagged Alliance 2 */
void CheckLarryCrossSell()
{
	auto const& listings = GCM->getMERCListings();
	auto const it = std::find_if(listings.begin(), listings.end(), [](MERCListingModel const* const l) { return l->profileID == LARRY_NORMAL; });
	Check(it != listings.end(), "M.E.R.C. lists Larry");
	auto const quotes = (*it)->getQuotesByType(SpeckQuoteType::CROSS_SELL);
	UINT16 const expected = UB::IsActive() ? SPECK_QUOTE_PLAYERS_HIRES_LARRY_SPECK_PLUGS_BIFF : SPECK_QUOTE_PLAYERS_HIRES_BIFF_SPECK_PLUGS_LARRY;
	Check(quotes.size() == 1 && quotes[0]->quoteID == expected && quotes[0]->relatedMercID == BIFF,
		ST::format("hiring Larry makes Speck plug Biff with quote {}", expected));
}


/** The game states keep the tags Speck says once in a game */
bool HasSpeckSaidOnce(UINT16 const quote)
{
	ST::string const key = ST::format("ub.speck.said_{}", quote);
	return g_gameStates.HasKey(key) && g_gameStates.Get<bool>(key);
}


/** Has Speck written about anything but a refund? In Unfinished Business he
 * writes only when he refunds the fee of a merc dismissed before the arrival. */
bool HasMailFromSpeck()
{
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		bool const refund = UB::IsActive() && m->usOffset == UB::MAIL_MERC_REFUND.offset;
		if (m->ubSender == SPECK_FROM_MERC && !refund) return true;
	}
	return false;
}



Email const* LastMail()
{
	Email const* last = nullptr;
	for (Email const* m = pEmailList; m; m = m->Next) last = m;
	return last;
}


/** The account, the list of mercs and the site on the first day. In
 * Unfinished Business the account is open, all mercs are there and the site
 * is in the bookmarks. In Jagged Alliance 2 Speck writes first and the later
 * mercs come one by one. */
void CheckMercSiteAtStart()
{
	std::vector<ProfileID> const ids = MercListing();
	UINT8 const last = LaptopSaveInfo.gubLastMercIndex;
	CheckLarryCrossSell();
	if (UB::IsActive())
	{
		std::vector<ProfileID> const expected = { BIFF, HAYWIRE, GASKET, RAZOR, FLO, GUMPY, BUBBA, LARRY_NORMAL, NUMB, COUGAR, UB::GASTON, UB::STOGIE };
		Check(ids == expected, "M.E.R.C. lists its mercs in the order of Unfinished Business, Gaston and Stogie at the end");
		Check(last == ids.size() - 1, ST::format("all mercs of M.E.R.C. are there from day 1, not up to {}", last));
		Check(LaptopSaveInfo.gubPlayersMercAccountStatus == MERC_ACCOUNT_VALID, "the account at M.E.R.C. is open from the start");
		Check(HasBookmark(MERC_BOOKMARK), "M.E.R.C. is in the bookmarks from the start");
		Check(!HasMailFromSpeck(), "Speck doesn't write");
		CheckNewMercQuotes();

		auto const& listings = GCM->getMERCListings();
		for (size_t i = ids.size() - 2; i != ids.size(); ++i)
		{
			MERCListingModel const* const m = listings[i];
			Check(!m->description.empty(), ST::format("profile {} has a biography", m->profileID));
			for (size_t j = 0; j != i; ++j)
			{
				Check(listings[j]->description != m->description, ST::format("profile {} has a biography of their own", m->profileID));
			}
			MERCPROFILESTRUCT const& p = GetProfile(m->profileID);
			bool portrait = false;
			try { AutoSGPVObject face(LoadBigPortrait(p)); portrait = true; } catch (std::exception const&) {}
			Check(portrait, ST::format("profile {} has a portrait", m->profileID));
			Check(p.uiWeeklySalary > 0, ST::format("profile {} has a fee", m->profileID));
		}
	}
	else
	{
		Check(ids.size() == 10, ST::format("M.E.R.C. lists 10 mercs, not {}", ids.size()));
		Check(last < 6, ST::format("Bubba and the later mercs come later, the list ends at {}", last));
		Check(LaptopSaveInfo.gubPlayersMercAccountStatus == MERC_NO_ACCOUNT, "there is no account at M.E.R.C. at the start");
		Check(!HasBookmark(MERC_BOOKMARK), "M.E.R.C. is not in the bookmarks at the start");
	}
}


/** The last entry of the finances */
FinanceRecord LastFinanceRecord()
{
	return FinanceRecordsSince(FinanceFileSize() - FINANCE_RECORD_SIZE).back();
}


bool CarriesItem(SOLDIERTYPE const& s, UINT16 const item)
{
	for (OBJECTTYPE const& o : s.inv)
	{
		if (o.usItem == item) return true;
	}
	return false;
}


/** The total cost personnel shows for the merc: in Unfinished Business the
 * fee, in Jagged Alliance 2 what was paid so far */
void CheckPersonnelTotalCost(SOLDIERTYPE const& s, ST::string const& expected)
{
	ST::string const cost = GetPersonnelTotalCostString(s);
	Check(cost == expected, ST::format("personnel shows the total cost for profile {}: expected {}, got {}", s.ubProfile, expected, cost));
}


/** The merc of M.E.R.C. has been hired: in Unfinished Business for the fee,
 * up front, with an umbrella. In Jagged Alliance 2 the bill comes later. */
void CheckMercHired()
{
	SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(gMercHired);
	Check(s != nullptr, "the merc of M.E.R.C. is hired");
	Check(s->ubWhatKindOfMercAmI == MERC_TYPE__MERC, "the merc comes from M.E.R.C.");
	MERCPROFILESTRUCT const& p = GetProfile(gMercHired);
	INT32 const charged = gBalance - LaptopSaveInfo.iCurrentBalance;
	if (UB::IsActive())
	{
		Check(charged == INT32(p.uiWeeklySalary), ST::format("M.E.R.C. charges the fee of {} up front, not {}", p.uiWeeklySalary, charged));
		FinanceRecord const r = LastFinanceRecord();
		Check(r.code == PAY_SPECK_FOR_MERC && r.second_code == gMercHired && r.amount == -INT32(p.uiWeeklySalary),
			ST::format("the finances show the fee for the merc, not code {}, profile {}, amount {}", r.code, r.second_code, r.amount));
		Check(CarriesItem(*s, UB::MERC_UMBRELLA), "the merc of M.E.R.C. brings an umbrella");
		// The gifts of M.E.R.C. wait for the laptop quest
		Check(!CarriesItem(*s, UB::CHE_GUEVARA_CANTEEN) && !CarriesItem(*s, UB::MERC_WRISTWATCH) && !CarriesItem(*s, UB::SAM_GARVER_COMBAT_KNIFE),
			"the merc of M.E.R.C. brings no gifts before the laptop quest");
		CheckPersonnelTotalCost(*s, SPrintMoney(p.uiWeeklySalary));
	}
	else
	{
		Check(charged == 0, ST::format("M.E.R.C. charges nothing up front, not {}", charged));
		CheckPersonnelTotalCost(*s, SPrintMoney(0));
		Check(p.iMercMercContractLength == 1, "the bill of M.E.R.C. counts the first day");
		Check(!CarriesItem(*s, __ITEM_70), "the merc brings nothing extra");
	}
}


/** The daily rate personnel shows for the merc of the profile on the team */
void CheckPersonnelDailyRate(ProfileID const id, ST::string const& expected)
{
	ST::string const rate = GetPersonnelDailyRateString(*FindSoldierByProfileIDOnPlayerTeam(id));
	Check(rate == expected, ST::format("personnel shows the daily rate for profile {}: expected {}, got {}", id, expected, rate));
}


/** Days later, M.E.R.C. still wants no money and the site is up. Personnel
 * shows no daily rate, as for every merc in Unfinished Business. */
void CheckMercStays()
{
	Check(FindSoldierByProfileIDOnPlayerTeam(gMercHired) != nullptr, ST::format("the merc of M.E.R.C. is still there on day {}", GetWorldDay()));
	Check(LaptopSaveInfo.gubPlayersMercAccountStatus == MERC_ACCOUNT_VALID, ST::format("the account at M.E.R.C. is in order, not {}", LaptopSaveInfo.gubPlayersMercAccountStatus));
	Check(!LaptopSaveInfo.fMercSiteHasGoneDownYet, "the site of M.E.R.C. never goes down");
	Check(!HasMailFromSpeck(), "Speck doesn't write, neither for money nor about new mercs");
	CheckPersonnelDailyRate(gMercHired, gpStrategicString[STR_PB_NOTAPPLICABLE_ABBREVIATION]);
}


/** The character of the profile on the team, recruited as the player does */
void Recruit(ProfileID const id)
{
	SOLDIERCREATE_STRUCT c{};
	c.bTeam            = CIV_TEAM;
	c.ubProfile        = id;
	c.sSector          = gWorldSector;
	c.sInsertionGridNo = FirstMerc().sGridNo;
	SOLDIERTYPE* const s = TacticalCreateSoldier(c);
	Check(s != nullptr, ST::format("profile {} can be created", id));
	AddSoldierToSector(s);
	Check(RecruitRPC(id), ST::format("profile {} can be recruited", id));
	Check(FindSoldierByProfileIDOnPlayerTeam(id) != nullptr, ST::format("profile {} is on the team", id));
}


/** The size of the finances before the days with Biggens */
UINT32 gFinancesBeforeBiggens = 0;

/** In Unfinished Business, Biggens takes his fee once, when the player hires
 * him. Devin of Jagged Alliance 2 wants his salary every day. */
void CheckBiggensPaid(int const days)
{
	MERCPROFILESTRUCT const& p = GetProfile(UB::BIGGENS);
	Check(p.sSalary > 0, ST::format("profile {} has a salary", UB::BIGGENS));
	int payments = 0;
	for (FinanceRecord const& r : FinanceRecordsSince(gFinancesBeforeBiggens))
	{
		if (r.code != PAYMENT_TO_NPC || r.second_code != UB::BIGGENS) continue;
		++payments;
		Check(r.amount == -p.sSalary, ST::format("the daily salary is {}, not {}", p.sSalary, -r.amount));
	}
	int const expected = UB::IsActive() ? 0 : days;
	Check(payments == expected, ST::format("profile {} is paid {} times in {} days, not {}", UB::BIGGENS, expected, days, payments));
	Check(p.iBalance == 0, ST::format("the player owes profile {} nothing, not {}", UB::BIGGENS, -p.iBalance));
	Check(FindSoldierByProfileIDOnPlayerTeam(UB::BIGGENS) != nullptr, ST::format("profile {} is still on the team", UB::BIGGENS));
	CheckPersonnelDailyRate(UB::BIGGENS, UB::IsActive() ? gpStrategicString[STR_PB_NOTAPPLICABLE_ABBREVIATION] : SPrintMoney(p.sSalary));
}


/** The merc of the given kind, hired to arrive in a day */
SOLDIERTYPE& HireInTransit(ProfileID const id, INT8 const kind)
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
	return *s;
}


/** Another merc of A.I.M., who is not on the team */
ProfileID OtherAimMerc()
{
	for (auto const* const listing : *GCM->aimListings())
	{
		ProfileID const id = listing->profileID;
		if (id >= NUM_HIRED && id != gHired && !FindSoldierByProfileIDOnPlayerTeam(id)) return id;
	}
	Check(false, "A.I.M. has another merc to hire");
	return NO_PROFILE;
}


/** How many items lie in the sector */
size_t ItemsIn(SGPSector const& sector)
{
	size_t n = 0;
	if (gfWorldLoaded && sector == gWorldSector)
	{
		for (WORLDITEM const& wi : gWorldItems) n += wi.fExists ? 1 : 0;
	}
	else
	{
		for (WORLDITEM const& wi : LoadWorldItemsFromTempItemFile(sector)) n += wi.fExists ? 1 : 0;
	}
	return n;
}


size_t CountEvents(StrategicEventKind const kind)
{
	size_t n = 0;
	for (STRATEGICEVENT const* i = gpEventList; i; i = i->next)
	{
		if (i->ubCallbackID == kind) ++n;
	}
	return n;
}


bool IsListed(INT16 const (&list)[256], ProfileID const id)
{
	return std::find(std::begin(list), std::end(list), id) != std::end(list);
}


/** The merc dismissed before the arrival */
struct Leaver
{
	ProfileID id;
	INT8      kind;
	SGPSector sector;
	size_t    items;
	INT32     refund;
	INT32     balance;
	size_t    arrivals;
	int       mails;
};
Leaver gLeaver;


/** Dismisses the merc of the given kind on the way, in the contract menu.
 * Only Unfinished Business has the menu for a merc who hasn't arrived. */
bool DismissInTransit(ProfileID const id, INT8 const kind)
{
	size_t const arrivals = CountEvents(EVENT_DELAYED_HIRING_OF_MERC);
	SOLDIERTYPE& s = HireInTransit(id, kind);
	Check(CountEvents(EVENT_DELAYED_HIRING_OF_MERC) == arrivals + 1, "the arrival of the merc is planned");
	bool const can = CanExtendContractForSoldier(&s);
	Check(can == UB::IsActive(), ST::format("the contract menu {} for a merc on the way", UB::IsActive() ? "opens" : "doesn't open"));
	if (!can) return false;

	INT32 const fee = INT32(GetProfile(id).uiWeeklySalary);
	gLeaver = Leaver{ id, kind, s.sSector, ItemsIn(s.sSector), kind == MERC_TYPE__MERC ? fee - 10 : fee, LaptopSaveInfo.iCurrentBalance, arrivals, CountMails() };
	Check(std::any_of(std::begin(s.inv), std::end(s.inv), [](OBJECTTYPE const& o) { return o.usItem != NOTHING; }), "the merc on the way carries the gear");
	// The player picks the merc for the contract menu
	SetInfoChar(&s);
	DismissMercInContractMenu(s);
	return true;
}


/** One mail tells of the refund: from A.I.M. or from Speck, about the merc */
void CheckRefundMail()
{
	bool const aim = gLeaver.kind == MERC_TYPE__AIM_MERC;
	UB::MailText const text = aim ? UB::MAIL_AIM_REFUND : UB::MAIL_MERC_REFUND;
	UINT8 const sender = aim ? AIM_SITE : SPECK_FROM_MERC;
	int const mails = CountMails();
	Check(mails == gLeaver.mails + 1, ST::format("one mail tells of the refund, not {}", mails - gLeaver.mails));
	Email const* const m = LastMail();
	Check(m->usOffset == text.offset && m->usLength == text.length && m->ubSender == sender && m->uiSecondData == gLeaver.id,
		ST::format("the mail of the refund is {}+{} from {} about profile {}, not {}+{} from {} about profile {}",
			text.offset, text.length, sender, gLeaver.id, m->usOffset, m->usLength, m->ubSender, m->uiSecondData));
}


/** The merc who never arrived has left: A.I.M. gives the whole fee back,
 * M.E.R.C. keeps 10 dollars. The gear goes with the merc, and personnel
 * doesn't list the merc as departed. */
void CheckRefund()
{
	ProfileID const id = gLeaver.id;
	Check(!FindSoldierByProfileIDOnPlayerTeam(id), ST::format("profile {} has left the team", id));
	INT32 const refund = LaptopSaveInfo.iCurrentBalance - gLeaver.balance;
	Check(refund == gLeaver.refund, ST::format("profile {} is refunded {}, not {}", id, gLeaver.refund, refund));
	FinanceRecord const r = LastFinanceRecord();
	Check(r.code == HIRED_MERC && r.second_code == id && r.amount == gLeaver.refund,
		ST::format("the finances show the refund, not code {}, profile {}, amount {}", r.code, r.second_code, r.amount));
	size_t const items = ItemsIn(gLeaver.sector);
	Check(items == gLeaver.items, ST::format("the gear is not left in {}: {} items, not {}", gLeaver.sector, gLeaver.items, items));
	Check(CountEvents(EVENT_MERC_LEAVE_EQUIP_IN_OMERTA) == 0 && CountEvents(EVENT_MERC_LEAVE_EQUIP_IN_DRASSEN) == 0, "no gear is shipped");
	Check(CountEvents(EVENT_DELAYED_HIRING_OF_MERC) == gLeaver.arrivals, "the merc doesn't arrive any more");
	Check(!PauseStateLocked(), "the dismissal leaves the pause unlocked");
	Check(!IsListed(LaptopSaveInfo.ubLeftCharactersList, id) && !IsListed(LaptopSaveInfo.ubOtherCharactersList, id),
		ST::format("personnel doesn't list profile {} as departed", id));
	CheckRefundMail();
}


/** What ScreenMsg() shows */
std::vector<ST::string> gMessages;

void RecordMessage(ST::string const& str)
{
	gMessages.push_back(str);
}


/** The quotes of the merc, on the A.I.M. site and when he is dismissed */
std::vector<UINT16> gQuotes;
/** The quotes of Speck since the last check, and all of the test */
std::vector<UINT16> gSpeckQuotes;
std::vector<UINT16> gAllSpeckQuotes;

void RecordHiringQuote(UINT8 const character, UINT16 const quote)
{
	if (character == gHired) gQuotes.push_back(quote);
	if (character == SPECK)
	{
		gSpeckQuotes.push_back(quote);
		gAllSpeckQuotes.push_back(quote);
	}
}


ST::string Describe(std::vector<UINT16> const& quotes)
{
	ST::string s;
	for (UINT16 const q : quotes) s += ST::format(" {}", q);
	return s;
}


/** Where the merc of A.I.M. is moved to be dismissed: in Unfinished Business
 * a tunnel and a sector past it, nobody leaves there. */
std::vector<SGPSector> const LOCKED_SECTORS = { SGPSector(14, 10, 1), SGPSector(16, 4, 0) };
size_t gLockCase = 0;
SGPSector gLockHome;


void TryToDismissEast()
{
	SOLDIERTYPE& s = *FindSoldierByProfileIDOnPlayerTeam(gHired);
	gLockHome = s.sSector;
	s.sSector = LOCKED_SECTORS[gLockCase];
	Check(UB::CanMercLeaveTeam(s) != UB::IsActive(), ST::format("the merc {} leave the team in {}", UB::IsActive() ? "can't" : "can", s.sSector));
	gMessages.clear();
	gOnScreenMsg = RecordMessage;
	gQuotes.clear();
	// He would not say the same quote twice in a row
	gTacticalStatus.ubLastQuoteProfileNUm = NO_PROFILE;
	// The player picks the merc for the contract menu
	SetInfoChar(&s);
	DismissMercInContractMenu(s);
}


/** In Unfinished Business the merc stays, says why, and nothing more happens */
void CheckStaysEast()
{
	gOnScreenMsg = nullptr;
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(gHired);
	Check(s != nullptr, ST::format("the merc stays on the team in {}", LOCKED_SECTORS[gLockCase]));
	// The merc of A.I.M. has none of the quotes of Unfinished Business
	Check(gQuotes == std::vector<UINT16>{ QUOTE_REFUSING_ORDER },
		ST::format("the merc says why he stays (quote {}) and doesn't get ready to leave, said:{}", QUOTE_REFUSING_ORDER, Describe(gQuotes)));
	Check(gMessages.empty(), ST::format("nothing appears on the screen, not {} messages", gMessages.size()));
	s->sSector = gLockHome;
	SGPSector west = gLockHome;
	west.x = 13;
	SOLDIERTYPE probe = *s;
	probe.sSector = west;
	Check(UB::CanMercLeaveTeam(probe), "a merc can leave the team west of column 14");
}


bool HasSpeckSaid(UINT16 const quote)
{
	return std::find(gSpeckQuotes.begin(), gSpeckQuotes.end(), quote) != gSpeckQuotes.end();
}


/** Without sound Speck talks as long as it takes to read his text, the test
 * reads faster */
void HurrySpeck()
{
	FACETYPE* const f = gpCurrentTalkingFace;
	if (f && f->ubCharacterNum == SPECK && !f->fValidSpeech) f->uiTalkingDuration = 0;
}


/** Has Speck said something and been quiet for some frames since? */
bool SpeckHasSpoken()
{
	static int frames = 0;
	// The face of the video stays the talking face after the last quote
	FACETYPE const* const f = gpCurrentTalkingFace;
	if (gSpeckQuotes.empty() || !DialogueQueueIsEmpty() || (f && f->fTalking))
	{
		frames = 0;
		return false;
	}
	return ++frames >= 30;
}


void CheckSpeckSaid(std::vector<UINT16> const& expected, ST::string const& when)
{
	Check(gSpeckQuotes == expected, ST::format("Speck says{} {}, not{}", Describe(expected), when, Describe(gSpeckQuotes)));
	gSpeckQuotes.clear();
}


/** After a hire Speck plugs a merc, says the tags of Unfinished Business
 * once in a game and thanks the player */
void CheckSpeckThanks(std::vector<UINT16> const& before, std::vector<UINT16> const& after)
{
	std::vector<UINT16> expected = before;
	UINT16 const thanks = HasSpeckSaid(SPECK_QUOTE_GENERIC_THANKS_FOR_HIRING_MERCS_1)
		? SPECK_QUOTE_GENERIC_THANKS_FOR_HIRING_MERCS_1
		: SPECK_QUOTE_GENERIC_THANKS_FOR_HIRING_MERCS_2;
	expected.push_back(thanks);
	expected.insert(expected.end(), after.begin(), after.end());
	CheckSpeckSaid(expected, "after the hire");
}


/** Speck of Unfinished Business never says the openings of Jagged Alliance 2:
 * not about the account, his business or new mercs, the first death or Flo's
 * wedding, nor the idle tags and the thanks for payments */
void CheckNoJA2Openings()
{
	for (UINT16 const q : gAllSpeckQuotes)
	{
		bool const ja2 =
			(q <= SPECK_QUOTE_ALTERNATE_OPENING_TAG_FIRST_MERC_DIES && q != SPECK_QUOTE_ALTERNATE_OPENING_12_PLAYERS_LOST_MERCS) ||
			q == SPECK_QUOTE_ALTERNATE_OPENING_TAG_FLO_MARRIED_A_COUSIN_BIFF_IS_ALIVE ||
			(q >= SPECK_QUOTE_ALTERNATE_OPENING_TAG_ON_AFTER_OTHER_TAGS_1 && q <= SPECK_QUOTE_PLAYER_MAKES_PARTIAL_PAYMENT);
		Check(!ja2, ST::format("Speck never says quote {} of Jagged Alliance 2", q));
	}
}


/** Only in Jagged Alliance 2 the merc asks how long the contract should be */
void CheckContractQuestion()
{
	bool const asked = std::find(gQuotes.begin(), gQuotes.end(), QUOTE_LENGTH_OF_CONTRACT) != gQuotes.end();
	Check(asked != UB::IsActive(), ST::format("the merc {} about the length of the contract", UB::IsActive() ? "doesn't ask" : "asks"));
}


/** One contract and the gear in Unfinished Business, the choices of Jagged
 * Alliance 2 without. */
void CheckTerms()
{
	bool const ub = UB::IsActive();
	int const ja2_contracts = CountButtons({ VideoConfercingText[AIM_MEMBER_ONE_DAY],
		VideoConfercingText[AIM_MEMBER_ONE_WEEK], VideoConfercingText[AIM_MEMBER_TWO_WEEKS] });
	int const ja2_gear = CountButtons({ VideoConfercingText[AIM_MEMBER_NO_EQUIPMENT],
		VideoConfercingText[AIM_MEMBER_BUY_EQUIPMENT] });
	int const one_time_fee = CountButtons({ NewString(NS_AIM_ONE_TIME_FEE) });
	int const gear_included = CountButtons({ NewString(NS_AIM_GEAR_INCLUDED) });
	Check(ja2_contracts == (ub ? 0 : 3), ST::format("there are {} contract lengths, not {}", ub ? 0 : 3, ja2_contracts));
	Check(ja2_gear == (ub ? 0 : 2), ST::format("there are {} choices of gear, not {}", ub ? 0 : 2, ja2_gear));
	Check(one_time_fee == (ub ? 1 : 0), ST::format("there are {} buttons for a one-time fee, not {}", ub ? 1 : 0, one_time_fee));
	Check(gear_included == (ub ? 1 : 0), ST::format("there are {} buttons for the gear, not {}", ub ? 1 : 0, gear_included));
}


void CheckHired()
{
	SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(gHired);
	Check(s != nullptr, "the merc is hired");
	Check(s->ubWhatKindOfMercAmI == MERC_TYPE__AIM_MERC, "the merc comes from A.I.M.");
	MERCPROFILESTRUCT const& p = GetProfile(gHired);
	INT32 const charged = gBalance - LaptopSaveInfo.iCurrentBalance;

	std::multiset<UINT16> carried;
	for (OBJECTTYPE const& o : s->inv)
	{
		if (o.usItem != NOTHING) carried.insert(o.usItem);
	}
	bool const has_gear = std::includes(carried.begin(), carried.end(), gGear.begin(), gGear.end());
	Check(!gGear.empty(), "the merc has gear");

	if (UB::IsActive())
	{
		Check(charged == INT32(p.uiWeeklySalary), ST::format("the fee of {} is charged, not {}", p.uiWeeklySalary, charged));
		Check(s->usMedicalDeposit == 0, "there is no deposit");
		Check(has_gear, "the gear comes with the merc");
		// The knife of A.I.M. waits for the laptop quest
		Check(carried.count(UB::SAM_GARVER_COMBAT_KNIFE) == gGear.count(UB::SAM_GARVER_COMBAT_KNIFE),
			"the merc of A.I.M. brings no gift before the laptop quest");
	}
	else
	{
		INT32 const expected = p.uiWeeklySalary + p.sMedicalDepositAmount + gGearCost;
		Check(charged == expected, ST::format("a week, the deposit and the gear cost {}, not {}", expected, charged));
		Check(s->usMedicalDeposit == p.sMedicalDepositAmount, "the deposit is paid");
		Check(has_gear, "the gear is bought");
		Check(s->iTotalContractLength == 7 && s->bTypeOfLastContract == CONTRACT_EXTEND_1_WEEK, "the contract runs a week");
	}
}


/** The cost of the current team in personnel, from the cost of each merc on
 * the map: in Unfinished Business the average fee, in Jagged Alliance 2 the
 * sum of the daily costs */
void CheckTeamCost()
{
	INT32 sum     = 0;
	INT32 n       = 0;
	INT32 highest = 0;
	INT32 lowest  = 999999;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->uiStatusFlags & SOLDIER_VEHICLE || s->bLife <= 0) continue;
		INT32 const cost = GetMapscreenDailyCost(*s);
		sum    += cost;
		n      += 1;
		highest = std::max(highest, cost);
		lowest  = std::min(lowest, cost);
	}
	Check(n > 0, "the team has mercs");
	PersonnelTeamCost const team = GetCostOfCurrentTeam();
	INT32 const daily = UB::IsActive() ? sum / n : sum;
	Check(team.daily == daily && team.highest == highest && team.lowest == lowest,
		ST::format("personnel shows the cost of the team: expected {}/{}/{}, got {}/{}/{}", daily, highest, lowest, team.daily, team.highest, team.lowest));
	ST::string const label    = GetPersonnelTeamCostLabel();
	ST::string const expected = UB::IsActive() ? NewString(NS_PERSONNEL_AVERAGE_COST) : pPersonelTeamStrings[2];
	Check(label == expected, ST::format("personnel labels the cost of the team: expected {}, got {}", expected, label));
	Check(!UB::IsActive() || label == "Average cost:", ST::format("the label in English is \"Average cost:\", not {}", label));
}


/** What the map screen shows of the contract of the merc */
void CheckMapDisplay(SOLDIERTYPE const& s)
{
	MERCPROFILESTRUCT const& p = GetProfile(s.ubProfile);
	ST::string const days = gpStrategicString[STR_PB_DAYS_ABBREVIATION];
	ST::string const contract = GetMapscreenContractString(s);
	ST::string const departure = GetMapscreenMercDepartureString(s, nullptr);
	ST::string const none = gpStrategicString[STR_PB_NOTAPPLICABLE_ABBREVIATION];
	INT32 const daily_cost = GetMapscreenDailyCost(s);
	if (UB::IsActive())
	{
		Check(s.iStartContractTime == 1, ST::format("the merc was hired on day 1, not {}", s.iStartContractTime));
		ST::string const expected = ST::format("{}{}", GetWorldDay(), days);
		Check(contract == expected, ST::format("the map shows the days since the hiring, {}, not {}", expected, contract));
		Check(daily_cost == INT32(p.uiWeeklySalary), ST::format("the map shows the fee {}, not {}", p.uiWeeklySalary, daily_cost));
		Check(departure == none, ST::format("the merc never departs, not {}", departure));
		ST::string const personnel_contract = GetPersonnelContractString(s);
		ST::string const personnel_rate = GetPersonnelDailyRateString(s);
		Check(personnel_contract == none, ST::format("personnel shows no contract, not {}", personnel_contract));
		Check(personnel_rate == none, ST::format("personnel shows no daily rate, not {}", personnel_rate));
		CheckPersonnelTotalCost(s, SPrintMoney(p.uiWeeklySalary));
	}
	else
	{
		ST::string const length = ST::format("/7{}", days);
		Check(contract.ends_with(length), ST::format("the map shows the time left of a week, not {}", contract));
		Check(daily_cost == INT32(p.uiWeeklySalary / 7), ST::format("the map shows a seventh of the weekly salary, not {}", daily_cost));
		Check(departure != none, "the map shows when the merc departs");
		ST::string const personnel_contract = GetPersonnelContractString(s);
		ST::string const personnel_rate = GetPersonnelDailyRateString(s);
		Check(personnel_contract.ends_with(ST::format("/ 7{}", days)), ST::format("personnel shows the time left of a week, not {}", personnel_contract));
		Check(personnel_rate == SPrintMoney(p.uiWeeklySalary / 7), ST::format("personnel shows a seventh of the weekly salary, not {}", personnel_rate));
		CheckPersonnelTotalCost(s, SPrintMoney(p.uiTotalCostToDate));
	}
	CheckTeamCost();
}


/** The merc is still there and nobody talks about leaving */
void CheckStays()
{
	CheckArrival();
	Check(!gfContractRenewalSquenceOn, "no contract runs out");
	Check(DialogueQueueIsEmptyAndNobodyIsTalking(), "nobody talks about the contract");
	SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(gHired);
	Check(s != nullptr, ST::format("the merc of A.I.M. is still there on day {}", GetWorldDay()));
	CheckMapDisplay(*s);
	CheckMercStays();
}


/** The afternoon of the given number of days later, when nothing of the
 * strategic AI comes in between */
UINT32 QuietDaysLater(UINT32 const days)
{
	UINT32 const end = ((GetWorldDay() + days) * 24 + 16) * 60;
	// The attacks of Unfinished Business have tests of their own
	UB::AttackState state = UB::LoadAttackState();
	state.last_battle = end;
	UB::SaveAttackState(state);
	DeleteAllStrategicEventsOfType(EVENT_UB_ATTACK_START_SECTOR);
	return end;
}


/** Saves the game and loads it again, then opens the tactical view, as the
 * load screen does at the end */
void SaveAndLoad()
{
	Save("hiring");
	// Nothing of the game states stays in memory
	g_gameStates.Clear();
	Load("hiring");
}


/** How long the greetings of Unfinished Business may take, which the test
 * skips as a player can */
constexpr UINT32 MAX_MS_GREETING = 60000;

/** How long the laptop may take to show Speck's page again */
constexpr UINT32 MAX_MS_PAGE = 10000;

/** hiring, or with Speck's visits hiring-speck */
bool gSpeck = false;


/** Both tests. hiring hires on the sites of M.E.R.C. and A.I.M., waits weeks
 * and lets mercs leave; hiring-speck visits Speck four times and lets the
 * mercs he hires after the laptop quest arrive. */
bool Step()
{
	static enum { START, MERC_SITE, SPECK_INTRO, SPECK_AWAY, SPECK_LAPTOP, SPECK_BACK, MERC_FILES, MERC_BROKE, MERC_CANT_AFFORD, MERC_HIRE, MERC_THANKS, AIM_SITE, SORTED, FACES, MEMBER, CONTACT, HIRE, TERMS, LEAVING, LANDING, WAITING, LOADED, WAITING_AFTER_LOAD,
		BIGGENS, BIGGENS_QUIET, BIGGENS_DAYS, DISMISS_MAP, DISMISS_CONFIRM, DISMISS_GONE, EAST_CONFIRM, EAST_STAYS, EAST_QUIET, EAST_GONE,
		SPECK_LEAVING, SPECK_LANDING, SPECK_LOADED, SPECK_WAITING, SPECK_MAP, SPECK_LATER, SPECK_LATER_VISIT, SPECK_LATER_FILES, SPECK_LATER_THANKS, LATER_LEAVING, LATER_SETTLING, LATER_ARRIVAL } phase = START;
	static UINT32 end;
	static UINT32 asked_at = 0;
	static UINT32 quiet_since = 0;
	bool const ub = UB::IsActive();
	HurrySpeck();
	switch (phase)
	{
		case START:
		{
			if (gSpeck)
			{
				StartNewGame();
				gSpeckQuotes.clear();
				gAllSpeckQuotes.clear();
				gOnCharacterDialogue = RecordHiringQuote;
				SetPendingNewScreen(LAPTOP_SCREEN);
				SELFTEST_PHASE(MERC_SITE);
				return false;
			}
			StartNewGame();
			CheckPolicies();
			CheckAds();
			CheckOnAssignment();
			StartNewGame();
			gHired = ChooseAimMerc();
			// Some mercs are randomly away at the start of a game
			MERCPROFILESTRUCT& p = GetProfile(gHired);
			p.bMercStatus           = MERC_OK;
			p.uiDayBecomesAvailable = 0;
			for (UINT16 const item : p.inv)
			{
				if (item != NOTHING) gGear.insert(item);
			}
			gSpeckQuotes.clear();
			gAllSpeckQuotes.clear();
			gOnCharacterDialogue = RecordHiringQuote;
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(MERC_SITE);
			return false;
		}

		case MERC_SITE:
			if (guiCurrentScreen != LAPTOP_SCREEN || !IsSettledIn(LAPTOP_SCREEN)) return false;
			CheckMercSiteAtStart();
			// Opened by now in Jagged Alliance 2, when the player has read the mail of Speck
			if (!ub) LaptopSaveInfo.gubPlayersMercAccountStatus = MERC_ACCOUNT_VALID;
			GoToWebPage(MERC_BOOKMARK);
			if (gSpeck)
			{
				SELFTEST_PHASE(SPECK_INTRO);
				return false;
			}
			// Leaving his page cuts Speck's greeting short
			SELFTEST_PHASE(MERC_FILES);
			return false;

		case SPECK_INTRO:
			// The first visit. Speck's introduction of Jagged Alliance 2 is long, its first quote is enough.
			if (ub)
			{
				if (!SpeckHasSpoken()) return false;
				CheckSpeckSaid({ SPECK_QUOTE_NEW_INTRO_1, SPECK_QUOTE_NEW_INTRO_2, SPECK_QUOTE_NEW_INTRO_3, SPECK_QUOTE_NEW_INTRO_4,
					SPECK_QUOTE_NEW_INTRO_5, SPECK_QUOTE_NEW_INTRO_6, SPECK_QUOTE_NEW_INTRO_7 }, "on the first visit");
			}
			else
			{
				if (gSpeckQuotes.empty()) return false;
				Check(gSpeckQuotes.front() == SPECK_QUOTE_FIRST_TIME_IN_0, ST::format("Speck begins the first visit with quote 0, not {}", gSpeckQuotes.front()));
			}
			SELFTEST_PHASE(SPECK_AWAY);
			return false;

		case SPECK_AWAY:
			// Speck greets the player on the first visit to his site each time the laptop opens
			if (guiCurrentScreen == LAPTOP_SCREEN)
			{
				// The first key may only close the bookmarks
				if (IsSettledIn(LAPTOP_SCREEN)) PressKey(SDLK_ESCAPE);
				return false;
			}
			if (!IsSettledIn(MAP_SCREEN)) return false;
			gSpeckQuotes.clear();
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(SPECK_LAPTOP);
			return false;

		case SPECK_LAPTOP:
			if (!IsSettledIn(LAPTOP_SCREEN)) return false;
			GoToWebPage(MERC_BOOKMARK);
			SELFTEST_PHASE(SPECK_BACK);
			return false;

		case SPECK_BACK:
			if (!SpeckHasSpoken()) return false;
			if (ub)
			{
				CheckSpeckSaid({ SPECK_QUOTE_DEFAULT_INTRO_HAVENT_HIRED_MERCS }, "on the next visit, before the first hire");
			}
			else
			{
				Check(gSpeckQuotes.front() == SPECK_QUOTE_ALTERNATE_OPENING_1_TOUGH_START, ST::format("Speck begins the second visit with quote 10, not {}", gSpeckQuotes.front()));
				gSpeckQuotes.clear();
			}
			SELFTEST_PHASE(MERC_FILES);
			return false;

		case MERC_FILES:
		{
			if (!IsOnPage(LAPTOP_MODE_MERC)) return false;
			// Gaston in Unfinished Business, who is always there, Biff in Jagged Alliance 2
			gMercHired = ub ? UB::GASTON : BIFF;
			MERCPROFILESTRUCT& p = GetProfile(gMercHired);
			if (!ub)
			{
				// Some mercs are randomly away at the start of a game
				p.bMercStatus           = MERC_OK;
				p.uiDayBecomesAvailable = 0;
			}
			std::vector<ProfileID> const ids = MercListing();
			auto const it = std::find(ids.begin(), ids.end(), gMercHired);
			Check(it != ids.end(), "the merc is on the list of M.E.R.C.");
			// As the files of M.E.R.C. would show them, one after the other
			gubCurMercIndex = UINT8(it - ids.begin());
			guiCurrentLaptopMode = LAPTOP_MODE_MERC_FILES;
			SELFTEST_PHASE(MERC_BROKE);
			return false;
		}

		case MERC_BROKE:
		{
			if (!IsOnPage(LAPTOP_MODE_MERC_FILES)) return false;
			MERCPROFILESTRUCT const& p = GetProfile(gMercHired);
			ST::string const salary = GetMercFilesSalaryString(p);
			ST::string const expected = ub ? SPrintMoney(p.uiWeeklySalary) : ST::format("{} {}", p.sSalary, MercInfo[MERC_FILES_PER_DAY]);
			Check(salary == expected, ST::format("the files show the price {}, not {}", expected, salary));
			{
				// The price stays in the stats box, right of its label
				MercFilesSalaryLayout const l = GetMercFilesSalaryLayout(p);
				Check(l.value == salary, "the files draw the price they show");
				int const label_end = l.label_x + StringPixLength(l.label, l.font);
				int const value_start = l.value_x + l.value_width - StringPixLength(l.value, l.font);
				int const value_end = l.value_x + l.value_width;
				Check(value_start > label_end, ST::format("the price starts at {}, right of its label '{}' ending at {}", value_start, l.label, label_end));
				if (ub)
				{
					Check(value_end <= MercFilesStatsBoxRight(), ST::format("the fee ends at {}, in the stats box ending at {}", value_end, MercFilesStatsBoxRight()));
					// As in the original: a short label, the fee right-justified
					// in the box from x 490 to 563, under the numbers of the stats
					Check(l.label == NewString(NS_MERC_FILES_FEE), ST::format("the fee has the label '{}', not '{}'", NewString(NS_MERC_FILES_FEE), l.label));
					Check(l.value_x == STD_SCREEN_X + 490 && l.value_width == 73,
						ST::format("the fee is right-justified in the box at {} of width 73, not at {} of width {}", STD_SCREEN_X + 490, l.value_x, l.value_width));
				}
			}
			SELFTEST_PHASE(MERC_HIRE);
			if (!ub) return false;
			// A dollar short of the fee. The next transaction reads the balance from the disk again.
			gBalance = LaptopSaveInfo.iCurrentBalance;
			LaptopSaveInfo.iCurrentBalance = INT32(p.uiWeeklySalary) - 1;
			Check(Click(MercInfo[MERC_FILES_HIRE]), "the hire button of M.E.R.C. can be clicked");
			Check(FindSoldierByProfileIDOnPlayerTeam(gMercHired) == nullptr, "M.E.R.C. hires nobody who can't pay the fee");
			Check(LaptopSaveInfo.iCurrentBalance == INT32(p.uiWeeklySalary) - 1, "M.E.R.C. charges nothing when the money is short");
			LaptopSaveInfo.iCurrentBalance = gBalance;
			asked_at = GetJA2Clock();
			SELFTEST_PHASE(MERC_CANT_AFFORD);
			return false;
		}

		case MERC_CANT_AFFORD:
			// Speck says it, back on his page, as in the original
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "no message box tells that the money is short");
			if (gSpeck)
			{
				if (!SpeckHasSpoken()) return false;
				Check(guiCurrentLaptopMode == LAPTOP_MODE_MERC, "the laptop shows Speck's page when the money is short");
				CheckSpeckSaid({ SPECK_QUOTE_PLAYER_CANT_AFFORD_TO_HIRE_MERC }, "when the money is short");
			}
			else if (!IsOnPage(LAPTOP_MODE_MERC))
			{
				// IsOnPage() would close a message box
				Check(GetJA2Clock() - asked_at < MAX_MS_PAGE, "the laptop shows Speck's page when the money is short");
				return false;
			}
			asked_at = 0;
			guiCurrentLaptopMode = LAPTOP_MODE_MERC_FILES;
			SELFTEST_PHASE(MERC_HIRE);
			return false;

		case MERC_HIRE:
			if (!IsOnPage(LAPTOP_MODE_MERC_FILES)) return false;
			// Speck plugs Flo after the hire of Gaston, Flo may be away at the start of a game
			if (ub)
			{
				MERCPROFILESTRUCT& flo = GetProfile(FLO);
				flo.bMercStatus           = MERC_OK;
				flo.uiDayBecomesAvailable = 0;
			}
			gSpeckQuotes.clear();
			gBalance = LaptopSaveInfo.iCurrentBalance;
			Check(Click(MercInfo[MERC_FILES_HIRE]), "the merc of M.E.R.C. can be hired");
			CheckMercHired();
			SELFTEST_PHASE(MERC_THANKS);
			return false;

		case MERC_THANKS:
			// IsOnPage() confirms the message about the arrival
			if (!IsOnPage(LAPTOP_MODE_MERC)) return false;
			if (gSpeck && !HasSpeckSaid(SPECK_QUOTE_GENERIC_THANKS_FOR_HIRING_MERCS_1) && !HasSpeckSaid(SPECK_QUOTE_GENERIC_THANKS_FOR_HIRING_MERCS_2)) return false;
			// Before the flight Unfinished Business doesn't tell where the merc
			// will arrive: that comes after Jerry's talk at the crash site
			Check(LaptopSaveInfo.sLastHiredMerc.fHaveDisplayedPopUpInLaptop == !ub,
				ub ? "the laptop doesn't tell where the merc arrives before the flight" : "the laptop tells where the merc arrives");
			if (!gSpeck)
			{
				SELFTEST_PHASE(AIM_SITE);
				return false;
			}
			if (!ub)
			{
				for (UINT16 const q : gSpeckQuotes) Check(q < SPECK_QUOTE_NEW_INTRO_1, ST::format("Speck of Jagged Alliance 2 doesn't say quote {}", q));
				gOnCharacterDialogue = nullptr;
				return true;
			}
			CheckSpeckThanks({ SPECK_QUOTE_PLAYER_HIRES_GASTON, SPECK_QUOTE_BETTER_STARTING_EQPMNT_TAG_ON }, { SPECK_QUOTE_ENCOURAGE_SHOP_TAG_ON });
			SELFTEST_PHASE(SPECK_LEAVING);
			return false;

		case AIM_SITE:
			if (!IsOnPage(LAPTOP_MODE_MERC)) return false;
			GoToWebPage(AIM_BOOKMARK);
			SELFTEST_PHASE(SORTED);
			return false;

		case SORTED:
			if (!IsOnPage(LAPTOP_MODE_AIM)) return false;
			guiCurrentLaptopMode = LAPTOP_MODE_AIM_MEMBERS_SORTED_FILES;
			SELFTEST_PHASE(FACES);
			return false;

		case FACES:
			if (!IsOnPage(LAPTOP_MODE_AIM_MEMBERS_SORTED_FILES)) return false;
			guiCurrentLaptopMode = LAPTOP_MODE_AIM_MEMBERS_FACIAL_INDEX;
			SELFTEST_PHASE(MEMBER);
			return false;

		case MEMBER:
		{
			if (!IsOnPage(LAPTOP_MODE_AIM_MEMBERS_FACIAL_INDEX)) return false;
			// As a click on the face of the merc, in the order the page sorted them
			auto const it = std::find(AimMercArray.begin(), AimMercArray.end(), gHired);
			Check(it != AimMercArray.end(), "the merc is on the list of A.I.M.");
			gbCurrentIndex = UINT8(it - AimMercArray.begin());
			guiCurrentLaptopMode = LAPTOP_MODE_AIM_MEMBERS;
			SELFTEST_PHASE(CONTACT);
			return false;
		}

		case CONTACT:
			if (!IsOnPage(LAPTOP_MODE_AIM_MEMBERS)) return false;
			Check(Click(CharacterInfo[AIM_MEMBER_CONTACT]), "the merc can be contacted");
			SELFTEST_PHASE(HIRE);
			return false;

		case HIRE:
			// Once the merc has said hello
			if (!Click(VideoConfercingText[AIM_MEMBER_HIRE])) return false;
			SELFTEST_PHASE(TERMS);
			return false;

		case TERMS:
			if (gubVideoConferencingMode != AIM_VIDEO_HIRE_MERC_MODE || !FindButton(VideoConfercingText[AIM_MEMBER_TRANSFER_FUNDS])) return false;
			// Long enough for what the merc says on this screen, which comes after 750 ms
			if (asked_at == 0)
			{
				gQuotes.clear();
				asked_at = GetJA2Clock();
			}
			if (GetJA2Clock() - asked_at < 1500) return false;
			CheckContractQuestion();
			CheckTerms();
			gBalance = LaptopSaveInfo.iCurrentBalance;
			gGearCost = GetProfile(gHired).usOptionalGearCost;
			Check(Click(VideoConfercingText[AIM_MEMBER_TRANSFER_FUNDS]), "the funds can be transferred");
			CheckHired();
			SELFTEST_PHASE(LEAVING);
			return false;

		case LEAVING:
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				PressKey(SDLK_RETURN);
				return false;
			}
			if (guiCurrentScreen == LAPTOP_SCREEN)
			{
				if (Click(VideoConfercingText[AIM_MEMBER_OK])) return false;
				// The first key may only close the bookmarks
				if (IsSettledIn(LAPTOP_SCREEN)) PressKey(SDLK_ESCAPE);
				return false;
			}
			if (!IsSettledIn(MAP_SCREEN)) return false;
			// With the merc of A.I.M. and the one of M.E.R.C.
			HireMercs(0, NUM_HIRED - 2);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
		{
			if (!Land()) return false;
			SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(gHired);
			Check(s != nullptr, "the merc of A.I.M. has arrived");
			CheckMapDisplay(*s);
			Check(FindSoldierByProfileIDOnPlayerTeam(gMercHired) != nullptr, "the merc of M.E.R.C. has arrived");
			// The contract of A.I.M. in Jagged Alliance 2 runs out while waiting
			if (!ub)
			{
				SELFTEST_PHASE(BIGGENS);
				return false;
			}
			// Long past the end of every contract of Jagged Alliance 2
			end = QuietDaysLater(30);
			SELFTEST_PHASE(WAITING);
			return false;
		}

		case WAITING:
			if (GetWorldTotalMin() < end)
			{
				WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			CheckStays();
			SaveAndLoad();
			SELFTEST_PHASE(LOADED);
			return false;

		case LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckStays();
			end = QuietDaysLater(8);
			SELFTEST_PHASE(WAITING_AFTER_LOAD);
			return false;

		case WAITING_AFTER_LOAD:
			if (GetWorldTotalMin() < end)
			{
				WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			CheckStays();
			SELFTEST_PHASE(BIGGENS);
			return false;

		case BIGGENS:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Recruit(UB::BIGGENS);
			gFinancesBeforeBiggens = FinanceFileSize();
			quiet_since = GetJA2Clock();
			SELFTEST_PHASE(BIGGENS_QUIET);
			return false;

		case BIGGENS_QUIET:
			// The greetings of Unfinished Business, which are in the test recruit
			QuietFaces();
			if (!DialogueQueueIsEmptyAndNobodyIsTalking())
			{
				Check(GetJA2Clock() - quiet_since < MAX_MS_GREETING, "Biggens has greeted the squad within a minute");
				return false;
			}
			end = QuietDaysLater(3);
			SELFTEST_PHASE(BIGGENS_DAYS);
			return false;

		case BIGGENS_DAYS:
			if (GetWorldTotalMin() < end)
			{
				WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			CheckBiggensPaid(3);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(DISMISS_MAP);
			return false;

		case DISMISS_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			if (DismissInTransit(OtherAimMerc(), MERC_TYPE__AIM_MERC))
			{
				SELFTEST_PHASE(DISMISS_CONFIRM);
				return false;
			}
			// Jagged Alliance 2 lets nobody go before the arrival
			TryToDismissEast();
			SELFTEST_PHASE(EAST_CONFIRM);
			return false;

		case DISMISS_CONFIRM:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gMsgBox.usFlags == MSG_BOX_FLAG_YESNO, "the player is asked to confirm the dismissal");
			PressKey(SDLK_RETURN);
			SELFTEST_PHASE(DISMISS_GONE);
			return false;

		case DISMISS_GONE:
			// Only the question just answered, nothing about the gear of a merc who never arrived
			if (guiCurrentScreen == MSG_BOX_SCREEN) Check(gMsgBox.usFlags == MSG_BOX_FLAG_YESNO, "the player isn't asked about the gear");
			if (!DialogueQueueIsEmptyAndNobodyIsTalking() || !IsSettledIn(MAP_SCREEN)) return false;
			CheckRefund();
			if (gLeaver.kind == MERC_TYPE__AIM_MERC)
			{
				// Biff, Gaston is on the team
				Check(DismissInTransit(BIFF, MERC_TYPE__MERC), "the merc of M.E.R.C. can be dismissed on the way");
				SELFTEST_PHASE(DISMISS_CONFIRM);
				return false;
			}
			// The refund of M.E.R.C. doesn't spoil the cost when the merc comes back
			CheckPersonnelTotalCost(HireInTransit(BIFF, MERC_TYPE__MERC), SPrintMoney(GetProfile(BIFF).uiWeeklySalary));
			TryToDismissEast();
			SELFTEST_PHASE(EAST_CONFIRM);
			return false;

		case EAST_CONFIRM:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gMsgBox.usFlags == MSG_BOX_FLAG_YESNO, "the player is asked to confirm the dismissal");
			PressKey(SDLK_RETURN);
			if (ub) SELFTEST_PHASE(EAST_STAYS);
			else SELFTEST_PHASE(EAST_GONE);
			return false;

		case EAST_STAYS:
			if (guiCurrentScreen == MSG_BOX_SCREEN) Check(gMsgBox.usFlags == MSG_BOX_FLAG_YESNO, "nothing more is asked of the player");
			if (!IsSettledIn(MAP_SCREEN)) return false;
			CheckStaysEast();
			quiet_since = GetJA2Clock();
			SELFTEST_PHASE(EAST_QUIET);
			return false;

		case EAST_QUIET:
			// Until he has said why, which locks the pause of the map
			QuietFaces();
			if (!DialogueQueueIsEmptyAndNobodyIsTalking())
			{
				Check(GetJA2Clock() - quiet_since < 60000, "the merc has said why he stays within a minute");
				return false;
			}
			if (++gLockCase == LOCKED_SECTORS.size())
			{
				gOnCharacterDialogue = nullptr;
				return true;
			}
			TryToDismissEast();
			SELFTEST_PHASE(EAST_CONFIRM);
			return false;

		case EAST_GONE:
			// Jagged Alliance 2 asks where the gear goes, with the buttons of the sectors
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				if (IsSettledIn(MSG_BOX_SCREEN) && gMsgBox.usFlags != MSG_BOX_FLAG_YESNO) gMsgBox.bHandled = MSG_BOX_RETURN_YES;
				return false;
			}
			// Until the merc has said goodbye
			if (!DialogueQueueIsEmptyAndNobodyIsTalking() || !IsSettledIn(MAP_SCREEN)) return false;
			gOnScreenMsg = nullptr;
			Check(FindSoldierByProfileIDOnPlayerTeam(gHired) == nullptr, ST::format("the merc has left the team in {}", LOCKED_SECTORS[gLockCase]));
			Check(std::find(gMessages.begin(), gMessages.end(), NewString(NS_MERC_WONT_LEAVE_THIS_FAR_EAST)) == gMessages.end(), "nobody refuses to leave");
			gOnCharacterDialogue = nullptr;
			return true;

		// Unfinished Business: the squad lands without a merc of A.I.M.
		case SPECK_LEAVING:
			if (guiCurrentScreen == LAPTOP_SCREEN)
			{
				// The first key may only close the bookmarks
				if (IsSettledIn(LAPTOP_SCREEN)) PressKey(SDLK_ESCAPE);
				return false;
			}
			if (!IsSettledIn(MAP_SCREEN)) return false;
			// With the merc of M.E.R.C.
			HireMercs(0, NUM_HIRED - 1);
			SELFTEST_PHASE(SPECK_LANDING);
			return false;

		case SPECK_LANDING:
			if (!Land()) return false;
			// What the game remembers comes from the save, not from memory
			for (UINT16 const q : { SPECK_QUOTE_BETTER_STARTING_EQPMNT_TAG_ON, SPECK_QUOTE_ENCOURAGE_SHOP_TAG_ON })
			{
				Check(HasSpeckSaidOnce(q), ST::format("the game states note that Speck has said quote {}", q));
			}
			SaveAndLoad();
			for (UINT16 const q : { SPECK_QUOTE_BETTER_STARTING_EQPMNT_TAG_ON, SPECK_QUOTE_ENCOURAGE_SHOP_TAG_ON })
			{
				Check(HasSpeckSaidOnce(q), ST::format("after loading, the game states note that Speck has said quote {}", q));
			}
			SELFTEST_PHASE(SPECK_LOADED);
			return false;

		case SPECK_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			// Day 42 as in a game where the player has waited, as hiring
			// does: the site of M.E.R.C. of Jagged Alliance 2 goes down,
			// brings new mercs and has other openings by the day
			end = QuietDaysLater(41);
			SELFTEST_PHASE(SPECK_WAITING);
			return false;

		case SPECK_WAITING:
			if (GetWorldTotalMin() < end)
			{
				WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			Check(GetWorldDay() >= 42, ST::format("Speck is visited again on day 42 or later, not on day {}", GetWorldDay()));
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(SPECK_MAP);
			return false;

		case SPECK_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			// Jerry has broken the antenna, the transmitter from Betty fixes
			// it (laptopquest)
			EndQuest(QUEST_FIX_LAPTOP, SGPSector(-1, -1));
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(SPECK_LATER);
			return false;

		// After saving and loading: Speck doesn't repeat his tags
		case SPECK_LATER:
			if (!IsSettledIn(LAPTOP_SCREEN)) return false;
			gSpeckQuotes.clear();
			GoToWebPage(MERC_BOOKMARK);
			SELFTEST_PHASE(SPECK_LATER_VISIT);
			return false;

		case SPECK_LATER_VISIT:
		{
			if (!SpeckHasSpoken()) return false;
			// The first visit since the laptop works again (laptopquest)
			CheckSpeckSaid({ SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_1, SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_2,
				SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_3, SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_4,
				SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_5, SPECK_QUOTE_2ND_INTRO_LAPTOP_WORKING_AGAIN_6 },
				"on the first visit after the laptop quest");
			// Speck plugs Biff after the hire of Stogie, both may be away at
			// the start of a game
			for (ProfileID const id : { ProfileID(UB::STOGIE), ProfileID(BIFF) })
			{
				MERCPROFILESTRUCT& p = GetProfile(id);
				p.bMercStatus           = MERC_OK;
				p.uiDayBecomesAvailable = 0;
			}
			std::vector<ProfileID> const ids = MercListing();
			gubCurMercIndex = UINT8(std::find(ids.begin(), ids.end(), UB::STOGIE) - ids.begin());
			guiCurrentLaptopMode = LAPTOP_MODE_MERC_FILES;
			SELFTEST_PHASE(SPECK_LATER_FILES);
			return false;
		}

		case SPECK_LATER_FILES:
			if (!IsOnPage(LAPTOP_MODE_MERC_FILES)) return false;
			Check(Click(MercInfo[MERC_FILES_HIRE]), "Stogie can be hired");
			Check(FindSoldierByProfileIDOnPlayerTeam(UB::STOGIE) != nullptr, "Stogie is hired");
			SELFTEST_PHASE(SPECK_LATER_THANKS);
			return false;

		case SPECK_LATER_THANKS:
			if (!IsOnPage(LAPTOP_MODE_MERC)) return false;
			if (!HasSpeckSaid(SPECK_QUOTE_GENERIC_THANKS_FOR_HIRING_MERCS_1) && !HasSpeckSaid(SPECK_QUOTE_GENERIC_THANKS_FOR_HIRING_MERCS_2)) return false;
			CheckSpeckThanks({ SPECK_QUOTE_PLAYER_HIRES_STOGIE }, {});
			CheckNoJA2Openings();
			Check(UB::GetJerryTalk() == UB::JerryTalk::Done && LaptopSaveInfo.sLastHiredMerc.fHaveDisplayedPopUpInLaptop,
				"after Jerry's talk the laptop tells where the merc arrives");
			gOnCharacterDialogue = nullptr;
			SELFTEST_PHASE(LATER_LEAVING);
			return false;

		// Unfinished Business: Stogie and a merc of A.I.M. arrive without a helicopter
		case LATER_LEAVING:
			if (guiCurrentScreen == LAPTOP_SCREEN)
			{
				if (IsSettledIn(LAPTOP_SCREEN)) PressKey(SDLK_ESCAPE);
				return false;
			}
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Check(gWorldSector == UB::CRASH_SITE_SECTOR && g_merc_arrive_sector == UB::CRASH_SITE_SECTOR,
				"the crash site is loaded and the landing zone");
			// M.E.R.C. hires with the insertion code of the north edge, A.I.M.
			// with the one of arriving in the game
			gLaterHires = { UB::STOGIE, HireInTransit(OtherAimMerc(), MERC_TYPE__AIM_MERC).ubProfile };
			end = QuietDaysLater(2);
			EnterTacticalScreen();
			SELFTEST_PHASE(LATER_SETTLING);
			return false;

		case LATER_SETTLING:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			SELFTEST_PHASE(LATER_ARRIVAL);
			return false;

		case LATER_ARRIVAL:
		{
			// An hour in every frame, the A.I.M. merc arrives in a day
			Check(guiCurrentScreen == GAME_SCREEN, ST::format("the tactical view stays open, not screen {}", int(guiCurrentScreen)));
			for (ProfileID const id : gLaterHires)
			{
				SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(id);
				Check(s != nullptr, ST::format("profile {} is on the team", id));
				if (s->bAssignment != IN_TRANSIT) continue;
				Check(GetWorldTotalMin() < end, ST::format("{} arrives within two days", s->name));
				WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			for (ProfileID const id : gLaterHires)
			{
				SOLDIERTYPE const& s = *FindSoldierByProfileIDOnPlayerTeam(id);
				SLOGI("Self test: {} arrives on tile {}, insertion code {}", s.name, s.sGridNo, s.ubStrategicInsertionCode);
				Check(!gfTacticalDoHeliRun && s.ubStrategicInsertionCode != INSERTION_CODE_CHOPPER, ST::format("{} doesn't come by helicopter", s.name));
				Check(s.sSector == UB::CRASH_SITE_SECTOR && s.bInSector, ST::format("{} is at the crash site", s.name));
				// The original lets them in at the north edge, it knows no
				// other tile than the one in Omerta (strategicmap.c)
				Check(s.sInsertionGridNo == gMapInformation.sNorthGridNo,
					ST::format("{} comes in at the north edge, tile {}, not {}", s.name, gMapInformation.sNorthGridNo, s.sInsertionGridNo));
				Check(0 <= s.sGridNo && s.sGridNo < WORLD_MAX, ST::format("{} is on a valid tile", s.name));
			}
			// Hired after the laptop quest, they bring the gifts of A.I.M. and M.E.R.C.
			SOLDIERTYPE const& stogie = *FindSoldierByProfileIDOnPlayerTeam(gLaterHires[0]);
			Check(CarriesItem(stogie, UB::MERC_UMBRELLA) && CarriesItem(stogie, UB::CHE_GUEVARA_CANTEEN)
				&& CarriesItem(stogie, UB::MERC_WRISTWATCH) && CarriesItem(stogie, UB::SAM_GARVER_COMBAT_KNIFE),
				"Stogie brings the umbrella and the gifts of M.E.R.C.");
			Check(CarriesItem(*FindSoldierByProfileIDOnPlayerTeam(gLaterHires[1]), UB::SAM_GARVER_COMBAT_KNIFE),
				"the later merc of A.I.M. brings the knife of the gifts");
			return true;
		}
	}
	return false;
}

}


bool SelfTest::HiringStep()
{
	gSpeck = false;
	return Step();
}


bool SelfTest::HiringSpeckStep()
{
	gSpeck = true;
	return Step();
}
