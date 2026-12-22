#pragma once

#include "Types.h"

struct SECTORINFO;

/** The rules of Unfinished Business for its dealers Betty and Raul, and the
 * quests that belong to them: the bloodcats at Betty's (quest 25). Queen
 * Command.c, Arms Dealer Init.c and ShopKeeper Interface.c of the original.
 * Only call these while Unfinished Business is active. */
namespace UB
{
	/** The quotes of the dealers of Unfinished Business beyond the 28 that
	 * every dealer has (SK_QUOTES_* of ShopKeeper Quotes.h of the original).
	 * NUM_COMMON_SK_QUOTES covers them. */
	constexpr UINT16 SK_QUOTE_WHEN_PLAYER_BUYS_PORNO = 34;
	constexpr UINT16 SK_QUOTE_RANDOM_3 = 38;
	constexpr UINT16 SK_QUOTE_RANDOM_4 = 39;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_40 = 40;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_41 = 41;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_42 = 42;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_43 = 43;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_44 = 44;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_45 = 45;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_46 = 46;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_47 = 47;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_48 = 48;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_49 = 49;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_50 = 50;
	constexpr UINT16 SK_QUOTE_NPC_SPECIFIC_51 = 51;

	/** A bloodcat has died in the loaded sector, whose counters are given.
	 * Once the last one in I10 on the surface is dead, the bloodcats at
	 * Betty's are gone (fact 420), whether quest 25 runs or not: Betty and
	 * Raul get their goods at once, and one of two random mercs with the
	 * quotes of Unfinished Business, who is not Tex, says so
	 * (QUOTE_RENEW_REFUSAL_DUE_TO_LACK_OF_FUNDS). HandleBloodCatDeaths of
	 * the original. */
	void HandleBloodCatDeaths(SECTORINFO const&);

	/** The price of the item at the dealer after the rules of Unfinished
	 * Business, given the price the trade screen has worked out: the videos
	 * of Tex cost at Betty what the item costs. */
	UINT32 DealerItemPrice(INT8 dealer, UINT16 item, UINT32 price);

	/** The player has bought from the dealer and paid that much from the
	 * account: 10 dollars or more at Betty set fact 403, 100 or more at Raul
	 * fact 407. */
	void OnPurchaseFromDealer(INT8 dealer, UINT32 paid);

	/** The player has bought the item from the dealer. Betty comments on a
	 * porno magazine (SK_QUOTE_WHEN_PLAYER_BUYS_PORNO), a video of Tex sets
	 * fact 404. Only while the trade screen is open. */
	void OnItemBoughtFromDealer(INT8 dealer, UINT16 item);

	/** One of Betty's four quotes while the player decides, each with 25 % */
	INT16 BettysRandomQuote();
}
