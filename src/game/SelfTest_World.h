#pragma once

#include "JA2Types.h"

#include <string_theory/string>

#include <stdexcept>

/** The self test of the world data. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	inline void Check(bool const ok, ST::string const& expectation)
	{
		if (!ok) throw std::runtime_error(("expected: " + expectation).c_str());
	}

	/** The strategic map of a new game that has just been set up shows the world
	 * of the active campaign. Throws if it doesn't. */
	void CheckWorld();

	/** Is there a map of Unfinished Business for this sector on any level? */
	bool IsInWorld(SGPSector const& sector);

	/** A merc in H7 can set every sector on the surface as his destination that
	 * he can reach in Unfinished Business, and no other one. */
	void CheckDestinations(SOLDIERTYPE const& s);

	/** Every sector on the surface has the enemies it should have at the start of
	 * a new game of Unfinished Business on the current difficulty level. */
	void CheckSurfaceEnemies();
}
