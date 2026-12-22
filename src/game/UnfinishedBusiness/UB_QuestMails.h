#pragma once

#include "Types.h"

#include <string_theory/string>

#include <functional>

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
	/** Miguel's mail on J11 or I12, sorry or on Manuel, has come */
	constexpr INT32 SECTOR_MAIL_J11_I12 = 0x02;
	/** Miguel's mail on the power plant in J13 has come */
	constexpr INT32 SECTOR_MAIL_POWER_PLANT = 0x04;
	/** The tunnel J14-1 has been reached, with or without Enrico's mail on
	 * the pilot found */
	constexpr INT32 SECTOR_MAIL_TUNNEL = 0x08;

	/** The bits of the sector mails that are due now and not sent yet: for
	 * the sector the squad has just entered, if any, and,
	 * if the laptop has just been fixed, for all sectors entered before
	 * (visited). J11 and I12 count on the surface only, which fixes a slip of
	 * the original, where J11 counted on every level. Neither the laptop nor
	 * Miguel, Manuel or Jerry are checked here. */
	UINT8 SectorMailsDue(SGPSector const* entered, bool laptop_just_fixed,
		std::function<bool(SGPSector const&)> const& visited, UINT8 sent);

	/** The squad has entered the sector in the tactical view (not by
	 * loading a game), or the laptop has just been fixed (entered is null
	 * then): Miguel and Enrico write on
	 * the sectors (SectorMailsDue), once each. While the laptop is broken
	 * the mails wait, unless it has just been fixed. Enrico's mail on the
	 * pilot found does not come if Jerry is dead, it never comes then.
	 * HandleEmailBeingSentWhenEnteringSector of the original. */
	void SendSectorMails(SGPSector const* entered, bool laptop_just_fixed);
}
