#pragma once

/** The self test of the broken laptop of Unfinished Business. See
 * SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** After the landing in H7 Jerry has broken the antenna of the laptop
	 * (quest 24): every web site shows the broken link, the reply of an
	 * A.I.M. merc back from a job and the I.M.P. reminder wait, also in a
	 * game saved and loaded then. With all mercs dead the map screen says
	 * that nobody new can be hired. The player buys the transmitter in
	 * Betty's trade screen: a message box says that it goes into the laptop,
	 * no merc gets it, the quest ends, the mails of Enrico, A.I.M., M.E.R.C.
	 * and Miguel come in the order of the original (Enrico's on Manuel only
	 * with Manuel on the team), then the mails that waited. Leaving the trade
	 * screen, the player's own character says the laptop works, once. Betty
	 * no longer stocks the transmitter, the sites open, also after saving
	 * and loading. Opening Enrico's mail asking for contact three times
	 * brings his understanding once, a few hours later, and the quest's
	 * mails never come twice. The squad enters J11 while the laptop is
	 * broken: Miguel's mail waits and comes last with the transmitter, sorry
	 * without Manuel, on Manuel with him. I12 brings no second one, J13
	 * Miguel's mail on the power plant, a game saved and loaded in J13
	 * nothing, and the tunnel J14-1 nothing with Jerry dead. A merc of
	 * A.I.M. hired while the laptop is broken gets no gift; once it works a
	 * merc of A.I.M. brings the combat knife of the gifts, one of M.E.R.C.
	 * the umbrella, canteen, watch and knife, the player's own character and
	 * Manuel nothing. The site of M.E.R.C. opens for the first time: Speck
	 * introduces himself, on the next visit he greets the player a second
	 * time (quotes 88-93), on later visits as usual, also after saving and
	 * loading. Without Unfinished Business the laptop works after
	 * the landing, none of these mails come, the senders keep their names
	 * and the mercs of A.I.M. and M.E.R.C. bring no gifts. Called once per frame,
	 * returns true at the end. */
	bool LaptopQuestStep();
}
