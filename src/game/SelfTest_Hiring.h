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
}
