
#include "SelfTest_Helpers.h"
#include "SelfTest_Game.h"
#include "SelfTest_World.h"

#include "Button_System.h"
#include "Dialogue_Control.h"
#include "EMail.h"
#include "Explosion_Control.h"
#include "Faces.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "Handle_UI.h"
#include "Input.h"
#include "Interface.h"
#include "Interface_Dialogue.h"
#include "Isometric_Utils.h"
#include "JAScreens.h"
#include "Logger.h"
#include "MessageBoxScreen.h"
#include "MouseSystem.h"
#include "Overhead.h"
#include "PreBattle_Interface.h"
#include "SaveLoadGame.h"
#include "Soldier_Control.h"
#include "Strategic_Movement.h"
#include "Text.h"
#include "Timer_Control.h"
#include "UILayout.h"
#include "Weapons.h"

#include "SDL3/SDL.h"

#include <string_theory/format>

#include <algorithm>
#include <cstdlib>
#include <cstring>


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
	if (guiCurrentScreen == MSG_BOX_SCREEN) AcceptBox();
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


bool SelfTest::IsTouchOnly()
{
	static bool const touch = [] {
		char const* const v = std::getenv("JA2_SELFTEST_TOUCH");
		return v && std::strcmp(v, "1") == 0;
	}();
	return touch;
}


void SelfTest::Tap(INT16 const x, INT16 const y)
{
	SDL_TouchFingerEvent e{};
	e.touchID = 1;
	e.fingerID = 1;
	e.x = x;
	e.y = y;
	FingerDown(&e);
	FingerUp(&e);
}


void SelfTest::TapButton(GUI_BUTTON const& b)
{
	Tap(b.X() + b.W() / 2, b.Y() + b.H() / 2);
}


void SelfTest::TapRegion(MOUSE_REGION const& r)
{
	Tap(r.X() + r.W() / 2, r.Y() + r.H() / 2);
}


void SelfTest::TapBoxButton(MessageBoxReturnValue const answer)
{
	Check(gfInMsgBox, ST::format("a message box is open for the tap on answer {}", int(answer)));
	// The buttons of the box, as DoMessageBox creates them. The others hold
	// what an earlier box left there.
	bool ok = false;
	bool yes_no = false;
	switch (gMsgBox.usFlags)
	{
		case MSG_BOX_FLAG_OK:
			ok = true;
			break;
		case MSG_BOX_FLAG_YESNO:
		case MSG_BOX_FLAG_CONTINUESTOP:
		case MSG_BOX_FLAG_OKCONTRACT:
		case MSG_BOX_FLAG_GENERIC:
		case MSG_BOX_FLAG_OKSKIP:
			yes_no = true;
			break;
		case MSG_BOX_FLAG_GENERICCONTRACT:
		case MSG_BOX_FLAG_YESNOLIE:
			ok = yes_no = true;
			break;
		default:
			break;
	}
	GUI_BUTTON const* b = nullptr;
	switch (answer)
	{
		case MSG_BOX_RETURN_OK:  if (ok)     b = gMsgBox.uiOKButton;  break;
		case MSG_BOX_RETURN_YES: if (yes_no) b = gMsgBox.uiYESButton; break;
		case MSG_BOX_RETURN_NO:  if (yes_no) b = gMsgBox.uiNOButton;  break;
		default: break;
	}
	Check(b != nullptr, ST::format("the message box (flags {}) has a button for answer {}", int(gMsgBox.usFlags), int(answer)));
	TapButton(*b);
}


void SelfTest::AcceptBox()
{
	if (!IsTouchOnly())
	{
		PressKey(SDLK_RETURN);
		return;
	}
	bool const ok = gMsgBox.usFlags == MSG_BOX_FLAG_OK || gMsgBox.usFlags == MSG_BOX_FLAG_GENERICCONTRACT ||
		gMsgBox.usFlags == MSG_BOX_FLAG_YESNOLIE;
	TapBoxButton(ok ? MSG_BOX_RETURN_OK : MSG_BOX_RETURN_YES);
}


