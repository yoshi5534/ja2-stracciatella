#pragma once

/** The self test of the e-mails. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** Unfinished Business reads its mails from email25.edt: at the start
	 * Enrico, A.I.M. and I.M.P. write, later the reminder of I.M.P. and the
	 * replies of A.I.M. mercs come, each with the subject of its own record.
	 * Opening a mail of I.M.P. puts the site in the bookmarks, opening
	 * Enrico's doesn't. The code of the I.M.P. site is the one in the mail.
	 * Nobody writes when a merc of M.E.R.C. goes up a level, and no unhired
	 * merc dies. The mails survive a savegame. Jagged Alliance 2 keeps its
	 * mails. Called once per frame, returns true at the end. */
	bool EMailsStep();

	/** Enrico's background file in the laptop's files opens at the start of
	 * a new game. Unfinished Business shows its own, shorter text from
	 * ris25.edt (39 clauses, each with a text, not those of ris.edt) with
	 * the map of Tracona; Jagged Alliance 2 its 68 clauses
	 * from ris.edt with the map of Arulco. Called once per frame, returns
	 * true at the end. */
	bool FilesStep();
}
