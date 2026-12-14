#include "SelfTest.h"
#include "SelfTest_Events.h"
#include "SelfTest_World.h"

#include "AI.h"
#include "Assignments.h"
#include "Auto_Resolve.h"
#include "Campaign.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "FileMan.h"
#include "GameInstance.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "Game_Init.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "GameSettings.h"
#include "Handle_UI.h"
#include "Input.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Map.h"
#include "Meanwhile.h"
#include "Merc_Contract.h"
#include "Merc_Hiring.h"
#include "MessageBoxScreen.h"
#include "Options_Screen.h"
#include "Overhead.h"
#include "Player_Command.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "SaveLoadScreen.h"
#include "ScreenIDs.h"
#include "SGPFile.h"
#include "Soldier_Control.h"
#include "Soldier_Find.h"
#include "Soldier_Tile.h"
#include "ItemModel.h"
#include "OppList.h"
#include "Cursor_Control.h"
#include "Touch_UI.h"
#include "UI_Cursors.h"
#include "Isometric_Utils.h"
#include "Structure_Wrap.h"
#include "PathAI.h"
#include "Animation_Control.h"
#include "RenderWorld.h"
#include "Interface.h"
#include "Handle_Items.h"
#include "Points.h"
#include "World_Items.h"
#include "Items.h"
#include "Interface_Items.h"
#include "Interface_Panels.h"
#include "Interface_Control.h"
#include "Item_Types.h"
#include "TeamTurns.h"
#include "Soldier_Profile.h"
#include "Strategic.h"
#include "Strategic_Movement.h"
#include "StrategicMap.h"
#include "UB_Campaign.h"
#include "UB_GameStart.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"

#include <string_theory/format>
#include <string_theory/iostream>
#include <string_theory/string>

#include <cstdlib>
#include <exception>
#include <iostream>
#include <set>
#include <stdexcept>
#include <vector>

extern BOOLEAN gUIActionModeChangeDueToMouseOver;
extern BOOLEAN gfTacticalDoHeliRun;
extern BOOLEAN gfFirstHeliRun;

using SelfTest::Check;

namespace
{

/** Limit for reaching the main menu, and again for the test itself */
constexpr int MAX_FRAMES = 6000;
constexpr size_t NUM_UB_MAPS = 24;

struct Test
{
	char const* name;
	/** Called once per frame, starting in the main menu. Returns true when the
	 * test has passed and throws when it has failed. */
	bool (*step)();
};


/** Sector of a map file, such as "i13_b1.dat" for the first basement of I13. */
SGPSector SectorOfMap(ST::string const& map)
{
	auto const level = map.find("_b", ST::case_insensitive);
	// Parsing a number stops at the first character that is not a digit
	return SGPSector::FromShortString(map, level < 0 ? 0 : map.substr(level + 2).to_int());
}


/** Every map of the Unfinished Business campaign can be loaded. */
bool MapsStep()
{
	if (!UB::IsActive()) throw std::runtime_error("Unfinished Business is not active");

	auto const maps = GCM->getAllFiles("campaigns/unfinished business", "dat");
	if (maps.size() != NUM_UB_MAPS)
	{
		throw std::runtime_error(ST::format("expected {} maps, found {}", NUM_UB_MAPS, maps.size()).c_str());
	}

	ST::string errors;
	for (auto const& path : maps)
	{
		auto const map = FileMan::getFileName(path);
		SLOGI("Self test: loading map {}", map);
		TrashWorld();
		// The game enters the sector first and LoadWorld() relies on it, for example
		// to find out how light it is there
		gWorldSector = SectorOfMap(map);
		try
		{
			LoadWorld(map);
			if (!gfWorldLoaded) throw std::runtime_error("world is not loaded");
		}
		catch (std::exception const& e)
		{
			if (!errors.empty()) errors += "; ";
			errors += ST::format("{}: {}", map, e.what());
			// Otherwise the next TrashWorld() would leave the partly loaded map in place
			gfWorldLoaded = TRUE;
		}
	}
	if (!errors.empty()) throw std::runtime_error(errors.c_str());
	return true;
}


/** Name of the savegame the test was started with. */
ST::string GivenSave()
{
	char const* const save = std::getenv("JA2_SELFTEST_SAVE");
	if (!save || !*save) throw std::runtime_error("JA2_SELFTEST_SAVE is not set");
	return save;
}


/** The savegame named by JA2_SELFTEST_SAVE can be loaded. */
bool LoadStep()
{
	static bool loaded = false;
	if (!loaded)
	{
		LoadSavedGame(GivenSave());
		SetPendingNewScreen(guiScreenToGotoAfterLoadingSavedGame);
		loaded = true;
		return false;
	}
	return guiCurrentScreen == MAP_SCREEN || guiCurrentScreen == GAME_SCREEN;
}


/** More mercs than there are crash site tiles */
constexpr int NUM_HIRED = 8;


void StartNewGame(int const difficulty = DIF_LEVEL_EASY, bool const sci_fi = false)
{
	gGameOptions = GAME_OPTIONS{};
	gGameOptions.fSciFi = sci_fi;
	gGameOptions.ubDifficultyLevel = difficulty;
	InitNewGame();
	if (UB::IsActive())
	{
		// Which sectors have an alternate map in Arulco is random, so check them all
		for (int i = 0; i < 256; ++i)
		{
			ST::string const map = GetMapFileName(SGPSector(i), TRUE);
			Check(!map.contains("_a"), ST::format("{} is not an alternate map", map));
		}
	}
}


/** Hire mercs of A.I.M., from the first profile up to but not including the last. */
void HireMercs(int const first, int const last, int const days = 7)
{
	for (int i = first; i < last; ++i)
	{
		// Some mercs are randomly away at the start of a game
		MERCPROFILESTRUCT& p = GetProfile(static_cast<ProfileID>(i));
		p.bMercStatus           = MERC_OK;
		p.uiDayBecomesAvailable = 0;

		MERC_HIRE_STRUCT h{};
		h.ubProfileID               = static_cast<UINT8>(i);
		h.sSector                   = g_merc_arrive_sector;
		h.iTotalContractLength      = days;
		h.fCopyProfileItemsOver     = TRUE;
		h.uiTimeTillMercArrives     = GetMercArrivalTimeOfDay();
		h.ubInsertionCode           = INSERTION_CODE_ARRIVING_GAME;
		h.fUseLandingZoneForArrival = TRUE;
		h.bWhatKindOfMerc           = MERC_TYPE__AIM_MERC;
		// Only the player's own characters have something to say about arriving in Omerta
		if (UB::IsActive() && i == NUM_HIRED - 1) h.bWhatKindOfMerc = MERC_TYPE__PLAYER_CHARACTER;
		Check(HireMerc(h) == MERC_HIRE_OK, ST::format("merc {} can be hired", i));
	}
}


void CheckProgress(int const expected)
{
	int const progress = CurrentPlayerProgressPercentage();
	Check(progress == expected, ST::format("the progress is {}%, not {}%", expected, progress));
}


/** The squad of a new game has arrived: at the crash site in Unfinished
 * Business, by helicopter in Jagged Alliance 2. */
void CheckArrival()
{
	bool const ub = UB::IsActive();
	SGPSector const start = ub ? UB::CRASH_SITE_SECTOR : SGPSector(9, 1, 0);
	Check(gfWorldLoaded, "world is loaded");
	Check(gWorldSector == start, ST::format("current sector is {}, not {}", start, gWorldSector));
	Check(!DidGameJustStart(), "the game start is over");

	int mercs = 0;
	std::set<INT16> tiles;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		++mercs;
		SLOGI("Self test: {} is on tile {}, insertion code {}", s->name, s->sGridNo, s->ubStrategicInsertionCode);
		Check(s->sSector == start, ST::format("{} is in the start sector", s->name));
		Check((s->ubStrategicInsertionCode == INSERTION_CODE_CHOPPER) != ub,
			ST::format("{} arrives by {}", s->name, ub ? "crash, not helicopter" : "helicopter"));
		if (!ub) continue;

		Check(s->bInSector, ST::format("{} is on the map", s->name));
		Check(s->bLife >= OKLIFE, ST::format("{} is fit", s->name));
		Check(0 <= s->sGridNo && s->sGridNo < WORLD_MAX, ST::format("{} is on a valid tile", s->name));
		Check(tiles.insert(s->sGridNo).second, ST::format("{} has a tile of their own", s->name));
	}
	Check(mercs == NUM_HIRED, ST::format("{} mercs on the team, not {}", NUM_HIRED, mercs));

