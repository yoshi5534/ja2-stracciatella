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
	};

	/** Enrico's call for help at the start of the game */
	constexpr MailText MAIL_START_GAME{ 0, 8 };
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
}
