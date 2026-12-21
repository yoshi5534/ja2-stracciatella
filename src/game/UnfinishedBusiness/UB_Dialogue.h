#pragma once

#include "Types.h"

/** The NPC actions of Unfinished Business and the quotes of the mercs that
 * belong to the conversations with its characters. */
namespace UB
{
	/** The NPC actions that Unfinished Business adds, numbers as in the
	 * original (Tactical/interface Dialogue.h). They are in the scripts and in
	 * the saves, so they do not change. 303 is not used. */
	enum NPCAction : UINT16
	{
		NPC_ACTION_TRIGGER_JERRY_CONVERSATION_WITH_PGC_1 = 301,
		NPC_ACTION_TRIGGER_JERRY_CONVERSATION_WITH_PGC_2 = 302,
		NPC_ACTION_LEAVING_NPC_TALK_MENU = 304,
		NPC_ACTION_BIGGENS_DETONATES_BOMBS = 305,
		NPC_ACTION_RAUL_BLOWS_HIMSELF_UP = 306,
		NPC_ACTION_TEX_FLUSHES_TOILET = 307,
		NPC_ACTION_MARK_TEX_AS_ALREADY_INTRODUCED_HIMSELF = 308,
		NPC_ACTION_MAKE_TEX_CAMOED = 309,
		NPC_ACTION_HAVE_DEALER_OPEN_BUY_SELL_SCREEN = 310
	};

	/** Runs an action of Unfinished Business, 301-310. Returns false for
	 * every other action, which the game handles as in Jagged Alliance 2.
	 * Only call it while Unfinished Business is active. */
	bool DoNPCAction(UINT8 npc, UINT16 action, UINT8 quote);

	/** The talk menu of the character or the trade screen of the dealer has
	 * just closed. After action 304 (fact 413) a merc near Betty, Raul or Rudy
	 * says something about them, unless the player is on the way into the
	 * trade screen. Only call it while Unfinished Business is active. */
	void CheckQuotesWhenLeavingDealer(UINT8 npc, bool going_to_trade_screen);
}
