#include "SelfTest_LaptopQuest.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_World.h"

#include "Arms_Dealer.h"
#include "Arms_Dealer_Init.h"
#include "Dialogue_Control.h"
#include "EMail.h"
#include "Finances.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Items.h"
#include "JAScreens.h"
#include "Laptop.h"
#include "LaptopSave.h"
#include "MessageBoxScreen.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "ScreenIDs.h"
#include "ShopKeeper_Interface.h"
#include "Soldier_Profile.h"
#include "UB_EMail.h"
#include "UB_Items.h"
#include "UB_Laptop.h"
#include "UB_Mercs.h"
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


bool HasAimReply(ProfileID const merc = REPLYING_MERC)
{
	return HasMail(UB::MAIL_AIM_REPLY_BARRY.offset + merc * UB::MAIL_AIM_REPLY_BARRY.length,
		static_cast<UINT8>(BARRY_MAIL + merc));
}


bool HasImpReminder()
{
	return HasMail(UB::MAIL_IMP_AGAIN.offset, CHAR_PROFILE_SITE);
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
	static enum { START, LAND, BROKEN_LAPTOP, BROKEN_LEFT, BROKEN_LOADED, LOST, LOST_LOADED, SHOP, OFFER, PAY, BOUGHT, SHOP_LEFT,
		SHOP_AGAIN, FIXED_LOADED, FIXED_LAPTOP, JA2_LAPTOP } phase = START;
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
			phase = LAND;
			return false;

		case LAND:
		{
			if (!Land()) return false;
			if (!UB::IsActive())
			{
				Check(!UB::IsLaptopBroken() && gubQuest[QUEST_FIX_LAPTOP] == QUESTNOTSTARTED, "Jagged Alliance 2 has no broken laptop");
				SetPendingNewScreen(LAPTOP_SCREEN);
				phase = JA2_LAPTOP;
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
			Check(SaveGame("laptopquest-broken", "laptopquest-broken"), "the game can be saved");
			SetPendingNewScreen(LAPTOP_SCREEN);
			phase = BROKEN_LAPTOP;
			return false;
		}

		case BROKEN_LAPTOP:
			if (!VisitSites(BROKEN_SITES)) return false;
			phase = BROKEN_LEFT;
			return false;

		case BROKEN_LEFT:
			if (!LeaveLaptop()) return false;
			Load("laptopquest-broken");
			phase = BROKEN_LOADED;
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
			phase = LOST;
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
			Load("laptopquest-broken");
			phase = LOST_LOADED;
			return false;

		case LOST_LOADED:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(UB::GetPlayerLostFrames() == 0, "the player has not lost in the game saved before");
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
			phase = SHOP;
			return false;
		}

		case SHOP:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			ClickFirstGoods();
			phase = OFFER;
			return false;

		case OFFER:
			if (!ClickTransaction()) return false;
			waited = 0;
			box_seen = false;
			phase = PAY;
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
			Check(LaptopFixedQuotes().empty(), "nobody talks about the laptop in the trade screen");
			phase = BOUGHT;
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
			phase = SHOP_LEFT;
			return false;
		}

		case SHOP_LEFT:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			phase = SHOP_AGAIN;
			return false;

		case SHOP_AGAIN:
			if (!LeaveShop()) return false;
			Check(LaptopFixedQuotes().size() == 1, "the quote about the laptop comes once");
			Check(SaveGame("laptopquest-fixed", "laptopquest-fixed"), "the game can be saved");
			Load("laptopquest-fixed");
			phase = FIXED_LOADED;
			return false;

		case FIXED_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFixed("after loading");
			Check(TransmittersOfBetty() == 0, "Betty has no transmitter after loading");
			SetPendingNewScreen(LAPTOP_SCREEN);
			phase = FIXED_LAPTOP;
			return false;

		case FIXED_LAPTOP:
			return VisitSites(WORKING_SITES);

		case JA2_LAPTOP:
			return VisitSites(WORKING_SITES);
	}
	return false;
}
