#pragma once

/** A survey of the maps of the Unfinished Business main quest. See SelfTest.h,
 * only for builds with unit tests. */
namespace SelfTest
{
	/** Loads each map on the way from the power plant to the missile complex
	 * once and prints what the main quest needs from it: exits, doors and
	 * locks, action items, switches and bombs, fan structures, placements with
	 * a profile and their inventory, entry points and items the game does not
	 * know. For the complex also the doors, tiles and placements that its
	 * rules use. Checks nothing but that each map loads. */
	bool MapSurveyStep();
}
