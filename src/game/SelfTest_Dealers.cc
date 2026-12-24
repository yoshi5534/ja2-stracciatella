#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Arms_Dealer.h"
#include "Arms_Dealer_Init.h"
#include "ArmsDealerInvInit.h"
#include "Button_System.h"
#include "Cursors.h"
#include "ContentManager.h"
#include "DealerInventory.h"
#include "DealerModel.h"
#include "Dialogue_Control.h"
#include "Finances.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Input.h"
#include "Interface_Items.h"
#include "ItemModel.h"
#include "Items.h"
#include "JAScreens.h"
#include "LaptopSave.h"
#include "MercProfile.h"
#include "MercProfileInfo.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "ScreenIDs.h"
#include "ShopKeeper_Interface.h"
#include "ShopKeeper_Quotes.h"
#include "Soldier_Add.h"
#include "Soldier_Create.h"
#include "StrategicMap.h"
#include "Text.h"
#include "UB_Dealers.h"
#include "UB_Items.h"
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <SDL3/SDL.h>

#include <algorithm>
#include <bitset>
#include <initializer_list>
#include <map>
#include <set>
#include <utility>
#include <vector>

using SelfTest::Check;
using SelfTest::gQuotes;
using SelfTest::RecordQuote;
using SelfTest::HasSaid;

