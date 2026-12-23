#pragma once

#include "JA2Types.h"

/** The self tests of the way into the complex of Unfinished Business, from
 * the tunnel to K15-1. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** Takes the squad out of the loaded sector and into another one, one
	 * step per frame. */
	class Entry
	{
	public:
		/** Leave the loaded sector once nobody talks anymore. Quotes that
		 * began there do not end on the map. */
		void Leave();

		/** Returns true once the squad stands in the sector. */
		bool Step(SGPSector const& sector, SGPSector const& from);

	private:
		enum { QUIET, MAP, PLACED, ENTERING } phase = QUIET;
		int frames = 0;
	};

	/** An Entry into a sector whose enemies and bloodcats are gone first,
	 * for the tests that are not about them */
	class Visit
	{
	public:
		/** Returns true once the squad stands in the sector. */
		bool Step(SGPSector const& sector, SGPSector const& from);

	private:
		Entry entry;
		bool started = false;
	};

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

	/** When the squad enters K15-1 after the enemies heard it at the tunnel
	 * gate, enemies from three tiles wait near the way in from K14-1, others
	 * fill up to three, each moved once, also with fewer than three enemies.
	 * This happens once in a game and never without the noise. Once the
	 * player has taken K15-1 it counts as liberated, after saving and loading
	 * and when the enemies take it back: no more enemies come into the
	 * tunnels when the fan is blown up. Only with Unfinished Business. Called
	 * once per frame, returns true at the end. */
	bool ComplexStep();

	/** The squad walks from the tunnel J14-1 to the last level L15-3 the way
	 * the player sends it, with no enemies on the way: by the south edge to
	 * K14-1 (one level down only the whole squad may go, as in the original),
	 * kicks the tunnel gate open and takes the exit to K15-1. The fortified
	 * door keeps it from the way down, so it goes up to K15, uses the switch
	 * there and comes back to K15-1. Then the exit to K15-2, the south edge to
	 * L15-2 (two levels down a merc may go alone) and the exit to L15-3. On
	 * the way the mercs open every door they can, by hand or by force. Only
	 * with Unfinished Business. Called once per frame, returns true at the
	 * end. */
	bool ComplexWalkStep();
}
