#ifndef __IMP_MAINPAGE_H
#define __IMP_MAINPAGE_H
#include "Types.h"

void RenderIMPMainPage( void );
void ExitIMPMainPage( void );
void EnterIMPMainPage( void );
void HandleIMPMainPage( void );

/* The step the profile is at, see IMP_MainPage.cc. Unfinished Business keeps
 * the numbers and asks for the parts in another order: after the name (3) the
 * portrait, then the voice (4), the specialties (1) and the attributes (2),
 * which finish the profile (5). */
extern INT32 iCurrentProfileMode;

/** Where the buttons of the four parts of the profile stand on the main page
 * and on the finish page, by their index there: personality 2, attributes 3,
 * portrait 4 and voice 5. Unfinished Business shows them in the order it asks
 * for them. */
INT16 GetIMPPartButtonX(UINT idx);

SGPVObject* LoadIMPPortait();

#endif
