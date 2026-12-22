#include "UB_Dealers.h"

#include "Arms_Dealer.h"
#include "Arms_Dealer_Init.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Facts.h"
#include "GameInstance.h"
#include "ItemModel.h"
#include "Quests.h"
#include "Random.h"
#include "ShopKeeper_Interface.h"
#include "ShopKeeper_Quotes.h"
#include "Soldier_Control.h"
#include "StrategicMap.h"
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


bool IsTexVideo(UINT16 const item)
{
	return item == UB::TEX_MOVIE_ATTACK_CLYDESDALES || item == UB::TEX_MOVIE_WILD_EAST || item == UB::TEX_MOVIE_HAVE_HONDA;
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


UINT32 DealerItemPrice(INT8 const dealer, UINT16 const item, UINT32 const price)
{
	if (dealer == ARMS_DEALER_BETTY && IsTexVideo(item)) return GCM->getItem(item)->getPrice();
	return price;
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

}
