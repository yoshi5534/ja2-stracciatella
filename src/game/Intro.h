#ifndef _INTRO__C_
#define _INTRO__C_

#include "Types.h"
#include "ScreenIDs.h"

#include <string_theory/string>


ScreenID IntroScreenHandle(void);


//enums used for when the intro screen can come up, used with 'gbIntroScreenMode'
enum
{
	INTRO_BEGINING,			//set when viewing the intro at the begining of the game
	INTRO_ENDING,				//set when viewing the end game video.

	INTRO_SPLASH,

	// Unfinished Business: the crash of the helicopter before the squad enters the start sector
	INTRO_HELI_CRASH,
};


extern	UINT32	guiSmackerSurface;


void SetIntroType( INT8 bIntroType );

/** The file of the video the intro screen plays, empty if none. For the self
 * tests. */
ST::string IntroVideoPlaying();

#endif
