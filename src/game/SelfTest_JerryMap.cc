#include "SelfTest_JerryMap.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Faces.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "GameInstance.h"
#include "GameScreen.h"
#include "GameSettings.h"
#include "Interface_Panels.h"
#include "JAScreens.h"
#include "Map_Screen_Interface.h"
#include "Map_Screen_Interface_Bottom.h"
#include "MapScreen.h"
#include "Merc_Contract.h"
#include "Options_Screen.h"
#include "Overhead.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "SaveLoadScreen.h"
#include "ScreenIDs.h"
#include "Timer_Control.h"
#include "Soldier_Profile.h"
#include "Strategic.h"
#include "UB_GameStart.h"
#include "UB_JerryMap.h"
#include "UB_MainQuest.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <optional>
#include <vector>

using namespace SelfTest;

namespace
{

/** Fewer than 6, more than none */
constexpr int FEW_MERCS = 3;
/** What Jerry wants */
constexpr int FULL_LOAD = 6;
/** Something that is not in any savegame, so that the test can see that a game was loaded */
constexpr char UNSAVED[] = "selftest.unsaved";
/** Frames on the map in which Jerry must not say anything */
constexpr int QUIET_FRAMES = 120;

/** What Jerry has said, in order */
std::vector<UINT16> gJerry;

void RecordJerrysQuote(UINT8 const character, UINT16 const quote)
{
	if (character == UB::JERRY) gJerry.push_back(quote);
}


ST::string Said()
{
	ST::string s;
	for (UINT16 const q : gJerry) s += ST::format(" {}", q);
	return s;
}


/** The map is open, nobody talks or is about to, and the time may be paused
 * by the player only. Shortens Jerry's lines as a player can. */
bool IsMapIdle()
{
	static int frames = 0;
	if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking)
	{
		InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
	}
	if (guiCurrentScreen != MAP_SCREEN || !DialogueQueueIsEmptyAndNobodyIsTalking() || PauseStateLocked())
	{
		frames = 0;
		return false;
	}
	return ++frames >= 30;
}


void CheckStaysOnTheMap(ST::string const& when)
{
	Check(!IsTimeCompressionOn(), ST::format("the time does not pass {}", when));
	Check(guiCurrentScreen == MAP_SCREEN && guiPendingScreen != INTRO_SCREEN,
		ST::format("the map stays open {}", when));
	Check(!UB::WasHeliCrashVideoPlayed(), ST::format("the crash has not come {}", when));
}


/** The player tries to let the time pass, and Jerry answers with the quote
 * instead. Returns true once he has. */
bool TryToGo(UB::MiloQuote const expected)
{
	static bool tried = false;
	static size_t before = 0;
	if (!IsMapIdle()) return false;
	if (!tried)
	{
		before = gJerry.size();
		SetGameTimeCompressionLevel(TIME_COMPRESS_5MINS);
		CheckStaysOnTheMap("while Jerry answers");
		tried = true;
		return false;
	}
	tried = false;
	Check(gJerry.size() == before + 1 && gJerry.back() == expected,
		ST::format("Jerry answers with quote {}, he has said{}", int(expected), Said()));
	CheckStaysOnTheMap(ST::format("after quote {}", int(expected)));
	return true;
}


/** Dismiss the mercs on the way, from the last one down to this many */
void DismissDownTo(int const mercs)
{
	for (int i = NUM_HIRED - 1; i >= mercs; --i)
	{
		SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(i));
		if (s) StrategicRemoveMerc(*s);
	}
	Check(int(NumberOfMercsOnPlayerTeam()) == mercs, ST::format("{} mercs are left", mercs));
}


/** Jerry says nothing for a while on the open map. Returns true then. */
bool StaysQuiet(ST::string const& when)
{
	static int frames = 0;
	if (guiCurrentScreen != MAP_SCREEN) return false;
	Check(gJerry.empty(), ST::format("Jerry says nothing {}, but{}", when, Said()));
	if (++frames < QUIET_FRAMES) return false;
	frames = 0;
	return true;
}


/** The player hires mercs on the laptop and comes back to the map. Returns
 * true at the first frame back on the map. */
bool BackFromTheLaptop()
{
	if (guiCurrentScreen == LAPTOP_SCREEN)
	{
		if (IsSettledIn(LAPTOP_SCREEN)) CloseLaptop();
		return false;
	}
	return guiCurrentScreen == MAP_SCREEN && guiPendingScreen == NO_PENDING_SCREEN;
}


