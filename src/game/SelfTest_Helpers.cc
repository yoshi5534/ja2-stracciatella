
#include "SelfTest_Helpers.h"

#include "Dialogue_Control.h"
#include "Faces.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "Handle_UI.h"
#include "Interface_Dialogue.h"
#include "JAScreens.h"
#include "Logger.h"
#include "MessageBoxScreen.h"
#include "Overhead.h"
#include "Timer_Control.h"

#include <string_theory/format>


namespace
{

ST::string gPhase = "none";
UINT32 gPhaseSince = 0;
int gFrame = 0;
int gPhaseFrame = 0;


/** The time of the game as day, hours, minutes and seconds */
ST::string WorldTime()
{
	UINT32 const t = GetWorldTotalSeconds();
	return ST::format("day {} {02}:{02}:{02}", t / NUM_SEC_IN_DAY, t / NUM_SEC_IN_HOUR % 24, t / NUM_SEC_IN_MIN % 60, t % 60);
}

}


void SelfTest::Phase(ST::string const& name)
{
	// A phase set again goes on
	if (name == gPhase) return;
	gPhase = name;
	gPhaseSince = GetJA2Clock();
	gPhaseFrame = gFrame;
	SLOGI("Self test: phase {} from frame {}, game time {}", name, gFrame, WorldTime());
}


void SelfTest::CountFrame(int const frame)
{
	gFrame = frame;
}


ST::string SelfTest::DescribeState()
{
	FACETYPE const* const face = gpCurrentTalkingFace;
	ST::string const talking = face
		? ST::format("profile {} (talking {}, speech {}, duration {} ms)", face->ubCharacterNum,
			face->fTalking != FALSE, face->fValidSpeech != FALSE, face->uiTalkingDuration)
		: ST::string("none");
	ST::string const msg_box = gfInMsgBox ? ST::format("open (flags {})", int(gMsgBox.usFlags)) : ST::string("closed");
	return ST::format("game time {}, screen {}, pending screen {}, phase {} for {} ms and {} frames, paused {}, paused by the player {}, "
		"pause lock {} for reason {}, time compression {}, dialogue queue {} (paused {}), talking face {}, "
		"talk menu {}, conversation {}, message box {}, UI mode {}",
		WorldTime(), int(guiCurrentScreen), int(guiPendingScreen), gPhase, GetJA2Clock() - gPhaseSince, gFrame - gPhaseFrame,
		GamePaused() != FALSE, gfPauseDueToPlayerGamePause != FALSE, gfLockPauseState != FALSE,
		guiLockPauseStateLastReasonId, giTimeCompressMode, DialogueQueueLength(), IsDialogueQueuePaused(),
		talking, gfInTalkPanel != FALSE, (gTacticalStatus.uiFlags & ENGAGED_IN_CONV) != 0, msg_box,
		int(gCurrentUIMode));
}


void SelfTest::QuietFaces()
{
	if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
}

