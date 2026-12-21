#pragma once

/** The self test of Jerry's talk on the map before the flight in Unfinished
 * Business. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** On the map of a new game with 7 mercs Jerry greets the player
	 * (quotes 0 and 1). He does not let the time pass: he refuses more than
	 * 6 mercs (11, then 12 at every try). With 3 mercs, after dismissing the
	 * others on the way, he asks whether that is all (13). A game saved then
	 * and loaded keeps what he has said: no new greeting. Without mercs he
	 * asks for some (25), every time. With 3 mercs again (the save) the next
	 * try brings his last quote (21) and, after it, the intro screen on the
	 * way to the crash in H7, where the 3 mercs arrive. Afterwards, and
	 * after loading a game saved after the landing, Jerry says nothing on
	 * the map and the time passes. Only with Unfinished Business. Called
	 * once per frame, returns true at the end. */
	bool JerryMapStep();
}
