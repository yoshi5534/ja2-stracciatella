#pragma once

#include "Types.h"

/** What the credits read now */
struct CreditsReading
{
	/** From NOLAPTOP.EDT, which only Unfinished Business has, before
	 * credits.edt */
	bool no_laptop;
	/** The row of the file read last, CREDITS_NOTHING_READ until the
	 * credits have read their first row of that file (also after the
	 * switch from NOLAPTOP.EDT to credits.edt) */
	UINT32 record;
};

constexpr UINT32 CREDITS_NOTHING_READ = UINT32(-1);

CreditsReading GetCreditsReading();

/** The next row the credits read from the file they read now. For the self
 * tests. */
void SetNextCreditRecord(UINT32 record);