namespace
{

constexpr ProfileID BETTY = 73;
constexpr ProfileID RAUL = 74;
constexpr ProfileID DEVIN = 61;
// Unfinished Business puts them in the slots of these dealers
constexpr ArmsDealerID BETTY_SLOT = ARMS_DEALER_BETTY;
constexpr ArmsDealerID RAUL_SLOT = ARMS_DEALER_RAUL;
static_assert(BETTY_SLOT == ARMS_DEALER_DEVIN && RAUL_SLOT == ARMS_DEALER_PERKO);

/** Goods of Betty that she never sells to other customers. She has the
 * videos of Tex from the start, the transmitter until the laptop works. */
constexpr char const* KEPT_GOODS[] = {
	"TEX_MOVIE_ATTACK_CLYDESDALES", "TEX_MOVIE_WILD_EAST", "TEX_MOVIE_HAVE_HONDA", "LAPTOP_TRANSMITTER" };
/** Goods of Betty that come only after the bloodcats at her shop are dead */
constexpr char const* QUEST_GOODS[] = { "FIRSTAIDKIT", "MEDICKIT", "COMPOUND18", "CERAMIC_PLATES", "LAME_BOY" };

// The first slot of the dealer's goods in the trade screen, ShopKeeper_Interface.cc
constexpr UINT16 FIRST_GOODS_SLOT_X = 165 + 10;
constexpr UINT16 FIRST_GOODS_SLOT_Y = 30 + 10;


UINT16 Item(ST::string const& name)
{
	ItemModel const* const item = GCM->getItemByName(name);
	Check(item != nullptr, ST::format("there is an item {}", name));
	return item->getItemIndex();
}


std::bitset<ArmsDealerFlag::NUM_FLAGS> Flags(std::initializer_list<ArmsDealerFlag> const flags)
{
	std::bitset<ArmsDealerFlag::NUM_FLAGS> set;
	for (ArmsDealerFlag const f : flags) set.set(f);
	return set;
}


struct ExpectedDealer
{
	ArmsDealerID slot;
	ProfileID profile;
	ArmsDealerType type;
	FLOAT buying, selling, repair_speed, repair_cost;
	INT32 cash;
	std::bitset<ArmsDealerFlag::NUM_FLAGS> flags;
};


void CheckDealer(ExpectedDealer const& e)
{
	DealerModel const& d = *GCM->getDealer(e.slot);
	ST::string const name = GCM->getMercProfileInfo(e.profile)->internalName;
	Check(d.profileID == e.profile, ST::format("{} is the dealer in slot {}, not profile {}", name, static_cast<int>(e.slot), d.profileID));
	Check(d.type == e.type, ST::format("{} is a dealer of type {}, not {}", name, static_cast<int>(e.type), static_cast<int>(d.type)));
	Check(d.buyingPrice == e.buying && d.sellingPrice == e.selling,
		ST::format("{} buys at {} and sells at {}, not at {} and {}", name, e.buying, e.selling, d.buyingPrice, d.sellingPrice));
	Check(d.repairSpeed == e.repair_speed && d.repairCost == e.repair_cost,
		ST::format("{} repairs at speed {} and cost {}, not {} and {}", name, e.repair_speed, e.repair_cost, d.repairSpeed, d.repairCost));
	Check(d.initialCash == e.cash, ST::format("{} starts with {} dollars, not {}", name, e.cash, d.initialCash));
	for (size_t f = 0; f != e.flags.size(); ++f)
	{
		bool const has = d.hasFlag(static_cast<ArmsDealerFlag>(f));
		Check(has == e.flags.test(f), ST::format("{} has {}flag {}", name, e.flags.test(f) ? "" : "no ", f));
	}
	UINT32 const cash = gArmsDealerStatus[e.slot].uiArmsDealersCash;
	Check(cash == static_cast<UINT32>(e.cash), ST::format("{} has {} dollars at the start, not {}", name, e.cash, cash));
}


bool InTable(ArmsDealerID const slot, UINT16 const item)
{
	return GCM->getDealerInventory(slot)->hasItem(GCM->getItem(item));
}


/** The optimal number of items in the table of the dealer. Items with 0 are
 * in the table too, the dealer buys them but doesn't stock them. */
void CheckTable(ArmsDealerID const slot, std::initializer_list<std::pair<char const*, int>> const entries)
{
	for (auto const& [name, optimal] : entries)
	{
		UINT16 const item = Item(name);
		INT8 const amount = GetDealersMaxItemAmount(slot, item);
		Check(amount == optimal, ST::format("dealer {} should keep {} of {}, keeps {}", static_cast<int>(slot), optimal, name, amount));
		Check(InTable(slot, item), ST::format("dealer {} has {} in the table", static_cast<int>(slot), name));
		if (GCM->getDealer(slot)->type == ARMS_DEALER_BUYS_SELLS)
		{
			Check(CanDealerTransactItem(slot, item, TRUE), ST::format("dealer {} buys {}", static_cast<int>(slot), name));
		}
	}
}


void CheckNotInTable(ArmsDealerID const slot, std::initializer_list<char const*> const names)
{
	for (char const* const name : names)
	{
		Check(!InTable(slot, Item(name)), ST::format("dealer {} doesn't trade in {}", static_cast<int>(slot), name));
	}
}


/** Every item in stock is in the table of the dealer, no more than the
 * table says, except the given ones */
void CheckStockFromTable(ArmsDealerID const slot, std::initializer_list<char const*> const except = {})
{
	std::set<UINT16> excepted;
	for (char const* const name : except) excepted.insert(Item(name));
	int kinds = 0;
	for (UINT16 i = 1; i != MAXITEMS; ++i)
	{
		UINT8 const n = gArmsDealersInventory[slot][i].ubTotalItems;
		if (n == 0) continue;
		++kinds;
		if (excepted.count(i)) continue;
		INT8 const optimal = GetDealersMaxItemAmount(slot, i);
		Check(n <= optimal, ST::format("dealer {} has {} of item {}, at most {}", static_cast<int>(slot), n, i, optimal));
	}
	Check(kinds > 0, ST::format("dealer {} has goods", static_cast<int>(slot)));
}


void CheckStock(ArmsDealerID const slot, char const* const name, int const expected)
{
	UINT8 const n = gArmsDealersInventory[slot][Item(name)].ubTotalItems;
	Check(n == expected, ST::format("dealer {} should have {} of {}, has {}", static_cast<int>(slot), expected, name, n));
}


/** The dealer has tried to get the item at the start. Whether he got it is chance. */
void CheckEligible(ArmsDealerID const slot, std::initializer_list<char const*> const names, bool const eligible = true)
{
	for (char const* const name : names)
	{
		bool const is = gArmsDealersInventory[slot][Item(name)].fPreviouslyEligible;
		Check(is == eligible, ST::format("dealer {} {} {} for the stock", static_cast<int>(slot), eligible ? "has looked for" : "has not looked for", name));
	}
}


/** Values and tables of the original, ArmsDealerInit.c and ArmsDealerInvInit.c */
void CheckUBDealers()
{
	auto const flags = Flags({ ArmsDealerFlag::SOME_USED_ITEMS, ArmsDealerFlag::GIVES_CHANGE });
	CheckDealer({ BETTY_SLOT, BETTY, ARMS_DEALER_BUYS_SELLS, 0.75f, 1.25f, 0.0f, 0.0f, 10000, flags });
	CheckDealer({ RAUL_SLOT, RAUL, ARMS_DEALER_BUYS_SELLS, 0.8f, 1.8f, 0.0f, 0.0f, 20000, flags });

	CheckTable(RAUL_SLOT, {
		{ "ROCKET_RIFLE", 0 }, { "HAND_CANNON", 0 }, { "BARRETT", 1 }, { "GLOCK_17", 1 }, { "PSG1", 1 },
		{ "TAR21", 1 }, { "VAL_SILENT", 0 }, { "MICRO_UZI", 3 }, { "HARTFORD_6_SHOOTER", 0 }, { "CLIP9_15", 8 },
		{ "CLIP38_6", 10 }, { "CLIP50_11_SAP", 9 }, { "CLIP9_50", 3 }, { "CLIP9_50_AP", 4 }, { "CLIP9_50_HP", 2 },
		{ "CLIP9_20", 6 }, { "GL_FLARE", 3 }, { "SAM_GARVER_COMBAT_KNIFE", 0 }, { "THROWING_KNIFE", 6 },
		{ "SMOKE_GRENADE", 5 }, { "SPECTRA_HELMET", 0 } });
	CheckNotInTable(RAUL_SLOT, { "CLIPROCKET_AP", "PORNOS", "CANTEEN" });
	CheckTable(BETTY_SLOT, {
		{ "TEX_MOVIE_ATTACK_CLYDESDALES", 0 }, { "TEX_MOVIE_WILD_EAST", 0 }, { "TEX_MOVIE_HAVE_HONDA", 0 },
		{ "FIRSTAIDKIT", 5 }, { "LAME_BOY", 1 }, { "LAPTOP_TRANSMITTER", 0 }, { "PORNOS", 1 }, { "CANTEEN", 5 },
		{ "JAR", 3 }, { "BREAK_LIGHT", 5 }, { "CIGARS", 3 }, { "ALCOHOL", 2 }, { "MERC_WRISTWATCH", 0 },
		{ "CHE_GUEVARA_CANTEEN", 0 }, { "SAM_GARVER_COMBAT_KNIFE", 0 }, { "MERC_UMBRELLA", 0 } });
	CheckNotInTable(BETTY_SLOT, { "LASERSCOPE", "METALDETECTOR", "BARRETT" });

	CheckStockFromTable(RAUL_SLOT);
	CheckStockFromTable(BETTY_SLOT, { KEPT_GOODS[0], KEPT_GOODS[1], KEPT_GOODS[2], KEPT_GOODS[3] });
	// Staples that a dealer always gets, the rest is chance
	CheckStock(RAUL_SLOT, "CLIP9_15", 8);
	// One Barrett until he has sold it, new
	CheckStock(RAUL_SLOT, "BARRETT", 1);
	Check(gArmsDealersInventory[RAUL_SLOT][Item("BARRETT")].ubPerfectItems == 1, "the Barrett of Raul is new");
	for (char const* const name : KEPT_GOODS) CheckStock(BETTY_SLOT, name, 1);
	for (char const* const name : QUEST_GOODS) CheckStock(BETTY_SLOT, name, 0);
	Check(gArmsDealersInventory[BETTY_SLOT][Item("PORNOS")].ubTotalItems >= 1, "Betty has a porno");
	CheckStock(BETTY_SLOT, "CANTEEN", 5);
	CheckStock(BETTY_SLOT, "JAR", 3);
	CheckEligible(RAUL_SLOT, { "BARRETT", "PSG1", "CLIP9_50", "CLIP9_50_AP" });
	CheckEligible(BETTY_SLOT, { "PORNOS", "CIGARS" });
	// Nobody brings these to the shop at the start
	CheckEligible(RAUL_SLOT, { "VAL_SILENT", "HARTFORD_6_SHOOTER" }, false);
	CheckEligible(BETTY_SLOT, { "TEX_MOVIE_WILD_EAST", "LAPTOP_TRANSMITTER" }, false);
}


/** Devin and Perko as in dealers.json of Jagged Alliance 2 */
void CheckJA2Dealers()
{
	CheckDealer({ ARMS_DEALER_DEVIN, 61, ARMS_DEALER_SELLS_ONLY, 0.75f, 1.25f, 0.0f, 0.0f, 5000,
		Flags({ ArmsDealerFlag::GIVES_CHANGE }) });
	CheckDealer({ ARMS_DEALER_PERKO, 74, ARMS_DEALER_REPAIRS, 0.0f, 0.0f, 1.0f, 0.4f, 1000,
		Flags({ ArmsDealerFlag::HAS_NO_INVENTORY, ArmsDealerFlag::GIVES_CHANGE, ArmsDealerFlag::DELAYS_REPAIR }) });
	CheckTable(ARMS_DEALER_DEVIN, { { "STUN_GRENADE", 3 }, { "C4", 2 } });
	CheckNotInTable(ARMS_DEALER_DEVIN, { "PORNOS", "CANTEEN" });
	CheckStockFromTable(ARMS_DEALER_DEVIN);
	for (UINT16 i = 1; i != MAXITEMS; ++i)
	{
		Check(gArmsDealersInventory[ARMS_DEALER_PERKO][i].ubTotalItems == 0, ST::format("Perko has no item {}", i));
	}
}


bool RaulHasSoldBarrett()
{
	return gArmsDealerStatus[RAUL_SLOT].ubSpecificDealerFlags & ARMS_DEALER_FLAG__RAUL_HAS_SOLD_BARRETT_TO_PLAYER;
}


/** The open orders of the dealer arrive in min_days to max_days. The upkeep
 * delivers every order on the next day, so all open orders are new. */
void CheckOrders(ArmsDealerID const slot, UINT32 const min_days, UINT32 const max_days, int& orders)
{
	UINT32 const today = GetWorldDay();
	for (UINT16 i = 1; i != MAXITEMS; ++i)
	{
		DEALER_ITEM_HEADER const& h = gArmsDealersInventory[slot][i];
		if (h.ubQtyOnOrder == 0) continue;
		++orders;
		UINT32 const days = h.uiOrderArrivalTime - today;
		Check(min_days <= days && days <= max_days, ST::format("dealer {} should get item {} in {} to {} days, gets it in {}",
			static_cast<int>(slot), i, min_days, max_days, days));
	}
}


/** Used items of the dealer are in the given condition */
void CheckUsed(ArmsDealerID const slot, UINT16 const item, int const lowest, int const highest)
{
	for (DEALER_SPECIAL_ITEM const& s : gArmsDealersInventory[slot][item].SpecialItem)
	{
		if (!s.fActive || s.Info.bItemCondition == 100) continue;
		Check(lowest <= s.Info.bItemCondition && s.Info.bItemCondition <= highest,
			ST::format("dealer {} should have item {} in condition {} to {}, has it in {}",
			static_cast<int>(slot), item, lowest, highest, s.Info.bItemCondition));
	}
}


void CheckUsedGoods(ArmsDealerID const slot, int const lowest, int const highest)
{
	for (UINT16 i = 1; i != MAXITEMS; ++i) CheckUsed(slot, i, lowest, highest);
}

}


