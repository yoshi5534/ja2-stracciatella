#ifndef _DISPLAY_COVER__H_
#define _DISPLAY_COVER__H_

#include "JA2Types.h"


void DisplayCoverOfSelectedGridNo(void);
// Like DisplayCoverOfSelectedGridNo() but around the given gridno instead of the cursor
void DisplayCoverOfGridNo(GridNo);
void RemoveCoverOfSelectedGridNo(void);

void DisplayRangeToTarget(SOLDIERTYPE* pSoldier, INT16 sTargetGridNo);


void RemoveVisibleGridNoAtSelectedGridNo(void);
void DisplayGridNoVisibleToSoldierGrid(void);
// Like DisplayGridNoVisibleToSoldierGrid() but for the given gridno instead of the cursor
void DisplayGridNoVisibleToSoldierAtGridNo(GridNo);

void ChangeSizeOfDisplayCover( INT32 iNewSize );

void ChangeSizeOfLOS( INT32 iNewSize );

#endif
