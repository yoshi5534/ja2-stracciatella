#pragma once

#include <string_theory/string>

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
	 * message box and the time compression. For the log of a failed test. */
	ST::string DescribeState();

	/** Skips the line being said, as a player can. Without sound a line
	 * lasts as long as it takes to read its subtitle. */
	void QuietFaces();

}

/** Sets the variable phase of the test to the given value and reports it with
 * SelfTest::Phase() */
#define SELFTEST_PHASE(value) (phase = (value), SelfTest::Phase(#value))
