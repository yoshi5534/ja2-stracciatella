#pragma once

#include "JA2Types.h"
#include "Types.h"
#include "UB_EMail.h"

#include <vector>

/** The end of Unfinished Business in K16: the mercs say goodbye (End
 * Game.c of the original). Only call the functions that look at the game
 * while Unfinished Business is active. */
namespace UB
{
	/** A merc of the team who says goodbye */
	struct GoodbyeSpeaker
	{
		UINT8 profile;
		UINT8 merc_type;
	};

	/** A line one of them says */
	struct GoodbyeLine
	{
		UINT8 profile;
		UINT16 quote;
		bool operator==(GoodbyeLine const&) const = default;
	};

	/** EndGameEveryoneSayTheirGoodByQuotes of the original: first each
	 * speaker with the quotes of Unfinished Business says
	 * QUOTE_RENEWING_CAUSE_BUDDY_2_ON_TEAM, then each speaker says
	 * QUOTE_END_GAME_COMMENT, both in the order of the team */
	std::vector<GoodbyeLine> GoodbyeLines(std::vector<GoodbyeSpeaker> const& team_in_order);

	/** Can the merc say goodbye? Alive and conscious, with a face, no escort,
	 * vehicle or robot, not on the way, captured or dead. Fixed: the original
	 * also queued lines for mercs without a face or on the way, which never
	 * play and hold up the end for good. */
	bool CanSayGoodbye(SOLDIERTYPE const&);

	/** The mercs of the whole team who CanSayGoodbye(), in the order of the
	 * team, also those in other sectors */
	std::vector<SOLDIERTYPE*> GoodbyeSpeakers();

	/** The mercs say goodbye in K16, then OnGoodbyesDone() follows */
	void SayGoodbyes();

	/** HandleEveryoneDoneTheirEndGameQuotes of the original: the goodbyes
	 * are over. The laptop opens with Enrico's congratulations, or the
	 * credits follow if the laptop is still broken. */
	void OnGoodbyesDone();

	/** HandleAddingTheEndGameEmails of the original: which of Enrico's six
	 * congratulations comes at the end. As shipped, a Manuel who died
	 * without being recruited gets the mail for a Manuel never recruited. */
	MailText EndGameMail(bool miguel_alive, bool manuel_alive, bool manuel_hired);

	/** Enrico's congratulations come by mail, chosen by EndGameMail() */
	void AddEndGameMail();

	/** From SayGoodbyes() until OnGoodbyesDone(), the time in which the
	 * original sets IN_ENDGAME_SEQUENCE in K16 */
	bool AreGoodbyesUnderway();

	/** How often OnGoodbyesDone() has run since the game started. For the
	 * self tests. */
	int GoodbyesDone();

	/** The laptop was still broken at the end, the credits that follow
	 * begin with NOLAPTOP.EDT (gfPlayersLaptopWasntWorkingAtEndOfGame of the
	 * original). Not saved: nobody can save from the switch on. */
	void NoteLaptopBrokenAtEnd();

	/** Do the credits that open now begin with NOLAPTOP.EDT? True only once
	 * after NoteLaptopBrokenAtEnd(), the credits from the main menu later
	 * are the usual ones. */
	bool TakeNoLaptopCredits();

	/** Forgets all of the end that is not saved: the wait after the switch,
	 * the goodbyes and the credits without the laptop. When a game starts
	 * anew or is loaded. */
	void ResetEnding();
}
