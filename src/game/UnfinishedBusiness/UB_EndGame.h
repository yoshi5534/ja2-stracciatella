#pragma once

#include "JA2Types.h"
#include "Types.h"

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
	 * are over, the credits follow */
	void OnGoodbyesDone();

	/** From SayGoodbyes() until OnGoodbyesDone(), the time in which the
	 * original sets IN_ENDGAME_SEQUENCE in K16 */
	bool AreGoodbyesUnderway();

	/** How often OnGoodbyesDone() has run since the game started. For the
	 * self tests. */
	int GoodbyesDone();
}
