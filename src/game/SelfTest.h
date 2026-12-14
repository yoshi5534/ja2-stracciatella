#pragma once

/** Tests that run inside the real game with the original game data.
 *
 * Only available in builds with unit tests. The environment variable
 * JA2_SELFTEST selects the test, tools/selftest.sh sets up everything else.
 * The tests overwrite savegames. They refuse to run without
 * JA2_SELFTEST_ISOLATED, which the script sets for its temporary home. */
namespace SelfTest
{
	/** Run the next step of the selected test. Call it once per frame.
	 *
	 * Does nothing when no test is selected. Ends the process with exit code 0
	 * or 1 once the test has passed or failed. */
	void Update();
}
