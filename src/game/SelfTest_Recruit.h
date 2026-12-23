#pragma once

/** The self test of recruiting characters in the game. See SelfTest.h, only
 * for builds with unit tests. */
namespace SelfTest
{
	/** With Unfinished Business the mercs with its quotes who stand in the
	 * loaded sector greet a recruited Manuel, Biggens or Tex with a quote of
	 * their own (PATCH194 of the original): the others in the order of the
	 * team, then Gaston, last the recruited. The merc of A.I.M. says
	 * nothing, nor Gaston when he is not in the sector. The recruited greet
	 * those recruited after them. The greetings of all three play one after
	 * the other, in the order they were queued, without locking the user
	 * interface. Without Unfinished Business, recruiting Dimitri (the slot
	 * of Manuel) brings none of these quotes. Called once per frame, returns
	 * true at the end. */
	bool RecruitStep();
}
