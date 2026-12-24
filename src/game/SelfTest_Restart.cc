#include "SelfTest_Restart.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "Button_System.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "FileMan.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameSettings.h"
#include "HelpScreen.h"
#include "Interface.h"
#include "Overhead.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Map_Information.h"
#include "MessageBoxScreen.h"
#include "Options_Screen.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "SaveLoadScreen.h"
#include "ScreenIDs.h"
#include "SGPFile.h"
#include "Soldier_Control.h"
#include "StrategicMap.h"
#include "WorldDef.h"
#include "Text.h"
#include "Timer_Control.h"
#include "UB_GameStart.h"
#include "UILayout.h"
#include "UnfinishedBusiness.h"

#include "SDL3/SDL.h"

#include <string_theory/format>
#include <string_theory/string>

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace SelfTest;

namespace
{

/** Something that is not in any savegame, so that the test can see that a game was loaded */
constexpr char UNSAVED[] = "selftest.unsaved";
/** How long the test waits for the touch bar, the load screen, a message box
 * or a loaded game */
constexpr UINT32 MAX_MS_TO_WAIT = 60000;
/** How long the helicopter of Jagged Alliance 2 may take to drop the squad
 * and leave, on GetJA2Clock() */
constexpr UINT32 MAX_MS_FOR_HELICOPTER = 180000;
/** The game time that passes in the loaded game */
constexpr UINT32 ONE_HOUR = 60 * 60;


ST::string OwnSave()
{
	return UB::IsActive() ? "restart-ub" : "restart-ja2";
}


ST::string OtherSave()
{
	return UB::IsActive() ? "restart-ja2" : "restart-ub";
}


/** The quick save of the other game */
ST::string OtherQuickSave()
{
	return UB::IsActive() ? "QuickSave" : "UBQuickSave";
}


/** What GetLoadRefusal() says about a save of the other game */
ST::string OtherGameRefusal()
{
	return UB::IsActive() ?
		"This game was saved in Jagged Alliance 2 and cannot be loaded in Unfinished Business." :
		"This game was saved in Unfinished Business and cannot be loaded in Jagged Alliance 2.";
}


/** The text of the last message box */
ST::string gBox;

void RecordBox(ST::string const& text)
{
	gBox = text;
}


/** Fails once the wait that started at the first call with since 0 has
 * lasted longer than MAX_MS_TO_WAIT. On SDL_GetTicks(), not GetJA2Clock():
 * a loaded game sets that to what it was when the game was saved, in another
 * process. */
void WaitAtMost(UINT32& since, ST::string const& what)
{
	UINT32 const now = static_cast<UINT32>(SDL_GetTicks());
	if (since == 0) since = std::max(now, 1u);
	Check(now - since < MAX_MS_TO_WAIT, ST::format("{} within {} ms", what, MAX_MS_TO_WAIT));
}


/** Whether the save is there, when it was written and how big it is */
struct SaveStamp
{
	bool exists = false;
	double modified = 0;
	uint64_t size = 0;

