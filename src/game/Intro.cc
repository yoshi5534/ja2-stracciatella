#include "Cinematics.h"
#include "Cursor_Control.h"
#include "Directories.h"
#include "Game_Init.h"
#include "Input.h"
#include "Cursors.h"
#include "End_Game.h"
#include "Intro.h"
#include "MainMenuScreen.h"
#include "Map_Screen_Interface.h"
#include "MouseSystem.h"
#include "Music_Control.h"
#include "ContentMusic.h"
#include "Soldier_Profile.h"
#include "VObject.h"
#include "Video.h"
#include "VSurface.h"
#include "UILayout.h"
#include "UB_MainQuest.h"
#include "UnfinishedBusiness.h"


static BOOLEAN gfIntroScreenEntry = TRUE;
static BOOLEAN gfIntroScreenExit;

static ScreenID guiIntroExitScreen = INTRO_SCREEN;

static MOUSE_REGION gIntroBackgroundRegion;

extern	BOOLEAN	gfDoneWithSplashScreen;

static SMKFLIC* gpSmackFlic = 0;

#define SMKINTRO_FIRST_VIDEO	255
#define SMKINTRO_NO_VIDEO	-1

//enums for the various smacker files
enum
{
	SMKINTRO_REBEL_CRDT,
	SMKINTRO_OMERTA,
	SMKINTRO_PRAGUE_CRDT,
	SMKINTRO_PRAGUE,

	//there are no more videos shown for the begining


	SMKINTRO_END_END_SPEECH_MIGUEL,
	SMKINTRO_END_END_SPEECH_NO_MIGUEL,
	SMKINTRO_END_HELI_FLYBY,
	SMKINTRO_END_SKYRIDER_HELICOPTER,
	SMKINTRO_END_NOSKYRIDER_HELICOPTER,

	SMKINTRO_SPLASH_SCREEN,
	SMKINTRO_SPLASH_TALONSOFT,

	//there are no more videos shown for the endgame
	SMKINTRO_LAST_END_GAME,

	// The video of the end of Unfinished Business, UB::EndingVideo()
	SMKINTRO_UB_ENDING,
	// The video of the helicopter crash of Unfinished Business, UB::HeliCrashVideo()
	SMKINTRO_UB_HELI_CRASH,
};

static INT32 giCurrentIntroBeingPlayed = SMKINTRO_NO_VIDEO;


static char const* const gpzSmackerFileNames[] =
{
	//begining of the game
	INTRODIR "/rebel_cr.smk",
	INTRODIR "/omerta.smk",
	INTRODIR "/prague_cr.smk",
	INTRODIR "/prague.smk",


	//endgame
	INTRODIR "/throne_mig.smk",
	INTRODIR "/throne_nomig.smk",
	INTRODIR "/heli_flyby.smk",
	INTRODIR "/heli_sky.smk",
	INTRODIR "/heli_nosky.smk",

	INTRODIR "/splashscreen.smk",
	INTRODIR "/talonsoftid_endhold.smk",
};


//enums used for when the intro screen can come up, either begining game intro, or end game cinematic
static INT8 gbIntroScreenMode = -1;

// Unfinished Business: the squad has been put into a sector since the intro
// screen was entered, into H7 after the crash or into K16 at the end. Without
// a video the exit is prepared up to twice in the first frame, the squad goes
// there once.
static bool gfUBSectorEntered = false;

// Unfinished Business: ESC and SPACE pressed down while the intro screen is
// shown. Only their release acts, not that of a key pressed elsewhere: the
// SPACE that starts the time compression on the map is released here and
// would skip the video of the crash.
static bool gfEscapeDownHere = false;
static bool gfSpaceDownHere = false;


static void EnterIntroScreen(void);
static void ExitIntroScreen(void);
static void GetIntroScreenUserInput(void);
static void HandleIntroScreen(void);


ScreenID IntroScreenHandle(void)
{
	if( gfIntroScreenEntry )
	{
		EnterIntroScreen();
		gfIntroScreenEntry = FALSE;
		gfIntroScreenExit = FALSE;

		InvalidateScreen();
	}

	GetIntroScreenUserInput();

	HandleIntroScreen();

	if( gfIntroScreenExit )
	{
		ExitIntroScreen();
		gfIntroScreenExit = FALSE;
		gfIntroScreenEntry = TRUE;
	}

	return( guiIntroExitScreen );
}


static INT32 GetNextIntroVideo(UINT32 uiCurrentVideo);
static void PrepareToExitIntroScreen(void);
static void StartPlayingIntroFlic(INT32 iIndexOfFlicToPlay);
static void BackgroundRegionCallback(MOUSE_REGION* region, UINT32 reason);

