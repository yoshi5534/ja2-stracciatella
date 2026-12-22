#pragma once

/** The self test of Raul's death in Unfinished Business. See SelfTest.h,
 * only for builds with unit tests. */
namespace SelfTest
{
	/** Action 306 in the landing sector, without Raul, does nothing. The
	 * squad enters I11, Raul's sector. With fact 406 his record 21 makes him
	 * blow himself up (action 306): he dies, leaves neither goods nor cash,
	 * one or two mercs with the quotes of Unfinished Business say
	 * QUOTE_GREETING and QUOTE_SMALL_TALK, and leaving the talk brings no
	 * quote about him. A save keeps that he blew himself up. Loaded from
	 * before, Raul killed otherwise drops his goods and cash, every item
	 * with a trap of 4 to 9, the cash with 10, and nobody says those quotes.
	 * Without Unfinished Business Perko, in the same slot, drops his goods
	 * without traps. Called once per frame, returns true at the end. */
	bool RaulSuicideStep();
}