	bool operator==(SaveStamp const&) const = default;
};

SaveStamp Stamp(ST::string const& name)
{
	SaveStamp stamp;
	ST::string const path = GetSaveGamePath(name);
	stamp.exists = GCM->saveGameFiles()->exists(path);
	if (!stamp.exists) return stamp;
	stamp.modified = GCM->saveGameFiles()->getLastModifiedTime(path);
	AutoSGPFile f(GCM->saveGameFiles()->openForReading(path));
	stamp.size = f->size();
	return stamp;
}


SaveGameInfo ReadSaveInfo(ST::string const& name)
{
	AutoSGPFile f(GCM->saveGameFiles()->openForReading(GetSaveGamePath(name)));
	return SaveGameInfo(name, f);
}


/** The save belongs to the running game: with the mod and state version 15 of
 * Unfinished Business, or without both in Jagged Alliance 2 */
void CheckSaveOfThisGame(ST::string const& name)
{
	SaveGameInfo const info = ReadSaveInfo(name);
	ST::string const refusal = GetLoadRefusal(info);
	Check(refusal.empty(), ST::format("the running game can load {}, not \"{}\"", name, refusal));
	bool const with_ub = std::any_of(info.mods().begin(), info.mods().end(),
		[](auto const& mod) { return mod.first == UB::MOD_ID; });
	Check(with_ub == UB::IsActive(), ST::format("{} was saved {} Unfinished Business", name, UB::IsActive() ? "with" : "without"));
	SavedGameStates const& states = info.states();
	if (UB::IsActive())
	{
		Check(states.HasKey(UB::STATE_VERSION_KEY) && states.Get<int32_t>(UB::STATE_VERSION_KEY) == UB::STATE_VERSION,
			ST::format("{} has ub.version {}", name, UB::STATE_VERSION));
	}
	else
	{
		Check(!states.HasKey(UB::STATE_VERSION_KEY), ST::format("{} has no state of Unfinished Business", name));
	}
}


/** Jagged Alliance 2 runs as it does without the folder of Unfinished
 * Business next to its data: no mod, no item 336, no quest 23 */
void CheckGame()
{
	if (!UB::IsActive()) Check(GCM->getEnabledMods().empty(), "Jagged Alliance 2 runs without mods");
	CheckMainQuest();
	Check(!UB::IsCrashSceneRunning(), "nobody lies on the ground after the crash");
}


/** The squad is in the start sector after it has arrived, and the game is
 * the one it should be. CheckArrival() in Unfinished Business. In Jagged
 * Alliance 2, once the helicopter has left, the mercs no longer have the
 * insertion code of the helicopter, which CheckArrival() expects. */
void CheckSquad()
{
	CheckGame();
	if (UB::IsActive())
	{
		CheckArrival();
		return;
	}
	SGPSector const start(9, 1, 0);
	Check(gfWorldLoaded && gWorldSector == start, ST::format("the world of {} is loaded, not of {}", start, gWorldSector));
	Check(!DidGameJustStart(), "the game start is over");
	int mercs = 0;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		++mercs;
		Check(s->sSector == start && s->bInSector, ST::format("{} is on the map of the start sector", s->name));
	}
	Check(mercs == NUM_HIRED, ST::format("{} mercs on the team, not {}", NUM_HIRED, mercs));
}


/** Every process after the first finds the Ja2.set of the one before. Unless
 * it hides all help, the help screens of the map and tactical then come once
 * more, as on every start of the game; a player closes them with a tap, the
 * test's way to the start sector does not. Without Ja2.set, as in the first
 * process and in the other tests, none comes. */
void SkipHelpScreens()
{
	gHelpScreen.usHasPlayerSeenHelpScreenInCurrentScreen = 0;
}


/** Taps the button of the touch bar, once it is there and nobody talks: the
 * face of a merc who talks lies over the buttons for saving and loading. A tap
 * into the view brings the bar up if it is not there. */
class TouchBarTap
{
public:
	/** Called once per frame, returns true once the button was tapped */
	bool Step(TouchBarItem const item)
	{
		char const* const what = item == TouchBarItem::Save ? "save" : "load";
		WaitAtMost(since_, ST::format("the touch bar shows its button to {}", what));
		QuietFaces();
		if (!IsSettledIn(GAME_SCREEN) || !DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
		GUI_BUTTON* const b = TouchBarButton(item);
		if (!b)
		{
			if (!view_tapped_) TapRegion(gViewportRegion);
			view_tapped_ = true;
			return false;
		}
		SLOGI("Self test: a tap on the button to {} of the touch bar", what);
		TapButton(*b);
		return true;
	}

private:
	UINT32 since_ = 0;
	bool view_tapped_ = false;
};


/** The saves as the load screen lists them, the last written first */
std::vector<ST::string> SavesInLoadScreen()
{
	std::vector<std::pair<double, ST::string>> saves;
	for (ST::string const& file : GCM->saveGameFiles()->findAllFilesInDir("", false, false, true))
	{
		if (!HasSaveGameExtension(file)) continue;
		ST::string const name = FileMan::getFileNameWithoutExt(file);
		saves.emplace_back(GCM->saveGameFiles()->getLastModifiedTime(GetSaveGamePath(name)), name);
	}
	std::sort(saves.begin(), saves.end(), [](auto const& a, auto const& b) { return a.first > b.first; });
	std::vector<ST::string> names;
	for (size_t i = 0; i < saves.size(); ++i)
	{
		// Else the order of the list is not known
		if (i > 0)
		{
			Check(saves[i].first != saves[i - 1].first,
				ST::format("{} and {} were not written at the same time", saves[i].second, saves[i - 1].second));
		}
		names.push_back(saves[i].second);
	}
	return names;
}


/** A tap on the slot of the save in the load screen, as SaveLoadScreen.cc
 * places them, one below the other from the top of the list */
void TapSaveSlot(ST::string const& name)
{
	constexpr INT16 SLOT_X = 17;
	constexpr INT16 SLOT_Y = 49;
	constexpr INT16 SLOT_W = 575;
	constexpr INT16 SLOT_H = 30;
	constexpr INT16 SLOT_GAP = 35;
	constexpr size_t SLOTS = 11;
	std::vector<ST::string> const saves = SavesInLoadScreen();
	auto const i = std::find(saves.begin(), saves.end(), name);
	Check(i != saves.end(), ST::format("the load screen lists {}", name));
	INT16 const slot = static_cast<INT16>(i - saves.begin());
	Check(static_cast<size_t>(slot) < SLOTS, ST::format("{} is on the first page of the load screen", name));
	SLOGI("Self test: a tap on slot {} of the load screen, {}", slot, name);
	Tap(STD_SCREEN_X + SLOT_X + SLOT_W / 2, STD_SCREEN_Y + SLOT_Y + slot * SLOT_GAP + SLOT_H / 2);
}


/** A tap on the button of the load screen that loads the selected save */
void TapLoadButton()
{
	GUI_BUTTON* const load = ButtonWithText(zSaveLoadText[SLG_LOAD_GAME]);
	Check(load != nullptr && load->Enabled(), "the load screen has its button to load, and it can be pressed");
	TapButton(*load);
}


/** Neither the intro screen nor a message box comes while a game loads */
void CheckLoading(ST::string const& what)
{
	Check(guiCurrentScreen != INTRO_SCREEN && guiPendingScreen != INTRO_SCREEN,
		ST::format("no intro screen comes while {} loads", what));
	Check(!gfInMsgBox, ST::format("no message box comes while {} loads, not \"{}\"", what, gBox));
}

}