	if (!ub)
	{
		Check(!g_gameStates.HasKey("ub.version"), "no Unfinished Business state in the game");
		return;
	}
	Check(!gfTacticalDoHeliRun && !gfFirstHeliRun, "no helicopter is coming");
	Check(gCurrentUIMode != LOCKUI_MODE, "the user interface is not locked");
	Check(!StrategicMap[start.AsStrategicIndex()].fEnemyControlled, "the start sector belongs to the player");
	Check(giTimeCompressMode == TIME_COMPRESS_X1 && !GamePaused(), "time passes at normal speed");
	Check(g_gameStates.HasKey("ub.version") && g_gameStates.Get<int32_t>("ub.version") == 1, "ub.version is 1");
	CheckProgress(44);
}


/** Let the squad of a new game arrive, starting in the map screen.
 * Returns true once it has arrived as it should. */
bool Land()
{
	static bool travelling = false;
	static int frames = 0;
	if (!travelling)
	{
		// The screen needs a few frames to set itself up
		if (guiCurrentScreen != MAP_SCREEN || ++frames < 10) return false;
		frames = 0;
		SetGameTimeCompressionLevel(TIME_COMPRESS_5MINS);
		travelling = true;
		return false;
	}

	if (guiCurrentScreen != GAME_SCREEN) return false;
	if (frames == 0 && UB::IsActive())
	{
		// Later on the view scrolls away, because the mouse is at the edge of the screen
		Check(GridNoOnScreen(UB::CRASH_SITE_VIEW_GRIDNO), "the view shows the crash site");
		Check(DialogueQueueIsEmptyAndNobodyIsTalking(), "nobody comments on the arrival");
	}
	if (++frames < 100) return false;
	CheckArrival();
	return true;
}


/** A new game can be started and the squad arrives in the first sector. */
bool NewGameStep()
{
	static bool started = false;
	if (!started)
	{
		StartNewGame();
		HireMercs(0, NUM_HIRED);
		SetPendingNewScreen(MAP_SCREEN);
		started = true;
		return false;
	}
	return Land();
}


void PressKey(SDL_Keycode const key, SDL_Keymod const mod = SDL_KMOD_NONE)
{
	SDL_KeyboardEvent e{};
	e.key = key;
	e.mod = mod;
	KeyDown(&e);
	KeyUp(&e);
}


/** Has the given screen been shown without interruption for some frames? */
bool IsSettledIn(ScreenID const screen)
{
	static int frames = 0;
	if (guiCurrentScreen != screen)
	{
		frames = 0;
		return false;
	}
	if (++frames < 30) return false;
	frames = 0;
	return true;
}


/** Where everybody is, and the saved game states. */
ST::string DescribeGame()
{
	ST::string text = ST::format("{} {}", gWorldSector, g_gameStates.Serialize());
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		text += ST::format("; {} {} {} {}", s->name, s->sSector, s->sGridNo, s->bLife);
	}
	return text;
}


/** Something that is not in any savegame, so that a test can see that a game was loaded. */
constexpr char UNSAVED[] = "selftest.unsaved";


std::vector<uint8_t> ReadSave(ST::string const& name)
{
	AutoSGPFile f(GCM->saveGameFiles()->openForReading(GetSaveGamePath(name)));
	return f->readToEnd();
}


void WriteSave(ST::string const& name, std::vector<uint8_t> const& data)
{
	AutoSGPFile f(GCM->saveGameFiles()->openForWriting(GetSaveGamePath(name)));
	f->write(data.data(), data.size());
}


/** Quick saves and autosaves leave those of Jagged Alliance 2 alone. */
void CheckAutomaticSaves()
{
	auto const ja2_save = ReadSave(GivenSave());
	for (char const* const name : {"QuickSave", "Auto01", "Auto02"}) WriteSave(name, ja2_save);

	guiPreviousOptionScreen = GAME_SCREEN;
	DoQuickSave();
	// The two autosaves take turns
	DoAutoSave();
	DoAutoSave();
	for (char const* const name : {"QuickSave", "Auto01", "Auto02"})
	{
		Check(ReadSave(name) == ja2_save, ST::format("the Jagged Alliance 2 save {} is unchanged", name));
		Check(GCM->saveGameFiles()->exists(GetSaveGamePath(ST::format("UB{}", name))), ST::format("UB{} exists", name));
	}
}


