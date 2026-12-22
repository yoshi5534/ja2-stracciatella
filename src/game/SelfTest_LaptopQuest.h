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
	 * mails never come twice. Without Unfinished Business the laptop works
	 * after the landing and none of these mails come. Called once per frame,
	 * returns true at the end. */
	bool LaptopQuestStep();
}