bool SelfTest::RestartSaveStep()
{
	static enum { START, LANDING, SETTLING, QUICK_SAVE, QUICK_SAVED } phase = START;
	static SaveStamp other_quick_save;
	static TouchBarTap tap;
	static UINT32 landed_at = 0;
	static UINT32 since = 0;
	switch (phase)
	{
		case START:
			SLOGI("Self test: saving in {}", UB::IsActive() ? "Unfinished Business" : "Jagged Alliance 2");
			Check(!GCM->saveGameFiles()->exists(GetSaveGamePath(OwnSave())), ST::format("there is no {} yet", OwnSave()));
			Check(!GCM->saveGameFiles()->exists(GetSaveGamePath(GetQuickSaveName())),
				ST::format("there is no {} yet", GetQuickSaveName()));
			gOnMessageBox = RecordBox;
			SkipHelpScreens();
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			CheckArrival();
			CheckGame();
			SELFTEST_PHASE(SETTLING);
			return false;

		case SETTLING:
			// In Jagged Alliance 2 the helicopter leaves, which ends the pause
			// of its drop, as a player waits for it before saving
			if (landed_at == 0) landed_at = std::max(GetJA2Clock(), 1u);
			Check(GetJA2Clock() - landed_at < MAX_MS_FOR_HELICOPTER, "the helicopter has dropped the squad and left");
			if (PauseStateLocked() || GamePaused()) return false;
			SLOGI("Self test: the time runs in the start sector after {} ms", GetJA2Clock() - landed_at);
			CheckSquad();
			// As when the player saves from tactical, which the game goes
			// on in after loading
			guiPreviousOptionScreen = GAME_SCREEN;
			Save(OwnSave());
			CheckSaveOfThisGame(OwnSave());
			other_quick_save = Stamp(OtherQuickSave());
			SELFTEST_PHASE(QUICK_SAVE);
			return false;

		case QUICK_SAVE:
			if (!tap.Step(TouchBarItem::Save)) return false;
			SELFTEST_PHASE(QUICK_SAVED);
			return false;

		case QUICK_SAVED:
			WaitAtMost(since, ST::format("the touch bar's Save writes {}", GetQuickSaveName()));
			Check(!gfInMsgBox, ST::format("no message box comes after the touch bar's Save, not \"{}\"", gBox));
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(Stamp(GetQuickSaveName()).exists, ST::format("the touch bar's Save writes {}", GetQuickSaveName()));
			CheckSaveOfThisGame(GetQuickSaveName());
			Check(Stamp(OtherQuickSave()) == other_quick_save,
				ST::format("{} of the other game is as it was", OtherQuickSave()));
			gOnMessageBox = nullptr;
			return true;
	}
	return false;
}


