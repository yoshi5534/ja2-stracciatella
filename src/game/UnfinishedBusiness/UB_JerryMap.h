#pragma once

#include "Types.h"

/** Jerry Melo, the pilot, talks to the player on the map before the flight to
 * Tracona: he greets the squad, finds it too big or too small and, once he is
 * happy with it, heads off, and the video of the crash plays. Until then he
 * does not let the time pass. Strategic/MapScreen Quotes.c of the original, as
 * shipped: the published source switches it off (//AA). */
namespace UB
{
	/** Jerry's quotes, numbers as in the original. They are the quotes of
	 * his NPC file, which his scripts in H7 also use. */
	enum MiloQuote : UINT16
	{
		MILO_QUOTE__OPENING_GREETING_PART_1,
		MILO_QUOTE__OPENING_GREETING_PART_2,
		MILO_QUOTE__FRIENDLY_APPROACH_NOTHING_TO_SAY,
		MILO_QUOTE__FRIENDLY_APPROACH_NOTHING_TO_SAY_ALT,
		MILO_QUOTE__REFUSE_TO_ACCEPT_ITEM,
		MILO_QUOTE__DIRECT_APPROACH_NOTHING_TO_SAY,
		MILO_QUOTE__THREATEN_APPROACH_NOTHING_TO_SAY,
		MILO_QUOTE__RECRUITMENT_REFUSAL,
		MILO_QUOTE__WOUNDED,
		MILO_QUOTE__GET_LOST,
		MILO_QUOTE__ACCEPT_MONEY,
		MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS,
		MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS_2ND_TIME,
		MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS,
		MILO_QUOTE__CRASH_QUOTE,
		MILO_QUOTE__FOLLOWS_PC_ANSWER_TO_14_PART_1,
		MILO_QUOTE__FOLLOWS_PC_ANSWER_TO_14_PART_2,
		MILO_QUOTE__FOLLOWS_PC_ANSWER_TO_14_PART_3,
		MILO_QUOTE__ALTERNATE_DIRECT_DEFAULT,
		MILO_QUOTE__FIRST_RESPONSE_TO_THREATENING,
		MILO_QUOTE__DEFAULT_COWERING_QUOTE,
		MILO_QUOTE__HEADED_TO_TRACONA_QUOTE,
		MILO_QUOTE__JERRY_HEALED,
		MILO_QUOTE__JERRY_BECOMES_ENEMY,
		MILO_QUOTE__ALREADY_HAS_6_MERCS,
		MILO_QUOTE__PLAYER_HAS_NO_MERCS,

		MILO_NO_QUOTE = 0xFFFF
	};

	/** What Jerry says after the first part of his greeting, with this many
	 * mercs on the team and the quotes of the bit set already said. */
	MiloQuote GreetingPart2(UINT mercs, UINT32 said);

	/** What Jerry says when the player wants to go before he has said
	 * HEADED_TO_TRACONA. More than 6 mercs: he refuses, the second refusal
	 * again and again. Fewer: he asks once whether that is all. Then, and
	 * with exactly 6, he heads off. HaveJerrySayWhyPlayerCantTimeCompress-
	 * AtBeginningOfGame of the original. */
	MiloQuote JerrysAnswerToLeaving(UINT mercs, UINT32 said);

	/** Has Jerry said the quote in this game? The said quotes are a bit set
	 * in the game states. */
	bool HasJerrySaidMapQuote(MiloQuote);
	void JerrySaidMapQuote(MiloQuote);

	/** Jerry talks on the map until the squad flies off: the game has just
	 * started and the crash has not had its turn. Only call it while
	 * Unfinished Business is active. */
	bool IsJerryMapTalkDue();

	/** The map screen opens: Jerry greets the player a moment later, if he
	 * has not yet, or tells a player who now has exactly 6 mercs that it is a
	 * full load. Only call it while Unfinished Business is active. */
	void JerryOnEnteringMap();

	/** Every frame of the map screen: Jerry says the quote that is due, or,
	 * once he has said HEADED_TO_TRACONA and nobody talks any more, the map
	 * leaves for the video of the crash. Only call it while Unfinished
	 * Business is active. */
	void HandleJerryMapQuotes();

	/** The map screen closes: a quote that Jerry was about to say is
	 * forgotten, and comes again at the next visit if still due. */
	void ForgetJerrysWaitingQuote();

	/** Does Jerry let this many mercs go, with the quotes of the bit set
	 * already said? Once he has said HEADED_TO_TRACONA, as long as there are
	 * no more than 6: mercs hired while the map waited for him to finish the
	 * quote are refused as before. */
	bool DoesJerryLetTheSquadGo(UINT mercs, UINT32 said);

	/** Jerry lets the time pass when DoesJerryLetTheSquadGo, or when his talk
	 * is not due. Only call it while Unfinished Business is active. */
	bool WillJerryLetTheSquadGo();

	/** The player tried to let time pass, but Jerry does not let them go:
	 * he says why. Only call it while Unfinished Business is active. */
	void JerrySaysWhyTheSquadCannotGo();

	/** The player tried to let time pass without any merc on the team: before
	 * the flight Jerry asks for some, every time, and this returns true.
	 * Only call it while Unfinished Business is active. */
	bool JerryAsksForMercs();
}
