#pragma once

#include "JA2Types.h"
#include "MercProfileInfo.h"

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

	/** A character of Unfinished Business in a profile slot that Jagged
	 * Alliance 2 gives to somebody else, with the internal name and the kind
	 * the mod gives it (docs/unfinished-business/figuren.md). */
	struct UBCharacter
	{
		ProfileID id;
		char const* name;
		MercType type;
	};
	extern UBCharacter const UB_CHARACTERS[14];
}