namespace SelfTest
{

void AddDealer(ProfileID const id)
{
	SOLDIERTYPE const* const merc = GetSelectedMan();
	Check(merc != nullptr, "a merc is selected");
	SOLDIERCREATE_STRUCT c{};
	c.bTeam            = CIV_TEAM;
	c.ubProfile        = id;
	c.sSector          = gWorldSector;
	c.sInsertionGridNo = merc->sGridNo;
	SOLDIERTYPE* const s = TacticalCreateSoldier(c);
	Check(s != nullptr, ST::format("dealer {} can be created", id));
	AddSoldierToSector(s);
	Check(s->bInSector, ST::format("dealer {} is in the sector", id));
}


void ClickFirstGoods()
{
	if (IsTouchOnly())
	{
		Tap(FIRST_GOODS_SLOT_X, FIRST_GOODS_SLOT_Y);
		return;
	}
	SDL_MouseButtonEvent e{};
	e.button = SDL_BUTTON_LEFT;
	e.x = FIRST_GOODS_SLOT_X;
	e.y = FIRST_GOODS_SLOT_Y;
	MouseButtonDown(&e);
	MouseButtonUp(&e);
}


bool ClickTransaction()
{
	for (GUI_BUTTON* const b : ButtonList)
	{
		if (!b || ST::string::from_utf32(b->codepoints.data(), b->codepoints.size()) != SKI_Text[SKI_TEXT_TRANSACTION]) continue;
		if (!b->Enabled()) return false;
		if (IsTouchOnly()) TapButton(*b);
		else b->ClickCallback(b, MSYS_CALLBACK_REASON_POINTER_UP);
		return true;
	}
	return false;
}


bool LeaveShop()
{
	if (guiCurrentScreen == MSG_BOX_SCREEN)
	{
		if (IsSettledIn(MSG_BOX_SCREEN)) AcceptBox();
		return false;
	}
	if (guiCurrentScreen == SHOPKEEPER_SCREEN)
	{
		if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
		if (IsTouchOnly())
		{
			// The button that ends the trade, as ESC does
			GUI_BUTTON* const done = ButtonWithText(SKI_Text[SKI_TEXT_DONE]);
			Check(done != nullptr, "the trade screen has its button to end the trade");
			TapButton(*done);
		}
		else
		{
			PressKey(SDLK_ESCAPE);
		}
		return false;
	}
	return IsSettledIn(GAME_SCREEN);
}


}


