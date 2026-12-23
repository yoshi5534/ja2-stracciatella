#pragma once

#include "Types.h"

/** The e-mails of Unfinished Business in binarydata/email25.edt (Laptop/email.h
 * of the original). Their offsets overlap with those of Jagged Alliance 2 in
 * EMail.h, so they are only meaningful while Unfinished Business is active. */
namespace UB
{
	/** Where the records of a mail start in the file and how many there are.
	 * The first record is the subject. */
	struct MailText
	{
		INT32 offset;
		INT32 length;
		bool operator==(MailText const&) const = default;
	};

	/** Enrico's call for help at the start of the game */
	constexpr MailText MAIL_START_GAME{ 0, 8 };
	/** Enrico on the missing pilot, when the laptop works again */
	constexpr MailText MAIL_PILOT_MISSING{ 8, 2 };
	/** Enrico asks the player to get in touch, with the same mails. Opening
	 * it brings his understanding a few hours later. */
	constexpr MailText MAIL_MAKE_CONTACT{ 10, 3 };
	/** Enrico on Manuel, with the same mails if Manuel is on the team */
	constexpr MailText MAIL_MANUEL{ 13, 4 };
	/** Miguel says hello, with the same mails */
	constexpr MailText MAIL_MIGUEL_HELLO{ 17, 3 };
	/** Miguel is sorry, when the mercs reach J11 or I12 without Manuel */
	constexpr MailText MAIL_MIGUEL_SORRY{ 25, 3 };
	/** Miguel on Manuel, when they reach J11 or I12 with Manuel */
	constexpr MailText MAIL_MIGUEL_MANUEL{ 28, 4 };
	/** Miguel is sick, when the mercs reach the power plant in J13 */
	constexpr MailText MAIL_MIGUEL_SICK{ 32, 3 };
	/** Enrico's understanding, after the player has opened MAIL_MAKE_CONTACT */
	constexpr MailText MAIL_UNDERSTANDING{ 35, 3 };
	/** Enrico on the pilot found, when the mercs reach the tunnel J14-1 */
	constexpr MailText MAIL_PILOT_FOUND{ 42, 2 };
	/** Enrico's congratulations at the end of the game, one of six by
	 * Miguel and Manuel (HandleAddingTheEndGameEmails of the original):
	 * Miguel dead, Manuel never recruited (12a) */
	constexpr MailText MAIL_CONGRATS{ 44, 4 };
	/** Miguel alive, Manuel never recruited (12b) */
	constexpr MailText MAIL_CONGRATS_MIGUEL_SICK{ 48, 5 };
	/** Miguel alive, Manuel dead (12c) */
	constexpr MailText MAIL_CONGRATS_MIGUEL_MANUEL_DEAD{ 53, 6 };
	/** Miguel alive, Manuel recruited and alive (12d) */
	constexpr MailText MAIL_CONGRATS_MIGUEL_MANUEL_ALIVE{ 59, 6 };
	/** Miguel dead, Manuel dead (12e) */
	constexpr MailText MAIL_CONGRATS_MANUEL_DEAD{ 65, 5 };
	/** Miguel dead, Manuel recruited and alive (12f) */
	constexpr MailText MAIL_CONGRATS_MANUEL_ALIVE{ 70, 5 };
	/** The offer of A.I.M. at the start of the game */
	constexpr MailText MAIL_AIM_DISCOUNT{ 75, 7 };
	/** The invitation of I.M.P., with the activation code GP97SL */
	constexpr MailText MAIL_IMP_INTRO{ 83, 10 };
	/** The reminder of I.M.P. */
	constexpr MailText MAIL_IMP_AGAIN{ 93, 5 };
	/** The reply of Barry, the first A.I.M. merc, to the message the player
	 * left. The replies of the others follow in the order of their profiles. */
	constexpr MailText MAIL_AIM_REPLY_BARRY{ 98, 2 };
	/** A.I.M. credits the fee of a merc dismissed before the arrival. The
	 * text names the merc, the profile is the second data of the mail. */
	constexpr MailText MAIL_AIM_REFUND{ 178, 3 };
	/** Speck refunds the fee of such a merc of M.E.R.C., less 10 dollars.
	 * The text names the merc as well. */
	constexpr MailText MAIL_MERC_REFUND{ 181, 3 };
	/** The promotions of A.I.M. and M.E.R.C. when the laptop works again,
	 * which come with gifts for the mercs hired there */
	constexpr MailText MAIL_AIM_PROMOTION_1{ 184, 4 };
	constexpr MailText MAIL_MERC_PROMOTION_1{ 188, 5 };
	constexpr MailText MAIL_AIM_PROMOTION_2{ 193, 5 };

	/** The sender of Miguel's mails, after the senders of Jagged Alliance 2
	 * (MAIL_MIGUEL of the original). Its name is not in pSenderNameList. */
	constexpr UINT8 MAIL_SENDER_MIGUEL = 51;
}
