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

	/** Quote numbers from DQ_NORMAL_DELAYED_QUOTE on are no quotes but things
	 * that happen after a while, numbers as the DQ__ codes of the original
	 * (Tactical/Ja25_Tactical.h). They are in the saves, so they do not
	 * change. */
	enum DelayedQuote : UINT16
	{
		DQ_NORMAL_DELAYED_QUOTE = 0xff00,
		DQ_START_EVERYONE_TALKING_AT_END_OF_GAME = 0xfff0,
		DQ_FADE_OUT_TO_END_GAME_CINEMATIC = 0xfff9,
		DQ_NEW_MERC_SAY_NOTE_QUOTES = 0xfffa,
		DQ_SHOW_RADIO_LOCATOR = 0xfffb,
		DQ_MORRIS_NOTE_DISPLAY_NOTE_2 = 0xfffc,
		DQ_MORRIS_NOTE_DISPLAY_NOTE_1 = 0xfffd,
		DQ_MORRIS_NOTE_NEW_MERC_DELAY = 0xfffe,
		DQ_JERRY_BROKE_TRANSMITTER = 0xffff
	};

	/** The merc of the profile says the quote at the given time of the
	 * game, in seconds (GetWorldTotalSeconds()), through a strategic event
	 * that the save keeps. DelayedMercQuote of the original. */
	void DelayedMercQuote(UINT16 profile, UINT16 quote, UINT32 when);

	/** The event of DelayedMercQuote() has come. Only call it while
	 * Unfinished Business is active. */
	void SayDelayedMercQuote(UINT32 event_param);

	/** The end of Jerry's talk after the crash, action 302: one of the mercs
	 * with the quotes of Unfinished Business finds Jerry's story a lame
	 * excuse, another one (the same if alone) says in 15 seconds that it is
	 * cold, unless gone from H7, and the mercs say what they think of who
	 * else has arrived. Only while the talk goes on (JerryTalk::Talking), so
	 * it comes once. */
	void EndJerrysTalk();
}
