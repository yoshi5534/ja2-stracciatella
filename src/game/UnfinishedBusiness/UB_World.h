#pragma once

#include "Types.h"

/** What the JSON files of the mod cannot express about the world of Unfinished Business. */
namespace UB
{
	/** The sector whose loading screen is shown for the given one.
	 *
	 * The loading screen of H7 is the crashed helicopter until the squad has been
	 * to H8. After that it is the same one as for H8. */
	SGPSector LoadingScreenSector(SGPSector const& sector, bool visited_h8);
}
