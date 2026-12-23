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
	 * I10 brings Tex (fact 402), who dies there; a friendly talk with Betty
	 * then leaves out her introduction of Tex (record 11) and the user
	 * interface usable. In another new game I9 comes first and keeps
	 * Manuel, H10 stays without him, and loading a save in H10 puts nobody
	 * there; in I10 Tex joins without action 309, in his camouflage, and
	 * Betty leaves out record 11 as before. In a fourth new game a friendly
	 * talk with Betty in I10 brings Tex out of her toilet (action 307) to
	 * 13374, and the two introduce him, Betty 35, Tex 13, Betty 36, Tex 14,
	 * Betty 37; that counts as talking to him (action 308) and frees the
	 * user interface. With fact 404 he joins on the recruit approach: he
	 * puts on his camouflage (action 309, trait CAMOUFLAGED, b64c.sti with
	 * its eyes and mouth), the player's character greets him, he last, and
	 * he gets his second trait back when he leaves. Without Unfinished
	 * Business, entering H10, I9 and I10 leaves Dimitri and Slay (the slots
	 * of Manuel and Tex) where they are, recruiting Dimitri brings none of
	 * the quotes, Darrel's record 11 (Betty's number) can come without Slay,
	 * and a recruited Slay keeps his trait and his big face. Called once
	 * per frame, returns true at the end. */
	bool RecruitStep();
}
