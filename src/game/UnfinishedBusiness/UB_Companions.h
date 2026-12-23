#pragma once

#include "Directories.h"
#include "Item_Types.h"
#include "JA2Types.h"
#include "Types.h"

#include <string_theory/string>

#include <optional>
#include <vector>

struct SOLDIERTYPE;
struct STRUCTURE;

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
	 * talked to them, leave the map for good, and so does Jerry when it is
	 * H7 (HandleQuestCodeOnSectorExit of the original). */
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

	/** A game saved by a version without ub.npc.placed (before version 14),
	 * which put nobody on the map: Manuel counts as placed if the squad has
	 * entered H10 or I9 or he has been recruited or killed, and goes to H10
	 * if the squad has only entered H10. Tex, if the squad has entered I10,
	 * comes to I10 with the next entry, while he is in Betty's store (fact
	 * 402), alive and never recruited. */
	void PlaceCompanionsOfOldSave();

	/** A game saved by a version in which Betty's record 11 came without Tex
	 * (before version 14): while Tex has never been talked to, recruited or
	 * killed, the record may come again, and the lock of the user interface
	 * it left in the loaded I10 ends. */
	void ReopenTexIntroOfOldSave();

	/** A game saved by a version without Biggens' fee (before version 14):
	 * if he has been recruited, fact 421, without booking the fee, and with
	 * him on the team and the fan in J13 stopped (fact 422) fact 423. */
	void NoteBiggensOfOldSave();

	/** A game saved by a version in which Jerry stayed in H7 when the squad
	 * left (before version 15): if the squad has been in H7 and no merc of
	 * the player is there now, alive and not on his way, Jerry is gone as if
	 * it had left after this version. With the squad in H7 he stays, and
	 * goes when it leaves. */
	void LetJerryLeaveCrashSiteOfOldSave();

	/** The sound of action 307 in the data of Unfinished Business */
	constexpr char TEX_TOILET_SOUND[] = "sounds/toiletflush.wav";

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

	/** I13, where Biggens has laid his bombs around the way into the mine,
	 * and the level of the mine below it */
	constexpr SGPSector MINE_SECTOR{13, 9, 0};
	constexpr SGPSector MINE_LEVEL{13, 9, 1};
	/** An explosion of the map's bombs on this tile of I13 brings the mine
	 * entrance down */
	constexpr GridNo MINE_ENTRANCE_BLAST_GRIDNO = 12421;
	/** The exits of I13 into the mine */
	constexpr GridNo MINE_EXIT_GRIDNOS[] = { 12422, 12423 };
	/** Where the rubble of the collapsed entrance goes */
	constexpr GridNo COLLAPSED_ENTRANCE_GRIDNO = 12745;
	/** The frequency of Biggens' remote bombs in I13 */
	constexpr INT8 BIGGENS_BOMB_FREQUENCY = FIRST_MAP_PLACED_FREQUENCY + 1;
	/** Biggens' records on the action items in I13: his warning about the
	 * bombs (ACTION_ITEM_BIGGENS_WARNING), he runs for cover to set them off
	 * (ACTION_ITEM_BIGGENS_BOMBS) */
	constexpr UINT8 BIGGENS_RECORD_WARNING = 16;
	constexpr UINT8 BIGGENS_RECORD_BOMBS = 17;

	/** May the squad not take the exit of the loaded sector into the mine?
	 * In I13 on the surface, while Biggens is not on the team and the
	 * entrance has not collapsed. Fixed: the original only blocked 12422,
	 * and 12423 next to it led past the bombs. */
	bool IsMineExitBlocked(SGPSector const& sector, GridNo exit, bool biggens_on_team, bool collapsed);

	/** Does the merc stop on an action item of Biggens, which brings his
	 * record? Only while Biggens is neither on the team nor dead and has not
	 * said the record yet. */
	bool ShouldStopOnBiggensActionItem(UINT8 record);

	/** An action item of Biggens has gone off on the tile
	 * (ACTION_ITEM_BIGGENS_WARNING, ACTION_ITEM_BIGGENS_BOMBS): if
	 * ShouldStopOnBiggensActionItem(), the merc of the squad on the tile
	 * stops and Biggens says the record. */
	void OnBiggensActionItem(GridNo, UINT8 record);

	/** Action 305: Biggens sets off his bombs by the mine entrance in I13 */
	void BiggensDetonatesBombs();

	/** An explosion reaches a structure on the tile: the map's bombs (no
	 * owner) on MINE_ENTRANCE_BLAST_GRIDNO in I13 bring the entrance down. A
	 * merc's explosive leaves it standing, as in the original. */
	void OnMineEntranceExplosion(GridNo, SOLDIERTYPE const* owner);

	/** The entrance of the mine in I13, the loaded sector, collapses, once in
	 * a game: rubble on COLLAPSED_ENTRANCE_GRIDNO, no exits into the mine
	 * from I13, and in I13-1 the tunnel ends in rubble without its exit. All
	 * of it goes into the map temp files of I13 and I13-1. */
	void CollapseMineEntrance();

	/** Does an explosion leave the structure standing? The rubble of the
	 * collapsed entrance, so that the bombs that go off after the first one
	 * do not blow it away again. Fixed: the bomb on 12422 brings the entrance
	 * down first, and with the code of the original the later ones next to
	 * 12745 destroyed the rubble, which left the entrance open to the eye. */
	bool KeepsMineRubble(STRUCTURE&);

	/** Has the entrance of the mine collapsed? State key ub.biggens.detonated */
	bool IsMineEntranceCollapsed();
}
