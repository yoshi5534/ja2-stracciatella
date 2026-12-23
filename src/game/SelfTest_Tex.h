#pragma once

#include <string_theory/string>

/** The self test of Tex in Unfinished Business. See SelfTest.h, only for
 * builds with unit tests. */
namespace SelfTest
{
	/** With Unfinished Business, in three new games: Tex lies dying in I10,
	 * then dies there; a friendly talk with Betty leaves out her
	 * introduction of Tex (record 11) both times and keeps the user
	 * interface usable. In the second game Tex joins without action 309, in
	 * his camouflage, and Betty leaves out record 11 as before. In the third
	 * game a friendly talk with Betty in I10 brings Tex out of her toilet
	 * (action 307, whose sound is in the data) to 13374, and the two
	 * introduce him, Betty 35, Tex 13, Betty 36, Tex 14, Betty 37; that
	 * counts as talking to him (action 308) and frees the user interface.
	 * With fact 404 he joins on the recruit approach: he puts on his
	 * camouflage (action 309, trait CAMOUFLAGED, b64c.sti with its eyes and
	 * mouth), the player's character greets him, he last, and he gets his
	 * second trait back when he leaves. Without Unfinished Business,
	 * Darrel's record 11 (Betty's number) can come without Slay, and a
	 * recruited Slay keeps his trait and his big face. Called once per
	 * frame, returns true at the end. */
	bool TexStep();

	/** Talk to Betty in I10 in a friendly way, which can bring her record
	 * 11, while Tex is not there to introduce himself (`why`): she leaves
	 * out the record and quote 35 and the user interface stays usable. The
	 * player's own character of HireMercs() talks. Called once per frame,
	 * returns true at the end. */
	bool TalkToBettyWithoutTex(ST::string const& why);
}
