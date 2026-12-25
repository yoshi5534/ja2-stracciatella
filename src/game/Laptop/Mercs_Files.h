#ifndef __MERCS_FILES_H
#define __MERCS_FILES_H

#include "JA2Types.h"
#include <string_theory/string>

void EnterMercsFiles(void);
void ExitMercsFiles(void);
void RenderMercsFiles(void);

/** The price of the merc on the files page: the fee in Unfinished Business,
 * the daily salary in Jagged Alliance 2. */
ST::string GetMercFilesSalaryString(MERCPROFILESTRUCT const&);

/** Where the files page draws the price and its label, one line in the
 * second column of the stats box. The value is right-justified in its box. */
struct MercFilesSalaryLayout
{
	SGPFont font;
	ST::string label;
	UINT16 label_x;
	ST::string value;
	UINT16 value_x;
	UINT16 value_width;
};
MercFilesSalaryLayout GetMercFilesSalaryLayout(MERCPROFILESTRUCT const&);

/** The right edge of the stats box, while the files page is open. */
UINT16 MercFilesStatsBoxRight();

#endif
