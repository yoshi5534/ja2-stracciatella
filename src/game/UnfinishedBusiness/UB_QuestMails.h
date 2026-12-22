#pragma once

#include "Types.h"

#include <string_theory/string>

/** The mails of Unfinished Business that follow quest 24 (QUEST_FIX_LAPTOP):
 * once Betty's transmitter fixes the laptop, Enrico, Miguel, A.I.M. and
 * M.E.R.C. write, and A.I.M. and M.E.R.C. give their mercs gifts. Enrico
 * understands a few hours after the player has opened his mail asking for
 * contact. Strategic/Quests.c, Laptop/email.c and Strategic/Ja25 Strategic
 * Ai.c of the original. Only call these while Unfinished Business is active. */
namespace UB
{
	/** The laptop works again: A.I.M. and M.E.R.C. give gifts from now on,
	 * Enrico's understanding is due, and the mails of Enrico, A.I.M.,
	 * M.E.R.C. and Miguel come, in the order of the original. Only once per
	 * game. */
	void SendQuestMailsOfFixedLaptop();

	/** Do A.I.M. and M.E.R.C. give their mercs gifts, since the laptop works
	 * again (fHaveAimandMercOffferItems of the original)? */
	bool HaveAimAndMercGifts();

	/** The player opens the mail at the offset. Opening Enrico's mail asking
	 * for contact brings his understanding two to four hours later, unless
	 * it has come already. Each opening plans it once more, as in the
	 * original; it comes once. */
	void OnMailOpened(INT32 offset);

	/** The event EVENT_UB_SEND_ENRICO_UNDERSTANDING_EMAIL: Enrico's
	 * understanding comes, if it is still due */
	void SendEnricosUnderstandingMail();

	/** The name of the sender of a mail: Miguel, who is not in
	 * pSenderNameList, or the one in it */
	ST::string const& MailSenderName(UINT8 sender);

	/** The bits of ub.mail.sector_flags, ubEmailFromSectorFlag of the original:
	 * Enrico's understanding has come */
	constexpr INT32 SECTOR_MAIL_UNDERSTANDING = 0x01;
}
