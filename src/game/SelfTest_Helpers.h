#pragma once

#include "JA2Types.h"

#include <string_theory/string>

#include <utility>
#include <vector>

/** Helpers that several self tests share. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** The test begins the given phase. Logs it, and the report of a test that
	 * fails names the phase it was in. */
	void Phase(ST::string const& name);

	/** The test runner counts the frames of the test with it */
	void CountFrame(int frame);

	/** What the game is doing: the screen, the phase of the test and for how
	 * long, the pause and its lock, the dialogue queue, the talking face, the
	 * message box, the time compression, combat, the prebattle interface and
	 * the enemy groups. For the log of a failed test. */
	ST::string DescribeState();

	/** Skips the line being said, as a player can. Without sound a line
	 * lasts as long as it takes to read its subtitle. */
	void QuietFaces();

	/** The quotes that RecordQuote() has seen, with who said them */
	extern std::vector<std::pair<ProfileID, UINT16>> gQuotes;
	/** For gOnCharacterDialogue: notes the quote in gQuotes */
	void RecordQuote(UINT8 character, UINT16 quote);
	bool HasSaid(ProfileID character, UINT16 quote);

	/** All enemies in the sector die at once */
	void KillEnemies();
	/** After KillEnemies(): returns true once the battle is over. Skips the
	 * lines being said and fails after 10 s on GetJA2Clock(), counted from
	 * the first call with since 0. */
	bool IsBattleOver(UINT32& since);

	/** Nobody is attacking, nothing waits on the explosion queue */
	bool IsExplosionOver();

	/** All mails in the laptop */
	int CountMails();

	void Save(ST::string const& name);
	/** Load a saved game and go on in tactical, as the load screen does */
	void Load(ST::string const& name);
}

/** Sets the variable phase of the test to the given value and reports it with
 * SelfTest::Phase() */
#define SELFTEST_PHASE(value) (phase = (value), SelfTest::Phase(#value))
