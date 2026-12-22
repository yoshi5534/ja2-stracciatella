#pragma once

#include "Types.h"

struct OBJECTTYPE;
struct SECTORINFO;
struct SOLDIERTYPE;

/** The rules of Unfinished Business for its dealers Betty and Raul, and the
 * quests that belong to them: the bloodcats at Betty's (quest 25) and Raul's
 * antique musket (quest 26). Queen Command.c, Arms Dealer Init.c, ShopKeeper
 * Interface.c, Interface Dialogue.c and Overhead.c of the original. Only call
 * these while Unfinished Business is active. */
namespace UB
{
	/** Raul, the dealer in I11, in the slot of Perko */
	constexpr UINT8 RAUL = 74;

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

	/** A game saved by a version without fact 420: if the squad has been in
	 * I10 and Betty's bloodcats are dead, fact 420 is set and Betty and Raul
	 * get their goods at once, without a quote. Otherwise Betty's goods of
	 * quest 25 would never come. */
	void NoteDeadBloodcatsOfOldSave();

	/** The price of the item at the dealer after the rules of Unfinished
	 * Business, given the price the trade screen has worked out: the videos
	 * of Tex cost at Betty what the item costs. While quest 26 runs Raul
	 * pays 1 dollar for the antique musket, 100 once he has seen the player
	 * take it back (quote 49). After the musket the Barrett costs half. */
	UINT32 DealerItemPrice(INT8 dealer, UINT16 item, UINT32 price);

	/** The dealer has looked at the item the player offers, and its price is
	 * known. While quest 26 runs Raul says quote 48 on the musket once, and
	 * once he has said 49 quote 50 once. Returns true if the dealer has said
	 * quote 48, which takes the place of the usual words on the offer. */
	bool OnDealerEvaluatesItem(INT8 dealer, UINT16 item);

	/** The player has taken the item back from the table of the dealer.
	 * While quest 26 runs Raul says quote 49 on the musket once. */
	void OnItemTakenBackFromDealer(INT8 dealer, UINT16 item);

	/** The dealer has bought the item from the player. Raul takes the musket:
	 * while quest 26 runs he says quote 51 and the Barrett costs half from
	 * now on; quest 26 ends in any case. */
	void OnItemSoldToDealer(INT8 dealer, UINT16 item);

	/** Does the item the dealer has bought stay out of his goods? Raul keeps
	 * the musket and the cannon balls for himself. */
	bool KeepItemFromDealer(INT8 dealer, UINT16 item);

	/** A trade with the dealer has gone through, the goods have changed
	 * hands. The first trade with Raul while he still has the Barrett starts
	 * quest 26 with quotes 46 and 47. */
	void OnTradeWithDealer(INT8 dealer);

	/** The trade screen of the dealer opens: Raul's goods are no longer new
	 * to the player (fact 405). */
	void OnTradeScreenOpened(INT8 dealer);

	/** The dealer has got new goods, by any way: Raul's goods have changed
	 * since the last visit (fact 405). */
	void OnDealerGetsFreshStock(INT8 dealer);

	/** The player has bought from the dealer and paid that much from the
	 * account: 10 dollars or more at Betty set fact 403, 100 or more at Raul
	 * fact 407. */
	void OnPurchaseFromDealer(INT8 dealer, UINT32 paid);

	/** The player has bought the item from the dealer. Betty comments on a
	 * porno magazine (SK_QUOTE_WHEN_PLAYER_BUYS_PORNO), a video of Tex sets
	 * fact 404. Only while the trade screen is open. */
	void OnItemBoughtFromDealer(INT8 dealer, UINT16 item);

	/** One of Betty's four quotes while the player decides, 12 with 24 %,
	 * 13 and 38 with 25 %, 39 with 26 % */
	INT16 BettysRandomQuote();

	/** Action 306: Raul blows himself up with a hand grenade on his own
	 * tile, with 5 hit points left, if he is in the loaded sector. He is the
	 * one who throws it. HandleRaulBlowingHimselfUp of the original. */
	void BlowUpRaul();

	/** Has Raul blown himself up? */
	bool WasRaulBlownUp();

	/** The character has died in the loaded sector. When Raul has blown
	 * himself up, two random mercs with the quotes of Unfinished Business
	 * (one, if alone) say QUOTE_GREETING and QUOTE_SMALL_TALK. */
	void OnCharacterDied(SOLDIERTYPE const&);

	/** How a dead dealer leaves his goods and cash */
	enum class DealerDrop { Normal, Nothing, BoobyTrapped };

	/** Raul takes everything with him when he blows himself up, and booby
	 * traps it when killed otherwise. Every other dealer drops it as in
	 * Jagged Alliance 2. */
	DealerDrop HowDealerDropsItems(UINT8 profile);

	/** A trap of 4 to 9 on the dropped item of a dealer, 10 on money */
	void BoobyTrapDealerItem(OBJECTTYPE&);
}