bool SelfTest::RestartLoadStep()
{
	static enum { START, LOAD_SCREEN, LOAD_OTHER, OTHER_REFUSED, BACK_IN_LOAD_SCREEN, LOAD_OWN, LOADING,
		HOUR, QUICK_LOAD, QUICK_LOAD_ASKED, QUICK_LOADING, QUICK_SAVE, QUICK_SAVED } phase = START;
	static UINT32 since = 0;
	static UINT32 hour_start = 0;
	static TouchBarTap load_tap;
	static TouchBarTap save_tap;
	static SaveStamp own_quick_save;
	static SaveStamp other_quick_save;
	switch (phase)
	{
		case START:
			if (!IsSettledIn(MAINMENU_SCREEN)) return false;
			SLOGI("Self test: loading in {}", UB::IsActive() ? "Unfinished Business" : "Jagged Alliance 2");
			gOnMessageBox = RecordBox;
			SkipHelpScreens();
			for (ST::string const& name : { OwnSave(), OtherSave(), ST::string("QuickSave"), ST::string("UBQuickSave") })
			{
				Check(GCM->saveGameFiles()->exists(GetSaveGamePath(name)), ST::format("{} is there", name));
			}
			if (IsTouchOnly())
			{
				GUI_BUTTON* const load_game = MainMenuButton(MainMenuItem::LoadGame);
				Check(load_game != nullptr && load_game->Enabled(), "the main menu has its button to load a game, and it can be pressed");
				TapButton(*load_game);
				SELFTEST_PHASE(LOAD_SCREEN);
				return false;
			}
			{
				ST::string error;
				try
				{
					LoadSavedGame(OtherSave());
				}
				catch (std::runtime_error const& e)
				{
					error = e.what();
				}
				Check(error == OtherGameRefusal(), ST::format("loading {} is refused, not \"{}\"", OtherSave(), error));
				Check(guiCurrentScreen == MAINMENU_SCREEN && guiPendingScreen == NO_PENDING_SCREEN,
					"the main menu stays after the refused load");
			}
			LoadSavedGame(OwnSave());
			Check(guiScreenToGotoAfterLoadingSavedGame == GAME_SCREEN, "the saved game continues in tactical");
			// As SelfTest::Load(): the load screen does the same at the end
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(LOADING);
			return false;

		case LOAD_SCREEN:
			WaitAtMost(since, "Load Game of the main menu opens the load screen");
			if (!IsSettledIn(SAVE_LOAD_SCREEN)) return false;
			Check(!gfSaveGame, "the screen is for loading");
			TapSaveSlot(OtherSave());
			since = 0;
			SELFTEST_PHASE(LOAD_OTHER);
			return false;

		case LOAD_OTHER:
			TapLoadButton();
			SELFTEST_PHASE(OTHER_REFUSED);
			return false;

		case OTHER_REFUSED:
			WaitAtMost(since, ST::format("the load screen refuses {}", OtherSave()));
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gBox == OtherGameRefusal(), ST::format("the load screen refuses {}, not with \"{}\"", OtherSave(), gBox));
			Check(gMsgBox.usFlags == MSG_BOX_FLAG_OK, "the player is told, not asked");
			TapBoxButton(MSG_BOX_RETURN_OK);
			since = 0;
			SELFTEST_PHASE(BACK_IN_LOAD_SCREEN);
			return false;

		case BACK_IN_LOAD_SCREEN:
			WaitAtMost(since, "OK closes the message and the load screen stays");
			Check(guiCurrentScreen == SAVE_LOAD_SCREEN || guiCurrentScreen == MSG_BOX_SCREEN,
				ST::format("the load screen stays after the refusal, not screen {}", int(guiCurrentScreen)));
			if (!IsSettledIn(SAVE_LOAD_SCREEN)) return false;
			Check(!gfInMsgBox, "OK closes the message");
			TapSaveSlot(OwnSave());
			since = 0;
			SELFTEST_PHASE(LOAD_OWN);
			return false;

		case LOAD_OWN:
			TapLoadButton();
			gBox.clear();
			SELFTEST_PHASE(LOADING);
			return false;

		case LOADING:
			WaitAtMost(since, ST::format("{} loads", OwnSave()));
			CheckLoading(OwnSave());
			QuietFaces();
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gGameSettings.sCurrentSavedGameName == OwnSave(),
				ST::format("the game of {} runs, not of {}", OwnSave(), gGameSettings.sCurrentSavedGameName));
			CheckSquad();
			hour_start = GetWorldTotalSeconds();
			// In Unfinished Business the enemies attack the crash site at
			// 7:10, which h7attack tests. A battle is not what this test is
			// about, the hour passes without it.
			DeleteAllStrategicEventsOfType(EVENT_UB_ATTACK_START_SECTOR);
			since = 0;
			SELFTEST_PHASE(HOUR);
			return false;

		case HOUR:
			WaitAtMost(since, "an hour of game time passes");
			Check(guiCurrentScreen == GAME_SCREEN && !gfInMsgBox,
				ST::format("the game goes on in tactical, screen {}, message \"{}\"", int(guiCurrentScreen), gfInMsgBox ? gBox : ST::string()));
			QuietFaces();
			if (GetWorldTotalSeconds() < hour_start + ONE_HOUR)
			{
				WarpGameTime(60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			CheckSquad();
			guiPreviousOptionScreen = GAME_SCREEN;
			Save(ST::format("{}-2", OwnSave()));
			CheckSaveOfThisGame(ST::format("{}-2", OwnSave()));
			g_gameStates.Set(UNSAVED, true);
			since = 0;
			SELFTEST_PHASE(QUICK_LOAD);
			return false;

		case QUICK_LOAD:
			if (!load_tap.Step(TouchBarItem::Load)) return false;
			SELFTEST_PHASE(QUICK_LOAD_ASKED);
			return false;

		case QUICK_LOAD_ASKED:
			WaitAtMost(since, "the touch bar's Load asks whether to load");
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gMsgBox.usFlags == MSG_BOX_FLAG_YESNO && gBox.contains(GetQuickSaveName()),
				ST::format("the touch bar's Load asks whether to load {}, not \"{}\"", GetQuickSaveName(), gBox));
			TapBoxButton(MSG_BOX_RETURN_YES);
			gBox.clear();
			since = 0;
			SELFTEST_PHASE(QUICK_LOADING);
			return false;

		case QUICK_LOADING:
			WaitAtMost(since, ST::format("Yes loads {}", GetQuickSaveName()));
			CheckLoading(GetQuickSaveName());
			QuietFaces();
			if (g_gameStates.HasKey(UNSAVED) || !IsSettledIn(GAME_SCREEN)) return false;
			Check(gGameSettings.sCurrentSavedGameName == GetQuickSaveName(),
				ST::format("the quick save of this game, {}, is loaded, not {}", GetQuickSaveName(), gGameSettings.sCurrentSavedGameName));
			// The quick save was written soon after the own save, which
			// loaded at hour_start
			Check(GetWorldTotalSeconds() < hour_start + ONE_HOUR / 2,
				ST::format("the time is that of the quick save, before the hour, second {}, not {} or later",
					GetWorldTotalSeconds(), hour_start + ONE_HOUR / 2));
			CheckSquad();
			// Once more the touch bar's Save, now that the quick saves of
			// both games are there: it writes the own one only
			own_quick_save = Stamp(GetQuickSaveName());
			other_quick_save = Stamp(OtherQuickSave());
			Check(other_quick_save.exists, ST::format("{} of the other game is there", OtherQuickSave()));
			since = 0;
			SELFTEST_PHASE(QUICK_SAVE);
			return false;

		case QUICK_SAVE:
			if (!save_tap.Step(TouchBarItem::Save)) return false;
			SELFTEST_PHASE(QUICK_SAVED);
			return false;

		case QUICK_SAVED:
		{
			WaitAtMost(since, ST::format("the touch bar's Save writes {} again", GetQuickSaveName()));
			Check(!gfInMsgBox, ST::format("no message box comes after the touch bar's Save, not \"{}\"", gBox));
			if (!IsSettledIn(GAME_SCREEN)) return false;
			SaveStamp const own = Stamp(GetQuickSaveName());
			Check(own.exists && own.modified > own_quick_save.modified,
				ST::format("the touch bar's Save writes {} again", GetQuickSaveName()));
			CheckSaveOfThisGame(GetQuickSaveName());
			Check(Stamp(OtherQuickSave()) == other_quick_save,
				ST::format("{} of the other game is as it was", OtherQuickSave()));
			gOnMessageBox = nullptr;
			return true;
		}
	}
	return false;
}
