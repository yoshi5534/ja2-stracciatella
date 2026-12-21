#ifndef __Q_ARRAY_H
#define __Q_ARRAY_H

#include "Types.h"
#include <array>


extern std::array<INT8, 75> const QuoteExp_HeadShotOnly;
extern BOOLEAN QuoteExp_GenderCode[75];
extern BOOLEAN QuoteExp_GotGunOrUsedGun[75];
extern BOOLEAN QuoteExp_PassingDislike[75];
extern BOOLEAN QuoteExp_WitnessQueenBugDeath[73];
extern BOOLEAN QuoteExp_WitnessDeidrannaDeath[73];

/* The values of the first four tables for a profile in the active campaign.
 * Unfinished Business has other characters in the profiles 57 to 64 and its
 * own values for them, the other profiles share the tables above. */
INT8 QuoteExpHeadShotOnly(UINT8 profile);
UINT8 QuoteExpGenderCode(UINT8 profile);
UINT8 QuoteExpGotGunOrUsedGun(UINT8 profile);
UINT8 QuoteExpPassingDislike(UINT8 profile);



#endif
