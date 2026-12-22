#include "UB_Dealers.h"

#include "Arms_Dealer.h"
#include "Arms_Dealer_Init.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Explosion_Control.h"
#include "Facts.h"
#include "GameInstance.h"
#include "ItemModel.h"
#include "Quests.h"
#include "Random.h"
#include "SaveLoadGameStates.h"
#include "ShopKeeper_Interface.h"
#include "ShopKeeper_Quotes.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "StrategicMap.h"
#include "Tactical_Save.h"
#include "UB_Items.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"

namespace
{

/** The first part of the town, with Betty's shop and her bloodcats */
SGPSector const BETTYS_SECTOR(10, 9, 0);

/** What the player pays from the account at least to set the facts,
 * SKI_BETTY_MINIMUM_AMOUNT_TO_SET_FACT and SKI_RAUL_MINIMUM_AMOUNT_TO_SET_FACT
 * of the original */
constexpr UINT32 BETTY_MINIMUM_FOR_FACT = 10;
constexpr UINT32 RAUL_MINIMUM_FOR_FACT = 100;

static_assert(UB::SK_QUOTE_NPC_SPECIFIC_51 < NUM_COMMON_SK_QUOTES);

/** What Raul pays for the musket while quest 26 runs, and once he has seen
 * the player take it back from the table */
constexpr UINT32 MUSKET_REWARD_PRICE = 1;
constexpr UINT32 MUSKET_SECOND_PRICE = 100;
/** The hit points Raul keeps before the grenade goes off */
constexpr INT8 RAUL_LIFE_BEFORE_BLAST = 5;
/** The traps on the goods of dead Raul: 4 to 9, money 10 */
constexpr INT8 LOWEST_DEALER_TRAP = 4;
constexpr UINT32 DEALER_TRAP_RANGE = 6;
constexpr INT8 DEALER_MONEY_TRAP = 10;

/** Raul has blown himself up, JA_GF__RAUL_BLOW_HIMSELF_UP of the original */
constexpr char BLOWN_UP_KEY[] = "ub.raul.blown_up";
/** The Barrett costs half, JA_GF__BARRETT_IS_HALF_PRICE of the original */
constexpr char BARRETT_HALF_PRICE_KEY[] = "ub.raul.barrett_half_price";
/** Raul's quotes on the musket, ARMS_DEALER_FLAG__RAUL_SAID_QUOTE_* of the
 * original. Not among his dealer flags, so the saved dealers stay as they are. */
constexpr char SAID_48_KEY[] = "ub.raul.said_48";
constexpr char SAID_49_KEY[] = "ub.raul.said_49";
constexpr char SAID_50_KEY[] = "ub.raul.said_50";


bool IsTexVideo(UINT16 const item)
{
	return item == UB::TEX_MOVIE_ATTACK_CLYDESDALES || item == UB::TEX_MOVIE_WILD_EAST || item == UB::TEX_MOVIE_HAVE_HONDA;
}


bool Flag(char const* const key)
{
	return g_gameStates.HasKey(key) && g_gameStates.Get<bool>(key);
}


/** The antique musket at Raul's while he asks for it (quest 26) */
bool IsQuestMusket(INT8 const dealer, UINT16 const item)
{
	return dealer == ARMS_DEALER_RAUL && item == UB::HAND_CANNON &&
		gubQuest[QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL] == QUESTINPROGRESS;
}


/** Raul says the quote once, remembered under the key */
bool SayOnce(char const* const key, UINT16 const quote)
{
	if (Flag(key)) return false;
	StartShopKeeperTalking(quote);
	g_gameStates.Set(key, true);
	return true;
}

}