/** Jerry says nothing on the open map for a while of the clock of the
 * program, longer than he waits before a quote. Returns true then. */
bool StaysQuietForAWhile(ST::string const& when)
{
	static std::optional<UINT32> since;
	if (guiCurrentScreen != MAP_SCREEN) return false;
	Check(gJerry.empty(), ST::format("Jerry says nothing {}, but{}", when, Said()));
	UINT32 const now = GetJA2Clock();
	if (!since) since = now;
	if (now - *since < 2000) return false;
	since.reset();
	return true;
}

}


namespace
{

/** Alt+S on the map. In touch mode, where saving is not what the test is
 * about, what Alt+S does there. */
void QuickSave()
{
	if (IsTouchOnly())
	{
		Check(CanGameBeSaved(), "the game can be saved on the map");
		guiPreviousOptionScreen = guiCurrentScreen;
		DoQuickSave();
		Check(GCM->saveGameFiles()->exists(GetSaveGamePath(GetQuickSaveName())), "the quick save is there");
	}
	else
	{
		PressKey(SDLK_S, SDL_KMOD_ALT);
	}
}


/** Alt+L on the map. In touch mode, where loading is not what the test is
 * about, what Alt+L does there. */
void QuickLoad()
{
	if (IsTouchOnly()) DoQuickLoad();
	else PressKey(SDLK_L, SDL_KMOD_ALT);
}

}