static void EnterIntroScreen(void)
{
	INT32 iFirstVideoID = -1;

	ClearMainMenu();

	gfUBSectorEntered = false;
	gfEscapeDownHere = false;
	gfSpaceDownHere = false;

	// Unfinished Business: the crash plays once in a game, from now on it
	// counts as played
	if (gbIntroScreenMode == INTRO_HELI_CRASH) UB::TakeHeliCrashVideo();

	SetCurrentCursorFromDatabase( VIDEO_NO_CURSOR );

	MSYS_DefineRegion(&gIntroBackgroundRegion, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, MSYS_PRIORITY_NORMAL, CURSOR_NORMAL, MSYS_NO_CALLBACK, BackgroundRegionCallback);

	// Don't play music....
	SetMusicMode( MUSIC_NONE );

	SmkInitialize();

	//get the index opf the first video to watch
	iFirstVideoID = GetNextIntroVideo( SMKINTRO_FIRST_VIDEO );


	if( iFirstVideoID != -1 )
	{

		StartPlayingIntroFlic( iFirstVideoID );

		guiIntroExitScreen = INTRO_SCREEN;
	}

	//Got no intro video, exit
	else
	{
		PrepareToExitIntroScreen();
	}
}


static void ExitIntroScreen(void)
{
	//shutdown smaker
	SmkShutdown();

	MSYS_RemoveRegion( &gIntroBackgroundRegion );
}


static void HandleIntroScreen(void)
{
	//if we are exiting this screen, this frame, dont update the screen
	if( gfIntroScreenExit )
		return;

	//handle smaker each frame
	while (!SmkPollFlics())
	{
		INT32 iNextVideoToPlay = -1;

		iNextVideoToPlay = GetNextIntroVideo( giCurrentIntroBeingPlayed );

		if( iNextVideoToPlay != -1 )
		{
			StartPlayingIntroFlic( iNextVideoToPlay );
		}
		else
		{
			PrepareToExitIntroScreen();
			giCurrentIntroBeingPlayed = -1;
			break;
		}
	}

	InvalidateScreen();
}


/** Was the key released now pressed down on the intro screen? Always true
 * without Unfinished Business, as Jagged Alliance 2 has it. */
static bool ReleasedHere(bool& down_here)
{
	bool const here = down_here || !UB::IsActive();
	down_here = false;
	return here;
}


static void GetIntroScreenUserInput(void)
{
	InputAtom Event;
	while( DequeueSpecificEvent(&Event, KEYBOARD_EVENTS) )
	{
		if (Event.usEvent == KEY_DOWN)
		{
			switch (Event.usParam)
			{
				case SDLK_ESCAPE: gfEscapeDownHere = true; break;
				case SDLK_SPACE:  gfSpaceDownHere = true;  break;
			}
		}
		else if( Event.usEvent == KEY_UP )
		{
			switch( Event.usParam )
			{
				case SDLK_ESCAPE: if (ReleasedHere(gfEscapeDownHere)) PrepareToExitIntroScreen(); break;
				case SDLK_SPACE:  if (ReleasedHere(gfSpaceDownHere))  SmkCloseFlic(gpSmackFlic);  break;
			}
		}
	}
}

static void BackgroundRegionCallback(MOUSE_REGION* region, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_ANY_BUTTON_DWN) {
		//advance to the next flic
		SmkCloseFlic( gpSmackFlic );
	}
}


static void DisplaySirtechSplashScreen(void);


static void PrepareToExitIntroScreen(void)
{
	//if its the intro at the begining of the game
	if( gbIntroScreenMode == INTRO_BEGINING )
	{
		//go to the init screen
		guiIntroExitScreen = INIT_SCREEN;
	}
	else if( gbIntroScreenMode == INTRO_SPLASH )
	{
		//display a logo when exiting
		DisplaySirtechSplashScreen();

		gfDoneWithSplashScreen = TRUE;
		guiIntroExitScreen = INIT_SCREEN;
	}
	else if (gbIntroScreenMode == INTRO_ENDING && UB::IsActive())
	{
		// The squad waits in K16 for the credits
		guiIntroExitScreen = GAME_SCREEN;
		if (!gfUBSectorEntered)
		{
			gfUBSectorEntered = true;
			EnterTacticalInFinalSector();
		}
	}
	else if (gbIntroScreenMode == INTRO_HELI_CRASH)
	{
		// The squad enters the crash site, as without the video
		if (!gfUBSectorEntered)
		{
			gfUBSectorEntered = true;
			guiIntroExitScreen = EnterStartSectorAtGameStart() ? GAME_SCREEN : MAP_SCREEN;
		}
	}
	else
	{
		//We want to reinitialize the game
		ReStartingGame();

//		guiIntroExitScreen = MAINMENU_SCREEN;
		guiIntroExitScreen = CREDIT_SCREEN;
	}

	gfIntroScreenExit = TRUE;
}