void SelfTest::TapTalkingFace()
{
	Tap(FACE_POPUP_X + FACE_POPUP_W / 2, FACE_POPUP_Y + FACE_POPUP_H / 2);
}


void SelfTest::TapCredits()
{
	Tap(STD_SCREEN_X + CREDITS_TAP_X, STD_SCREEN_Y + CREDITS_TAP_Y);
}


GUI_BUTTON* SelfTest::ButtonWithText(ST::string const& text)
{
	for (GUI_BUTTON* const b : ButtonList)
	{
		if (b && ST::string::from_utf32(b->codepoints.data(), b->codepoints.size()) == text) return b;
	}
	return nullptr;
}


GUI_BUTTON* SelfTest::ButtonAt(INT16 const x, INT16 const y)
{
	for (GUI_BUTTON* const b : ButtonList)
	{
		if (b && b->X() == x && b->Y() == y) return b;
	}
	return nullptr;
}


GUI_BUTTON* SelfTest::NewMailNoticeButton()
{
	for (GUI_BUTTON* const b : ButtonList)
	{
		if (b && b->Area.PriorityLevel == MSYS_PRIORITY_HIGHEST - 2) return b;
	}
	return nullptr;
}


void SelfTest::CloseLaptop()
{
	if (!IsTouchOnly())
	{
		PressKey(SDLK_ESCAPE);
		return;
	}
	if (fNewMailFlag)
	{
		GUI_BUTTON* const ok = NewMailNoticeButton();
		Check(ok != nullptr, "the notice of the new mail has a button");
		TapButton(*ok);
		return;
	}
	GUI_BUTTON* const power = ButtonWithText(pLaptopIcons[6]);
	Check(power != nullptr, "the laptop has its power button");
	TapButton(*power);
}


GUI_BUTTON* SelfTest::TouchBarButton(TouchBarItem const item)
{
	// TACTICAL_TOUCH_UI_BUTTON_SIZE
	constexpr INT16 TOUCH_BAR_BUTTON_SIZE = 36;
	INT16 const x = gViewportRegion.RegionTopLeftX;
	INT16 const y = gViewportRegion.RegionTopLeftY + (item == TouchBarItem::Load ? TOUCH_BAR_BUTTON_SIZE : 0);
	return ButtonAt(x, y);
}


bool SelfTest::TouchBarTaps::Step(ST::string const& when)
{
	// Frames the touch bar may take to show up after the first tap
	constexpr int MAX_FRAMES_FOR_TOUCH_BAR = 30;
	if (taps_ == 0)
	{
		TapRegion(gViewportRegion);
		++taps_;
		frames_ = 0;
		return false;
	}
	if (taps_ == 3) return true;
	TouchBarItem const item = taps_ == 1 ? TouchBarItem::Save : TouchBarItem::Load;
	char const* const what = item == TouchBarItem::Save ? "save" : "load";
	GUI_BUTTON* const b = TouchBarButton(item);
	if (!b)
	{
		Check(++frames_ < MAX_FRAMES_FOR_TOUCH_BAR, ST::format("the touch bar shows its button to {} {}", what, when));
		return false;
	}
	SLOGI("Self test: a tap on the button to {} of the touch bar {}", what, when);
	TapButton(*b);
	frames_ = 0;
	return ++taps_ == 3;
}


GUI_BUTTON* SelfTest::MainMenuButton(MainMenuItem const item)
{
	// As CreateDestroyMainMenuButtons places them, one below the other with
	// the entry as their user data
	constexpr INT16 MAINMENU_Y = 277;
	constexpr INT16 MAINMENU_Y_SPACE = 37;
	int const i = static_cast<int>(item);
	for (GUI_BUTTON* const b : ButtonList)
	{
		if (b && b->Y() == STD_SCREEN_Y + MAINMENU_Y + i * MAINMENU_Y_SPACE && b->GetUserData() == i) return b;
	}
	return nullptr;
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
