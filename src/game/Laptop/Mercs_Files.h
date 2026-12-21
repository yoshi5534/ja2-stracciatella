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

#endif