bool SelfTest::JerryMapStep()
{
	static enum
	{
		START, GREETING, MORE_1, MORE_2, MORE_3, FEWER, SAVE, NONE_1, NONE_2,
		LOAD, LOADED, FULL_HIRE, FULL_BACK, FEW_LOADED, FULL_BACK_AGAIN, FULL_QUOTE, GO, LANDED_MAP, LANDED_GO, LANDED_LOADING, LANDED_LOADED, LANDED_LOADED_GO
	} phase = START;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			gOnCharacterDialogue = RecordJerrysQuote;
			StartNewGame();
			HireMercs(0, 7);
			Check(UB::IsJerryMapTalkDue(), "Jerry's talk is due at the start");
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(GREETING);
			return false;

		case GREETING:
			if (!IsMapIdle() || gJerry.size() < 2) return false;
			Check(gJerry == std::vector<UINT16>{UB::MILO_QUOTE__OPENING_GREETING_PART_1, UB::MILO_QUOTE__OPENING_GREETING_PART_2},
				ST::format("Jerry greets 7 mercs with quotes 0 and 1, not{}", Said()));
			CheckStaysOnTheMap("after the greeting");
			SELFTEST_PHASE(MORE_1);
			return false;

		case MORE_1:
			if (TryToGo(UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS)) SELFTEST_PHASE(MORE_2);
			return false;

		case MORE_2:
			if (TryToGo(UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS_2ND_TIME)) SELFTEST_PHASE(MORE_3);
			return false;

		case MORE_3:
			if (!TryToGo(UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS_2ND_TIME)) return false;
			DismissDownTo(FEW_MERCS);
			SELFTEST_PHASE(FEWER);
			return false;

		case FEWER:
			if (TryToGo(UB::MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS)) SELFTEST_PHASE(SAVE);
			return false;

		case SAVE:
			if (!IsMapIdle()) return false;
			QuickSave();
			SELFTEST_PHASE(NONE_1);
			return false;

		case NONE_1:
			if (!IsMapIdle()) return false;
			if (NumberOfMercsOnPlayerTeam() != 0) DismissDownTo(0);
			if (TryToGo(UB::MILO_QUOTE__PLAYER_HAS_NO_MERCS)) SELFTEST_PHASE(NONE_2);
			return false;

		case NONE_2:
			if (TryToGo(UB::MILO_QUOTE__PLAYER_HAS_NO_MERCS)) SELFTEST_PHASE(LOAD);
			return false;

		case LOAD:
			if (!IsMapIdle()) return false;
			g_gameStates.Set(UNSAVED, true);
			// Quick load finds nothing while this is set, as it is at the start of the program
			gfSaveGame = FALSE;
			gJerry.clear();
			QuickLoad();
			SELFTEST_PHASE(LOADED);
			return false;

		case LOADED:
			if (g_gameStates.HasKey(UNSAVED)) return false;
			Check(int(NumberOfMercsOnPlayerTeam()) == FEW_MERCS, ST::format("the save has {} mercs", FEW_MERCS));
			for (UB::MiloQuote const q : { UB::MILO_QUOTE__OPENING_GREETING_PART_1, UB::MILO_QUOTE__OPENING_GREETING_PART_2,
				UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS, UB::MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS_2ND_TIME,
				UB::MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS })
			{
				Check(UB::HasJerrySaidMapQuote(q), ST::format("the save knows that Jerry has said quote {}", int(q)));
			}
			Check(!UB::HasJerrySaidMapQuote(UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE), "Jerry has not headed off yet");
			if (!StaysQuiet("on the map after loading")) return false;
			SELFTEST_PHASE(FULL_HIRE);
			return false;

		case FULL_HIRE:
			// The player hires the mercs that Jerry asked for
			HireMercs(FEW_MERCS, FULL_LOAD);
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(FULL_BACK);
			return false;

		case FULL_BACK:
			if (!BackFromTheLaptop()) return false;
			// Jerry is about to say that it is a full load, but the player
			// quickly loads the game with fewer mercs first
			Check(gJerry.empty(), ST::format("Jerry waits a moment before he speaks, but{}", Said()));
			g_gameStates.Set(UNSAVED, true);
			gfSaveGame = FALSE;
			QuickLoad();
			SELFTEST_PHASE(FEW_LOADED);
			return false;

		case FEW_LOADED:
			if (g_gameStates.HasKey(UNSAVED)) return false;
			Check(int(NumberOfMercsOnPlayerTeam()) == FEW_MERCS, ST::format("the loaded game has {} mercs", FEW_MERCS));
			if (!StaysQuietForAWhile("about a full load in a game loaded with fewer mercs")) return false;
			HireMercs(FEW_MERCS, FULL_LOAD);
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(FULL_BACK_AGAIN);
			return false;

		case FULL_BACK_AGAIN:
			if (!BackFromTheLaptop()) return false;
			SELFTEST_PHASE(FULL_QUOTE);
			return false;

		case FULL_QUOTE:
			// DidPlayerInitiallyHaveLessThen6MercsAndNowHaveExactly6AndHasntSaidFullLoadQuote
			if (!IsMapIdle() || gJerry.empty()) return false;
			Check(gJerry == std::vector<UINT16>{UB::MILO_QUOTE__ALREADY_HAS_6_MERCS},
				ST::format("back on the map with 6 mercs, Jerry says that it is a full load (quote 24), not{}", Said()));
			Check(!IsTimeCompressionOn() && !UB::WasHeliCrashVideoPlayed(), "Jerry doesn't head off by himself");
			gJerry.clear();
			SELFTEST_PHASE(GO);
			return false;

		case GO:
			// Jerry heads off at the try to go, and the crash follows
			if (!Land(HeliCrashVideo::Broken, FULL_LOAD)) return false;
			// In H7 he goes on with the quotes of his scripts, from 14 on
			Check(!gJerry.empty() && gJerry.front() == UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE &&
				std::count(gJerry.begin(), gJerry.end(), UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE) == 1,
				ST::format("Jerry has said quote 21 once on the map, then the quotes in H7:{}", Said()));
			Check(!UB::IsJerryMapTalkDue(), "Jerry's talk is over after the crash");
			Check(SaveGame("jerrymap", "jerrymap"), "the game can be saved after the landing");
			gJerry.clear();
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(LANDED_MAP);
			return false;

		case LANDED_MAP:
		case LANDED_LOADED:
			if (!StaysQuiet("on the map after the landing")) return false;
			SetGameTimeCompressionLevel(TIME_COMPRESS_5MINS);
			if (phase == LANDED_MAP) SELFTEST_PHASE(LANDED_GO);
			else SELFTEST_PHASE(LANDED_LOADED_GO);
			return false;

		case LANDED_GO:
		case LANDED_LOADED_GO:
			Check(IsTimeCompressionOn(), "the time passes after the landing");
			if (!StaysQuiet("while the time passes after the landing")) return false;
			SetGameTimeCompressionLevel(TIME_COMPRESS_X1);
			if (phase == LANDED_LOADED_GO) return true;
			LoadSavedGame("jerrymap");
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(LANDED_LOADING);
			return false;

		case LANDED_LOADING:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(LANDED_LOADED);
			return false;
	}
	return false;
}
