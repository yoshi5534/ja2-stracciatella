#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Arms_Dealer.h"
#include "Arms_Dealer_Init.h"
#include "ArmsDealerInvInit.h"
#include "Button_System.h"
#include "ContentManager.h"
#include "DealerInventory.h"
#include "DealerModel.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "Input.h"
#include "ItemModel.h"
#include "Items.h"
#include "JAScreens.h"
#include "LaptopSave.h"
#include "MercProfile.h"
#include "MercProfileInfo.h"
#include "Overhead.h"
#include "ScreenIDs.h"
#include "ShopKeeper_Interface.h"
#include "Soldier_Add.h"
#include "Soldier_Create.h"
#include "StrategicMap.h"
#include "Text.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <SDL3/SDL.h>

#include <bitset>
#include <initializer_list>

using SelfTest::Check;

namespace
{

constexpr ProfileID BETTY = 73;
constexpr ProfileID RAUL = 74;
// Unfinished Business puts them in the slots of these dealers
constexpr ArmsDealerID BETTY_SLOT = ARMS_DEALER_DEVIN;
constexpr ArmsDealerID RAUL_SLOT = ARMS_DEALER_PERKO;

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
		Check(amount == optimal, ST::format("dealer {} keeps {} of {}, not {}", static_cast<int>(slot), optimal, name, amount));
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


/** Every item in stock is in the table of the dealer, no more than the table says */
void CheckStockFromTable(ArmsDealerID const slot)
{
	int kinds = 0;
	for (UINT16 i = 1; i != MAXITEMS; ++i)
	{
		UINT8 const n = gArmsDealersInventory[slot][i].ubTotalItems;
		if (n == 0) continue;
		++kinds;
		INT8 const optimal = GetDealersMaxItemAmount(slot, i);
		Check(n <= optimal, ST::format("dealer {} has {} of item {}, at most {}", static_cast<int>(slot), n, i, optimal));
	}
	Check(kinds > 0, ST::format("dealer {} has goods", static_cast<int>(slot)));
}


void CheckStock(ArmsDealerID const slot, char const* const name, int const expected)
{
	UINT8 const n = gArmsDealersInventory[slot][Item(name)].ubTotalItems;
	Check(n == expected, ST::format("dealer {} has {} of {}, not {}", static_cast<int>(slot), expected, name, n));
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

	for (ArmsDealerID const slot : { BETTY_SLOT, RAUL_SLOT }) CheckStockFromTable(slot);
	// Staples that a dealer always gets, the rest is chance
	CheckStock(RAUL_SLOT, "CLIP9_15", 8);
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


/** The character of the profile, as a civilian next to the selected merc */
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
		b->ClickCallback(b, MSYS_CALLBACK_REASON_POINTER_UP);
		return true;
	}
	return false;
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


/** Leave the trade screen once it is quiet, confirming the questions on the way */
bool LeaveShop()
{
	if (guiCurrentScreen == MSG_BOX_SCREEN)
	{
		if (SelfTest::IsSettledIn(MSG_BOX_SCREEN)) SelfTest::PressKey(SDLK_RETURN);
		return false;
	}
	if (guiCurrentScreen == SHOPKEEPER_SCREEN)
	{
		if (SelfTest::IsSettledIn(SHOPKEEPER_SCREEN)) SelfTest::PressKey(SDLK_ESCAPE);
		return false;
	}
	return SelfTest::IsSettledIn(GAME_SCREEN);
}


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

}


bool SelfTest::DealersStep()
{
	static enum { START, LAND, RAUL_SHOP, RAUL_OFFER, RAUL_PAY, RAUL_LEAVE, BETTY_SHOP, BETTY_PAY, BETTY_LEAVE } phase = START;
	static Money before;
	switch (phase)
	{
		case START:
			StartNewGame();
			if (!UB::IsActive())
			{
				CheckJA2Dealers();
				return true;
			}
			CheckUBDealers();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LAND;
			return false;

		case LAND:
		{
			if (!Land()) return false;
			SelectSoldier(&FirstMerc(), SELSOLDIER_FORCE_RESELECT);
			AddDealer(RAUL);
			// Only the staple that he always has, on the first place of the trade screen
			UINT16 const clip = Item("CLIP9_15");
			for (UINT16 i = 1; i != MAXITEMS; ++i)
			{
				if (i != clip) gArmsDealersInventory[RAUL_SLOT][i] = DEALER_ITEM_HEADER{};
			}
			before = Now();
			EnterShopKeeperInterfaceScreen(RAUL);
			phase = RAUL_SHOP;
			return false;
		}

		case RAUL_SHOP:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			ClickFirstGoods();
			phase = RAUL_OFFER;
			return false;

		case RAUL_OFFER:
			if (!ClickTransaction()) return false;
			phase = RAUL_PAY;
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
			Money const after = Now();
			UINT16 const clip = Item("CLIP9_15");
			UINT32 const price = Price(RAUL_SLOT, clip, true, 1.8f);
			Check(after.raul == before.raul + price, ST::format("Raul gets {} dollars for a magazine, not {}", price, after.raul - before.raul));
			Check(after.balance == before.balance - static_cast<INT32>(price),
				ST::format("the magazine costs the player {} dollars, not {}", price, before.balance - after.balance));
			CheckStock(RAUL_SLOT, "CLIP9_15", 7);
			phase = RAUL_LEAVE;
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
			EnterShopKeeperInterfaceScreen(BETTY);
			phase = BETTY_SHOP;
			return false;
		}

		case BETTY_SHOP:
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			if (!ClickTransaction()) return false;
			phase = BETTY_PAY;
			return false;

		case BETTY_PAY:
		{
			if (!IsSettledIn(SHOPKEEPER_SCREEN)) return false;
			Money const after = Now();
			UINT32 const price = Price(BETTY_SLOT, Item("CANTEEN"), false, 0.75f);
			Check(after.betty == before.betty - price, ST::format("Betty pays {} dollars for a canteen, not {}", price, before.betty - after.betty));
			Check(after.raul == before.raul && after.balance == before.balance, "nobody else pays");
			CheckStock(BETTY_SLOT, "CANTEEN", 6);
			phase = BETTY_LEAVE;
			return false;
		}

		case BETTY_LEAVE:
			return LeaveShop();
	}
	return false;
}
