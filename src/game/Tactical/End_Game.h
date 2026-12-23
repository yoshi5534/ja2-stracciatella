#ifndef __ENDGAME_H
#define __ENDGAME_H

#include "JA2Types.h"

void HandleStatueDamaged(INT16 sectorX, INT16 sectorY, INT8 sectorZ, INT16 sGridNo, STRUCTURE *s, UINT32 uiDist, BOOLEAN_S *skipDamage);
void ChangeO3SectorStatue( BOOLEAN fFromExplosion );

void BeginHandleDeidrannaDeath( SOLDIERTYPE *pKillerSoldier, INT16 sGridNo, INT8 bLevel );

void EndQueenDeathEndgameBeginEndCimenatic(void);
void EndQueenDeathEndgame(void);

void BeginHandleQueenBitchDeath( SOLDIERTYPE *pKillerSoldier, INT16 sGridNo, INT8 bLevel );

/** Unfinished Business: the screen fades out after the switch of the
 * missiles, then the mercs in the complex go to K16 and the video of the end
 * plays. */
void FadeOutToUBEnding(void);

/** Unfinished Business: the video of the end is over. K16 fades in, and after
 * a pause there the mercs say goodbye. */
void EnterTacticalInFinalSector(void);

/** Unfinished Business: the screen fades out to the credits, then the game
 * starts anew */
void FadeOutToUBCredits(void);

/** Unfinished Business: the screen fades out to the laptop, where Enrico's
 * congratulations wait. Leaving it leads to the credits. */
void FadeOutToUBEndLaptop(void);

/** Unfinished Business: how often the squad has been put into K16 for the end
 * and how often K16 has faded in since the game started. For the self tests. */
struct FinalSectorVisits
{
	int entered;
	int faded_in;
};
FinalSectorVisits GetFinalSectorVisits(void);

#endif
