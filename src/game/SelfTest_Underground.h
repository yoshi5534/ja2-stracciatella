#pragma once

/** The self test of enemy groups underground. See SelfTest.h, only for builds
 * with unit tests. */
namespace SelfTest
{
	/** Unfinished Business: while the squad is in K15-1 and another sector is
	 * loaded, a group of attackers appears in K15-1. The prebattle interface
	 * counts them and offers neither retreat nor autoresolve. In the battle
	 * they stand at the tile of the attack and seek the mercs; once they are
	 * dead the group is gone. A tile nobody can stand on gives the nearest
	 * one, and without a tile they come to the middle of the map. Jagged
	 * Alliance 2: the battle in the basement of Tixa has the enemies of the
	 * sector. On the surface both games offer retreat and autoresolve as
	 * before. Called once per frame, returns true at the end. */
	bool UndergroundGroupStep();
}