/** Loading a save of the other campaign fails and doesn't harm the running game. */
void CheckRefused(ST::string const& save, ST::string const& refusal)
{
	ST::string const before = DescribeGame();
	ST::string error;
	try
	{
		LoadSavedGame(save);
	}
	catch (std::runtime_error const& e)
	{
		error = e.what();
	}
	Check(error == refusal, ST::format("loading is refused, not \"{}\"", error));
	CheckArrival();
	Check(DescribeGame() == before, "the game is unchanged after a refused load");
}


/** The game goes on after a round trip through a savegame. Savegames of Jagged
 * Alliance 2 are refused on every way to load them and don't harm the game. */
bool SaveLoadStep()
{
	static enum { START, LANDING, LOADED, QUICK_LOAD, QUICK_LOAD_REFUSED, LOAD_SCREEN,
		LOAD_SCREEN_REFUSED, LEAVING, BACK } phase = START;
	static ST::string expected;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			CheckAutomaticSaves();
			Check(SaveGame("selftest", "selftest"), "the game can be saved");
			expected = DescribeGame();
			g_gameStates.Set(UNSAVED, true);
			LoadSavedGame("selftest");
			// The load screen does the same at the end
			UnPauseGame();
			Check(guiScreenToGotoAfterLoadingSavedGame == GAME_SCREEN, "the saved game continues in tactical");
			EnterTacticalScreen();
			phase = LOADED;
			return false;

		case LOADED:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckArrival();
			Check(DescribeGame() == expected, ST::format("the loaded game is {}, not {}", expected, DescribeGame()));

			CheckRefused(GivenSave(), "This game was saved in Jagged Alliance 2 and cannot be loaded in Unfinished Business.");

			// The same savegame again, the way a player loads it. The name of the quick
			// save doesn't say what is in the file.
			WriteSave(GetQuickSaveName(), ReadSave(GivenSave()));
			phase = QUICK_LOAD;
			return false;
		}

		case QUICK_LOAD:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			// Quick load finds nothing while this is set, as it is at the start of the program
			gfSaveGame = FALSE;
			PressKey(SDLK_L, SDL_KMOD_ALT);
			phase = QUICK_LOAD_REFUSED;
			return false;

		case QUICK_LOAD_REFUSED:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			PressKey(SDLK_RETURN);
			phase = LOAD_SCREEN;
			return false;

		case LOAD_SCREEN:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckArrival();
			Check(DescribeGame() == expected, "the game is unchanged after a refused quick load");
			// The load screen selects this one
			gGameSettings.sCurrentSavedGameName = GetQuickSaveName();
			PressKey(SDLK_L, SDL_KMOD_CTRL);
			phase = LOAD_SCREEN_REFUSED;
			return false;

		case LOAD_SCREEN_REFUSED:
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
				Check(gMsgBox.usFlags == MSG_BOX_FLAG_OK, "the player is told, not asked");
				PressKey(SDLK_RETURN);
				phase = LEAVING;
			}
			else if (IsSettledIn(SAVE_LOAD_SCREEN))
			{
				PressKey(SDLK_RETURN);
			}
			return false;

		case LEAVING:
			if (!IsSettledIn(SAVE_LOAD_SCREEN)) return false;
			// The first one only clears the selection
			PressKey(SDLK_ESCAPE);
			PressKey(SDLK_ESCAPE);
			phase = BACK;
			return false;

		case BACK:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckArrival();
			Check(DescribeGame() == expected, "the game is unchanged after leaving the load screen");
			return true;
	}
	return false;
}


/** Mercs hired before and after a round trip through a savegame arrive together. */
bool SaveLoadPrelandingStep()
{
	static enum { START, SAVE, LOAD, LOADED, LANDING } phase = START;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED / 2);
			SetPendingNewScreen(MAP_SCREEN);
			phase = SAVE;
			return false;

		case SAVE:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			PressKey(SDLK_S, SDL_KMOD_ALT);
			phase = LOAD;
			return false;

		case LOAD:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			g_gameStates.Set(UNSAVED, true);
			// Quick load finds nothing while this is set, as it is at the start of the program
			gfSaveGame = FALSE;
			PressKey(SDLK_L, SDL_KMOD_ALT);
			phase = LOADED;
			return false;

		case LOADED:
			if (g_gameStates.HasKey(UNSAVED) || !IsSettledIn(MAP_SCREEN)) return false;
			HireMercs(NUM_HIRED / 2, NUM_HIRED);
			phase = LANDING;
			return false;

		case LANDING:
			return Land();
	}
	return false;
}


/** Write the Unfinished Business save for UBSaveRefusedStep(). */
bool UBSaveStep()
{
	static bool started = false;
	if (!started)
	{
		Check(UB::IsActive(), "Unfinished Business is active");
		StartNewGame();
		HireMercs(0, NUM_HIRED);
		SetPendingNewScreen(MAP_SCREEN);
		started = true;
		return false;
	}
	if (!Land()) return false;
	Check(SaveGame("ubsave", "ubsave"), "the game can be saved");
	return true;
}


/** Jagged Alliance 2 refuses the save of UBSaveStep() and goes on unharmed. */
bool UBSaveRefusedStep()
{
	static bool started = false;
	if (!started)
	{
		Check(!UB::IsActive(), "Unfinished Business is not active");
		StartNewGame();
		HireMercs(0, NUM_HIRED);
		SetPendingNewScreen(MAP_SCREEN);
		started = true;
		return false;
	}
	if (!Land()) return false;
	CheckRefused("ubsave", "This game was saved in Unfinished Business and cannot be loaded in Jagged Alliance 2.");
	return true;
}


/** A merc who is neither in the start sector nor in a town can leave the team
 * while the enemy holds the airport. */
