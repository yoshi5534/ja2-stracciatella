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
	/** Bits of the state key ub.npc.placed, fNpcHasBeenAdded of the
	 * original: the character has been put on the map (0x04 was John Kulba,
	 * who only comes with the import of a Jagged Alliance 2 save) */
	constexpr UINT8 PLACED_MANUEL = 0x01;
	constexpr UINT8 PLACED_TEX    = 0x02;

	/** Who comes to the sector the squad has entered, as bits of
	 * PLACED_*, of those not yet `placed`: Manuel to H10 or I9 on the
	 * surface, whichever comes first, Tex to I10 on the surface if he is in
	 * Betty's store (fact 402, `tex_in_store`)
	 * (ShouldNpcBeAddedToSector of the original). */
	UINT8 CompanionsToPlace(SGPSector const& entered, UINT8 placed, bool tex_in_store);

	/** The squad enters the sector in the tactical view, not by loading a
	 * saved game: put the characters of CompanionsToPlace() there. */
	void PlaceCompanionsOnFirstEntry(SGPSector const& entered);

	/** Put the character, Manuel or Tex, in the sector, once for all: his
	 * profile has the sector, ub.npc.placed his bit. */
	void PlaceCompanion(UINT8 profile, SGPSector const& sector);

	/** The squad leaves the loaded sector `old`: Manuel and Tex, if they
	 * stand there on the surface, are not on the team and the player has
	 * talked to them, leave the map for good
	 * (HandleQuestCodeOnSectorExit of the original). */
	void OnQuestCodeSectorExit(SGPSector const& old);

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