static INT32 GetNextIntroVideo(UINT32 uiCurrentVideo)
{
	INT32 iStringToUse = -1;

	//switch on whether it is the beginging or the end game video
	switch( gbIntroScreenMode )
	{
		//the video at the begining of the game
		case INTRO_BEGINING:
		{
			switch( uiCurrentVideo )
			{
				case SMKINTRO_FIRST_VIDEO:
					iStringToUse = SMKINTRO_REBEL_CRDT;
					break;
				case SMKINTRO_REBEL_CRDT:
					iStringToUse = SMKINTRO_OMERTA;
					break;
				case SMKINTRO_OMERTA:
					iStringToUse = SMKINTRO_PRAGUE_CRDT;
					break;
				case SMKINTRO_PRAGUE_CRDT:
					iStringToUse = SMKINTRO_PRAGUE;
					break;
				case SMKINTRO_PRAGUE:
					iStringToUse = -1;
					break;
//				case SMKINTRO_LAST_INTRO:
//					iStringToUse = -1;
//					break;
			}
		}
		break;

		//end game
		case INTRO_ENDING:
		{
			if (UB::IsActive())
			{
				// None of the videos of Deidranna's end
				if (uiCurrentVideo == SMKINTRO_FIRST_VIDEO)
				{
					iStringToUse = SMKINTRO_UB_ENDING;
				}
				break;
			}

			switch( uiCurrentVideo )
			{
				case SMKINTRO_FIRST_VIDEO:
					//if Miguel is dead, play the flic with out him in it
					if( gMercProfiles[ MIGUEL ].bMercStatus == MERC_IS_DEAD )
						iStringToUse = SMKINTRO_END_END_SPEECH_NO_MIGUEL;
					else
						iStringToUse = SMKINTRO_END_END_SPEECH_MIGUEL;
					break;

				case SMKINTRO_END_END_SPEECH_MIGUEL:
				case SMKINTRO_END_END_SPEECH_NO_MIGUEL:
					iStringToUse = SMKINTRO_END_HELI_FLYBY;
					break;

				//if SkyRider is dead, play the flic without him
				case SMKINTRO_END_HELI_FLYBY:
					if( gMercProfiles[ SKYRIDER ].bMercStatus == MERC_IS_DEAD )
						iStringToUse = SMKINTRO_END_NOSKYRIDER_HELICOPTER;
					else
						iStringToUse = SMKINTRO_END_SKYRIDER_HELICOPTER;
					break;
			}
		}
		break;

		case INTRO_HELI_CRASH:
			if (uiCurrentVideo == SMKINTRO_FIRST_VIDEO)
			{
				iStringToUse = SMKINTRO_UB_HELI_CRASH;
			}
			break;

		case INTRO_SPLASH:
			// The original Unfinished Business plays no video at the start, only
			// the logo when the intro screen exits
			if (UB::IsActive()) break;
			switch( uiCurrentVideo )
			{
				case SMKINTRO_FIRST_VIDEO:
					iStringToUse = SMKINTRO_SPLASH_SCREEN;
					break;
				case SMKINTRO_SPLASH_SCREEN:
					//iStringToUse = SMKINTRO_SPLASH_TALONSOFT;
					break;
			}
			break;
	}

	return( iStringToUse );
}


static ST::string IntroVideoFile(INT32 const index)
{
	if (index == SMKINTRO_UB_ENDING) return UB::EndingVideo();
	if (index == SMKINTRO_UB_HELI_CRASH) return UB::HeliCrashVideo();
	return gpzSmackerFileNames[index];
}


static void StartPlayingIntroFlic(INT32 iIndexOfFlicToPlay)
{
	if( iIndexOfFlicToPlay != -1 )
	{
		//start playing a flic
		gpSmackFlic = SmkPlayFlic( IntroVideoFile( iIndexOfFlicToPlay ).c_str(), STD_SCREEN_X, STD_SCREEN_Y , TRUE );

		// Urban Chaos support: UC contains some quasi-empty smacker videos for which
		// SmkPlayFlic returns nullptr. Ignoring this result will cause us to continue
		// with the next video.
		giCurrentIntroBeingPlayed = iIndexOfFlicToPlay;
	}
}


void SetIntroType( INT8 bIntroType )
{
	if( bIntroType == INTRO_BEGINING )
	{
		gbIntroScreenMode = INTRO_BEGINING;
	}
	else if( bIntroType == INTRO_ENDING )
	{
		gbIntroScreenMode = INTRO_ENDING;
	}
	else if( bIntroType == INTRO_SPLASH )
	{
		gbIntroScreenMode = INTRO_SPLASH;
	}
	else if (bIntroType == INTRO_HELI_CRASH)
	{
		gbIntroScreenMode = INTRO_HELI_CRASH;
	}
}


ST::string IntroVideoPlaying()
{
	if (giCurrentIntroBeingPlayed == SMKINTRO_NO_VIDEO) return {};
	return IntroVideoFile(giCurrentIntroBeingPlayed);
}


static void DisplaySirtechSplashScreen(void)
{
	FRAME_BUFFER->Fill(0);
	BltVideoObjectOnce(FRAME_BUFFER, INTERFACEDIR "/sirtechsplash.sti", 0, STD_SCREEN_X, STD_SCREEN_Y);
	InvalidateScreen();
	RefreshScreen();
}
