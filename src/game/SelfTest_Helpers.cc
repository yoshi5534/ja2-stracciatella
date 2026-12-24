
#include "SelfTest_Helpers.h"
#include "SelfTest_Game.h"
#include "SelfTest_World.h"

#include "Dialogue_Control.h"
#include "EMail.h"
#include "Explosion_Control.h"
#include "Faces.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "Handle_UI.h"
#include "Interface_Dialogue.h"
#include "Isometric_Utils.h"
#include "JAScreens.h"
#include "Logger.h"
#include "MessageBoxScreen.h"
#include "Overhead.h"
#include "PreBattle_Interface.h"
#include "SaveLoadGame.h"
#include "Soldier_Control.h"
#include "Strategic_Movement.h"
#include "Timer_Control.h"
#include "Weapons.h"

#include <string_theory/format>

#include <algorithm>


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
	// Enemies on their way, for a battle that comes unexpectedly
	ST::string groups;
	CFOR_EACH_GROUP(g)
	{
		if (!g->fPlayer) groups += ST::format(" {}{}", g->ubSector, g->fBetweenSectors ? "->" : "");
	}
	ST::string const msg_box = gfInMsgBox ? ST::format("open (flags {})", int(gMsgBox.usFlags)) : ST::string("closed");
	return ST::format("game time {}, screen {}, pending screen {}, phase {} for {} ms and {} frames, paused {}, paused by the player {}, "
		"pause lock {} for reason {}, time compression {}, dialogue queue {} (paused {}), talking face {}, "
		"talk menu {}, conversation {}, message box {}, UI mode {}, in combat {}, enemies in the sector {}, "
		"prebattle interface {} (encounter code {}), enemy groups:{}",
		WorldTime(), int(guiCurrentScreen), int(guiPendingScreen), gPhase, GetJA2Clock() - gPhaseSince, gFrame - gPhaseFrame,
		GamePaused() != FALSE, gfPauseDueToPlayerGamePause != FALSE, gfLockPauseState != FALSE,
		guiLockPauseStateLastReasonId, giTimeCompressMode, DialogueQueueLength(), IsDialogueQueuePaused(),
		talking, gfInTalkPanel != FALSE, (gTacticalStatus.uiFlags & ENGAGED_IN_CONV) != 0, msg_box,
		int(gCurrentUIMode), (gTacticalStatus.uiFlags & INCOMBAT) != 0, gTacticalStatus.fEnemyInSector != FALSE,
		gfPreBattleInterfaceActive != FALSE, gubEnemyEncounterCode, groups.empty() ? ST::string(" none") : groups);
}


void SelfTest::QuietFaces()
{
	if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
}


std::vector<std::pair<ProfileID, UINT16>> SelfTest::gQuotes;


void SelfTest::RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}


bool SelfTest::HasSaid(ProfileID const character, UINT16 const quote)
{
	return std::find(gQuotes.begin(), gQuotes.end(), std::make_pair(character, quote)) != gQuotes.end();
}


void SelfTest::KillEnemies()
{
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (!s->bInSector || s->bLife <= 0) continue;
		EVENT_SoldierGotHit(s, STRUCTURE_EXPLOSION, 10000, 0, s->bDirection, 320, nullptr, FIRE_WEAPON_NO_SPECIAL, s->bAimShotLocation, NOWHERE);
	}
}


bool SelfTest::IsBattleOver(UINT32& since)
{
	// The dead fall in real time, which takes about four seconds. Shared by
	// counterattack, h7attack, undergroundgroup, attack-k15-1, attack-l15-2
	// and attack-underground-saveload.
	constexpr UINT32 MAX_MS_BATTLE_END = 10000;
	UINT32 const now = GetJA2Clock();
	if (since == 0) since = std::max(now, 1u);
	Check(now - since < MAX_MS_BATTLE_END, "the battle ends");
	// What the mercs say about the dead lasts seconds without sound, and the
	// battle ends only after it
	QuietFaces();
	if (guiCurrentScreen == MSG_BOX_SCREEN) PressKey(SDLK_RETURN);
	if (gTacticalStatus.fEnemyInSector || gTacticalStatus.uiFlags & INCOMBAT) return false;
	return IsSettledIn(GAME_SCREEN);
}


bool SelfTest::IsExplosionOver()
{
	return gTacticalStatus.ubAttackBusyCount == 0 && gubElementsOnExplosionQueue == 0;
}


int SelfTest::CountMails()
{
	int n = 0;
	for (Email const* m = pEmailList; m; m = m->Next) ++n;
	return n;
}


void SelfTest::Save(ST::string const& name)
{
	Check(SaveGame(name, name), ST::format("the game can be saved as {}", name));
}


void SelfTest::Load(ST::string const& name)
{
	LoadSavedGame(name);
	// The load screen does the same at the end
	UnPauseGame();
	EnterTacticalScreen();
}
