#pragma once

/** The self tests of the way into the complex of Unfinished Business, from
 * the tunnel to K15-1. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** The enemies in the complex hear the squad at the tunnel gate in K14-1:
	 * when a merc kicks the gate, whether it opens or not, and when an
	 * explosion hits a structure in the tunnel J14-1 or K14-1. Picking the lock
	 * and the crowbar are silent, and so is an explosion in J13 away from the
	 * fan. In Jagged Alliance 2 nothing of this happens. Called once per frame,
	 * returns true at the end. */
	bool GateStep();

	/** The switch in K15 opens the fortified door in K15-1 the next time the
	 * squad enters K15-1, and the door stays open after saving and loading.
	 * Enemies and civilians find no way through the closed doors of the
	 * original in I10, K15 and K15-1, but through the open fortified door. In
	 * Jagged Alliance 2 nothing of this happens. Called once per frame,
	 * returns true at the end. */
	bool FortifiedDoorStep();
}