namespace
{



/** One day later, then the upkeep of the dealers, so that the rules which
 * depend on the day (orders, arrival) see distinct days. Nothing else of the
 * day happens: the events move on with the clock. Otherwise all of them would
 * come due at once at the next tick of the clock, in a frame the test does not
 * know, such as between filling the stock of a dealer and his trade screen:
 * the upkeep of the dealers once for each day, and the attacks. */
void NextUpkeepDay()
{
	UINT32 const day = 24 * 60 * 60;
	WarpGameTime(day, WARPTIME_NO_PROCESSING_OF_EVENTS);
	for (STRATEGICEVENT* e = gpEventList; e; e = e->next) e->uiTimeStamp += day;
	DailyUpdateOfArmsDealersInventory();
}


/** How many of 200 fresh items the dealer gets used, each in the given condition */
int UsedOf200(ArmsDealerID const slot, char const* const name, int const lowest, int const highest)
{
	UINT16 const item = Item(name);
	gArmsDealersInventory[slot][item] = DEALER_ITEM_HEADER{};
	GuaranteeAtLeastXItemsOfIndex(slot, item, 200);
	DEALER_ITEM_HEADER const& h = gArmsDealersInventory[slot][item];
	Check(h.ubTotalItems == 200, ST::format("dealer {} has got 200 of {}", static_cast<int>(slot), name));
	CheckUsed(slot, item, lowest, highest);
	int const used = h.ubTotalItems - h.ubPerfectItems;
	gArmsDealersInventory[slot][item] = DEALER_ITEM_HEADER{};
	return used;
}


/** Tony gets half of his goods used, as in Jagged Alliance 2, also in
 * Unfinished Business, which leaves the dealers of Jagged Alliance 2 alone.
 * 200 with a chance of 50 %: 100 +- 30 is more than 4 standard deviations. */
void CheckTonysUsedGoods()
{
	int const used = UsedOf200(ARMS_DEALER_TONY, "GLOCK_17", 20, 79);
	Check(70 <= used && used <= 130, ST::format("Tony should get about 100 of 200 pistols used, gets {}", used));
}


/** Betty and Raul get every item of their tables that they get at all with
 * a chance of 80 %: suitability is always high, and the original raises the
 * chance for restocking, as it says for the big guns, but its test of the
 * kind of item is always true. Once sold, Raul gets no Barrett anymore. */
void CheckUBChances()
{
	UINT16 const barrett = Item("BARRETT");
	for (ArmsDealerID const slot : { BETTY_SLOT, RAUL_SLOT })
	{
		int high = 0;
		for (auto const item : *GCM->items())
		{
			UINT16 const i = item->getItemIndex();
			if (i == NOTHING || GetDealersMaxItemAmount(slot, i) <= 0) continue;
			UINT8 const chance = ChanceOfItemTransaction(slot, i, DEALER_BUYING, FALSE);
			if (slot == RAUL_SLOT && i == barrett && RaulHasSoldBarrett())
			{
				Check(chance == 0, ST::format("Raul gets no Barrett after selling it, not with {} %", chance));
				continue;
			}
			Check(chance == 0 || chance == 80 || chance == 100,
				ST::format("dealer {} should get {} with 0, 80 or 100 %, not {} %", static_cast<int>(slot), item->getInternalName(), chance));
			if (chance == 80) ++high;
		}
		Check(high > 0, ST::format("dealer {} gets goods with 80 %", static_cast<int>(slot)));
	}
}


/** No enemies come to the squad during the given days and for a while after.
 * The strategic AI goes by the clock and would decide on a counterattack in
 * the first frame after the days, the attack on the crash site comes at 7:10.
 * Either brings up the prebattle interface between the trades. The attacks
 * have tests of their own. */
void KeepEnemiesAway(int const days)
{
	DeleteAllStrategicEventsOfType(EVENT_UB_ATTACK_START_SECTOR);
	UB::AttackState state = UB::LoadAttackState();
	state.last_battle = GetWorldTotalMin() + (days + 1) * 24 * 60;
	UB::SaveAttackState(state);
}


/** Days of upkeep for Betty and Raul with the rules of the original */
void CheckUBUpkeep(int const days)
{
	KeepEnemiesAway(days);
	bool const sold = RaulHasSoldBarrett();
	bool const cats_dead = CheckFact(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS, 0);
	UINT16 const barrett = Item("BARRETT");
	// More than the one she keeps, other customers would buy them
	for (char const* const name : KEPT_GOODS) GuaranteeAtLeastXItemsOfIndex(BETTY_SLOT, Item(name), 5);
	// Not the cash they start with, which JA2 gives the dealers every day
	UINT32 const raul_cash = 19876;
	UINT32 const betty_cash = 9876;
	gArmsDealerStatus[RAUL_SLOT].uiArmsDealersCash = raul_cash;
	gArmsDealerStatus[BETTY_SLOT].uiArmsDealersCash = betty_cash;
	int orders = 0;
	for (int day = 0; day != days; ++day)
	{
		NextUpkeepDay();
		Check(gArmsDealerStatus[RAUL_SLOT].uiArmsDealersCash == raul_cash, "Raul gets no new cash");
		Check(gArmsDealerStatus[BETTY_SLOT].uiArmsDealersCash == betty_cash, "Betty gets no new cash");
		DEALER_ITEM_HEADER const& b = gArmsDealersInventory[RAUL_SLOT][barrett];
		Check(b.ubTotalItems == (sold ? 0 : 1), ST::format("Raul should have {} Barrett, has {}", sold ? 0 : 1, b.ubTotalItems));
		Check(b.ubPerfectItems == b.ubTotalItems, "the Barrett of Raul is new");
		Check(gArmsDealersInventory[BETTY_SLOT][Item("PORNOS")].ubTotalItems >= 1, "Betty has a porno");
		for (char const* const name : KEPT_GOODS) CheckStock(BETTY_SLOT, name, 5);
		if (!cats_dead)
		{
			for (char const* const name : QUEST_GOODS) CheckStock(BETTY_SLOT, name, 0);
		}
		for (ArmsDealerID const slot : { BETTY_SLOT, RAUL_SLOT })
		{
			CheckUsedGoods(slot, 40, 89);
			// Devin waits 2-3 days for his goods in Jagged Alliance 2
			CheckOrders(slot, 1, 2, orders);
		}
	}
	Check(orders > 0, "Betty and Raul order goods");
}


/** 30 % used, 200 with a chance of 30 %: 60 +- 25 is nearly 4 standard
 * deviations, and far from the 100 of Jagged Alliance 2. The Barrett is
 * always new. */
void CheckUBUsedGoods()
{
	int const used = UsedOf200(RAUL_SLOT, "GLOCK_17", 40, 89);
	Check(35 <= used && used <= 85, ST::format("Raul should get about 60 of 200 pistols used, gets {}", used));
	Check(UsedOf200(RAUL_SLOT, "BARRETT", 100, 100) == 0, "Raul gets every Barrett new");
	// Back to one, or none once sold
	NextUpkeepDay();
	CheckTonysUsedGoods();
}


/** The goods that come once the bloodcats at Betty's are dead (fact 420),
 * not only after quest 25, whose end needs a talk with Betty. They stay
 * while it runs. */
void CheckQuestGoods()
{
	gubQuest[QUEST_GET_RID_BLOODCATS_AT_BETTYS] = QUESTINPROGRESS;
	SetFactTrue(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS);
	// Half as many again, at once
	for (char const* const name : { "FIRSTAIDKIT", "MEDICKIT" })
	{
		DEALER_ITEM_HEADER& h = gArmsDealersInventory[BETTY_SLOT][Item(name)];
		h = DEALER_ITEM_HEADER{};
		h.fPreviouslyEligible = TRUE;
	}
	RestockUBDealersInstantly();
	CheckStock(BETTY_SLOT, "FIRSTAIDKIT", 7);
	CheckStock(BETTY_SLOT, "MEDICKIT", 4);

	std::set<ST::string> seen;
	for (int day = 0; day != 10; ++day)
	{
		NextUpkeepDay();
		for (char const* const name : QUEST_GOODS)
		{
			if (gArmsDealersInventory[BETTY_SLOT][Item(name)].ubTotalItems > 0) seen.insert(name);
		}
	}
	for (char const* const name : QUEST_GOODS)
	{
		Check(seen.count(name) == 1, ST::format("Betty sells {} once the bloodcats are dead", name));
	}

	// The end of the quest changes nothing, the bloodcats do
	gubQuest[QUEST_GET_RID_BLOODCATS_AT_BETTYS] = QUESTDONE;
	SetFactFalse(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS);
	NextUpkeepDay();
	for (char const* const name : QUEST_GOODS) CheckStock(BETTY_SLOT, name, 0);
}


/** Upkeep of the dealers of Jagged Alliance 2 */
void CheckJA2Upkeep()
{
	gArmsDealerStatus[ARMS_DEALER_DEVIN].uiArmsDealersCash = 123;
	int orders = 0;
	for (int day = 0; day != 20; ++day)
	{
		NextUpkeepDay();
		UINT32 const cash = gArmsDealerStatus[ARMS_DEALER_DEVIN].uiArmsDealersCash;
		Check(cash == 5000, ST::format("Devin should get his 5000 dollars every day, has {}", cash));
		// Imported goods
		CheckOrders(ARMS_DEALER_DEVIN, 2, 3, orders);
		Check(gArmsDealersInventory[ARMS_DEALER_SAM][JAR].ubTotalItems >= 1, "Sam has a jar");
		Check(gArmsDealersInventory[ARMS_DEALER_FRANZ][VIDEO_CAMERA].ubTotalItems >= 1, "Franz has a video camera");
	}
	Check(orders > 0, "Devin orders goods");
	CheckTonysUsedGoods();
}


/** The price of a new item without attachments for the dealer and the
 * selected merc, as the trade screen works it out */
UINT32 Price(ArmsDealerID const slot, UINT16 const item, bool const dealer_sells, FLOAT const factor)
{
	MercProfileInfo const& info = MercProfile{ GetSelectedMan()->ubProfile }.getInfo();
	Check(info.weaponSaleModifier == 100, "the selected merc has no talent for trade");
	UINT32 const price = static_cast<UINT32>(CalcValueOfItemToDealer(slot, item, dealer_sells) * 1.0f * factor);
	Check(price > 0, ST::format("item {} has a price", item));
	return price;
}


/** Frames to wait for a trade to finish */
constexpr int TRADE_FRAMES = 300;
/** Frames to wait in Jagged Alliance 2 for the helicopter to drop the squad */
constexpr int HELICOPTER_FRAMES = 2000;


struct Money
{
	UINT32 raul, betty;
	INT32 balance;
};

Money Now()
{
	return { gArmsDealerStatus[RAUL_SLOT].uiArmsDealersCash, gArmsDealerStatus[BETTY_SLOT].uiArmsDealersCash,
		LaptopSaveInfo.iCurrentBalance };
}




/** Betty's four quotes while the player decides, about 25 % each. 400 draws give
 * each 100 +- 40, which is more than 4 standard deviations. */
void CheckBettysRandomQuotes()
{
	std::map<INT16, int> drawn;
	for (int i = 0; i != 400; ++i) ++drawn[UB::BettysRandomQuote()];
	static constexpr INT16 QUOTES[] = { SK_QUOTES_RANDOM_QUOTE_WHILE_PLAYER_DECIDING_1, SK_QUOTES_RANDOM_QUOTE_WHILE_PLAYER_DECIDING_2,
		UB::SK_QUOTE_RANDOM_3, UB::SK_QUOTE_RANDOM_4 };
	for (INT16 const q : QUOTES)
	{
		Check(drawn[q] >= 60, ST::format("Betty says quote {} in 400 draws at least 60 times, not {}", q, drawn[q]));
	}
	Check(drawn.size() == 4, ST::format("Betty has four quotes while the player decides, not {}", drawn.size()));
}


OBJECTTYPE NewItem(UINT16 const item)
{
	OBJECTTYPE o;
	CreateItem(item, 100, &o);
	return o;
}


/** The player buys the item from the dealer, who has nothing else for sale
 * but the item to keep (after the item in the trade screen), with the given
 * item (or NOTHING) on the table, and the account pays the rest. The quotes
 * are recorded. Returns true once the trade screen has closed again, with
 * what the account has paid. */
bool Buy(ProfileID const dealer, UINT16 const item, UINT16 const offer, INT32& paid, UINT16 const keep = NOTHING)
{
	static enum { START, SHOP, OFFER, PAY, LEAVE } step = START;
	static INT32 balance;
	static int waited;
	ArmsDealerID const slot = GetArmsDealerIDFromMercID(dealer);
	switch (step)
	{
		case START:
			for (UINT16 i = 0; i != MAXITEMS; ++i)
			{
				if (i != keep) gArmsDealersInventory[slot][i] = DEALER_ITEM_HEADER{};
			}
			// One new item, for its full price. Restocked, it would be used
			// with a chance of 30 %, and a used porno magazine costs less than
			// the alcohol that the player gives for it.
			gArmsDealersInventory[slot][item].ubTotalItems = 1;
			gArmsDealersInventory[slot][item].ubPerfectItems = 1;
			if (offer != NOTHING)
			{
				OBJECTTYPE o = NewItem(offer);
				AddItemToPlayersOfferAreaAfterShopKeeperOpen(&o, -1);
			}
			balance = LaptopSaveInfo.iCurrentBalance;
			waited = 0;
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			EnterShopKeeperInterfaceScreen(dealer);
			step = SHOP;
			return false;

		case SHOP:
			if (!SelfTest::IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			SelfTest::ClickFirstGoods();
			step = OFFER;
			return false;

		case OFFER:
			if (!SelfTest::ClickTransaction())
			{
				Check(++waited < TRADE_FRAMES, ST::format("the transaction with dealer {} can start", dealer));
				return false;
			}
			waited = 0;
			step = PAY;
			return false;

		case PAY:
			// The player pays the rest from his account
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				if (SelfTest::IsSettledIn(MSG_BOX_SCREEN)) SelfTest::PressKey(SDLK_RETURN);
				return false;
			}
			if (guiCurrentScreen != SHOPKEEPER_SCREEN) return false;
			if (LaptopSaveInfo.iCurrentBalance == balance)
			{
				Check(++waited < TRADE_FRAMES, ST::format("the player pays dealer {} for item {}", dealer, item));
				return false;
			}
			paid = balance - LaptopSaveInfo.iCurrentBalance;
			Check(gArmsDealersInventory[slot][item].ubTotalItems == 0, ST::format("dealer {} has sold item {}", dealer, item));
			waited = 0;
			step = LEAVE;
			return false;

		case LEAVE:
			if (!SelfTest::LeaveShop())
			{
				Check(++waited < TRADE_FRAMES, ST::format("the trade screen of dealer {} closes", dealer));
				return false;
			}
			gOnCharacterDialogue = nullptr;
			step = START;
			return true;
	}
	return false;
}


/** In the open trade screen the player picks a new item, as from a stack of
 * his merc's, and so puts it on the table of the dealer, who looks at it */
void PutOnTable(UINT16 const item)
{
	gItemPointer = NewItem(item);
	SetItemPointer(&gItemPointer, GetSelectedMan());
	BeginSkiItemPointer(PLAYERS_INVENTORY, -1, TRUE);
}


/** How often the character has said the quote since the test began to listen */
int TimesSaid(ProfileID const character, UINT16 const quote)
{
	return static_cast<int>(std::count(gQuotes.begin(), gQuotes.end(), std::make_pair(character, quote)));
}


/** Raul's goods change, by the daily upkeep or at once: that sets fact 405
 * (his goods have changed since the last visit). He keeps the Barrett. */
void CheckRaulsNewGoods()
{
	UINT16 const barrett = Item("BARRETT");
	auto const empty = [barrett]
	{
		for (UINT16 i = 1; i != MAXITEMS; ++i)
		{
			if (i != barrett) gArmsDealersInventory[RAUL_SLOT][i] = DEALER_ITEM_HEADER{};
		}
	};
	empty();
	SetFactFalse(FACT_RAULS_INVENTORY_CHANGED_SINCE_LAST_VISIT);
	NextUpkeepDay();
	NextUpkeepDay();
	NextUpkeepDay();
	Check(CheckFact(FACT_RAULS_INVENTORY_CHANGED_SINCE_LAST_VISIT, 0), "Raul's goods of the daily upkeep set fact 405");
	empty();
	SetFactFalse(FACT_RAULS_INVENTORY_CHANGED_SINCE_LAST_VISIT);
	RestockUBDealersInstantly();
	Check(CheckFact(FACT_RAULS_INVENTORY_CHANGED_SINCE_LAST_VISIT, 0), "Raul's goods at once set fact 405");
}


/** Raul never has more than one Barrett, and none once he has sold it. A
 * simulated customer can buy it in the upkeep; Raul then orders a new one,
 * and the rule of the day gives him one at once. Before, the restock at once
 * (when Betty's bloodcats die) delivered that order as well: two Barretts,
 * or one after the sale. */
void CheckRaulsOneBarrett()
{
	UINT16 const barrett = Item("BARRETT");
	DEALER_ITEM_HEADER& b = gArmsDealersInventory[RAUL_SLOT][barrett];
	UINT8& flags = gArmsDealerStatus[RAUL_SLOT].ubSpecificDealerFlags;
	auto const ordered = [&b]
	{
		b.ubQtyOnOrder = 1;
		b.uiOrderArrivalTime = GetWorldDay() + 1;
	};
	auto const check = [&b](int const n, char const* const when)
	{
		Check(b.ubTotalItems == n, ST::format("Raul has {} Barrett {}, not {}", n, when, b.ubTotalItems));
		Check(b.ubPerfectItems == b.ubTotalItems, ST::format("the Barrett of Raul is new {}", when));
		Check(b.ubQtyOnOrder == 0, ST::format("Raul has no Barrett on order {}", when));
	};

	// The order of the day before arrives in the upkeep
	ordered();
	NextUpkeepDay();
	check(1, "after an order of the upkeep");

	// The customer has bought it, the upkeep orders one and gives him one
	b = DEALER_ITEM_HEADER{};
	b.fPreviouslyEligible = TRUE;
	DailyUpdateOfArmsDealersInventory();
	check(1, "after the upkeep with none");

	// The order arrives with the goods at once
	ordered();
	RestockUBDealersInstantly();
	check(1, "after the goods at once with an order");

	// Once sold, no order brings one back
	UINT8 const before = flags;
	flags |= ARMS_DEALER_FLAG__RAUL_HAS_SOLD_BARRETT_TO_PLAYER;
	b = DEALER_ITEM_HEADER{};
	b.fPreviouslyEligible = TRUE;
	ordered();
	RestockUBDealersInstantly();
	check(0, "at once after the sale");
	ordered();
	NextUpkeepDay();
	check(0, "in the upkeep after the sale");
	flags = before;
	NextUpkeepDay();
	check(1, "again before the sale");
}


/** The player opens the trade screen, picks the item, as from a stack of
 * his merc's, and so puts it on the table of the dealer, who doesn't take
 * it, then leaves. Put on the table before the screen opens, it would be
 * looked at while the screen still counts as closing from the last visit,
 * and the dealer would say nothing. The quotes are recorded. Returns true
 * once the trade screen has closed again. */
bool Offer(ProfileID const dealer, UINT16 const item)
{
	static enum { START, SHOP, LISTEN, LEAVE } step = START;
	static int waited;
	switch (step)
	{
		case START:
			waited = 0;
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			EnterShopKeeperInterfaceScreen(dealer);
			step = SHOP;
			return false;

		case SHOP:
			if (!SelfTest::IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			PutOnTable(item);
			step = LISTEN;
			return false;

		case LISTEN:
			// Until the dealer has said why he doesn't take it
			if (!HasSaid(dealer, SK_QUOTES_NOT_INTERESTED_IN_THIS_ITEM) && !HasSaid(dealer, SK_QUOTES_DURING_EVALUATION_STUFF_REJECTED) &&
				!HasSaid(dealer, UB::SK_QUOTE_NPC_SPECIFIC_40) && ++waited < TRADE_FRAMES) return false;
			waited = 0;
			step = LEAVE;
			return false;

		case LEAVE:
			if (!SelfTest::LeaveShop())
			{
				Check(++waited < TRADE_FRAMES, ST::format("the trade screen of dealer {} closes", dealer));
				return false;
			}
			gOnCharacterDialogue = nullptr;
			step = START;
			return true;
	}
	return false;
}

}


bool SelfTest::DealersStep()
{
	static enum { START, LAND, RAUL_FIRST, RAUL_SECOND, MUSKET_SHOP, MUSKET_LOOKED_AT, MUSKET_AGAIN, MUSKET_SOLD, MUSKET_OUT,
		CANNON_BALLS, CANNON_BALLS_SELL, CANNON_BALLS_SOLD, CANNON_BALLS_OUT, RAUL_BARRETT, RAUL_SHOP, RAUL_OFFER, RAUL_PAY, RAUL_LEAVE, BETTY_SHOP, BETTY_PAY, BETTY_OUT, BETTY_CHEAP,
		BETTY_VIDEO, BETTY_GUN, BETTY_OTHER, BETTY_LEAVE, LOADED, DEVIN_NEAR, DEVIN_BUY, DEVIN_GUN } phase = START;
	static Money before;
	static INT32 paid;
	// Of the goods that are not traded, or of those that the dealer buys
	static UINT8 stock;
	static int waited;
	switch (phase)
	{
		case START:
			StartNewGame();
			if (!UB::IsActive())
			{
				CheckJA2Dealers();
			}
			else
			{
				CheckUBDealers();
				CheckUBChances();
				CheckBettysRandomQuotes();
			}
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LAND);
			return false;

		case LAND:
		{
			if (!Land()) return false;
			SelectSoldier(&FirstMerc(), SELSOLDIER_FORCE_RESELECT);
			if (LaptopSaveInfo.iCurrentBalance < 20000)
			{
				AddTransactionToPlayersBook(ANONYMOUS_DEPOSIT, 0, GetWorldTotalMin(), 20000);
			}
			if (!UB::IsActive())
			{
				waited = 0;
				SELFTEST_PHASE(DEVIN_NEAR);
				return false;
			}
			// After the arrival, because the days of upkeep move the world clock
			CheckUBUpkeep(10);
			CheckUBUsedGoods();
			CheckRaulsNewGoods();
			CheckRaulsOneBarrett();
			AddDealer(RAUL);
			Check(!CheckFact(FACT_PLAYER_BOUGHT_SOMETHING_FROM_RAUL, 0), "nothing bought from Raul yet (fact 407)");
			Check(gubQuest[QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL] == QUESTNOTSTARTED, "quest 26 has not started");
			Check(UB::DealerItemPrice(RAUL_SLOT, UB::BARRETT, 1000) == 1000, "the Barrett costs what it costs before the musket");
			SELFTEST_PHASE(RAUL_FIRST);
			return false;
		}

		case RAUL_FIRST:
			// A pistol, which comes before the Barrett in the trade screen
			if (!Buy(RAUL, GLOCK_17, NOTHING, paid, UB::BARRETT)) return false;
			Check(HasSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_46) && HasSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_47),
				"the first purchase from Raul brings his quotes 46 and 47");
			Check(gubQuest[QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL] == QUESTINPROGRESS, "the first purchase from Raul starts quest 26");
			Check(!CheckFact(FACT_RAULS_INVENTORY_CHANGED_SINCE_LAST_VISIT, 0), "Raul's trade screen clears fact 405");
			Check(paid >= 100 && CheckFact(FACT_PLAYER_BOUGHT_SOMETHING_FROM_RAUL, 0),
				ST::format("paying Raul 100 dollars or more ({}) sets fact 407", paid));
			SELFTEST_PHASE(RAUL_SECOND);
			return false;

		case RAUL_SECOND:
			if (!Buy(RAUL, GLOCK_17, NOTHING, paid, UB::BARRETT)) return false;
			Check(!HasSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_46) && !HasSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_47),
				"the second purchase from Raul brings neither quote 46 nor 47");
			Check(gubQuest[QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL] == QUESTINPROGRESS, "quest 26 runs on");
			Check(UB::DealerItemPrice(RAUL_SLOT, UB::HAND_CANNON, 500) == 1, "Raul pays 1 dollar for the musket while quest 26 runs");
			before = Now();
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			waited = 0;
			EnterShopKeeperInterfaceScreen(RAUL);
			SELFTEST_PHASE(MUSKET_SHOP);
			return false;

		case MUSKET_SHOP:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			PutOnTable(UB::HAND_CANNON);
			SELFTEST_PHASE(MUSKET_LOOKED_AT);
			return false;

		case MUSKET_LOOKED_AT:
			Check(TimesSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_48) == 1, "Raul says quote 48 on the musket");
			Check(!HasSaid(RAUL, SK_QUOTES_EVALUATION_RESULT_NORMAL), "quote 48 takes the place of the usual words on the offer");
			Check(!HasSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_49) && !HasSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_50), "no quote 49 or 50 yet");
			// The player takes it back from the table, twice, and lets it go
			for (int i = 0; i != 2; ++i)
			{
				BeginSkiItemPointer(PLAYERS_OFFER_AREA, 0, FALSE);
				Check(gMoveingItem.sItemIndex == UB::HAND_CANNON, "the player has the musket in his hand");
				SetSkiCursor(CURSOR_NORMAL);
				if (i == 0) PutOnTable(UB::HAND_CANNON);
			}
			Check(TimesSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_49) == 1, "taking the musket back brings quote 49 once");
			Check(UB::DealerItemPrice(RAUL_SLOT, UB::HAND_CANNON, 500) == 100, "after quote 49 Raul pays 100 dollars for the musket");
			PutOnTable(UB::HAND_CANNON);
			SELFTEST_PHASE(MUSKET_AGAIN);
			return false;

		case MUSKET_AGAIN:
			if (!ClickTransaction())
			{
				Check(++waited < TRADE_FRAMES, "the musket can be sold to Raul");
				return false;
			}
			Check(TimesSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_48) == 1, "Raul says quote 48 only once");
			Check(TimesSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_50) == 1, "the musket on the table again brings quote 50 once");
			waited = 0;
			SELFTEST_PHASE(MUSKET_SOLD);
			return false;

		case MUSKET_SOLD:
		{
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			if (Now().raul == before.raul && ++waited < TRADE_FRAMES) return false;
			Check(before.raul - Now().raul == 100, ST::format("Raul pays 100 dollars for the musket, not {}", before.raul - Now().raul));
			Check(HasSaid(RAUL, UB::SK_QUOTE_NPC_SPECIFIC_51), "Raul says quote 51 when he gets the musket");
			Check(gubQuest[QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL] == QUESTDONE, "selling the musket ends quest 26");
			CheckStock(RAUL_SLOT, "HAND_CANNON", 0);
			Check(UB::DealerItemPrice(RAUL_SLOT, UB::BARRETT, 1000) == 500, "after the musket the Barrett costs half");
			waited = 0;
			SELFTEST_PHASE(MUSKET_OUT);
			return false;
		}

		case MUSKET_OUT:
			if (!LeaveShop())
			{
				Check(++waited < TRADE_FRAMES, "Raul's trade screen closes");
				return false;
			}
			gOnCharacterDialogue = nullptr;
			before = Now();
			waited = 0;
			EnterShopKeeperInterfaceScreen(RAUL);
			SELFTEST_PHASE(CANNON_BALLS);
			return false;

		case CANNON_BALLS:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			PutOnTable(UB::CLIP_CANNON_BALL);
			SELFTEST_PHASE(CANNON_BALLS_SELL);
			return false;

		case CANNON_BALLS_SELL:
			if (!ClickTransaction())
			{
				Check(++waited < TRADE_FRAMES, "the cannon balls can be sold to Raul");
				return false;
			}
			waited = 0;
			SELFTEST_PHASE(CANNON_BALLS_SOLD);
			return false;

		case CANNON_BALLS_SOLD:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			if (Now().raul == before.raul && ++waited < TRADE_FRAMES) return false;
			Check(Now().raul < before.raul, "Raul pays for the cannon balls");
			CheckStock(RAUL_SLOT, "CLIP_CANNON_BALL", 0);
			waited = 0;
			SELFTEST_PHASE(CANNON_BALLS_OUT);
			return false;

		case CANNON_BALLS_OUT:
			if (!LeaveShop())
			{
				Check(++waited < TRADE_FRAMES, "Raul's trade screen closes");
				return false;
			}
			SELFTEST_PHASE(RAUL_BARRETT);
			return false;

		case RAUL_BARRETT:
		{
			// Only the Barrett, on the first place of the trade screen, and a staple
			GuaranteeAtLeastXItemsOfIndex(RAUL_SLOT, UB::BARRETT, 1);
			UINT16 const barrett = Item("BARRETT");
			UINT16 const clip = Item("CLIP9_15");
			for (UINT16 i = 1; i != MAXITEMS; ++i)
			{
				if (i != barrett && i != clip) gArmsDealersInventory[RAUL_SLOT][i] = DEALER_ITEM_HEADER{};
			}
			CheckStock(RAUL_SLOT, "BARRETT", 1);
			GuaranteeAtLeastXItemsOfIndex(RAUL_SLOT, clip, 1);
			stock = gArmsDealersInventory[RAUL_SLOT][clip].ubTotalItems;
			before = Now();
			waited = 0;
			EnterShopKeeperInterfaceScreen(RAUL);
			SELFTEST_PHASE(RAUL_SHOP);
			return false;
		}

		case RAUL_SHOP:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			ClickFirstGoods();
			SELFTEST_PHASE(RAUL_OFFER);
			return false;

		case RAUL_OFFER:
			if (!ClickTransaction()) return false;
			SELFTEST_PHASE(RAUL_PAY);
			return false;

		case RAUL_PAY:
		{
			// The player pays from his account
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				if (IsSettledIn(MSG_BOX_SCREEN)) PressKey(SDLK_RETURN);
				return false;
			}
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			// Until the money has gone
			if (Now().balance == before.balance && ++waited < TRADE_FRAMES) return false;
			Money const after = Now();
			// Half the price after the musket
			UINT32 const price = Price(RAUL_SLOT, Item("BARRETT"), true, 1.8f) / 2;
			Check(after.raul == before.raul + price, ST::format("Raul should get {} dollars for the Barrett, gets {}", price, after.raul - before.raul));
			Check(after.balance == before.balance - static_cast<INT32>(price),
				ST::format("the Barrett should cost the player {} dollars, costs {}", price, before.balance - after.balance));
			CheckStock(RAUL_SLOT, "BARRETT", 0);
			CheckStock(RAUL_SLOT, "CLIP9_15", stock);
			Check(RaulHasSoldBarrett(), "Raul knows that he has sold the Barrett");
			SELFTEST_PHASE(RAUL_LEAVE);
			return false;
		}

		case RAUL_LEAVE:
		{
			if (!LeaveShop()) return false;
			AddDealer(BETTY);
			OBJECTTYPE canteen;
			CreateItem(Item("CANTEEN"), 100, &canteen);
			AddItemToPlayersOfferAreaAfterShopKeeperOpen(&canteen, -1);
			before = Now();
			stock = gArmsDealersInventory[BETTY_SLOT][Item("CANTEEN")].ubTotalItems;
			waited = 0;
			EnterShopKeeperInterfaceScreen(BETTY);
			SELFTEST_PHASE(BETTY_SHOP);
			return false;
		}

		case BETTY_SHOP:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			if (!ClickTransaction()) return false;
			SELFTEST_PHASE(BETTY_PAY);
			return false;

		case BETTY_PAY:
		{
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			if (Now().betty == before.betty && ++waited < TRADE_FRAMES) return false;
			Money const after = Now();
			UINT32 const price = Price(BETTY_SLOT, Item("CANTEEN"), false, 0.75f);
			Check(after.betty == before.betty - price, ST::format("Betty should pay {} dollars for a canteen, pays {}", price, before.betty - after.betty));
			Check(after.raul == before.raul && after.balance == before.balance, "nobody else pays");
			CheckStock(BETTY_SLOT, "CANTEEN", stock + 1);
			Check(!CheckFact(FACT_PLAYER_PAID_BETTY_MORE_THEN_X_FOR_ITEM, 0), "selling to Betty does not set fact 403");
			SELFTEST_PHASE(BETTY_OUT);
			return false;
		}

		case BETTY_OUT:
			if (!LeaveShop()) return false;
			SELFTEST_PHASE(BETTY_CHEAP);
			return false;

		case BETTY_CHEAP:
		{
			// The alcohol pays for most of the porno magazine
			if (!Buy(BETTY, UB::PORNOS, ALCOHOL, paid)) return false;
			INT32 const rest = static_cast<INT32>(Price(BETTY_SLOT, UB::PORNOS, true, 1.25f) - Price(BETTY_SLOT, ALCOHOL, false, 0.75f));
			Check(paid == rest && 0 < paid && paid < 10, ST::format("the account pays {} dollars, under 10, for the magazine, not {}", rest, paid));
			Check(!CheckFact(FACT_PLAYER_PAID_BETTY_MORE_THEN_X_FOR_ITEM, 0), "paying Betty less than 10 dollars does not set fact 403");
			Check(HasSaid(BETTY, UB::SK_QUOTE_WHEN_PLAYER_BUYS_PORNO), "Betty comments on the porno magazine (quote 34)");
			Check(!CheckFact(FACT_PLAYER_BOUGHT_A_TEX_VIDEO_FROM_BETTY, 0), "no video of Tex bought yet (fact 404)");
			SELFTEST_PHASE(BETTY_VIDEO);
			return false;
		}

		case BETTY_VIDEO:
		{
			if (!Buy(BETTY, UB::TEX_MOVIE_WILD_EAST, NOTHING, paid)) return false;
			INT32 const price = GCM->getItem(UB::TEX_MOVIE_WILD_EAST)->getPrice();
			Check(price >= 10 && price != static_cast<INT32>(Price(BETTY_SLOT, UB::TEX_MOVIE_WILD_EAST, true, 1.25f)),
				"the video costs other than Betty's usual price");
			Check(paid == price, ST::format("a video of Tex costs at Betty what the item costs, {} dollars, not {}", price, paid));
			Check(CheckFact(FACT_PLAYER_PAID_BETTY_MORE_THEN_X_FOR_ITEM, 0), "paying Betty 10 dollars or more sets fact 403");
			Check(CheckFact(FACT_PLAYER_BOUGHT_A_TEX_VIDEO_FROM_BETTY, 0), "buying a video of Tex sets fact 404");
			Check(!HasSaid(BETTY, UB::SK_QUOTE_WHEN_PLAYER_BUYS_PORNO), "Betty says nothing about a porno magazine for the video");
			SELFTEST_PHASE(BETTY_GUN);
			return false;
		}

		case BETTY_GUN:
			if (!Offer(BETTY, GLOCK_17)) return false;
			Check(HasSaid(BETTY, UB::SK_QUOTE_NPC_SPECIFIC_40) && !HasSaid(BETTY, SK_QUOTES_DURING_EVALUATION_STUFF_REJECTED),
				"Betty turns down a gun with her own words (quote 40)");
			SELFTEST_PHASE(BETTY_OTHER);
			return false;

		case BETTY_OTHER:
			if (!Offer(BETTY, METALDETECTOR)) return false;
			Check(HasSaid(BETTY, SK_QUOTES_DURING_EVALUATION_STUFF_REJECTED) && !HasSaid(BETTY, UB::SK_QUOTE_NPC_SPECIFIC_40),
				"Betty turns down other things as every dealer does (quote 17)");
			SELFTEST_PHASE(BETTY_LEAVE);
			return false;

		case BETTY_LEAVE:
			if (!LeaveShop()) return false;
			CheckUBChances();
			CheckUBUpkeep(5);
			CheckUBUsedGoods();
			Check(SaveGame("dealers", "dealers"), "the game can be saved");
			// The save has to bring it back
			gArmsDealerStatus[RAUL_SLOT].ubSpecificDealerFlags = 0;
			LoadSavedGame("dealers");
			// The load screen does the same at the end
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(LOADED);
			return false;

		case LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(RaulHasSoldBarrett(), "Raul knows after loading that he has sold the Barrett");
			Check(UB::DealerItemPrice(RAUL_SLOT, UB::BARRETT, 1000) == 500, "after loading the Barrett costs half");
			Check(gubQuest[QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL] == QUESTDONE, "quest 26 is done after loading");
			CheckUBChances();
			CheckUBUpkeep(5);
			CheckQuestGoods();
			return true;

		// Jagged Alliance 2: Devin, in the slot of Betty, without her rules
		case DEVIN_NEAR:
		{
			// The squad has landed by helicopter, the merc can be selected once he stands
			SOLDIERTYPE& merc = FirstMerc();
			SelectSoldier(&merc, SELSOLDIER_FORCE_RESELECT);
			if (GetSelectedMan() != &merc)
			{
				Check(++waited < HELICOPTER_FRAMES, ST::format("the merc can be selected (in sector {}, screen {})", merc.bInSector, static_cast<int>(guiCurrentScreen)));
				return false;
			}
			AddDealer(DEVIN);
			SELFTEST_PHASE(DEVIN_BUY);
			return false;
		}

		case DEVIN_BUY:
		{
			if (!Buy(DEVIN, STUN_GRENADE, NOTHING, paid)) return false;
			UINT32 const price = Price(ARMS_DEALER_DEVIN, STUN_GRENADE, true, 1.25f);
			Check(paid == static_cast<INT32>(price) && price >= 10, ST::format("Devin's stun grenade costs {} dollars, not {}", price, paid));
			for (Fact const f : { FACT_PLAYER_PAID_BETTY_MORE_THEN_X_FOR_ITEM, FACT_PLAYER_BOUGHT_A_TEX_VIDEO_FROM_BETTY,
				FACT_PLAYER_BOUGHT_SOMETHING_FROM_RAUL })
			{
				Check(!CheckFact(f, 0), ST::format("buying from Devin does not set fact {}", static_cast<int>(f)));
			}
			Check(!HasSaid(DEVIN, UB::SK_QUOTE_WHEN_PLAYER_BUYS_PORNO), "Devin has no quote 34");
			SELFTEST_PHASE(DEVIN_GUN);
			return false;
		}

		case DEVIN_GUN:
			if (!Offer(DEVIN, GLOCK_17)) return false;
			Check(HasSaid(DEVIN, SK_QUOTES_NOT_INTERESTED_IN_THIS_ITEM) && !HasSaid(DEVIN, UB::SK_QUOTE_NPC_SPECIFIC_40),
				"Devin turns down a gun as in Jagged Alliance 2 (quote 4)");
			SetFactFalse(FACT_RAULS_INVENTORY_CHANGED_SINCE_LAST_VISIT);
			CheckJA2Upkeep();
			Check(!CheckFact(FACT_RAULS_INVENTORY_CHANGED_SINCE_LAST_VISIT, 0), "the upkeep of Jagged Alliance 2 does not set fact 405");
			return true;
	}
	return false;
}
