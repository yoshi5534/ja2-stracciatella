#pragma once

#include "JA2Types.h"

/** The self test of the dealers. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** Betty and Raul trade in Unfinished Business with the values and the
	 * goods of the original, in the slots of Devin and Perko, which keep their
	 * own in Jagged Alliance 2. Over several days of upkeep the two follow the
	 * rules of the original: the Barrett of Raul, the goods Betty keeps or
	 * sells only once the bloodcats at her shop are dead (fact 420), used
	 * goods, no new cash. In Betty's trade screen a porno magazine makes her
	 * say quote 34, paying her 10 dollars or more from the account sets fact
	 * 403, a video of Tex costs what the item costs and sets fact 404, a gun
	 * on the table gets her quote 40 and other things she doesn't take the
	 * usual quote 17; Betty has four random quotes. Paying Raul 100 dollars
	 * or more sets fact 407. Devin in Jagged Alliance 2 trades without these
	 * rules. Called once per frame, returns true at the end. */
	bool DealersStep();

	/** The character of the profile, as a civilian next to the selected merc */
	void AddDealer(ProfileID id);

	/** In the trade screen, put the first of the dealer's goods on the table */
	void ClickFirstGoods();

	/** In the trade screen, click the button for the transaction. Returns
	 * false while it is disabled. */
	bool ClickTransaction();

	/** Leave the trade screen once it is quiet, confirming the questions on
	 * the way. Returns true once the tactical screen is back. */
	bool LeaveShop();
}
