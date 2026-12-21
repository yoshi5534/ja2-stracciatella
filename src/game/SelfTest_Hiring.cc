#include "SelfTest_Hiring.h"
#include "SelfTest_Game.h"
#include "SelfTest_World.h"

#include "AIM.h"
#include "AIMListingModel.h"
#include "AIMMembers.h"
#include "AIMPolicies.h"
#include "Button_System.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "EDT.h"
#include "EMail.h"
#include "FileMan.h"
#include "Finances.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "GameLoop.h"
#include "GameInstance.h"
#include "GameScreen.h"
#include "JAScreens.h"
#include "Laptop.h"
#include "LaptopSave.h"
#include "MapScreen.h"
#include "MERCListingModel.h"
#include "MercPortrait.h"
#include "MercProfile.h"
#include "Mercs.h"
#include "Mercs_Files.h"
#include "Merc_Contract.h"
#include "MessageBoxScreen.h"
#include "MouseSystem.h"
#include "NewStrings.h"
#include "Overhead.h"
#include "Personnel.h"
#include "SaveLoadGame.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "Soldier_Find.h"
#include "Soldier_Profile.h"
#include "Text.h"
#include "Timer_Control.h"
#include "UB_Items.h"
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"
#include "VObject.h"

#include <string_theory/format>
#include <string_theory/string>

#include <algorithm>
#include <exception>
#include <initializer_list>
#include <set>
#include <vector>

extern UINT8 gbCurrentIndex;

using namespace SelfTest;

namespace
{

/** The merc hired on the M.E.R.C. site */
ProfileID gMercHired = NO_PROFILE;
/** The merc hired on the A.I.M. site */
ProfileID gHired = NO_PROFILE;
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
	ProfileID const aim_merc = (*GCM->aimListings()->begin())->profileID;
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


bool HasMailFromSpeck()
{
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		if (m->ubSender == SPECK_FROM_MERC) return true;
	}
	return false;
}


/** The account, the list of mercs and the site on the first day. In
 * Unfinished Business the account is open, all mercs are there and the site
 * is in the bookmarks. In Jagged Alliance 2 Speck writes first and the later
 * mercs come one by one. */
void CheckMercSiteAtStart()
{
	std::vector<ProfileID> const ids = MercListing();
	UINT8 const last = LaptopSaveInfo.gubLastMercIndex;
	if (UB::IsActive())
	{
		std::vector<ProfileID> const expected = { BIFF, HAYWIRE, GASKET, RAZOR, FLO, GUMPY, BUBBA, LARRY_NORMAL, NUMB, COUGAR, UB::GASTON, UB::STOGIE };
		Check(ids == expected, "M.E.R.C. lists its mercs in the order of Unfinished Business, Gaston and Stogie at the end");
		Check(last == ids.size() - 1, ST::format("all mercs of M.E.R.C. are there from day 1, not up to {}", last));
		Check(LaptopSaveInfo.gubPlayersMercAccountStatus == MERC_ACCOUNT_VALID, "the account at M.E.R.C. is open from the start");
		Check(HasBookmark(MERC_BOOKMARK), "M.E.R.C. is in the bookmarks from the start");
		Check(!HasMailFromSpeck(), "Speck doesn't write");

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
struct FinanceRecord { UINT8 code; UINT8 second_code; INT32 amount; };

FinanceRecord LastFinanceRecord()
{
	AutoSGPFile f(GCM->tempFiles()->openForReading(FINANCES_DATA_FILE));
	BYTE data[1 + 1 + 4 + 4 + 4];
	f->seek(f->size() - sizeof(data), FILE_SEEK_FROM_START);
	f->read(data, sizeof(data));
	FinanceRecord r;
	r.code        = data[0];
	r.second_code = data[1];
	r.amount      = INT32(UINT32(data[6]) | UINT32(data[7]) << 8 | UINT32(data[8]) << 16 | UINT32(data[9]) << 24);
	return r;
}


bool CarriesItem(SOLDIERTYPE const& s, UINT16 const item)
{
	for (OBJECTTYPE const& o : s.inv)
	{
		if (o.usItem == item) return true;
	}
	return false;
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
	}
	else
	{
		Check(charged == 0, ST::format("M.E.R.C. charges nothing up front, not {}", charged));
		Check(p.iMercMercContractLength == 1, "the bill of M.E.R.C. counts the first day");
		Check(!CarriesItem(*s, __ITEM_70), "the merc brings nothing extra");
	}
}


/** Days later, M.E.R.C. still wants no money and the site is up */
void CheckMercStays()
{
	Check(FindSoldierByProfileIDOnPlayerTeam(gMercHired) != nullptr, ST::format("the merc of M.E.R.C. is still there on day {}", GetWorldDay()));
	Check(LaptopSaveInfo.gubPlayersMercAccountStatus == MERC_ACCOUNT_VALID, ST::format("the account at M.E.R.C. is in order, not {}", LaptopSaveInfo.gubPlayersMercAccountStatus));
	Check(!LaptopSaveInfo.fMercSiteHasGoneDownYet, "the site of M.E.R.C. never goes down");
	Check(!HasMailFromSpeck(), "Speck doesn't write, neither for money nor about new mercs");
}


/** The quotes of the merc on the A.I.M. site */
std::vector<UINT16> gQuotes;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	if (character == gHired) gQuotes.push_back(quote);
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
	}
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

}


