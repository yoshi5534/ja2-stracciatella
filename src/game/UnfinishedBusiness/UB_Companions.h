#pragma once

#include "Types.h"

#include <optional>
#include <vector>

struct SOLDIERTYPE;

/** The companions of Unfinished Business: Manuel, Biggens and Tex, whom the
 * player can recruit in the game. Tactical/Ja25_Tactical.c of the original.
 * Only call the functions that look at the team while Unfinished Business is
 * active. */
namespace UB
{
	/** The quote the mercs of Unfinished Business say when the player has
	 * recruited the character: Manuel, Biggens and Tex have one, nobody else
	 * (HandlePlayingQuoteWhenHiringNpc of the original, without John Kulba,
	 * who only comes with the import of a Jagged Alliance 2 save). */
	std::optional<UINT16> HireQuoteOf(UINT8 profile);

	/** Who says the quote on the recruiting of the character `hired`, in
	 * this order: the mercs of `qualified_in_team_order` but Gaston and the
	 * recruited, in the order of the team, then Gaston if he is among them,
	 * last the recruited, also if he is not among them
	 * (SayQuoteFromAllNewHiredMercButDoGastonLast of the original). */
	std::vector<UINT8> HireQuoteOrder(std::vector<UINT8> const& qualified_in_team_order, UINT8 hired);

	/** The character has just been recruited (end of RecruitRPC): the
	 * mercs of Unfinished Business in the loaded sector and the recruited
	 * say the quote of HireQuoteOf() in the order of HireQuoteOrder(). */
	void GreetRecruitedCharacter(SOLDIERTYPE& s);
}
