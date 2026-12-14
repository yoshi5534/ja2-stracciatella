#pragma once

/** The self test of the events that pass by while the player does nothing. See
 * SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** Remember the kinds of strategic events that are executed from now on. */
	void RecordEvents();

	/** Nothing that belongs to the Arulco campaign has happened since
	 * RecordEvents() or is about to happen. Throws if it has. */
	void CheckNoArulcoEvents();

	/** The opposite for a game of Jagged Alliance 2. */
	void CheckArulcoEvents();
}