bool MercLeavesStep()
{
	static enum { START, LANDING, ASKED, GONE } phase = START;
	static ProfileID const leaver = static_cast<ProfileID>(NUM_HIRED - 2);
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
		{
			if (!Land()) return false;
			SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(leaver);
			Check(s != nullptr, "the merc is on the team");
			// The second squad walks one sector to the east
			SGPSector const next = gWorldSector + SGPSector(1, 0);
			PlaceGroupInSector(*GetGroup(s->ubGroupID), gWorldSector, next, false);
			Check(s->sSector == next, ST::format("the merc is in {}, not {}", next, s->sSector));
			MakeCharacterDialogueEventContractEnding(*s, false);
			phase = ASKED;
			return false;
		}

		case ASKED:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gMsgBox.usFlags == MSG_BOX_FLAG_GENERIC, "the player can choose where the equipment goes");
			// These buttons have no keys. The second one is the start sector.
			gMsgBox.bHandled = MSG_BOX_RETURN_2;
			phase = GONE;
			return false;

		case GONE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(!FindSoldierByProfileIDOnPlayerTeam(leaver), "the merc has left the team");
			return true;
	}
	return false;
}


bool IsCutsceneScheduled()
{
	for (STRATEGICEVENT const* i = gpEventList; i; i = i->next)
	{
		if (i->ubCallbackID == EVENT_MEANWHILE) return true;
	}
	return false;
}


/** The first battle leads to a cutscene in Arulco, but not in Unfinished
 * Business, where the game just goes on. */
bool FirstBattleStep()
{
	static enum { START, LANDING, AFTER } phase = START;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			// The game does this after the first battle, whether it is won or lost.
			// In a town such as Omerta the cutscene waits for the second call.
			HandleFirstBattleEndingWhileInTown(gWorldSector, FALSE);
			HandleFirstBattleEndingWhileInTown(gWorldSector, FALSE);
			// The helicopter is still flying, so the cutscene cannot start here
			if (!UB::IsActive())
			{
				Check(IsCutsceneScheduled(), "a cutscene is scheduled");
				return true;
			}
			WarpGameTime(10 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
			phase = AFTER;
			return false;

		case AFTER:
			// The cutscene announces itself with a message box
			if (guiCurrentScreen == MSG_BOX_SCREEN) PressKey(SDLK_RETURN);
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(!IsCutsceneScheduled() && !gfInMeanwhile, "there is no cutscene");
			CheckArrival();
			return true;
	}
	return false;
}


/** All enemies, and what the player has reached. */
ST::string DescribeCampaign()
{
	ST::string text = ST::format("{}% (highest {}%)", CurrentPlayerProgressPercentage(), HighestPlayerProgressPercentage());
	for (SGPSector const& sector : UB::OwnedSectors()) text += ST::format(" {}", sector);
	for (int i = 0; i < 256; ++i)
	{
		SECTORINFO const& s = SectorInfo[i];
		if (NumEnemiesInSector(SGPSector(i)) == 0) continue;
		text += ST::format("; {} {}/{}/{} {}", SGPSector(i), s.ubNumAdmins, s.ubNumTroops, s.ubNumElites, s.ubGarrisonID);
	}
	for (UNDERGROUND_SECTORINFO const* u = gpUndergroundSectorInfoHead; u; u = u->next)
	{
		text += ST::format("; {} {}/{}/{}", u->ubSector, u->ubNumAdmins, u->ubNumTroops, u->ubNumElites);
	}
	return text;
}


/** A squad comes to a sector with bloodcats and without enemies. There is an
 * ambush, but not in Unfinished Business. */
void CheckBloodcats()
{
	SGPSector const i10(10, 9);
	SECTORINFO& info = SectorInfo[i10.AsByte()];
	EliminateAllEnemies(i10);
	if (!UB::IsActive())
	{
		info.bBloodCats = info.bBloodCatPlacements = 3;
		// The squad would wait for the end of the battle in Omerta
		gTacticalStatus.fEnemyInSector = FALSE;
	}
	Check(info.bBloodCats == 3 && NumEnemiesInSector(i10) == 0, "there are only bloodcats in I10");

	// Otherwise an ambush is a matter of luck
	gfAutoAmbush = TRUE;
	SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(0));
	Check(s != nullptr, "the merc is on the team");
	PlaceGroupInSector(*GetGroup(s->ubGroupID), SGPSector(9, 9), i10, true);
	gfAutoAmbush = FALSE;
	Check(s->sSector == i10, ST::format("the squad is in I10, not in {}", s->sSector));
	Check((gubEnemyEncounterCode == BLOODCAT_AMBUSH_CODE) != UB::IsActive(),
		ST::format("there is {} ambush", UB::IsActive() ? "no" : "an"));
	Check(info.bBloodCats == 3, "the bloodcats are still in I10");
}


/** The squad waits in the start sector. In Unfinished Business eight days pass
 * and nothing happens, while Arulco comes to life within two days. */