namespace UB
{

void HandleBloodCatDeaths(SECTORINFO const& sector)
{
	if (gWorldSector != BETTYS_SECTOR || sector.bBloodCats != 0) return;

	SetFactTrue(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS);
	RestockUBDealersInstantly();

	// The first of two random mercs who is not Tex. With only one merc he
	// is both, so Tex alone says nothing.
	ThreeSpeakers<SOLDIERTYPE*> const s = ThreeRandomQualifiedMercs(false);
	if (s.different == 0) return;
	SOLDIERTYPE const* const speaker =
		s.first->ubProfile != TEX ? s.first :
		s.second->ubProfile != TEX ? s.second : nullptr;
	if (speaker) TacticalCharacterDialogue(speaker, QUOTE_RENEW_REFUSAL_DUE_TO_LACK_OF_FUNDS);
}


void NoteDeadBloodcatsOfOldSave()
{
	// The bloodcats of a sector are placed when the squad first enters it
	if (!GetSectorFlagStatus(BETTYS_SECTOR, SF_HAS_ENTERED_TACTICAL)) return;
	if (SectorInfo[BETTYS_SECTOR.AsByte()].bBloodCats != 0) return;
	if (CheckFact(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS, 0)) return;
	SetFactTrue(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS);
	RestockUBDealersInstantly();
}


UINT32 DealerItemPrice(INT8 const dealer, UINT16 const item, UINT32 const price)
{
	if (dealer == ARMS_DEALER_BETTY && IsTexVideo(item)) return GCM->getItem(item)->getPrice();
	if (IsQuestMusket(dealer, item)) return Flag(SAID_49_KEY) ? MUSKET_SECOND_PRICE : MUSKET_REWARD_PRICE;
	if (dealer == ARMS_DEALER_RAUL && item == BARRETT && Flag(BARRETT_HALF_PRICE_KEY)) return price / 2;
	return price;
}


bool OnDealerEvaluatesItem(INT8 const dealer, UINT16 const item)
{
	if (!IsQuestMusket(dealer, item)) return false;
	bool const said_48 = SayOnce(SAID_48_KEY, SK_QUOTE_NPC_SPECIFIC_48);
	if (Flag(SAID_49_KEY)) SayOnce(SAID_50_KEY, SK_QUOTE_NPC_SPECIFIC_50);
	return said_48;
}


void OnItemTakenBackFromDealer(INT8 const dealer, UINT16 const item)
{
	if (IsQuestMusket(dealer, item)) SayOnce(SAID_49_KEY, SK_QUOTE_NPC_SPECIFIC_49);
}


void OnItemSoldToDealer(INT8 const dealer, UINT16 const item)
{
	if (dealer != ARMS_DEALER_RAUL || item != HAND_CANNON) return;
	if (gubQuest[QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL] == QUESTINPROGRESS)
	{
		StartShopKeeperTalking(SK_QUOTE_NPC_SPECIFIC_51);
		// Fixed: the original also triggers Raul's record 52, but his script
		// has 50 records, so it read past their end
		g_gameStates.Set(BARRETT_HALF_PRICE_KEY, true);
	}
	EndQuest(QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL, SGPSector(-1, -1));
}


bool KeepItemFromDealer(INT8 const dealer, UINT16 const item)
{
	return dealer == ARMS_DEALER_RAUL && (item == HAND_CANNON || item == CLIP_CANNON_BALL);
}


void OnTradeWithDealer(INT8 const dealer)
{
	// The original asks for the first trade with Raul. As long as he still
	// has the Barrett and quest 26 has not started, this is the first one:
	// he gets no Barrett again once he has sold it.
	if (dealer != ARMS_DEALER_RAUL) return;
	if (gArmsDealersInventory[ARMS_DEALER_RAUL][BARRETT].ubTotalItems == 0) return;
	if (gubQuest[QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL] != QUESTNOTSTARTED) return;
	StartShopKeeperTalking(SK_QUOTE_NPC_SPECIFIC_46);
	StartShopKeeperTalking(SK_QUOTE_NPC_SPECIFIC_47);
	StartQuest(QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL, SGPSector(-1, -1));
}


void OnTradeScreenOpened(INT8 const dealer)
{
	if (dealer == ARMS_DEALER_RAUL) SetFactFalse(FACT_RAULS_INVENTORY_CHANGED_SINCE_LAST_VISIT);
}


void OnDealerGetsFreshStock(INT8 const dealer)
{
	if (dealer == ARMS_DEALER_RAUL) SetFactTrue(FACT_RAULS_INVENTORY_CHANGED_SINCE_LAST_VISIT);
}


void OnPurchaseFromDealer(INT8 const dealer, UINT32 const paid)
{
	if (dealer == ARMS_DEALER_BETTY && paid >= BETTY_MINIMUM_FOR_FACT)
	{
		SetFactTrue(FACT_PLAYER_PAID_BETTY_MORE_THEN_X_FOR_ITEM);
	}
	else if (dealer == ARMS_DEALER_RAUL && paid >= RAUL_MINIMUM_FOR_FACT)
	{
		SetFactTrue(FACT_PLAYER_BOUGHT_SOMETHING_FROM_RAUL);
	}
}


void OnItemBoughtFromDealer(INT8 const dealer, UINT16 const item)
{
	if (dealer != ARMS_DEALER_BETTY) return;
	if (item == PORNOS) StartShopKeeperTalking(SK_QUOTE_WHEN_PLAYER_BUYS_PORNO);
	if (IsTexVideo(item)) SetFactTrue(FACT_PLAYER_BOUGHT_A_TEX_VIDEO_FROM_BETTY);
}


INT16 BettysRandomQuote()
{
	UINT32 const r = Random(100);
	if (r > 75) return SK_QUOTES_RANDOM_QUOTE_WHILE_PLAYER_DECIDING_1;
	if (r > 50) return SK_QUOTES_RANDOM_QUOTE_WHILE_PLAYER_DECIDING_2;
	if (r > 25) return SK_QUOTE_RANDOM_3;
	return SK_QUOTE_RANDOM_4;
}


void BlowUpRaul()
{
	// Only the characters of the loaded sector are there
	SOLDIERTYPE* const raul = FindSoldierByProfileID(RAUL);
	if (!raul || raul->bLife <= 0) return;
	raul->bLife = RAUL_LIFE_BEFORE_BLAST;
	// Fixed: the original passes Raul's profile number as the soldier who
	// throws the grenade
	IgniteExplosion(raul, 0, raul->sGridNo, HAND_GRENADE, raul->bLevel);
	g_gameStates.Set(BLOWN_UP_KEY, true);
}


bool WasRaulBlownUp()
{
	return Flag(BLOWN_UP_KEY);
}


void OnCharacterDied(SOLDIERTYPE const& s)
{
	if (s.ubProfile != RAUL || !WasRaulBlownUp()) return;
	ThreeSpeakers<SOLDIERTYPE*> const speakers = ThreeRandomQualifiedMercs(false);
	if (speakers.different == 0) return;
	// That he has blown himself up, and with the second (the first if
	// alone) that he has taken his goods with him
	TacticalCharacterDialogue(speakers.first, QUOTE_GREETING);
	TacticalCharacterDialogue(speakers.second, QUOTE_SMALL_TALK);
}


DealerDrop HowDealerDropsItems(UINT8 const profile)
{
	if (profile != RAUL) return DealerDrop::Normal;
	return WasRaulBlownUp() ? DealerDrop::Nothing : DealerDrop::BoobyTrapped;
}


void BoobyTrapDealerItem(OBJECTTYPE& o)
{
	o.bTrap = o.usItem == MONEY ? DEALER_MONEY_TRAP :
		static_cast<INT8>(LOWEST_DEALER_TRAP + Random(DEALER_TRAP_RANGE));
}

}
