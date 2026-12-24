#pragma once

/** The self test of hiring. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** A merc is hired on the A.I.M. site, through the video conference. In
	 * Unfinished Business the merc costs a one-time fee with the gear and
	 * without a deposit, and stays for good, also after a savegame; the map
	 * shows the days since the hiring. Jagged Alliance 2 keeps its contracts
	 * of a day, a week or two weeks. Biggens takes no daily salary in
	 * Unfinished Business. A merc dismissed on the way is refunded there,
	 * and nobody can be dismissed from map column 14 on: the merc of A.I.M.
	 * says why (QUOTE_REFUSING_ORDER). Returns true at the end. */
	bool HiringStep();

	/** Speck greets the player on the first visit to M.E.R.C., on each new
	 * visit after the laptop has been opened, says when the money is short
	 * and thanks for a hire. In Unfinished Business he has his own lines,
	 * says his tags once in a game, also after a savegame, and greets the
	 * player once more after the laptop quest; the mercs hired then arrive
	 * at the crash site without a helicopter and bring the gifts of the
	 * laptop quest. Returns true at the end. */
	bool HiringSpeckStep();
}
