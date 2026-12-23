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
	 * interface. Then, in a new game, the squad enters H10 first: Manuel
	 * comes there, once in a game; after a friendly talk without recruiting
	 * he leaves the map with the squad, I9 and H10 stay without him, and
	 * I10 brings Tex (fact 402). In another new game I9 comes first and
	 * keeps Manuel, H10 stays without him, and loading a save in H10 puts
	 * nobody there. Without Unfinished Business, entering H10, I9 and I10
	 * leaves Dimitri and Slay (the slots of Manuel and Tex) where they are,
	 * and recruiting Dimitri brings none of the quotes. Called once per
	 * frame, returns true at the end. */
	bool RecruitStep();
}