bool SelfTest::HiringStep()
{
	static enum { START, MERC_SITE, MERC_FILES, MERC_BROKE, MERC_HIRE, AIM_SITE, SORTED, FACES, MEMBER, CONTACT, HIRE, TERMS, LEAVING, LANDING, WAITING, LOADED, WAITING_AFTER_LOAD } phase = START;
	static UINT32 end;
	static UINT32 asked_at = 0;
	bool const ub = UB::IsActive();
	switch (phase)
	{
		case START:
		{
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
			SetPendingNewScreen(LAPTOP_SCREEN);
			phase = MERC_SITE;
			return false;
		}

		case MERC_SITE:
			if (guiCurrentScreen != LAPTOP_SCREEN || !IsSettledIn(LAPTOP_SCREEN)) return false;
			CheckMercSiteAtStart();
			// Opened by now in Jagged Alliance 2, when the player has read the mail of Speck
			if (!ub) LaptopSaveInfo.gubPlayersMercAccountStatus = MERC_ACCOUNT_VALID;
			GoToWebPage(MERC_BOOKMARK);
			phase = MERC_FILES;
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
			phase = MERC_BROKE;
			return false;
		}

		case MERC_BROKE:
		{
			if (!IsOnPage(LAPTOP_MODE_MERC_FILES)) return false;
			MERCPROFILESTRUCT const& p = GetProfile(gMercHired);
			ST::string const salary = GetMercFilesSalaryString(p);
			ST::string const expected = ub ? SPrintMoney(p.uiWeeklySalary) : ST::format("{} {}", p.sSalary, MercInfo[MERC_FILES_PER_DAY]);
			Check(salary == expected, ST::format("the files show the price {}, not {}", expected, salary));
			phase = MERC_HIRE;
			if (!ub) return false;
			// A dollar short of the fee. The next transaction reads the balance from the disk again.
			gBalance = LaptopSaveInfo.iCurrentBalance;
			LaptopSaveInfo.iCurrentBalance = INT32(p.uiWeeklySalary) - 1;
			Check(Click(MercInfo[MERC_FILES_HIRE]), "the hire button of M.E.R.C. can be clicked");
			Check(FindSoldierByProfileIDOnPlayerTeam(gMercHired) == nullptr, "M.E.R.C. hires nobody who can't pay the fee");
			Check(LaptopSaveInfo.iCurrentBalance == INT32(p.uiWeeklySalary) - 1, "M.E.R.C. charges nothing when the money is short");
			LaptopSaveInfo.iCurrentBalance = gBalance;
			return false;
		}

		case MERC_HIRE:
		{
			// IsOnPage() confirms the message about the missing money
			if (!IsOnPage(LAPTOP_MODE_MERC_FILES)) return false;
			gBalance = LaptopSaveInfo.iCurrentBalance;
			Check(Click(MercInfo[MERC_FILES_HIRE]), "the merc of M.E.R.C. can be hired");
			CheckMercHired();
			phase = AIM_SITE;
			return false;
		}

		case AIM_SITE:
			if (!IsOnPage(LAPTOP_MODE_MERC)) return false;
			GoToWebPage(AIM_BOOKMARK);
			phase = SORTED;
			return false;

		case SORTED:
			if (!IsOnPage(LAPTOP_MODE_AIM)) return false;
			guiCurrentLaptopMode = LAPTOP_MODE_AIM_MEMBERS_SORTED_FILES;
			phase = FACES;
			return false;

		case FACES:
			if (!IsOnPage(LAPTOP_MODE_AIM_MEMBERS_SORTED_FILES)) return false;
			guiCurrentLaptopMode = LAPTOP_MODE_AIM_MEMBERS_FACIAL_INDEX;
			phase = MEMBER;
			return false;

		case MEMBER:
		{
			if (!IsOnPage(LAPTOP_MODE_AIM_MEMBERS_FACIAL_INDEX)) return false;
			// As a click on the face of the merc, in the order the page sorted them
			auto const it = std::find(AimMercArray.begin(), AimMercArray.end(), gHired);
			Check(it != AimMercArray.end(), "the merc is on the list of A.I.M.");
			gbCurrentIndex = UINT8(it - AimMercArray.begin());
			guiCurrentLaptopMode = LAPTOP_MODE_AIM_MEMBERS;
			phase = CONTACT;
			return false;
		}

		case CONTACT:
			if (!IsOnPage(LAPTOP_MODE_AIM_MEMBERS)) return false;
			Check(Click(CharacterInfo[AIM_MEMBER_CONTACT]), "the merc can be contacted");
			phase = HIRE;
			return false;

		case HIRE:
			// Once the merc has said hello
			if (!Click(VideoConfercingText[AIM_MEMBER_HIRE])) return false;
			phase = TERMS;
			return false;

		case TERMS:
			if (gubVideoConferencingMode != AIM_VIDEO_HIRE_MERC_MODE || !FindButton(VideoConfercingText[AIM_MEMBER_TRANSFER_FUNDS])) return false;
			// Long enough for what the merc says on this screen, which comes after 750 ms
			if (asked_at == 0)
			{
				gQuotes.clear();
				gOnCharacterDialogue = RecordQuote;
				asked_at = GetJA2Clock();
			}
			if (GetJA2Clock() - asked_at < 1500) return false;
			gOnCharacterDialogue = nullptr;
			CheckContractQuestion();
			CheckTerms();
			gBalance = LaptopSaveInfo.iCurrentBalance;
			gGearCost = GetProfile(gHired).usOptionalGearCost;
			Check(Click(VideoConfercingText[AIM_MEMBER_TRANSFER_FUNDS]), "the funds can be transferred");
			CheckHired();
			phase = LEAVING;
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
			phase = LANDING;
			return false;

		case LANDING:
		{
			if (!Land()) return false;
			SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(gHired);
			Check(s != nullptr, "the merc of A.I.M. has arrived");
			CheckMapDisplay(*s);
			Check(FindSoldierByProfileIDOnPlayerTeam(gMercHired) != nullptr, "the merc of M.E.R.C. has arrived");
			if (!ub) return true;
			// Long past the end of every contract of Jagged Alliance 2
			end = QuietDaysLater(30);
			phase = WAITING;
			return false;
		}

		case WAITING:
			if (GetWorldTotalMin() < end)
			{
				WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			CheckStays();
			Check(SaveGame("hiring", "hiring"), "the game can be saved");
			LoadSavedGame("hiring");
			// The load screen does the same at the end
			UnPauseGame();
			EnterTacticalScreen();
			phase = LOADED;
			return false;

		case LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckStays();
			end = QuietDaysLater(8);
			phase = WAITING_AFTER_LOAD;
			return false;

		case WAITING_AFTER_LOAD:
			if (GetWorldTotalMin() < end)
			{
				WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			CheckStays();
			return true;
	}
	return false;
}