bool QuietWeekStep()
{
	static enum { START, LANDING, WAITING } phase = START;
	static UINT32 end;
	static ST::string expected;
	switch (phase)
	{
		case START:
			StartNewGame(DIF_LEVEL_EASY, true);
			SelfTest::RecordEvents();
			// The contracts must not end in the meantime
			HireMercs(0, NUM_HIRED, 14);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			expected = DescribeCampaign();
			// In the afternoon, when the club and the museum of Arulco are open
			end = ((GetWorldDay() + (UB::IsActive() ? 8 : 2)) * 24 + 16) * 60;
			phase = WAITING;
			return false;

		case WAITING:
			if (GetWorldTotalMin() < end)
			{
				WarpGameTime(60 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
				return false;
			}
			if (!UB::IsActive())
			{
				SelfTest::CheckArulcoEvents();
				CheckBloodcats();
				return true;
			}
			SelfTest::CheckNoArulcoEvents();
			Check(DescribeCampaign() == expected, ST::format("the campaign is {}, not {}", expected, DescribeCampaign()));
			CheckArrival();
			CheckBloodcats();

			// More progress than it takes to bring Mike and Iggy to Arulco
			SetThisSectorAsPlayerControlled(SGPSector(13, 9, 1), FALSE);
			HourlyProgressUpdate();
			Check(HighestPlayerProgressPercentage() == 72, "the highest progress is 72%");
			SelfTest::CheckNoArulcoEvents();
			return true;
	}
	return false;
}


void CheckOwned(std::vector<SGPSector> const& expected)
{
	ST::string owned;
	for (SGPSector const& sector : UB::OwnedSectors()) owned += ST::format(" {}", sector);
	Check(UB::OwnedSectors() == expected, ST::format("the player owns {} sectors, not{}", expected.size(), owned));
}


/** The squad meets the enemies of H8. When they are gone the sector belongs to
 * the player, also after a round trip through a savegame. */
bool TakeSectorStep()
{
	static enum { START, LANDING, BATTLE, LOADED } phase = START;
	static ST::string expected;
	SGPSector const h7 = UB::CRASH_SITE_SECTOR;
	SGPSector const h8(8, 8);
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
		{
			if (!Land()) return false;
			CheckOwned({ h7 });
			Check(NumEnemiesInSector(h8) > 0, "there are enemies in H8");
			SetThisSectorAsPlayerControlled(h8, TRUE);
			CheckOwned({ h7 });

			// Both squads walk to the east, the battle starts when the second one arrives
			SOLDIERTYPE const* const first  = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(0));
			SOLDIERTYPE const* const second = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(NUM_HIRED - 1));
			Check(first && second && first->ubGroupID != second->ubGroupID, "there are two squads");
			PlaceGroupInSector(*GetGroup(second->ubGroupID), h7, h8, false);
			PlaceGroupInSector(*GetGroup(first->ubGroupID), h7, h8, true);
			phase = BATTLE;
			return false;
		}

		case BATTLE:
			if (!gfPreBattleInterfaceActive || !IsSettledIn(MAP_SCREEN)) return false;
			Check(gubPBSector == h8, ST::format("the battle is in H8, not in {}", gubPBSector));
			Check(gubEnemyEncounterCode == ENTERING_ENEMY_SECTOR_CODE, "the squad enters an enemy sector");
			Check(WhatPlayerKnowsAboutEnemiesInSector(h8) == KNOWS_HOW_MANY, "the number of enemies in H8 is known");
			CheckOwned({ h7 });

			EliminateAllEnemies(h8);
			KillPreBattleInterface();
			Check(NumEnemiesInSector(h8) == 0, "there are no enemies in H8");
			Check(!StrategicMap[h8.AsStrategicIndex()].fEnemyControlled, "H8 belongs to the player");
			CheckOwned({ h7, h8 });
			CheckProgress(45);

			expected = DescribeCampaign();
			// The savegame remembers this screen
			guiPreviousOptionScreen = MAP_SCREEN;
			Check(SaveGame("selftest", "selftest"), "the game can be saved");
			g_gameStates.Clear();
			SectorInfo[SEC_I10].ubNumTroops = 0;
			SectorInfo[SEC_I11].ubGarrisonID = 0;
			LoadSavedGame("selftest");
			// The load screen does the same at the end
			UnPauseGame();
			SetPendingNewScreen(guiScreenToGotoAfterLoadingSavedGame);
			phase = LOADED;
			return false;

		case LOADED:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Check(DescribeCampaign() == expected, ST::format("the loaded game is {}, not {}", expected, DescribeCampaign()));

			// H7 is empty now, so the enemy can take it. H8 still decides the progress.
			SetThisSectorAsEnemyControlled(h7);
			CheckOwned({ h8 });
			CheckProgress(45);
			SetThisSectorAsPlayerControlled(SGPSector(13, 9, 1), FALSE);
			CheckOwned({ h8, SGPSector(13, 9, 1) });
			CheckProgress(72);
			return true;
	}
	return false;
}


/** The last two mercs go down in the start sector, among enemies. They become
 * prisoners in Arulco. In Unfinished Business nobody asks them to surrender
 * and they are lost. */
bool AllDownStep()
{
	static enum { START, LANDING, LOST } phase = START;
	auto const isDown = [](SOLDIERTYPE const& s) { return s.ubProfile >= NUM_HIRED - 2; };
	SGPSector const start = gWorldSector;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
		{
			if (!Land()) return false;
			SectorInfo[start.AsByte()].ubNumTroops = 12;
			PrepareEnemyForSectorBattle();
			gTacticalStatus.fEnemyInSector = TRUE;
			FOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (!isDown(*s))
				{
					// Somewhere else, so that they don't belong to this battle
					if (s->bInSector) RemoveSoldierFromTacticalSector(*s);
					s->sSector = start + SGPSector(1, 0);
					continue;
				}
				if (!s->bInSector)
				{
					// In Arulco they are still in the helicopter
					s->ubStrategicInsertionCode = INSERTION_CODE_NORTH;
					UpdateMercInSector(*s, start);
				}
				Check(s->bInSector, ST::format("{} is on the map", s->name));
			}

			bool offered = false;
			int enemies = 0;
			FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
			{
				if (!s->bInSector) continue;
				++enemies;
				s->bVisible     = TRUE;
				s->bAlertStatus = STATUS_BLACK;
				if (DecideAction(s) == AI_ACTION_OFFER_SURRENDER) offered = true;
			}
			Check(enemies >= 6, ST::format("there are at least 6 enemies, not {}", enemies));
			Check(offered != UB::IsActive(), ST::format("the enemies {}", UB::IsActive() ? "don't ask to surrender" : "ask to surrender"));

			FOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (isDown(*s)) s->bLife = OKLIFE - 1;
			}
			Check(CheckForEndOfBattle(FALSE), "the battle is over");
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (!isDown(*s)) continue;
				if (UB::IsActive())
				{
					Check(s->bLife == 0, ST::format("{} is dead", s->name));
					Check(s->sSector == start, ST::format("{} is still in {}, not in {}", s->name, start, s->sSector));
				}
				else
				{
					Check(s->bLife > 0 && s->bAssignment == ASSIGNMENT_POW, ST::format("{} is a prisoner", s->name));
					Check(s->sSector == SGPSector(13, 9), ST::format("{} is in I13, not in {}", s->name, s->sSector));
				}
			}
			Check(gubQuest[QUEST_HELD_IN_ALMA] == (UB::IsActive() ? QUESTNOTSTARTED : QUESTINPROGRESS),
				ST::format("the quest about the prisoners has {}started", UB::IsActive() ? "not " : ""));
			if (!UB::IsActive()) return true;
			phase = LOST;
			return false;
		}

		case LOST:
			// The player is told that nobody is left
			if (guiCurrentScreen == MSG_BOX_SCREEN) PressKey(SDLK_RETURN);
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Check(!gfWorldLoaded, "the sector has been left");
			Check(StrategicMap[UB::CRASH_SITE_SECTOR.AsStrategicIndex()].fEnemyControlled, "the sector belongs to the enemy");
			Check(gubQuest[QUEST_HELD_IN_ALMA] == QUESTNOTSTARTED, "the quest about the prisoners has not started");
			return true;
	}
	return false;
}


