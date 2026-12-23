#pragma once

#include "Directories.h"
#include "Types.h"

#include <string_theory/string>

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

	/** Action 307: Tex flushes the toilet in Betty's store before he comes
	 * out to introduce himself (HandleTexFlushingToilet of the original). */
	void FlushTexsToilet();

	/** Action 308: Tex has introduced himself with Betty, which counts as
	 * talking to him: if the squad leaves him there, he leaves the map
	 * (HandleTexMakingHimselfAlreadyBeIntroduced of the original). */
	void MarkTexIntroduced();

	/** Action 309: Tex, who has agreed to join, puts on his camouflage, the
	 * talk menu closes and his record 15 recruits him
	 * (HandleTexBecomingCamoed of the original). */
	void CamouflageTex();

	/** May the record of the character come? Betty's record 11 brings Tex
	 * out of her toilet and keeps the user interface off until he has
	 * introduced himself, so it only comes while Tex is in the loaded sector,
	 * not on the team and well enough to walk (OKLIFE). Fixed: the original locked the user
	 * interface for good without him. Every other record may come. */
	bool IsRecordAllowed(UINT8 npc, UINT8 record);

	/** The big face of Tex once he wears his camouflage (Faces.c of the
	 * original), with the place of its eyes and mouth */
	constexpr char TEX_CAMO_FACE[] = FACESDIR "/b64c.sti";
	struct FacePoint { UINT16 x, y; };
	constexpr FacePoint TEX_CAMO_EYES{ 13, 34 };
	constexpr FacePoint TEX_CAMO_MOUTH{ 13, 55 };

	/** Does the character have the face of TEX_CAMO_FACE? Tex, while his
	 * profile has the camouflage of CamouflageTex() as his second trait. */
	bool HasCamouflagedFace(UINT8 profile);

	/** RecruitRPC is about to put the character on the team: Tex comes
	 * with his camouflage, also when he joins without action 309. */
	void BeforeRPCRecruited(UINT8 profile);

	/** The question of actions 211 and 212: the character joins for a
	 * one-time fee, his salary in the profile, not for a daily salary as in
	 * Jagged Alliance 2. */
	ST::string HireForFeePrompt(UINT8 profile);

	/** The player has answered the question of HireForFeePrompt() (Interface
	 * Dialogue.c of the original). Yes with the money: the fee is booked,
	 * the character's record 1 lets him join, and for Biggens fact 421 is
	 * set. Yes without the money: nothing is booked, and the next frame of
	 * the tactical view tells the player, see ShowPendingCannotAffordBox().
	 * No: the character's record 0. */
	void OnPayingRPCAnswered(UINT8 profile, bool yes);

	/** Called every frame of the tactical view: if the player has just
	 * agreed to a fee without the money, a box tells so, and its closing
	 * brings the character's record 0. The original always took Biggens'
	 * record here, also for the other scripts that ask (68 and 115). Not
	 * saved: the box comes in the frame after the answer. */
	void ShowPendingCannotAffordBox();

	/** The fan in J13 has stopped: with Biggens on the team at this moment,
	 * fact 423 (Ja25_Tactical.c of the original). */
	void OnFanStopped();

	/** The merc leaves the team for good (StrategicRemoveMerc): Tex takes
	 * off his camouflage and gets back the second trait he had before it,
	 * which the state key ub.tex.trait2 keeps. The original set no trait. */
	void OnMercRemoved(SOLDIERTYPE const&);
}
