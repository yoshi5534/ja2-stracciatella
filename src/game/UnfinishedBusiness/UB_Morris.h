#pragma once

#include "JA2Types.h"
#include "Types.h"
#include "UB_MainQuest.h"

/** Morris, the deputy commander in L15-3: he greets the squad, threatens a
 * merc he has hurt and a merc with the quotes of Unfinished Business reads
 * out his note (PATCH059 and PATCH140 of the original). Only call the
 * functions that look at the game while Unfinished Business is active. */
namespace UB
{
	/** What happens when a merc of the player takes Morris' note into his
	 * inventory */
	enum class NoteStep
	{
		Nothing,
		/** The taker has the quotes of Unfinished Business and reads it out */
		NewMercReads,
		/** Another merc with those quotes asks to be given the note */
		AskForNewMerc,
		/** Nobody can read it out: a message tells what it says */
		ShowNote,
	};

	/** HandlePickingUpMorrisInstructionNote of the original: the step for
	 * the state of the note, whether the taker has the quotes of Unfinished
	 * Business and whether a merc in the sector has them */
	NoteStep NoteStepOnTaking(MorrisNote note, bool taker_qualified, bool qualified_in_sector);

	/** A merc of the player has taken Morris' note into his inventory */
	void OnMorrisNoteTaken(SOLDIERTYPE const& taker);

	/** The event DQ_NEW_MERC_SAY_NOTE_QUOTES: the merc of the profile reads
	 * out the note, then the control panel opens. If he has left the loaded
	 * sector, he doesn't read it out, and the panel opens on entering L15-3. */
	void SayNoteQuotes(UINT8 profile);

	/** The event DQ_MORRIS_NOTE_NEW_MERC_DELAY: unless a merc with the quotes
	 * of Unfinished Business has the note by now, the one who asked for it
	 * asks once more, or another one */
	void AskForNoteAgain();

	/** The event DQ_MORRIS_NOTE_DISPLAY_NOTE_1: the message with what the
	 * note says, once it is closed the control panel opens */
	void ShowMorrisNote();

	/** usQuoteSaidExtFlags: the merc has said his line on meeting Morris. The
	 * value of SOLDIER_QUOTE_SAID_EXT_MIKE, as in the original. */
	constexpr UINT16 SOLDIER_QUOTE_SAID_EXT_MORRIS = 0x0010;

	/** A merc of the player sees Morris. With a merc with the quotes of
	 * Unfinished Business in the sector Morris is to greet the squad, once. */
	void OnMercSeesMorris(SOLDIERTYPE const& seer);

	/** The dialogue queue is empty. Morris greets the nearest merc with the
	 * talk menu; once it is closed, the mercs with the quotes of Unfinished
	 * Business answer and Morris turns hostile (his record 2). Without
	 * Morris alive in the loaded sector the greeting is forgotten. */
	void HandleMorrisHi();

	/** The attacker has hurt the victim. When Morris has hurt a merc of the
	 * player without killing him, he threatens him in his next turn; when
	 * he kills that merc before, he doesn't. */
	void OnSoldierHurtBy(SOLDIERTYPE const& victim, SOLDIERTYPE const& attacker);

	/** Morris' turn in turn-based combat begins, not in an interrupt: he
	 * threatens the merc he has hurt (his record 6) */
	void OnMorrisTurn();

	/** Morris has died: a merc with the quotes of Unfinished Business says
	 * something about it */
	void OnMorrisDied();

	/** A game saved by a version in which Morris didn't greet the squad
	 * (before version 15): if he is dead, the squad has been in L15-3 or
	 * a merc has taken his note, he has met it already. */
	void NoteMorrisOfOldSave();
}