/** The strategic map shows the world of the active campaign. */
bool WorldStep()
{
	StartNewGame();
	SelfTest::CheckWorld();
	if (!UB::IsActive()) return true;

	for (int const difficulty : { DIF_LEVEL_EASY, DIF_LEVEL_MEDIUM, DIF_LEVEL_HARD })
	{
		ReStartingGame();
		StartNewGame(difficulty);
		SelfTest::CheckSurfaceEnemies();
		// Before the squad has landed
		CheckProgress(44);
		Check(HighestPlayerProgressPercentage() == 44, "the highest progress is 44%");
	}
	return true;
}



void Finger(bool const down, int const x, int const y)
{
	SDL_TouchFingerEvent e{};
	e.touchID = 7; e.fingerID = 1; e.x = x; e.y = y;
	if (down) FingerDown(&e); else FingerUp(&e);
}

/** Temporary: shoot several times at the same enemy with touch input. */
bool TouchStep()
{
	static enum { START, LANDING, SETTLE, TARGET, TAP, TAP_UP, CONFIRM, CONFIRM_UP, SHOOTING, AWAY, ENEMY, MYTURN, MYTURN_UP, MYTURN_CHECK } phase = START;
	static SOLDIERTYPE* merc; static SOLDIERTYPE* foe; static int wait, shots, good;
	static std::string last;
	char const* const where = std::getenv("JA2_TOUCH_WHERE");
	double const part = where ? std::atof(where) : 0.5;
	bool const scroll = std::getenv("JA2_TOUCH_SCROLL") != nullptr;
	bool const crouch = std::getenv("JA2_TOUCH_CROUCH") != nullptr;
	auto const doX = [] { return gViewportRegion.RegionBottomRightX - 18; };
	auto const doY = [] { return gViewportRegion.RegionBottomRightY - 18; };
	auto const rect = [] { INT16 x, y; GetSoldierScreenPos(foe, &x, &y); return SGPRect{(UINT16)x, (UINT16)y, (UINT16)(x + foe->sBoundingBoxWidth), (UINT16)(y + foe->sBoundingBoxHeight)}; };
	if (phase >= TARGET)
	{
		foe->bLife = foe->bLifeMax = 100; foe->bActionPoints = 0; foe->bBreath = 100; foe->bVisible = TRUE; foe->bBleeding = 0;
		merc->bActionPoints = 100; merc->bLife = merc->bLifeMax;
		if (merc->inv[HANDPOS].usItem) merc->inv[HANDPOS].ubGunShotsLeft = 5;
		auto const c = GetCursorPos(); auto const r = rect();
		std::string const now = ST::format("ev {} over {} phase {} mode {} busy {} tile {} (foe {}) target {} cursor {},{} foe rect {},{}-{},{} aim {} center {},{}", (int)guiCurrentEvent, (int)gUIActionModeChangeDueToMouseOver, (int)phase, (int)gCurrentUIMode, gTacticalStatus.ubAttackBusyCount, guiCurrentCursorGridNo, foe->sGridNo, gUIFullTarget == foe ? "FOE" : gUIFullTarget ? "other" : "none", c.iX, c.iY, r.iLeft, r.iTop, r.iRight, r.iBottom, (int)merc->bAimShotLocation, gsRenderCenterX, gsRenderCenterY).to_std_string();
		if (now != last) { std::cout << "TOUCH " << now << std::endl; last = now; }
	}
	switch (phase)
	{
		case START:
			StartNewGame(); HireMercs(0, NUM_HIRED); SetPendingNewScreen(MAP_SCREEN); phase = LANDING; return false;
		case LANDING:
		{
			if (!Land()) return false;
			SectorInfo[gWorldSector.AsByte()].ubNumTroops = 1;
			PrepareEnemyForSectorBattle();
			gTacticalStatus.fEnemyInSector = TRUE;
			merc = nullptr; foe = nullptr;
			FOR_EACH_IN_TEAM(s, OUR_TEAM) if (!merc && s->bInSector && GCM->getItem(s->inv[HANDPOS].usItem)->isWeapon() && s->inv[HANDPOS].usItem < 40) merc = s;
			FOR_EACH_IN_TEAM(s, ENEMY_TEAM) if (s->bInSector) foe = s;
			Check(merc && foe, "there are two fighters");
			GridNo spot = NOWHERE;
			for (int d : {6, 5, 7, 4, -5, -6}) for (int e : {0, 1, -1, 2, -2}) { GridNo const g = merc->sGridNo + d + e * WORLD_COLS; if (spot == NOWHERE && NewOKDestination(foe, g, TRUE, 0)) spot = g; }
			Check(spot != NOWHERE, "there is a place for the enemy");
			Check(TeleportSoldier(*foe, spot, true), "the enemy can be moved");
			foe->bVisible = TRUE; merc->bMarksmanship = 100;
			SelectSoldier(merc, SELSOLDIER_FORCE_RESELECT);
			HandleSight(*merc, SIGHT_LOOK | SIGHT_RADIO);
			InternalLocateGridNo(merc->sGridNo, TRUE);
			EnterCombatMode(OUR_TEAM);
			wait = 60; phase = SETTLE; return false;
		}
		case SETTLE:
			foe->bVisible = TRUE; foe->bActionPoints = 0;
			if (--wait) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "there is a fight");
			SelectSoldier(merc, SELSOLDIER_FORCE_RESELECT);
			gfIsUsingTouch = TRUE;
			InternalLocateGridNo(merc->sGridNo, TRUE);
			// A finger somewhere harmless first, so that the game knows about touch input
			Finger(true, 320, 60); Finger(false, 320, 60);
			wait = 20; phase = TARGET; return false;
		case TARGET:
			if (--wait) return false;
			guiPendingOverrideEvent = M_CHANGE_TO_ACTION; wait = 10; phase = TAP; return false;
		case TAP:
		{
			if (--wait) return false;
			auto const r = rect(); Finger(true, (r.iLeft + r.iRight) / 2, r.iTop + (r.iBottom - r.iTop) * part); wait = 5; phase = TAP_UP; return false;
		}
		case TAP_UP:
		{
			if (--wait) return false;
			auto const r = rect(); Finger(false, (r.iLeft + r.iRight) / 2, r.iTop + (r.iBottom - r.iTop) * part); wait = 30; phase = CONFIRM; return false;
		}
		case CONFIRM:
			if (--wait) return false;
			if (shots == 1 && std::getenv("JA2_TOUCH_AFTER")) { phase = MYTURN; return false; }
			if (shots > 0)
			{
				auto const c = GetCursorPos(); auto const r = rect(); bool const on = r.iLeft <= c.iX && c.iX <= r.iRight && r.iTop <= c.iY && c.iY <= r.iBottom;
				bool const ok = gCurrentUIMode == CONFIRM_ACTION_MODE && gUIFullTarget == foe && on && merc->bAimShotLocation != 0;
				std::cout << "TOUCH RESULT repeat " << shots << (ok ? " OK" : " LOST") << std::endl;
				if (ok) ++good; else Check(false, ST::format("repeat {} still aims at the enemy", shots));
				if (shots == 4 && std::getenv("JA2_TOUCH_AWAY")) { Finger(true, 200, 120); Finger(false, 200, 120); wait = 20; phase = AWAY; return false; }
				if (shots == 4 && std::getenv("JA2_TOUCH_CANCEL")) { Finger(true, doX(), doY() - 108); Finger(false, doX(), doY() - 108); wait = 20; phase = AWAY; return false; }
				if (shots == 4 && std::getenv("JA2_TOUCH_TURN")) { EndTurn(ENEMY_TEAM); wait = 30; phase = ENEMY; return false; }
				if (shots == 4) return true;
			}
			Check(gCurrentUIMode == CONFIRM_ACTION_MODE && gUIFullTarget == foe, "the first tap aims at the enemy");
			Finger(true, doX(), doY()); wait = 5; phase = CONFIRM_UP; return false;
		case ENEMY:
			foe->bActionPoints = 0;
			if (gTacticalStatus.ubCurrentTeam != OUR_TEAM || gCurrentUIMode == LOCKUI_MODE || gCurrentUIMode == ENEMYS_TURN_MODE) { wait = 30; return false; }
			if (--wait) return false;
			std::cout << "TOUCH my turn, mode " << (int)gCurrentUIMode << std::endl;
			phase = MYTURN; return false;
		case MYTURN:
			Finger(true, 250, 150); if (std::getenv("JA2_TOUCH_QUICK")) { Finger(false, 250, 150); wait = 20; phase = MYTURN_CHECK; return false; } wait = 3; phase = MYTURN_UP; return false;
		case MYTURN_UP:
			if (--wait) return false;
			Finger(false, 250, 150); wait = 20; phase = MYTURN_CHECK; return false;
		case MYTURN_CHECK:
		{
			if (--wait) return false;
			GridNo const got = guiCurrentCursorGridNo;
			INT16 gx, gy; GetGridNoScreenPos(got, 0, &gx, &gy);
			std::cout << "TOUCH RESULT tapped 250,150 got tile " << got << " which is at " << gx << "," << gy << " mode " << (int)gCurrentUIMode << std::endl;
			Check(std::abs(gx - 250) <= 45 && std::abs(gy - 150) <= 45, "the tapped tile is chosen");
			return true;
		}
		case AWAY:
			if (--wait) return false;
			Check(gUIFullTarget != foe, "the old target is released");
			return true;
		case CONFIRM_UP:
			if (--wait) return false;
			Finger(false, doX(), doY()); ++shots; wait = 400; phase = SHOOTING; return false;
		case SHOOTING:
			if (wait == 340 && scroll) { int const dir = shots % 2 ? 1 : -1; gsRenderCenterX += 60 * dir; gsRenderCenterY += 30 * dir; SetRenderFlags(RENDER_FLAG_FULL); }
			if (wait == 60 && std::getenv("JA2_TOUCH_LATE")) { int const dir = shots % 2 ? 1 : -1; gsRenderCenterX += 60 * dir; gsRenderCenterY += 30 * dir; SetRenderFlags(RENDER_FLAG_FULL); }
			if (wait == 340 && crouch) ChangeSoldierStance(foe, ANIM_CROUCH);
			if (--wait) return false;
			wait = 5; phase = CONFIRM; return false;
	}
	return false;
}


