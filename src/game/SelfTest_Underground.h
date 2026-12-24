#pragma once

/** The self tests of enemy groups underground and of where the mercs may
 * retreat (PATCH109). See SelfTest.h, only for builds with unit tests. */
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

	/** The squad attacks enemies in H9: in Unfinished Business the battle
	 * cannot be resolved automatically (PATCH108), in Jagged Alliance 2 it
	 * can, and the squad retreats. Then enemies come to the squad at the
	 * crash site H7. In Unfinished Business the mercs can neither retreat
	 * in the prebattle interface nor on the autoresolve screen, in Jagged
	 * Alliance 2 they can on the autoresolve screen. Called once per frame,
	 * returns true at the end. */
	bool AutoresolveRetreatStep();
}