/** Temporary: pick up an item, quick save and quick load with the touch buttons, in real time. */
bool TouchBarStep()
{
	static enum { START, LANDING, SETTLE, TAP, CHECK_MOVE, PICKUP, TAKING, HOLDING, PUTBACK, SAVE, SAVED, LOAD, ASKED, LOADED } phase = START;
	static SOLDIERTYPE* merc; static int wait; static GridNo spot = NOWHERE; static std::string before; static int slot; static UINT16 held;
	auto const tap = [](int const x, int const y) { Finger(true, x, y); Finger(false, x, y); };
	auto const rightButton = [&](int const n) { tap(gViewportRegion.RegionBottomRightX - 18, gViewportRegion.RegionBottomRightY - 18 - 36 * n); };
	auto const leftButton  = [&](int const n) { tap(gViewportRegion.RegionTopLeftX + 18, gViewportRegion.RegionBottomRightY - 18 - 36 * n); };
	static int total = 0; if (phase > LANDING && ++total > 4000) Check(false, ST::format("stuck in phase {} mode {} screen {}", (int)phase, (int)gCurrentUIMode, (int)guiCurrentScreen));
	switch (phase)
	{
		case START: StartNewGame(); HireMercs(0, NUM_HIRED); SetPendingNewScreen(MAP_SCREEN); phase = LANDING; return false;
		case LANDING:
		{
			if (!Land()) return false;
			merc = nullptr; FOR_EACH_IN_TEAM(s, OUR_TEAM) if (!merc && s->bInSector) merc = s;
			for (int d : {4, 3, 5, -3, -4}) for (int e : {0, 1, -1, 2}) { GridNo const g = merc->sGridNo + d + e * WORLD_COLS; if (spot == NOWHERE && NewOKDestination(merc, g, TRUE, 0)) spot = g; }
			OBJECTTYPE o; CreateItem(FIRSTAIDKIT, 100, &o);
			AddItemToPool(spot, &o, VISIBLE, 0, 0, 0);
			SelectSoldier(merc, SELSOLDIER_FORCE_RESELECT);
			tap(320, 60); InternalLocateGridNo(merc->sGridNo, TRUE); wait = 40; phase = SETTLE; return false;
		}
		case SETTLE: if (--wait) return false; InternalLocateGridNo(merc->sGridNo, TRUE); wait = 10; phase = TAP; return false;
		case TAP:
		{
			if (--wait) return false;
			INT16 x, y; GetGridNoScreenPos(spot, 0, &x, &y); std::cout << "TOUCH item tile " << spot << " at " << x << "," << y << std::endl;
			tap(x + 20, y + 10); wait = 30; phase = CHECK_MOVE; return false;
		}
		case CHECK_MOVE:
			if (--wait) return false;
			std::cout << "TOUCH tapped tile " << guiCurrentCursorGridNo << " mode " << (int)gCurrentUIMode << std::endl;
			Check(guiCurrentCursorGridNo == spot, "the tile of the item is chosen");
			Check(GetItemPool(spot, 0) != nullptr, "the item is there");
			rightButton(1); wait = 900; phase = PICKUP; return false;
		case PICKUP:
			Check(gCurrentUIMode != ACTION_MODE && gCurrentUIMode != CONFIRM_ACTION_MODE, "the hand doesn't start an attack");
			if (--wait) return false;
			Check(GetItemPool(spot, 0) == nullptr, "the item was picked up");
			slot = NO_SLOT; for (int i = HANDPOS; i < NUM_INV_SLOTS; ++i) if (slot == NO_SLOT && merc->inv[i].usItem != NOTHING) slot = i;
			held = merc->inv[slot].usItem; merc->bActionPoints = 1;
			SetNewPanel(merc); wait = 40; phase = TAKING; return false;
		case TAKING:
			if (--wait) return false;
			BeginItemPointer(merc, slot); Check(gpItemPointer != nullptr, "an item is in hand");
			SetNewPanel(nullptr); wait = 40; phase = HOLDING; return false;
		case HOLDING:
			if (--wait) return false;
			rightButton(0); wait = 20; phase = PUTBACK; return false;
		case PUTBACK:
			if (--wait) return false;
			Check(gpItemPointer == nullptr, "nothing is in hand anymore");
			Check(merc->inv[slot].usItem == held, "the item is back in its slot");
			Check(merc->bActionPoints == 1, "putting it back is free");
			phase = SAVE; return false;
		case SAVE:
			before = std::to_string(merc->sGridNo); leftButton(8); wait = 60; phase = SAVED; return false;
		case SAVED:
			if (--wait) return false;
			Check(GCM->saveGameFiles()->exists(GetSaveGamePath(GetQuickSaveName())), "the quick save exists");
			std::cout << "TOUCH saved, gfSaveGame " << (int)gfSaveGame << std::endl;
			merc->bLife = 33; gfSaveGame = TRUE; leftButton(7); wait = 40; phase = ASKED; return false;
		case ASKED:
			if (--wait) return false;
			Check(guiCurrentScreen == MSG_BOX_SCREEN, "the player is asked before loading");
			PressKey(SDLK_Y); wait = 400; phase = LOADED; return false;
		case LOADED:
		{
			if (--wait) return false;
			Check(guiCurrentScreen == GAME_SCREEN, "back in the game");
			SOLDIERTYPE* m = nullptr; FOR_EACH_IN_TEAM(s, OUR_TEAM) if (!m && s->bInSector) m = s;
			Check(m && m->bLife != 33, "the quick save was loaded");
			return true;
		}
		default: return false;
	}
}

constexpr Test TESTS[] = {
	{ "touchbar", TouchBarStep },
	{ "touch", TouchStep },
	{ "maps", MapsStep },
	{ "load", LoadStep },
	{ "newgame", NewGameStep },
	{ "saveload", SaveLoadStep },
	{ "saveload-prelanding", SaveLoadPrelandingStep },
	{ "ubsave", UBSaveStep },
	{ "ubsave-refused", UBSaveRefusedStep },
	{ "mercleaves", MercLeavesStep },
	{ "firstbattle", FirstBattleStep },
	{ "world", WorldStep },
	{ "takesector", TakeSectorStep },
	{ "quietweek", QuietWeekStep },
	{ "alldown", AllDownStep },
};


[[noreturn]] void Finish(int const exitCode, ST::string const& result)
{
	std::cout << "SELFTEST " << result << std::endl;
	// Skip the regular shutdown, it is not part of the test
	std::_Exit(exitCode);
}


Test const& FindTest(char const* const name)
{
	for (auto const& test : TESTS)
	{
		if (ST::string(name) == test.name) return test;
	}
	throw std::runtime_error("unknown test");
}

}


void SelfTest::Update()
{
	static char const* const name = std::getenv("JA2_SELFTEST");
	if (!name || !*name) return;

	static int frames = 0;
	static bool started = false;
	try
	{
		if (!std::getenv("JA2_SELFTEST_ISOLATED"))
		{
			throw std::runtime_error("the tests overwrite savegames, please use tools/selftest.sh");
		}
		Test const& test = FindTest(name);
		if (++frames > MAX_FRAMES)
		{
			throw std::runtime_error(ST::format("not finished after {} frames, current screen is {}",
				MAX_FRAMES, static_cast<int>(guiCurrentScreen)).c_str());
		}
		if (!started)
		{
			if (guiCurrentScreen != MAINMENU_SCREEN) return;
			started = true;
			// Splash screen and intro alone take about 2400 frames
			frames = 0;
		}
		if (!test.step()) return;
	}
	catch (std::exception const& e)
	{
		Finish(1, ST::format("FAIL {}: {}", name, e.what()));
	}
	catch (...)
	{
		Finish(1, ST::format("FAIL {}: unknown exception", name));
	}
	Finish(0, ST::format("PASS {}", name));
}
