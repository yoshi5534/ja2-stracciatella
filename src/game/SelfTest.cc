#include "SelfTest.h"
#include "SelfTest_Attacks.h"
#include "SelfTest_BiggensBombs.h"
#include "SelfTest_BloodcatsBetty.h"
#include "SelfTest_Characters.h"
#include "SelfTest_Complex.h"
#include "SelfTest_CrashScene.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Dialogue.h"
#include "SelfTest_Economy.h"
#include "SelfTest_EMails.h"
#include "SelfTest_EndGame.h"
#include "SelfTest_Ending.h"
#include "SelfTest_Events.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Hiring.h"
#include "SelfTest_IMP.h"
#include "SelfTest_Items.h"
#include "SelfTest_JerryMap.h"
#include "SelfTest_LaptopQuest.h"
#include "SelfTest_MapSurvey.h"
#include "SelfTest_PowerPlant.h"
#include "SelfTest_Quotes.h"
#include "SelfTest_RaulSuicide.h"
#include "SelfTest_Recruit.h"
#include "SelfTest_Rules.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_Strength.h"
#include "SelfTest_Tex.h"
#include "SelfTest_Underground.h"
#include "SelfTest_UndergroundAttacks.h"
#include "SelfTest_World.h"

#include "AI.h"
#include "Arms_Dealer.h"
#include "Arms_Dealer_Init.h"
#include "Assignments.h"
#include "Auto_Resolve.h"
#include "BinaryProfileData.h"
#include "Campaign.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "DealerModel.h"
#include "Dialogue_Control.h"
#include "Directories.h"
#include "EMail.h"
#include "Facts.h"
#include "FileMan.h"
#include "GameInstance.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "Game_Init.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "GameSettings.h"
#include "Handle_Items.h"
#include "Handle_UI.h"
#include "History.h"
#include "Interface_Panels.h"
#include "Input.h"
#include "Intro.h"
#include "ItemModel.h"
#include "Items.h"
#include "JAScreens.h"
#include "LaptopSave.h"
#include "Logger.h"
#include "MainMenuScreen.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Map.h"
#include "Meanwhile.h"
#include "Merc_Contract.h"
#include "Merc_Hiring.h"
#include "MessageBoxScreen.h"
#include "NPC.h"
#include "Options_Screen.h"
#include "Overhead.h"
#include "Player_Command.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "Quests.h"
#include "RPCSmallFaceModel.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "SaveLoadScreen.h"
#include "ScreenIDs.h"
#include "SGPFile.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Find.h"
#include "Soldier_Profile.h"
#include "Strategic.h"
#include "Strategic_Movement.h"
#include "StrategicMap.h"
#include "Tactical_Save.h"
#include "UB_Campaign.h"
#include "UB_Companions.h"
#include "UB_EMail.h"
#include "UB_GameStart.h"
#include "UB_Items.h"
#include "UB_JerryMap.h"
#include "UB_Laptop.h"
#include "UB_MainQuest.h"
#include "UB_Mercs.h"
#include "UB_Morris.h"
#include "UB_QuestMails.h"
#include "UB_Quotes.h"
#include "UB_StrategicAI.h"
#include "UB_World.h"
#include "UnfinishedBusiness.h"
#include "VSurface.h"
#include "World_Items.h"
#include "WorldDef.h"

#include <string_theory/format>
#include <string_theory/iostream>
#include <string_theory/string>

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <memory>
#include <iostream>
#include <iterator>
#include <optional>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

extern BOOLEAN gfDoneWithSplashScreen;

using namespace SelfTest;

namespace
{

/** Limit for reaching the main menu, and again for most tests */
constexpr int MAX_FRAMES = 3000;
constexpr size_t NUM_UB_MAPS = 24;

struct Test
{
	char const* name;
	/** Called once per frame, starting in the main menu. Returns true when the
	 * test has passed and throws when it has failed. */
	bool (*step)();
	/** Limit for the test itself */
	int max_frames = MAX_FRAMES;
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

	// Every item on the maps must be defined: the world would not load the map otherwise.
	// The hook sees the items as stored, before the replacements of the map items.
	static std::vector<ST::string> undefinedItems;
	static ST::string currentMap;
	undefinedItems.clear();
	gOnMapItemRead = [](WORLDITEM const& wi)
	{
		auto const& replacements = GCM->getMapItemReplacements();
		auto const it = replacements.find(wi.o.usItem);
		auto const usItem = it == replacements.end() ? wi.o.usItem : it->second;
		if (usItem != 0 && !GCM->getItem(usItem, ItemSystem::nothrow))
		{
			undefinedItems.push_back(ST::format("{}: item #{}", currentMap, usItem));
		}
	};

	ST::string errors;
	for (auto const& path : maps)
	{
		auto const map = FileMan::getFileName(path);
		currentMap = map;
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
	gOnMapItemRead = nullptr;
	for (auto const& item : undefinedItems)
	{
		if (!errors.empty()) errors += "; ";
		errors += ST::format("undefined map item {}", item);
	}
	if (!errors.empty()) throw std::runtime_error(errors.c_str());
	return true;
}


/** The videos the intro screen played before the main menu */
std::vector<ST::string> g_bootVideos;


/** Called once per frame until the main menu */
void RecordBootVideo()
{
	if (guiCurrentScreen != INTRO_SCREEN) return;
	ST::string const video = IntroVideoPlaying();
	if (video.empty() || (!g_bootVideos.empty() && g_bootVideos.back() == video)) return;
	SLOGI("Self test: the start plays {}", video);
	g_bootVideos.push_back(video);
}


/** Unfinished Business plays no video at the start, like the original, Jagged
 * Alliance 2 its splash video. The Sirtech logo follows in both. */
bool BootStep()
{
	Check(gfDoneWithSplashScreen, "the intro screen of the start has shown the Sirtech logo");
	if (UB::IsActive())
	{
		Check(g_bootVideos.empty(), ST::format("Unfinished Business plays no video at the start, not {}",
			g_bootVideos.empty() ? ST::string() : g_bootVideos.front()));
	}
	else
	{
		Check(g_bootVideos == std::vector<ST::string>{ INTRODIR "/splashscreen.smk" },
			ST::format("Jagged Alliance 2 plays its splash video at the start, {} videos", g_bootVideos.size()));
	}
	return true;
}


/** Unfinished Business draws its own background in the main menu, a 16 bit
 * image of 640x480 pixels without the logo; Jagged Alliance 2 its own. In
 * touch mode a tap on "New Game" then leads to the options of a new game. */
bool MainMenuStep()
{
	// How long the options of a new game may take to come after the tap, in
	// real time
	constexpr UINT32 MAX_MS_FOR_NEW_GAME_OPTIONS = 5000;
	static UINT32 tapped_at = 0;
	if (tapped_at != 0)
	{
		Check(GetJA2Clock() - tapped_at < MAX_MS_FOR_NEW_GAME_OPTIONS, "a tap on New Game leads to the options of a new game");
		Check(guiCurrentScreen == MAINMENU_SCREEN || guiCurrentScreen == GAME_INIT_OPTIONS_SCREEN,
			ST::format("a tap on New Game leads to the options of a new game, not to screen {}", int(guiCurrentScreen)));
		return IsSettledIn(GAME_INIT_OPTIONS_SCREEN);
	}
	if (!IsSettledIn(MAINMENU_SCREEN)) return false;
	if (UB::IsActive())
	{
		Check(g_mainMenuBackground == UB::MAIN_MENU_BACKGROUND,
			ST::format("the main menu shows {}, not {}", UB::MAIN_MENU_BACKGROUND, g_mainMenuBackground));
		std::unique_ptr<SGPVSurface> const image(AddVideoSurfaceFromFile(UB::MAIN_MENU_BACKGROUND));
		Check(image->Width() == 640 && image->Height() == 480,
			ST::format("the background of the main menu has 640x480 pixels, not {}x{}", image->Width(), image->Height()));
	}
	else
	{
		Check(g_mainMenuBackground == LOADSCREENSDIR "/mainmenubackground.sti",
			ST::format("the main menu shows the background of Jagged Alliance 2, not {}", g_mainMenuBackground));
	}
	if (!IsTouchOnly()) return true;
	GUI_BUTTON* const new_game = MainMenuButton(MainMenuItem::NewGame);
	Check(new_game != nullptr, "the main menu has its button for a new game");
	TapButton(*new_game);
	tapped_at = std::max(GetJA2Clock(), 1u);
	return false;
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


/** The quest to destroy the missiles runs in Unfinished Business only. Jagged
 * Alliance 2 has no quest 23, no fact 422 and no state of Unfinished Business. */
void CheckMainQuest()
{
	if (UB::IsActive())
	{
		Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTINPROGRESS, "the quest to destroy the missiles is in progress");
		Check(GCM->getItem(UB::MORRIS_NOTE_ITEM, ItemSystem::nothrow), "item 336 is Morris' note");
		return;
	}
	Check(!GCM->getItem(UB::MORRIS_NOTE_ITEM, ItemSystem::nothrow), "Jagged Alliance 2 has no item 336");
	Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTNOTSTARTED, "Jagged Alliance 2 has not started quest 23");
	Check(gubFact[FACT_FAN_STOPPPED] == 0, "Jagged Alliance 2 has not set fact 422");
	Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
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
	if (!Land()) return false;
	CheckMainQuest();
	if (UB::IsActive())
	{
		Check(UB::LoadMainQuestState() == UB::MainQuestState{}, "the fan runs and nothing of the main quest has happened");
		Check(UB::WasSectorLiberated(UB::CRASH_SITE_SECTOR), "the crash site counts as liberated");
		Check(!UB::WasSectorLiberated(UB::COMPLEX_SECTOR), "the complex has not been liberated");
		Check(GetProfile(UB::MORRIS_PROFILE).sSector == UB::MISSILE_SECTOR, "Morris waits in L15-3");
		// No attack before 11:00 on the first day
		UB::AttackState const state = UB::LoadAttackState();
		Check(state.last_battle == 1860 && state.last_check == 1860,
			ST::format("the strategic AI starts at 1860, not {} and {}", state.last_battle, state.last_check));
		Check(UB::AttackTarget(UB::OwnedSectors()) == 0u, "the crash site would be attacked");
	}
	return true;
}


/** Items on a tile without items near the first merc, seen as a merc sees
 * what an enemy has dropped: the pile flashes */
GridNo FlashingPile()
{
	GridNo const from = FirstMerc().sGridNo;
	GridNo tile = NOWHERE;
	for (INT16 d = 1; d <= 5 && tile == NOWHERE; ++d)
	{
		for (GridNo const t : { from + d, from - d, from + d * WORLD_COLS, from - d * WORLD_COLS })
		{
			if (t < 0 || t >= WORLD_MAX || GetItemPool(t, 0)) continue;
			tile = t;
			break;
		}
	}
	Check(tile != NOWHERE, ST::format("there is a tile without items near the first merc on {}", from));
	OBJECTTYPE o;
	CreateItem(FIRSTAIDKIT, 100, &o);
	tile = GetWorldItem(AddItemToPool(tile, &o, INVISIBLE, 0, 0, -1)).sGridNo;
	Check(SetItemsVisibilityOn(tile, 0, INVISIBLE, TRUE), "the merc sees the first item");
	// More falls on the pile while it still flashes, as when a second
	// enemy dies there
	CreateItem(FIRSTAIDKIT, 100, &o);
	Check(GetWorldItem(AddItemToPool(tile, &o, INVISIBLE, 0, 0, -1)).sGridNo == tile, "the second item is on the pile");
	Check(SetItemsVisibilityOn(tile, 0, INVISIBLE, TRUE), "the merc sees the second item");
	return tile;
}


/** A pile of items flashes once, however often it was seen, and no longer
 * after it is gone: picked up, or left behind with the sector. Else the
 * locator kept the pile after it had been freed, and drew it in a later
 * sector (an assert in RenderTopmostFlashingItems). */
bool FlashItemsStep()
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
	if (!Land()) return false;

	UINT32 const before = CountFlashingItemPools();
	GridNo const tile = FlashingPile();
	Check(CountFlashingItemPools() == before + 1,
		ST::format("the pile seen twice flashes once, {} piles flash instead of {}", CountFlashingItemPools(), before + 1));
	while (ITEM_POOL const* const ip = GetItemPool(tile, 0)) RemoveItemFromPool(GetWorldItem(ip->iItemIndex));
	Check(CountFlashingItemPools() == before,
		ST::format("the pile taken away flashes no more, {} piles flash instead of {}", CountFlashingItemPools(), before));

	FlashingPile();
	// As on leaving the sector
	TrashWorldItems();
	Check(CountFlashingItemPools() == 0,
		ST::format("nothing flashes once the items of the sector are gone, {} piles flash", CountFlashingItemPools()));
	return true;
}


/** The profiles in a profile file of the game data */
BinaryProfileData ReadProfiles(ST::string const& file)
{
	return BinaryProfileData::deserialize(AutoSGPFile{ GCM->openGameResForReading(file) });
}


/** The kind and the internal name of a profile, as the data files give them */
void CheckCharacter(ProfileID const id, ST::string const& name, MercType const type)
{
	MercProfileInfo const& info = *GCM->getMercProfileInfo(id);
	Check(info.internalName == name, ST::format("profile {} is called {}, not {}", id, name, info.internalName));
	Check(info.mercType == type, ST::format("profile {} is of kind {}, not {}", id, static_cast<int>(type), static_cast<int>(info.mercType)));
	MercProfileInfo const* const by_name = GCM->getMercProfileInfoByName(name);
	Check(by_name && by_name->profileID == id, ST::format("the name {} stands for profile {}", name, id));
}


/** The data files that name characters give the slots that Unfinished Business
 * fills with characters of its own to these characters (stage 4a, task 2).
 * Without Unfinished Business the characters of Jagged Alliance 2 keep them. */
void CheckCharacterData()
{
	if (!UB::IsActive())
	{
		CheckCharacter(57, "MIGUEL", MercType::RPC);
		CheckCharacter(58, "CARLOS", MercType::RPC);
		CheckCharacter(61, "DEVIN", MercType::RPC);
		CheckCharacter(75, "QUEEN", MercType::NPC);
		Check(GCM->getDealer(ARMS_DEALER_DEVIN)->profileID == 61, "Devin is a dealer");
		Check(GCM->getDealer(ARMS_DEALER_PERKO)->profileID == 74, "Perko is a dealer");
		Check(GCM->getRPCSmallFaceOffsets(57) != nullptr, "Miguel has a small face");
		Check(GCM->listNpcPlacements().count(61) == 1, "Devin moves around Arulco");
		Check(GCM->listNpcPlacements().count(63) == 1, "Hamous moves around Arulco");
		return;
	}

	for (SelfTest::UBCharacter const& c : SelfTest::UB_CHARACTERS)
	{
		CheckCharacter(c.id, c.name, c.type);
	}
	// No dealer of Jagged Alliance 2 has become a character of Unfinished
	// Business. Betty and Raul are dealers there, Biggens and Morris are not.
	for (DealerModel const* const dealer : GCM->getDealers())
	{
		ProfileID const id = dealer->profileID;
		bool const ub_character = std::any_of(std::begin(SelfTest::UB_CHARACTERS), std::end(SelfTest::UB_CHARACTERS),
			[id](SelfTest::UBCharacter const& c) { return c.id == id; });
		Check(!ub_character || id == 73 || id == 74,
			ST::format("dealer {} is not {}", static_cast<int>(dealer->dealerID), GCM->getMercProfileInfo(id)->internalName));
	}
	Check(GCM->getDealer(ARMS_DEALER_DEVIN)->profileID == 73, "Betty is the dealer in the slot of Devin");
	Check(GCM->getDealer(ARMS_DEALER_PERKO)->profileID == 74, "Raul is the dealer in the slot of Perko");
	// The faces of the characters for the small portrait, as in the original
	Check(GCM->getRPCSmallFaceOffsets(57) == nullptr, "the I.M.P. slot 57 has no small face of an RPC");
	RPCSmallFaceModel const* const gaston = GCM->getRPCSmallFaceOffsets(58);
	Check(gaston && gaston->bEyesX == 13 && gaston->bEyesY == 5 && gaston->bMouthX == 10 && gaston->bMouthY == 25,
		"Gaston has his small face");
	RPCSmallFaceModel const* const jerry = GCM->getRPCSmallFaceOffsets(76);
	Check(jerry && jerry->bEyesX == 9 && jerry->bEyesY == 3 && jerry->bMouthX == 8 && jerry->bMouthY == 25,
		"Jerry has his small face");
	// Devin and Hamous do not move around in Unfinished Business
	Check(GCM->listNpcPlacements().count(61) == 0, "Biggens has no places to move around");
	Check(GCM->listNpcPlacements().count(63) == 0, "profile 63 has no places to move around");
}


/** Unfinished Business reads its profiles from ja25prof.dat, Jagged Alliance 2
 * from prof.dat. Slot 58 has another merc in each, and Morris (75) waits in
 * L15-3 in the profile of Unfinished Business. The names of the mercs come
 * from the data files, not from this test. The internal names and kinds of the
 * characters are those of the mod (CheckCharacterData). */
bool ProfilesStep()
{
	LoadMercProfiles();
	// Every item in the profiles exists, the original ones of Unfinished
	// Business as well
	for (ProfileID id = 0; id < NUM_PROFILES; ++id)
	{
		for (UINT16 const item : GetProfile(id).inv)
		{
			Check(item == NOTHING || GCM->getItem(item, ItemSystem::nothrow),
				ST::format("item {} of profile {} exists", item, id));
		}
	}
	ProfileID const slot = 58;
	ST::string const name = GetProfile(slot).zName;
	ST::string const ja2_name = ReadProfiles(BINARYDATADIR "/prof.dat").getProfile(slot)->zName;
	if (UB::IsActive())
	{
		ST::string const ub_name = ReadProfiles(BINARYDATADIR "/ja25prof.dat").getProfile(slot)->zName;
		Check(!ub_name.empty() && ub_name != ja2_name, "ja25prof.dat has another merc in slot 58 than prof.dat");
		Check(name == ub_name, ST::format("profile 58 is the merc of ja25prof.dat, not {}", name));
		SGPSector const& sector = GetProfile(UB::MORRIS_PROFILE).sSector;
		Check(sector == UB::MISSILE_SECTOR, ST::format("the profile of Morris has L15-3, not {}", sector));
		// Item 43 is the Barrett of Unfinished Business, not the claws of a creature
		MERCPROFILESTRUCT const& morris = GetProfile(UB::MORRIS_PROFILE);
		Check(std::find(std::begin(morris.inv), std::end(morris.inv), 43) != std::end(morris.inv) &&
			GCM->getItem(43)->getItemClass() == IC_GUN, "Morris carries the gun 43");
		// His note comes from the profile, once, so the game gives him no second one
		int notes = 0;
		for (size_t i = 0; i < std::size(morris.inv); ++i)
		{
			if (morris.inv[i] == UB::MORRIS_NOTE_ITEM) notes += morris.bInvNumber[i];
		}
		Check(notes == 1, ST::format("the profile of Morris has one note, not {}", notes));
	}
	else
	{
		Check(name == ja2_name, ST::format("profile 58 is the merc of prof.dat, not {}", name));
	}
	CheckCharacterData();
	return true;
}


/** Code and second code of every record in the history */
std::vector<std::pair<UINT8, UINT8>> HistoryRecords()
{
	AutoSGPFile f(GCM->tempFiles()->openForReading(HISTORY_DATA_FILE));
	std::vector<std::pair<UINT8, UINT8>> records;
	// Code, second code, date, sector x, y, z and a byte of padding
	BYTE record[12];
	for (auto left = f->size(); left >= sizeof(record); left -= sizeof(record))
	{
		f->read(record, sizeof(record));
		records.emplace_back(record[0], record[1]);
	}
	return records;
}


/** The history shows the start and the end of the quest to destroy the
 * missiles. Unfinished Business has the texts of its quests in quests25.edt,
 * its quests.edt ends before quest 23 like that of Jagged Alliance 2 (decision
 * 9 of stage 3c). Jagged Alliance 2 still takes the texts of its last quest,
 * the one to free Shank, from quests.edt. */
bool HistoryStep()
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
	if (!Land()) return false;
	SGPSector const nowhere(-1, -1);
	UINT8 const quest = UB::IsActive() ? QUEST_DESTROY_MISSLES : QUEST_FREE_SHANK;
	// Unfinished Business has started its quest already
	if (!UB::IsActive()) StartQuest(quest, nowhere);
	EndQuest(quest, nowhere);

	int quest_records = 0;
	for (auto const& [code, second_code] : HistoryRecords())
	{
		// Every record of the page, not only those of the quest
		ST::string const text = GetHistoryText(code, second_code);
		if (second_code != quest || (code != HISTORY_QUEST_STARTED && code != HISTORY_QUEST_FINISHED)) continue;
		++quest_records;
		Check(!text.empty(), ST::format("the history has a text for record {} of quest {}", code, quest));
		if (UB::IsActive()) continue;
		// 80 characters per line, two lines per quest
		UINT32 const line = quest * 2 + (code == HISTORY_QUEST_FINISHED ? 1 : 0);
		Check(text == GCM->loadEncryptedString(BINARYDATADIR "/quests.edt", 80 * line, 80),
			ST::format("the text for record {} of quest {} comes from quests.edt", code, quest));
	}
	Check(quest_records == 2, ST::format("the history has the start and the end of quest {}, not {} records", quest, quest_records));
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


/** Save the running game as if it came from another version of Unfinished Business. */
void SaveWithVersion(ST::string const& name, int32_t const version)
{
	int32_t const current = g_gameStates.Get<int32_t>("ub.version");
	g_gameStates.Set("ub.version", version);
	bool const saved = SaveGame(name, name);
	g_gameStates.Set("ub.version", current);
	Check(saved, "the game can be saved");
}


/** Saves of older and newer versions of Unfinished Business are refused and don't harm the game. */
void CheckOtherVersionsRefused()
{
	SaveWithVersion("outdated", UB::OLDEST_READABLE_STATE_VERSION - 1);
	CheckRefused("outdated", "This game was saved with an older version of Unfinished Business and cannot be loaded anymore.");
	SaveWithVersion("newer", UB::STATE_VERSION + 1);
	CheckRefused("newer", "This game was saved with a newer version of Unfinished Business and cannot be loaded.");
}


/** The game goes on after a round trip through a savegame. Savegames of Jagged
 * Alliance 2 are refused on every way to load them and don't harm the game. So
 * are those of other versions of Unfinished Business. */
bool SaveLoadStep()
{
	SGPSector const I13(13, 9);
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
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			CheckAutomaticSaves();
			{
				// Something to compare after loading
				UB::MainQuestState quest;
				quest.passage = UB::FanPassage::Stopped;
				quest.fan_was_stopped = true;
				quest.turns = 3;
				quest.flags = UB::MQF_MONEY_IN_H9_PLACED | UB::MQF_MOVED_ENEMIES_IN_COMPLEX;
				quest.note = UB::MorrisNote::Finished;
				UB::SaveMainQuestState(quest);
				// Taken and lost again, it stays liberated. I13 has no enemies.
				UB::SetSectorOwned(I13, true);
				UB::SetSectorOwned(I13, false);
			}
			Check(SaveGame("selftest", "selftest"), "the game can be saved");
			expected = DescribeGame();
			g_gameStates.Set(UNSAVED, true);
			LoadSavedGame("selftest");
			// The load screen does the same at the end
			UnPauseGame();
			Check(guiScreenToGotoAfterLoadingSavedGame == GAME_SCREEN, "the saved game continues in tactical");
			EnterTacticalScreen();
			SELFTEST_PHASE(LOADED);
			return false;

		case LOADED:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckArrival();
			Check(DescribeGame() == expected, ST::format("the loaded game is {}, not {}", expected, DescribeGame()));
			CheckMainQuest();
			Check(UB::WasSectorLiberated(I13), "I13 is liberated after loading");

			CheckRefused(GivenSave(), "This game was saved in Jagged Alliance 2 and cannot be loaded in Unfinished Business.");
			CheckOtherVersionsRefused();

			// The same savegame again, the way a player loads it. The name of the quick
			// save doesn't say what is in the file.
			WriteSave(GetQuickSaveName(), ReadSave(GivenSave()));
			SELFTEST_PHASE(QUICK_LOAD);
			return false;
		}

		case QUICK_LOAD:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			// Quick load finds nothing while this is set, as it is at the start of the program
			gfSaveGame = FALSE;
			PressKey(SDLK_L, SDL_KMOD_ALT);
			SELFTEST_PHASE(QUICK_LOAD_REFUSED);
			return false;

		case QUICK_LOAD_REFUSED:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			PressKey(SDLK_RETURN);
			SELFTEST_PHASE(LOAD_SCREEN);
			return false;

		case LOAD_SCREEN:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckArrival();
			Check(DescribeGame() == expected, "the game is unchanged after a refused quick load");
			// The load screen selects this one
			gGameSettings.sCurrentSavedGameName = GetQuickSaveName();
			PressKey(SDLK_L, SDL_KMOD_CTRL);
			SELFTEST_PHASE(LOAD_SCREEN_REFUSED);
			return false;

		case LOAD_SCREEN_REFUSED:
			if (guiCurrentScreen == MSG_BOX_SCREEN)
			{
				if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
				Check(gMsgBox.usFlags == MSG_BOX_FLAG_OK, "the player is told, not asked");
				PressKey(SDLK_RETURN);
				SELFTEST_PHASE(LEAVING);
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
			SELFTEST_PHASE(BACK);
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
			// Jerry would greet the squad while the test saves
			SkipJerrysMapTalk();
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(SAVE);
			return false;

		case SAVE:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			PressKey(SDLK_S, SDL_KMOD_ALT);
			SELFTEST_PHASE(LOAD);
			return false;

		case LOAD:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			g_gameStates.Set(UNSAVED, true);
			// Quick load finds nothing while this is set, as it is at the start of the program
			gfSaveGame = FALSE;
			PressKey(SDLK_L, SDL_KMOD_ALT);
			SELFTEST_PHASE(LOADED);
			return false;

		case LOADED:
			if (g_gameStates.HasKey(UNSAVED) || !IsSettledIn(MAP_SCREEN)) return false;
			HireMercs(NUM_HIRED / 2, NUM_HIRED);
			// A merc is hired before he has a face. A line for a gun he
			// brings along would lock the pause on the map for good.
			Check(DialogueQueueIsEmpty() && !PauseStateLocked(), "the mercs hired on the map have nothing to say yet");
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			return Land();
	}
	return false;
}


/** The intro screen is neither shown nor on its way. */
void CheckNoIntro(ST::string const& when)
{
	Check(guiCurrentScreen != INTRO_SCREEN && guiPendingScreen != INTRO_SCREEN,
		ST::format("no intro screen comes {}", when));
}


/** The video of the helicopter crash plays at the first time compression,
 * before the squad enters H7. Not at the next one, and not after loading a
 * game in which it has played. Only with Unfinished Business. */
bool HeliCrashStep()
{
	// Frames of time compression in which no intro must come
	constexpr int COMPRESSED_FRAMES = 60;
	// As many as Jerry takes, so that SPACE starts the flight as it does for
	// a player
	constexpr int SQUAD = 6;
	static enum { START, LANDING, MAP, COMPRESSING, LOADED, LOADED_MAP, LOADED_COMPRESSING } phase = START;
	static int frames = 0;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			Check(GCM->doesGameResExists(UB::HeliCrashVideo()), ST::format("the test data has {}", UB::HeliCrashVideo()));
			StartNewGame();
			HireMercs(0, SQUAD);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land(HeliCrashVideo::TestClip, SQUAD)) return false;
			Check(SaveGame("helicrash", "helicrash"), "the game can be saved after the landing");
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
		case LOADED_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			SetGameTimeCompressionLevel(TIME_COMPRESS_5MINS);
			frames = 0;
			if (phase == MAP) SELFTEST_PHASE(COMPRESSING);
			else SELFTEST_PHASE(LOADED_COMPRESSING);
			return false;

		case COMPRESSING:
		case LOADED_COMPRESSING:
		{
			bool const loaded = phase == LOADED_COMPRESSING;
			ST::string const when = loaded ? "at a time compression after loading" : "at the second time compression";
			CheckNoIntro(when);
			if (++frames < COMPRESSED_FRAMES) return false;
			Check(guiCurrentScreen == MAP_SCREEN, ST::format("the map stays open {}", when));
			SetGameTimeCompressionLevel(TIME_COMPRESS_X1);
			if (loaded) return true;
			LoadSavedGame("helicrash");
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(LOADED);
			return false;
		}

		case LOADED:
			CheckNoIntro("after loading");
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckArrival(SQUAD);
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(LOADED_MAP);
			return false;
	}
	return false;
}


/** Forget the Unfinished Business state, but the version if asked to keep it. */
static void ForgetUBState(bool const keep_version)
{
	StateTable const all = g_gameStates.GetAll();
	g_gameStates.Clear();
	for (auto const& [key, value] : all)
	{
		if (key.starts_with("ub.") && !(keep_version && key == UB::STATE_VERSION_KEY)) continue;
		g_gameStates.Set(key, value);
	}
}


/** The two scripts have the same records, whatever was said */
static bool SameRecords(NPCQuoteInfo const* const a, NPCQuoteInfo const* const b)
{
	for (UINT8 i = 0; i != NUM_NPC_QUOTE_RECORDS; ++i)
	{
		NPCQuoteInfo const& x = a[i];
		NPCQuoteInfo const& y = b[i];
		if ((x.fFlags & ~QUOTE_FLAG_SAID) != (y.fFlags & ~QUOTE_FLAG_SAID) ||
			x.sRequiredItem != y.sRequiredItem || x.usFactMustBeTrue != y.usFactMustBeTrue ||
			x.usFactMustBeFalse != y.usFactMustBeFalse || x.ubQuest != y.ubQuest ||
			x.ubApproachRequired != y.ubApproachRequired || x.ubQuoteNum != y.ubQuoteNum ||
			x.ubNumQuotes != y.ubNumQuotes || x.ubStartQuest != y.ubStartQuest ||
			x.ubEndQuest != y.ubEndQuest || x.ubTriggerNPC != y.ubTriggerNPC ||
			x.ubTriggerNPCRec != y.ubTriggerNPCRec || x.usSetFactTrue != y.usSetFactTrue ||
			x.usGoToGridno != y.usGoToGridno || x.sActionData != y.sActionData)
		{
			return false;
		}
	}
	return true;
}


/** Refreshing the scripts keeps the own script of a recruited character apart
 * from the script he follows on the team. When he turns back into a
 * civilian, he has his own script again, with what he said before. */
static void CheckRecruitedScriptsRefreshed()
{
	static constexpr UINT8 SAID = 3;
	SOLDIERCREATE_STRUCT c{};
	c.bTeam            = CIV_TEAM;
	c.ubProfile        = UB::BIGGENS;
	c.sSector          = gWorldSector;
	c.sInsertionGridNo = FirstMerc().sGridNo;
	SOLDIERTYPE* const civ = TacticalCreateSoldier(c);
	Check(civ != nullptr, "Biggens can be created");
	AddSoldierToSector(civ);

	NPCQuoteInfo const* const own = GCM->getScriptRecords(UB::BIGGENS);
	Check(SameRecords(CurrentNPCScript(UB::BIGGENS), own), "Biggens has his own script");
	SetQuoteRecordAsUsed(UB::BIGGENS, SAID);
	Check(RecruitRPC(UB::BIGGENS), "Biggens can be recruited");
	NPCQuoteInfo const* const recruited = GCM->getScriptRecords(UB::BIGGENS);
	Check(!SameRecords(own, recruited), "Biggens has another script on the team");
	Check(SameRecords(CurrentNPCScript(UB::BIGGENS), recruited), "Biggens follows the script of the team");

	UB::MigrateLoadedState(UB::STATE_VERSION - 1);
	Check(SameRecords(CurrentNPCScript(UB::BIGGENS), recruited), "the refreshed Biggens follows the script of the team");

	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(UB::BIGGENS);
	Check(s != nullptr, "Biggens is on the team");
	ChangeSoldierTeam(s, CIV_TEAM);
	Check(SameRecords(CurrentNPCScript(UB::BIGGENS), own), "Biggens has his own script again as a civilian");
	Check(HasNpcSaidQuoteBefore(UB::BIGGENS, SAID), "Biggens' own script keeps what he said");
}


/** Forget the mails and the keys of the mails of the fixed laptop, which a
 * save of version 12 doesn't have */
static void ForgetMailsOfFixedLaptop()
{
	ShutDownEmailList();
	StateTable const all = g_gameStates.GetAll();
	g_gameStates.Clear();
	for (auto const& [key, value] : all)
	{
		if (key == "ub.laptop.quest_end" || key == "ub.laptop.gifts" || key.starts_with("ub.mail.")) continue;
		g_gameStates.Set(key, value);
	}
}



static int CountMailsOf(UB::MailText const& text, UINT8 const sender)
{
	int n = 0;
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		if (m->usOffset == text.offset && m->usLength == text.length && m->ubSender == sender) ++n;
	}
	return n;
}


/** Each mail of the fixed laptop has come once, with I12 entered Miguel's
 * mail on it as well, and the gifts and Enrico's understanding are due */
static void CheckMailsOfFixedLaptop(bool const i12, ST::string const& when)
{
	struct Mail { UB::MailText text; UINT8 sender; };
	std::vector<Mail> const mails = {
		{ UB::MAIL_PILOT_MISSING,    MAIL_ENRICO },
		{ UB::MAIL_MAKE_CONTACT,     MAIL_ENRICO },
		{ UB::MAIL_AIM_PROMOTION_1,  AIM_SITE },
		{ UB::MAIL_MERC_PROMOTION_1, SPECK_FROM_MERC },
		{ UB::MAIL_AIM_PROMOTION_2,  AIM_SITE },
		{ UB::MAIL_MIGUEL_HELLO,     UB::MAIL_SENDER_MIGUEL },
	};
	for (Mail const& m : mails)
	{
		Check(CountMailsOf(m.text, m.sender) == 1, ST::format("the mail at {} has come once {}, {} times",
			m.text.offset, when, CountMailsOf(m.text, m.sender)));
	}
	Check(CountMailsOf(UB::MAIL_MANUEL, MAIL_ENRICO) == 0, "no mail on Manuel comes without him " + when);
	Check(CountMailsOf(UB::MAIL_MIGUEL_SORRY, UB::MAIL_SENDER_MIGUEL) == (i12 ? 1 : 0),
		ST::format("Miguel is sorry {} {}", i12 ? "once" : "not", when));
	Check(UB::HaveAimAndMercGifts(), "A.I.M. and M.E.R.C. give gifts " + when);
	Check(g_gameStates.HasKey("ub.mail.understanding_due") && g_gameStates.Get<bool>("ub.mail.understanding_due"),
		"Enrico's understanding is due " + when);
}


static UINT8 StockOfBetty(UINT16 const item)
{
	return gArmsDealersInventory[ARMS_DEALER_BETTY][item].ubTotalItems;
}


/** A save of version 11 (stage 5a) after the landing, which knew nothing
 * of the broken laptop, loads with it broken and Jerry's talk over. A merc
 * who carries the transmitter already has it in the laptop, and the mails of
 * the fixed laptop come. */
static void CheckLaptopOfLandedSaveMigrated()
{
	// Version 11 neither broke the laptop nor talked
	gubQuest[QUEST_FIX_LAPTOP] = QUESTNOTSTARTED;
	ForgetUBState(true);
	SaveWithVersion("migration-laptop", 11);
	LoadSavedGame("migration-laptop");
	Check(UB::IsLaptopBroken() && gubQuest[QUEST_FIX_LAPTOP] == QUESTINPROGRESS,
		"the laptop of a save of version 11 after the landing is broken, quest 24 runs");
	Check(UB::GetJerryTalk() == UB::JerryTalk::Done, "Jerry's talk at the crash site is over");
	Check(!UB::IsCrashSceneRunning(), "nobody lies on the ground");
	Check(!UB::IsJerryMapTalkDue(), "Jerry doesn't talk on the map any more");
	Check(!UB::HasLaptopFixedQuoteCome(), "the quote about the fixed laptop is still to come");

	gubQuest[QUEST_FIX_LAPTOP] = QUESTNOTSTARTED;
	OBJECTTYPE o;
	CreateItem(UB::LAPTOP_TRANSMITTER, 100, &o);
	Check(AutoPlaceObject(&FirstMerc(), &o, FALSE), "a merc can carry the transmitter");
	ProfileID const carrier = FirstMerc().ubProfile;
	ForgetUBState(true);
	SaveWithVersion("migration-transmitter", 11);
	LoadSavedGame("migration-transmitter");
	Check(!UB::IsLaptopBroken() && gubQuest[QUEST_FIX_LAPTOP] == QUESTDONE,
		"the transmitter the player has bought is in the laptop, quest 24 is done");
	Check(UB::HasLaptopFixedQuoteCome(), "nobody says that the laptop works now");
	SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(carrier);
	Check(s && FindObj(s, UB::LAPTOP_TRANSMITTER) != NO_SLOT, "the merc keeps the transmitter");
	CheckMailsOfFixedLaptop(false, "for a save of version 11 with the transmitter");
}


/** A save of version 12 (stage 5b) gets what follows quest 24 and the
 * death of Betty's bloodcats, once, if the player has done them already:
 * the mails of the fixed laptop, with the mails on the sectors entered
 * before, and fact 420 with Betty's goods. One with the laptop still
 * broken gets nothing. */
static void CheckSaveOfVersion12Migrated()
{
	SGPSector const I10(10, 9);
	SGPSector const I12(12, 9);
	SetSectorFlag(I12, SF_HAS_ENTERED_TACTICAL);

	// The laptop is still broken
	gubQuest[QUEST_FIX_LAPTOP] = QUESTINPROGRESS;
	ForgetMailsOfFixedLaptop();
	SaveWithVersion("migration-broken", 12);
	LoadSavedGame("migration-broken");
	Check(UB::IsLaptopBroken(), "the laptop of a save of version 12 stays broken");
	Check(CountMails() == 0, ST::format("no mail comes to a save of version 12 with the broken laptop, {} came", CountMails()));
	Check(!UB::HaveAimAndMercGifts(), "A.I.M. and M.E.R.C. give no gifts with the broken laptop");

	// The player has bought the transmitter in stage 5b
	gubQuest[QUEST_FIX_LAPTOP] = QUESTDONE;
	ForgetMailsOfFixedLaptop();
	SaveWithVersion("migration-fixed", 12);
	LoadSavedGame("migration-fixed");
	CheckMailsOfFixedLaptop(true, "for a save of version 12 with the fixed laptop");
	int const mails = CountMails();
	Check(mails == 7, ST::format("the seven mails of the fixed laptop come and no other, {} came", mails));
	Check(SaveGame("migration-fixed-again", "migration-fixed-again"), "the game can be saved");
	LoadSavedGame("migration-fixed-again");
	Check(CountMails() == mails, ST::format("loading the game again brings no mail, {} came", CountMails() - mails));
	SaveWithVersion("migration-fixed-again", 12);
	LoadSavedGame("migration-fixed-again");
	Check(CountMails() == mails, ST::format("the step to version 13 again brings no mail, {} came", CountMails() - mails));

	// Betty's bloodcats live
	SECTORINFO& i10 = SectorInfo[I10.AsByte()];
	INT8 const cats = i10.bBloodCats;
	SetSectorFlag(I10, SF_HAS_ENTERED_TACTICAL);
	i10.bBloodCats = 3;
	SetFactFalse(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS);
	gArmsDealersInventory[ARMS_DEALER_BETTY][FIRSTAIDKIT] = DEALER_ITEM_HEADER{};
	gArmsDealersInventory[ARMS_DEALER_BETTY][MEDICKIT] = DEALER_ITEM_HEADER{};
	SaveWithVersion("migration-bloodcats", 12);
	LoadSavedGame("migration-bloodcats");
	Check(!CheckFact(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS, 0), "Betty's bloodcats live in a save of version 12 with bloodcats in I10");
	Check(StockOfBetty(FIRSTAIDKIT) == 0 && StockOfBetty(MEDICKIT) == 0, "Betty has no first aid kits and no medikits while her bloodcats live");

	// The squad has killed them in stage 5b
	SectorInfo[I10.AsByte()].bBloodCats = 0;
	SaveWithVersion("migration-bloodcats", 12);
	LoadSavedGame("migration-bloodcats");
	Check(CheckFact(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS, 0), "a save of version 12 with Betty's bloodcats dead has fact 420");
	Check(StockOfBetty(FIRSTAIDKIT) > 0 && StockOfBetty(MEDICKIT) > 0,
		ST::format("Betty has first aid kits and medikits, {} and {}", StockOfBetty(FIRSTAIDKIT), StockOfBetty(MEDICKIT)));
	SectorInfo[I10.AsByte()].bBloodCats = cats;
	ReSetSectorFlag(I10, SF_HAS_ENTERED_TACTICAL);
	ReSetSectorFlag(I12, SF_HAS_ENTERED_TACTICAL);
}


/** Forget one key of the game states, which a save of an older version
 * doesn't have */
static void ForgetUBKey(char const* const forgotten)
{
	StateTable const all = g_gameStates.GetAll();
	g_gameStates.Clear();
	for (auto const& [key, value] : all)
	{
		if (key != forgotten) g_gameStates.Set(key, value);
	}
}


static constexpr char PLACED_KEY[] = "ub.npc.placed";

/** Has the character been put on the map, by ub.npc.placed? */
static bool IsPlaced(UINT8 const bit)
{
	return g_gameStates.HasKey(PLACED_KEY) && g_gameStates.Get<int32_t>(PLACED_KEY) & bit;
}


/** A save of version 13 (stage 5c) that has entered H10 but not I9 has
 * Manuel in H10 and counts him as placed, also after another step to
 * version 14. One that has entered I9 keeps him in I9. */
static void CheckManuelOfVersion13Migrated()
{
	SGPSector const H10(10, MAP_ROW_H);
	SGPSector const I9(9, MAP_ROW_I);
	MERCPROFILESTRUCT& manuel = GetProfile(UB::MANUEL);
	SGPSector const data_sector = manuel.sSector;
	Check(data_sector == I9, ST::format("the data put Manuel in I9, not {}", data_sector.AsShortString()));

	SetSectorFlag(H10, SF_HAS_ENTERED_TACTICAL);
	ForgetUBKey(PLACED_KEY);
	SaveWithVersion("migration-manuel", 13);
	LoadSavedGame("migration-manuel");
	Check(manuel.sSector == H10 && IsPlaced(UB::PLACED_MANUEL),
		ST::format("a save of version 13 that has only entered H10 has Manuel placed in H10, not {}", manuel.sSector.AsShortString()));
	SaveWithVersion("migration-manuel", 13);
	LoadSavedGame("migration-manuel");
	Check(manuel.sSector == H10, "the step to version 14 again leaves Manuel in H10");

	SetSectorFlag(I9, SF_HAS_ENTERED_TACTICAL);
	manuel.sSector = data_sector;
	ForgetUBKey(PLACED_KEY);
	SaveWithVersion("migration-manuel", 13);
	LoadSavedGame("migration-manuel");
	Check(manuel.sSector == I9 && IsPlaced(UB::PLACED_MANUEL),
		ST::format("a save of version 13 that has entered I9 has Manuel placed in I9, not {}", manuel.sSector.AsShortString()));
	ReSetSectorFlag(H10, SF_HAS_ENTERED_TACTICAL);
	ReSetSectorFlag(I9, SF_HAS_ENTERED_TACTICAL);
}


/** A save of version 13 (stage 5c) in which Biggens has joined without a
 * fee gets fact 421 without a booking, fact 423 only with the fan stopped
 * while he is on the team. One in which he has never joined gets neither.
 * Biggens stands at the crash site as a civilian whom the player has
 * recruited before, as CheckRecruitedScriptsRefreshed() left him. */
static void CheckBiggensOfVersion13Migrated()
{
	MERCPROFILESTRUCT& biggens = GetProfile(UB::BIGGENS);
	auto const forget_facts = [] {
		SetFactFalse(FACT_BIGGENS_IS_ON_TEAM);
		SetFactFalse(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED);
	};
	INT32 const balance = LaptopSaveInfo.iCurrentBalance;
	UINT32 const finances = SelfTest::FinanceFileSize();

	biggens.ubMiscFlags &= ~PROFILE_MISC_FLAG_RECRUITED;
	forget_facts();
	SetFactTrue(FACT_FAN_STOPPPED);
	SaveWithVersion("migration-biggens", 13);
	LoadSavedGame("migration-biggens");
	Check(!CheckFact(FACT_BIGGENS_IS_ON_TEAM, 0) && !CheckFact(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED, 0),
		"a save of version 13 without Biggens recruited has neither fact 421 nor 423");
	biggens.ubMiscFlags |= PROFILE_MISC_FLAG_RECRUITED;

	Check(RecruitRPC(UB::BIGGENS), "Biggens can be recruited again");
	EmptyDialogueQueue();
	for (bool const fan_stopped : { false, true })
	{
		forget_facts();
		if (fan_stopped) SetFactTrue(FACT_FAN_STOPPPED); else SetFactFalse(FACT_FAN_STOPPPED);
		SaveWithVersion("migration-biggens", 13);
		LoadSavedGame("migration-biggens");
		Check(CheckFact(FACT_BIGGENS_IS_ON_TEAM, 0), "a save of version 13 with Biggens recruited has fact 421");
		Check(CheckFact(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED, 0) == fan_stopped,
			ST::format("with Biggens on the team and the fan {}, fact 423 is {}", fan_stopped ? "stopped" : "running", fan_stopped));
		Check(LaptopSaveInfo.iCurrentBalance == balance && SelfTest::FinanceRecordsSince(finances).empty(),
			ST::format("nobody pays Biggens' fee, the balance is {}, not {}", balance, LaptopSaveInfo.iCurrentBalance));
	}
	SetFactFalse(FACT_FAN_STOPPPED);
}


/** Tex's profile has the sector and ub.npc.placed his bit */
static void CheckTexOfVersion13Migrated(SGPSector const& sector, ST::string const& when)
{
	SGPSector const& tex = GetProfile(UB::TEX).sSector;
	Check(tex == sector && IsPlaced(UB::PLACED_TEX), ST::format("Tex is placed in {} {}, not in {}",
		sector.AsShortString(), when, tex.AsShortString()));
}


/** The delayed quotes of event 80 still to come */
static int DelayedQuotesToCome()
{
	int n = 0;
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID == EVENT_UB_DELAYED_MERC_QUOTE) ++n;
	}
	return n;
}


static UINT32 StateBits(char const* const key)
{
	return g_gameStates.HasKey(key) ? static_cast<UINT32>(g_gameStates.Get<int32_t>(key)) : 0;
}


static constexpr char QUOTE_SECTORS_KEY[] = "ub.quotes.sectors";
static constexpr char QUOTE_GUNS_KEY[] = "ub.quotes.guns";
static constexpr char MORRIS_SAY_HI_KEY[] = "ub.morris.say_hi";
/** The flags of the quotes that MigrateTo15 may set */
static constexpr UINT32 QUOTE_FLAGS = UB::MQF_BIGGENS_EXPLAINED_FAN | UB::MQF_FORTIFIED_DOOR_SEEN |
	UB::MQF_COMPLEX_TOP_CLEARED | UB::MQF_SAID_QUOTE_105 | UB::MQF_FAN_SEEN | UB::MQF_GATE_QUOTE_SAID;

static bool HasMorrisMetTheSquad()
{
	return GetProfile(UB::MORRIS_PROFILE).ubMiscFlags2 & PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE;
}


/** The quotes the mercs have said since the test began to listen */
static std::vector<std::pair<UINT8, UINT16>> gMigrationQuotes;

static void RecordMigrationQuote(UINT8 const character, UINT16 const quote)
{
	gMigrationQuotes.emplace_back(character, quote);
}


/** A save of version 14 (stage 5d) has what the squad is past as said,
 * also after saving and loading it again and after another step to
 * version 15: the quotes of the sectors entered, which an entry doesn't
 * bring again, quote 105, the fan, the gate, the fortified door, the dead
 * enemies in K15, Morris' greeting and the new guns a merc carries. One
 * that is past none of it has all of it to come. */
static void CheckQuotesOfVersion14Migrated()
{
	SGPSector const H9(9, MAP_ROW_H);
	SGPSector const H10(10, MAP_ROW_H);
	SGPSector const I9(9, MAP_ROW_I);
	SGPSector const J13 = UB::POWER_PLANT_SECTOR;
	SGPSector const J14_1 = UB::TUNNEL_SECTOR;
	SGPSector const K15_1 = UB::COMPLEX_SECTOR;
	SGPSector const K15 = UB::COMPLEX_TOP_SECTOR;
	SGPSector const L15_3 = UB::MISSILE_SECTOR;
	StateTable const states = g_gameStates.GetAll();
	MERCPROFILESTRUCT& morris = GetProfile(UB::MORRIS_PROFILE);
	INT8 const morris_status = morris.bMercStatus;

	// As a save of version 14 has it, past nothing
	auto const forget = [&] {
		for (SGPSector const& sector : { H9, H10, I9, J13, J14_1, K15_1, L15_3 }) ReSetSectorFlag(sector, SF_HAS_ENTERED_TACTICAL);
		for (char const* const key : { QUOTE_SECTORS_KEY, QUOTE_GUNS_KEY, MORRIS_SAY_HI_KEY, "ub.liberated", "ub.owned_sectors" }) ForgetUBKey(key);
		UB::SaveMainQuestState(UB::MainQuestState{});
		SetFactFalse(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING);
		morris.ubMiscFlags2 &= ~PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE;
		morris.bMercStatus = morris_status;
	};
	auto const migrate = [](ST::string const& name) {
		SaveWithVersion(name, 14);
		LoadSavedGame(name);
	};
	auto const flags = [] { return UB::LoadMainQuestState().flags & QUOTE_FLAGS; };

	// Past nothing
	forget();
	migrate("migration-quotes");
	Check(StateBits(QUOTE_SECTORS_KEY) == 0 && flags() == 0 && !HasMorrisMetTheSquad(),
		ST::format("a save of version 14 past nothing has all quotes to come, not sectors {#x}, flags {#x}", StateBits(QUOTE_SECTORS_KEY), flags()));
	SOLDIERTYPE const& seer = FirstMerc();
	UB::OnMercSeesMorris(seer);
	Check(g_gameStates.HasKey(MORRIS_SAY_HI_KEY) && g_gameStates.Get<bool>(MORRIS_SAY_HI_KEY),
		"Morris is to greet the squad in a save of version 14 that hasn't been in L15-3");
	g_gameStates.Set(MORRIS_SAY_HI_KEY, false);

	// Past H9 and J13, Biggens has explained the fan
	SetSectorFlag(H9, SF_HAS_ENTERED_TACTICAL);
	SetSectorFlag(J13, SF_HAS_ENTERED_TACTICAL);
	migrate("migration-quotes");
	UINT32 const sectors = StateBits(QUOTE_SECTORS_KEY);
	Check(sectors == (0x01 | 0x08) && flags() == UB::MQF_BIGGENS_EXPLAINED_FAN,
		ST::format("a save of version 14 past H9 and J13 has their quotes and Biggens' explanation as said, not sectors {#x}, flags {#x}", sectors, flags()));
	DeleteAllStrategicEventsOfType(EVENT_UB_DELAYED_MERC_QUOTE);
	UB::SayQuotesOnEnteringSector(H9);
	UB::SayQuotesOnEnteringSector(J13);
	Check(DelayedQuotesToCome() == 0, ST::format("entering H9 and J13 again brings no quote, {} come", DelayedQuotesToCome()));
	UB::SayQuotesOnEnteringSector(H10);
	Check(DelayedQuotesToCome() == 1, ST::format("entering H10 for the first time brings its quote, {} come", DelayedQuotesToCome()));
	DeleteAllStrategicEventsOfType(EVENT_UB_DELAYED_MERC_QUOTE);
	g_gameStates.Set(QUOTE_SECTORS_KEY, static_cast<int32_t>(sectors));

	Check(SaveGame("migration-quotes-again", "migration-quotes-again"), "the game can be saved");
	LoadSavedGame("migration-quotes-again");
	Check(StateBits(QUOTE_SECTORS_KEY) == sectors && flags() == UB::MQF_BIGGENS_EXPLAINED_FAN, "loading the game again changes nothing");
	migrate("migration-quotes-again");
	Check(StateBits(QUOTE_SECTORS_KEY) == sectors && flags() == UB::MQF_BIGGENS_EXPLAINED_FAN, "the step to version 15 again changes nothing");

	// Past I9, the fan, the tunnel, the gate and K15
	forget();
	SetSectorFlag(I9, SF_HAS_ENTERED_TACTICAL);
	SetSectorFlag(J14_1, SF_HAS_ENTERED_TACTICAL);
	SetSectorFlag(K15_1, SF_HAS_ENTERED_TACTICAL);
	UB::MainQuestState quest;
	quest.passage = UB::FanPassage::Stopped;
	UB::SaveMainQuestState(quest);
	g_gameStates.SetVector("ub.liberated", std::vector<ST::string>{ ST::format("{}", K15) });
	migrate("migration-quotes");
	Check(StateBits(QUOTE_SECTORS_KEY) == (0x02 | 0x10),
		ST::format("a save of version 14 past I9 and J14-1 has the quotes of I9, H10 and J14-1 as said, not {#x}", StateBits(QUOTE_SECTORS_KEY)));
	UINT32 const past = UB::MQF_SAID_QUOTE_105 | UB::MQF_FAN_SEEN | UB::MQF_GATE_QUOTE_SAID | UB::MQF_FORTIFIED_DOOR_SEEN | UB::MQF_COMPLEX_TOP_CLEARED;
	Check(flags() == past, ST::format("a save of version 14 past the fan, the gate and K15 has their quotes as said, not {#x}", flags()));
	Check(!HasMorrisMetTheSquad(), "Morris is still to greet the squad");

	// The fan stands still, the fortified door is open, the squad knows about the fan, owns J13
	for (int i = 0; i != 4; ++i)
	{
		forget();
		quest = UB::MainQuestState{};
		UINT32 expected = 0;
		switch (i)
		{
			case 0: quest.fan = UB::FanState::Stopped; quest.fan_was_stopped = true; expected = UB::MQF_FAN_SEEN; break;
			case 1: quest.fortified_door_open = true; expected = UB::MQF_FORTIFIED_DOOR_SEEN; break;
			case 2: SetFactTrue(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING); expected = UB::MQF_BIGGENS_EXPLAINED_FAN; break;
			case 3: g_gameStates.SetVector("ub.owned_sectors", std::vector<ST::string>{ ST::format("{}", J13) }); expected = UB::MQF_FAN_SEEN; break;
		}
		UB::SaveMainQuestState(quest);
		migrate("migration-quotes");
		Check(flags() == expected, ST::format("case {} of a save of version 14 has the flags {#x}, not {#x}", i, expected, flags()));
	}

	// Past Morris
	for (int i = 0; i != 3; ++i)
	{
		forget();
		switch (i)
		{
			case 0: SetSectorFlag(L15_3, SF_HAS_ENTERED_TACTICAL); break;
			case 1: morris.bMercStatus = MERC_IS_DEAD; break;
			case 2: quest = UB::MainQuestState{}; quest.note = UB::MorrisNote::Finished; UB::SaveMainQuestState(quest); break;
		}
		migrate("migration-morris");
		Check(HasMorrisMetTheSquad(), ST::format("case {} of a save of version 14 past Morris has his greeting as said", i));
	}
	UB::OnMercSeesMorris(FirstMerc());
	Check(!g_gameStates.HasKey(MORRIS_SAY_HI_KEY) || !g_gameStates.Get<bool>(MORRIS_SAY_HI_KEY),
		"Morris doesn't greet the squad of a save of version 14 past him");

	// A merc who comments on the new guns carries a Barrett
	forget();
	SOLDIERTYPE* commenter = nullptr;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (UB::IsQualifiedGunCommenter(s->ubProfile, s->ubWhatKindOfMercAmI)) commenter = s;
	}
	Check(commenter != nullptr, "a merc of the squad comments on the new guns");
	ProfileID const id = commenter->ubProfile;
	OBJECTTYPE o;
	// Too worn for the quote about something cool
	CreateItem(UB::BARRETT, 50, &o);
	Check(AutoPlaceObject(commenter, &o, FALSE), "the merc can carry a Barrett");
	// The squad may have brought other new guns along
	UINT32 carried = 0;
	CFOR_EACH_IN_TEAM(m, OUR_TEAM)
	{
		CFOR_EACH_SOLDIER_INV_SLOT(i, *m)
		{
			if (std::optional<UINT8> const index = UB::NewGunIndex(i->usItem)) carried |= 1u << *index;
		}
	}
	Check(carried & 1u << *UB::NewGunIndex(UB::BARRETT), "the Barrett is among the new guns of the squad");
	migrate("migration-guns");
	Check(StateBits(QUOTE_GUNS_KEY) == carried, ST::format("a save of version 14 has the new guns the squad carries as commented on, {#x}, not {#x}",
		carried, StateBits(QUOTE_GUNS_KEY)));
	// One that nobody carries, with the quote for all but the musket
	UINT16 uncarried = NOTHING;
	for (UINT16 const gun : UB::NEW_GUNS)
	{
		if (gun != UB::HAND_CANNON && !(carried & 1u << *UB::NewGunIndex(gun))) uncarried = gun;
	}
	Check(uncarried != NOTHING, "the squad doesn't carry every new gun");
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(id);
	Check(s != nullptr, "the merc is on the team");
	INT8 const slot = FindObj(s, UB::BARRETT);
	Check(slot != NO_SLOT, "the merc still carries the Barrett");
	// He puts it down and picks it up again
	OBJECTTYPE barrett_gun = s->inv[slot];
	DeleteObj(&s->inv[slot]);
	gMigrationQuotes.clear();
	gOnCharacterDialogue = RecordMigrationQuote;
	INT32 const index = AddItemToPool(s->sGridNo, &barrett_gun, VISIBLE, s->bLevel, 0, -1);
	SoldierGetItemFromWorld(s, index, s->sGridNo, 0, nullptr);
	Check(FindObj(s, UB::BARRETT) != NO_SLOT, "the merc has picked up the Barrett");
	Check(gMigrationQuotes.empty(), ST::format("the merc says nothing about the Barrett, {} lines", gMigrationQuotes.size()));
	// The control: a gun nobody carries
	UB::OnGunTaken(*s, uncarried, false);
	Check(gMigrationQuotes == std::vector<std::pair<UINT8, UINT16>>{ { id, QUOTE_HATE_MERC_1_ON_TEAM_WONT_RENEW } },
		ST::format("the merc comments on item {} that nobody carries, {} lines", uncarried, gMigrationQuotes.size()));
	gOnCharacterDialogue = nullptr;
	EmptyDialogueQueue();
	DeleteObj(&s->inv[FindObj(s, UB::BARRETT)]);

	forget();
	g_gameStates.Clear();
	for (auto const& [key, value] : states) g_gameStates.Set(key, value);
}


/** A save of version 14 (stage 5d) in H7 with the squad there keeps Jerry,
 * who leaves with the squad. */
static void CheckJerryOfVersion14MigratedInH7()
{
	MERCPROFILESTRUCT const& jerry = GetProfile(UB::JERRY);
	Check(jerry.sSector == UB::CRASH_SITE_SECTOR, ST::format("Jerry is in H7, not {}", jerry.sSector.AsShortString()));
	SaveWithVersion("migration-jerry", 14);
	LoadSavedGame("migration-jerry");
	Check(GetProfile(UB::JERRY).sSector == UB::CRASH_SITE_SECTOR, "a save of version 14 with the squad in H7 keeps Jerry there");
}


/** A save of version 14 (stage 5d) made after the squad left H7, which
 * left Jerry there, keeps him while a merc of the team is still in H7, as
 * the mercs of the second squad, whom the visit of I10 leaves behind. Once
 * they are on their way too, he is gone. */
static void CheckJerryOfVersion14MigratedAfterH7()
{
	MERCPROFILESTRUCT& jerry = GetProfile(UB::JERRY);
	Check(jerry.sSector == SGPSector(), ST::format("Jerry has left H7 with the squad, he is in {}", jerry.sSector.AsShortString()));
	bool in_h7 = false;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->sSector == UB::CRASH_SITE_SECTOR) in_h7 = true;
	}
	Check(in_h7, "the second squad has stayed in H7");

	jerry.sSector = UB::CRASH_SITE_SECTOR;
	SaveWithVersion("migration-jerry", 14);
	LoadSavedGame("migration-jerry");
	Check(GetProfile(UB::JERRY).sSector == UB::CRASH_SITE_SECTOR, "a save of version 14 with mercs left in H7 keeps Jerry there");

	// The mercs left in H7 are on their way out: nobody of the team is in
	// H7 any more. The step itself, without a save, which would keep them
	// on a way without a group.
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->sSector == UB::CRASH_SITE_SECTOR) s->fBetweenSectors = TRUE;
	}
	UB::MigrateLoadedState(14);
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->sSector == UB::CRASH_SITE_SECTOR) s->fBetweenSectors = FALSE;
	}
	Check(GetProfile(UB::JERRY).sSector == SGPSector(), "a save of version 14 after leaving H7 has Jerry gone");
}


/** A save of the oldest readable version of Unfinished Business loads.
 * The state it doesn't have yet takes its defaults. Refreshing the NPC scripts,
 * as a later version does for this save, keeps what was said and the own
 * script of a recruited character. A save whose version cannot be read goes
 * through the steps and gets the current one. A save of version 11 before
 * the landing gets Jerry at the crash site, one after it the broken laptop.
 * A save of version 12 gets the mails of the fixed laptop and fact 420 if
 * their time has come. A save of version 13 gets Manuel in H10 if the squad
 * has only been there, Tex in I10 if it has been there, with Betty's
 * introduction of him to come again and the user interface it locked
 * usable, and fact 421 for a recruited Biggens without his fee. A save of
 * version 14 has the quotes of the places it is past as said, Morris'
 * greeting past him and the new guns the team carries, and Jerry gone from
 * H7 once no merc of the team is there. */
bool MigrationStep()
{
	static constexpr ProfileID BETTY = 73;
	static constexpr UINT8 SAID = 14;
	static constexpr UINT8 NOT_SAID = 15;
	static constexpr UINT8 BETTYS_TEX_INTRO = 11;
	static SGPSector const I9(9, MAP_ROW_I);
	static SGPSector const I10(10, MAP_ROW_I);
	static enum { START, BEFORE_LANDING, LANDING, LOADED, RESUMED, IN_I10, LOADED_IN_I10, BETTY_WITHOUT_TEX,
		RESUMED_IN_I10, LEFT_I10, BACK_IN_I10 } phase = START;
	static SelfTest::Visit visit;
	static SGPSector tex_sector;
	switch (phase)
	{
		case START:
			Check(UB::IsActive(), "Unfinished Business is active");
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			// Where the data have Tex, until the first entry of I10
			tex_sector = GetProfile(UB::TEX).sSector;
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(BEFORE_LANDING);
			return false;

		case BEFORE_LANDING:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			// Version 11 left Jerry where his profile had him
			MERCPROFILESTRUCT& jerry = GetProfile(UB::JERRY);
			jerry.fUseProfileInsertionInfo = FALSE;
			jerry.sGridNo                  = 0;
			jerry.ubStrategicInsertionCode = 0;
			jerry.usStrategicInsertionData = 0;
			SaveWithVersion("migration-start", 11);
			LoadSavedGame("migration-start");
			Check(jerry.fUseProfileInsertionInfo && jerry.sSector == UB::CRASH_SITE_SECTOR &&
				jerry.ubStrategicInsertionCode == INSERTION_CODE_GRIDNO && jerry.usStrategicInsertionData == UB::JERRY_GRIDNO,
				"a save of version 11 before the landing has Jerry at the crash site");
			Check(gubQuest[QUEST_FIX_LAPTOP] == QUESTNOTSTARTED && UB::GetJerryTalk() == UB::JerryTalk::None,
				"before the landing the crash is still to come");
			Check(UB::IsJerryMapTalkDue(), "Jerry still talks on the map before the flight");
			SELFTEST_PHASE(LANDING);
			return false;
		}

		case LANDING:
		{
			if (!Land()) return false;
			SOLDIERTYPE const* const jerry = FindSoldierByProfileID(UB::JERRY);
			Check(jerry && jerry->sGridNo == UB::JERRY_GRIDNO, "Jerry is on his tile at the crash site");
			SGPSector const I13(13, 9);
			UB::MainQuestState quest;
			quest.turns = 3;
			quest.note = UB::MorrisNote::Finished;
			UB::SaveMainQuestState(quest);
			UB::SetSectorOwned(I13, true);
			SetQuoteRecordAsUsed(BETTY, SAID);
			Check(!HasNpcSaidQuoteBefore(BETTY, NOT_SAID), "Betty hasn't said everything yet");

			ForgetUBState(true);
			SaveWithVersion("migration", UB::OLDEST_READABLE_STATE_VERSION);
			g_gameStates.Set(UNSAVED, true);
			LoadSavedGame("migration");
			Check(!g_gameStates.HasKey(UNSAVED), "the game states come from the save");
			Check(g_gameStates.Get<int32_t>(UB::STATE_VERSION_KEY) == UB::STATE_VERSION,
				ST::format("the loaded game has version {}", UB::STATE_VERSION));
			Check(UB::LoadMainQuestState() == UB::MainQuestState{}, "the main quest has its defaults");
			Check(UB::LoadAttackState() == UB::AttackState{}, "the strategic AI has its defaults");
			Check(UB::OwnedSectors().empty() && !UB::WasSectorLiberated(I13), "no sector is liberated");
			Check(!UB::WasHeliCrashVideoPlayed(), "the crash video is still to come");
			Check(HasNpcSaidQuoteBefore(BETTY, SAID) && !HasNpcSaidQuoteBefore(BETTY, NOT_SAID),
				"Betty's script comes from the save");

			// What a later version does when it loads a save of this one
			UB::MigrateLoadedState(UB::STATE_VERSION - 1);
			Check(HasNpcSaidQuoteBefore(BETTY, SAID), "the refreshed script keeps what Betty said");
			Check(!HasNpcSaidQuoteBefore(BETTY, NOT_SAID), "the refreshed script keeps what Betty didn't say");
			Check(g_gameStates.Get<int32_t>(UB::STATE_VERSION_KEY) == UB::STATE_VERSION, "the version is current after the steps");

			CheckLaptopOfLandedSaveMigrated();
			CheckSaveOfVersion12Migrated();

			// The mod list of the save lets it through
			ForgetUBState(false);
			Check(SaveGame("noversion", "noversion"), "the game can be saved");
			LoadSavedGame("noversion");
			Check(g_gameStates.HasKey(UB::STATE_VERSION_KEY) &&
				g_gameStates.Get<int32_t>(UB::STATE_VERSION_KEY) == UB::STATE_VERSION,
				"a save without a version gets the current one when it loads");

			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(LOADED);
			return false;
		}

		case LOADED:
			// Not CheckArrival(), the crash video and the progress have their defaults
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gfWorldLoaded && gWorldSector == UB::CRASH_SITE_SECTOR, "the game goes on at the crash site");
			CheckRecruitedScriptsRefreshed();
			CheckManuelOfVersion13Migrated();
			CheckBiggensOfVersion13Migrated();
			CheckQuotesOfVersion14Migrated();
			CheckJerryOfVersion14MigratedInH7();
			UnPauseGame();
			EnterTacticalScreen();
			// As a save of version 13 has it, which never puts Tex in I10
			g_gameStates.Set(PLACED_KEY, static_cast<int32_t>(UB::PLACED_MANUEL | UB::PLACED_TEX));
			GetProfile(UB::TEX).sSector = tex_sector;
			SELFTEST_PHASE(RESUMED);
			return false;

		case RESUMED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			SELFTEST_PHASE(IN_I10);
			return false;

		case IN_I10:
			if (!visit.Step(I10, I9)) return false;
			Check(SelfTest::CharacterOnMap(UB::TEX) == nullptr, "Tex is not in I10 of a game of version 13");
			CheckJerryOfVersion14MigratedAfterH7();
			// Betty has introduced Tex without him, which locked the user interface
			ForgetUBKey(PLACED_KEY);
			GetProfile(UB::TEX).sSector = tex_sector;
			SetQuoteRecordAsUsed(BETTY, BETTYS_TEX_INTRO);
			gTacticalStatus.uiFlags |= ENGAGED_IN_CONV;
			SaveWithVersion("migration-tex", 13);
			LoadSavedGame("migration-tex");
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(LOADED_IN_I10);
			return false;

		case LOADED_IN_I10:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckTexOfVersion13Migrated(I10, "in a save of version 13 loaded in I10");
			Check(SelfTest::CharacterOnMap(UB::TEX) == nullptr, "Tex comes to I10 of a save loaded there only with the next entry");
			Check(!HasNpcSaidQuoteBefore(BETTY, BETTYS_TEX_INTRO), "Betty may introduce Tex once he is there");
			Check((gTacticalStatus.uiFlags & ENGAGED_IN_CONV) == 0, "the user interface is no longer locked");
			SELFTEST_PHASE(BETTY_WITHOUT_TEX);
			return false;

		case BETTY_WITHOUT_TEX:
			if (!SelfTest::TalkToBettyWithoutTex("in a save of version 13 loaded in I10")) return false;
			Check(SaveGame("migration-tex-again", "migration-tex-again"), "the game can be saved");
			LoadSavedGame("migration-tex-again");
			CheckTexOfVersion13Migrated(I10, "after loading the game again");
			SaveWithVersion("migration-tex-again", 13);
			LoadSavedGame("migration-tex-again");
			CheckTexOfVersion13Migrated(I10, "after the step to version 14 again");
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(RESUMED_IN_I10);
			return false;

		case RESUMED_IN_I10:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			SELFTEST_PHASE(LEFT_I10);
			return false;

		case LEFT_I10:
			if (!visit.Step(I9, I10)) return false;
			SELFTEST_PHASE(BACK_IN_I10);
			return false;

		case BACK_IN_I10:
			if (!visit.Step(I10, I9)) return false;
			SelfTest::CheckCharacterOnMap(UB::TEX, "Tex, once the squad has entered I10 again");
			return true;
	}
	return false;
}


/** Write the Unfinished Business save for UBSaveRefusedStep(). Unfinished
 * Business refuses saves of its other versions. */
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
	CheckMainQuest();
	CheckOtherVersionsRefused();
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
	CheckMainQuest();
	return true;
}


std::multiset<UINT16> CarriedItems(SOLDIERTYPE const& s)
{
	std::multiset<UINT16> items;
	CFOR_EACH_SOLDIER_INV_SLOT(i, s)
	{
		if (i->ubNumberOfObjects != 0) items.insert(i->usItem);
	}
	return items;
}


/** How many piles of an item can the player pick up in a sector that is not loaded? */
size_t CountItems(SGPSector const& sector, UINT16 const item)
{
	size_t n = 0;
	for (WORLDITEM const& wi : LoadWorldItemsFromTempItemFile(sector))
	{
		if (wi.fExists && wi.bVisible == VISIBLE && wi.usFlags & WORLD_ITEM_REACHABLE && wi.o.usItem == item) ++n;
	}
	return n;
}


bool IsEquipmentOnItsWay()
{
	for (STRATEGICEVENT const* i = gpEventList; i; i = i->next)
	{
		if (i->ubCallbackID == EVENT_MERC_LEAVE_EQUIP_IN_OMERTA) return true;
		if (i->ubCallbackID == EVENT_MERC_LEAVE_EQUIP_IN_DRASSEN) return true;
	}
	return false;
}


/** A merc who is neither in the start sector nor in a town can leave the team
 * while the enemy holds the airport. The player can choose where the equipment
 * goes, but in Unfinished Business it stays where the merc is, and no message
 * box comes. */
bool MercLeavesStep()
{
	/** Real time for the dialogue event of the end of the contract */
	constexpr UINT32 MAX_LEAVE_MS = 10000;
	static enum { START, LANDING, ASKED, GONE } phase = START;
	static ProfileID const leaver = static_cast<ProfileID>(NUM_HIRED - 2);
	static std::multiset<UINT16> equipment;
	static SGPSector next;
	static UINT32 deadline = 0;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
		{
			if (!Land()) return false;
			SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(leaver);
			Check(s != nullptr, "the merc is on the team");
			// The second squad walks one sector to the east
			next = gWorldSector + SGPSector(1, 0);
			PlaceGroupInSector(*GetGroup(s->ubGroupID), gWorldSector, next, false);
			Check(s->sSector == next, ST::format("the merc is in {}, not {}", next, s->sSector));
			equipment = CarriedItems(*s);
			Check(!equipment.empty(), "the merc carries something");
			MakeCharacterDialogueEventContractEnding(*s, false);
			deadline = GetJA2Clock() + MAX_LEAVE_MS;
			SELFTEST_PHASE(ASKED);
			return false;
		}

		case ASKED:
			if (UB::IsActive())
			{
				Check(guiCurrentScreen != MSG_BOX_SCREEN && !gfInMsgBox, "the player is neither asked nor told that the merc leaves");
				if (FindSoldierByProfileIDOnPlayerTeam(leaver))
				{
					Check(GetJA2Clock() < deadline, "the merc leaves the team");
					return false;
				}
				Check(!gfLockPauseState && !gfGamePaused, "the game is no longer paused");
			}
			else
			{
				if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
				Check(gMsgBox.usFlags == MSG_BOX_FLAG_GENERIC, "the player can choose where the equipment goes");
				// These buttons have no keys. The second one, the start sector, returns NO.
				gMsgBox.bHandled = MSG_BOX_RETURN_NO;
			}
			SELFTEST_PHASE(GONE);
			return false;

		case GONE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(!FindSoldierByProfileIDOnPlayerTeam(leaver), "the merc has left the team");
			for (UINT16 const item : UB::IsActive() ? equipment : std::multiset<UINT16>{})
			{
				Check(CountItems(next, item) == equipment.count(item), ST::format("item {} is in {}", item, next));
			}
			Check(IsEquipmentOnItsWay() != UB::IsActive(), "equipment is shipped only in Arulco");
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
			SELFTEST_PHASE(LANDING);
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
			// Not the attack of the enemies of H8 at 7:10, which has a test of
			// its own. The squad lands at 7:00, the ten minutes would bring
			// it, and its prebattle interface would pause the game.
			DeleteAllStrategicEventsOfType(EVENT_UB_ATTACK_START_SECTOR);
			WarpGameTime(10 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY);
			SELFTEST_PHASE(AFTER);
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


/** The quests of Unfinished Business run from the landing on, no other quest
 * starts */
void CheckQuests()
{
	for (int i = 0; i < MAX_QUESTS; ++i)
	{
		bool const ub_quest = i == QUEST_DESTROY_MISSLES || i == QUEST_FIX_LAPTOP;
		UINT8 const expected = ub_quest ? QUESTINPROGRESS : QUESTNOTSTARTED;
		Check(gubQuest[i] == expected, ST::format("quest {} is {} on day {} at {}:00, not {}",
			i, ub_quest ? "in progress" : "not started", GetWorldDay(), GetWorldHour(), gubQuest[i]));
	}
}


/** The squad waits in the start sector. In Unfinished Business eight days pass
 * and nothing happens, while Arulco comes to life within two days. */
bool QuietWeekStep()
{
	static enum { START, LANDING, WAITING } phase = START;
	static UINT32 end;
	static ST::string expected;
	// The strategic AI of Unfinished Business before it was held back
	static UB::AttackState held;
	switch (phase)
	{
		case START:
			StartNewGame(DIF_LEVEL_EASY, true);
			SelfTest::RecordEvents();
			// The contracts must not end in the meantime
			HireMercs(0, NUM_HIRED, 14);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			expected = DescribeCampaign();
			// In the afternoon, when the club and the museum of Arulco are open
			end = ((GetWorldDay() + (UB::IsActive() ? 8 : 2)) * 24 + 16) * 60;
			if (UB::IsActive())
			{
				// The attacks of Unfinished Business have tests of their own. Until the end
				// the strategic AI waits as after a battle.
				held = UB::LoadAttackState();
				UB::AttackState state = held;
				state.last_battle = end;
				UB::SaveAttackState(state);
				// Neither do the enemies of H8 attack the crash site every morning
				DeleteAllStrategicEventsOfType(EVENT_UB_ATTACK_START_SECTOR);
			}
			SELFTEST_PHASE(WAITING);
			return false;

		case WAITING:
			if (UB::IsActive())
			{
				// Every hour: no enemy moves, nobody takes a sector, no quest of
				// Arulco begins
				ST::string const campaign = DescribeCampaign();
				Check(campaign == expected, ST::format("the campaign is {} on day {} at {}:00, not {}",
					expected, GetWorldDay(), GetWorldHour(), campaign));
				CFOR_EACH_GROUP(g)
				{
					Check(g->fPlayer, ST::format("there is no enemy group in {} on day {} at {}:00",
						g->ubSector, GetWorldDay(), GetWorldHour()));
				}
				CheckQuests();
			}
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
			CheckArrival();

			// The attacks come back as they were: the strategic AI waits for
			// the same battle as before, and the enemies of H8 plan to come
			// every morning
			{
				UB::AttackState state = UB::LoadAttackState();
				state.last_battle = held.last_battle;
				UB::SaveAttackState(state);
				Check(UB::LoadAttackState().last_battle == held.last_battle,
					ST::format("the strategic AI waits for the battle at minute {} again", held.last_battle));
				// As the event plans itself again every day.
				// AddEveryDayStrategicEvent() plans it for today, which has
				// passed, and it would come at once.
				AddAdvancedStrategicEvent(EVERYDAY_EVENT, EVENT_UB_ATTACK_START_SECTOR,
					GetWorldDayInSeconds() + NUM_SEC_IN_DAY + UB::START_SECTOR_ATTACK_TIME * NUM_SEC_IN_MIN, 0);
				int next_morning = 0;
				int other_times = 0;
				for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
				{
					if (e->ubCallbackID != EVENT_UB_ATTACK_START_SECTOR) continue;
					// At 7:10 within the next day
					UINT32 const now = GetWorldTotalSeconds();
					bool const at_7_10 = e->uiTimeStamp > now && e->uiTimeStamp <= now + NUM_SEC_IN_DAY &&
						e->uiTimeStamp % NUM_SEC_IN_DAY == UB::START_SECTOR_ATTACK_TIME * NUM_SEC_IN_MIN;
					++(at_7_10 ? next_morning : other_times);
				}
				Check(next_morning == 1 && other_times == 0,
					"the attack on the crash site is planned again, once, for the next morning");

				// And it comes: at 7:10 the enemies of H8 set off for the crash
				// site, once
				UINT32 const now = GetWorldTotalSeconds();
				UINT32 const at = GetWorldDayInSeconds() + NUM_SEC_IN_DAY + UB::START_SECTOR_ATTACK_TIME * NUM_SEC_IN_MIN;
				WarpGameTime(at - now, WARPTIME_PROCESS_EVENTS_NORMALLY);
				Check(GetWorldTotalSeconds() == at, ST::format("the time has come to 7:10, not {}", GetWorldTotalSeconds() - at));
				std::vector<GROUP*> attackers;
				FOR_EACH_GROUP(g)
				{
					if (!g->fPlayer) attackers.push_back(g);
				}
				Check(attackers.size() == 1 && attackers[0]->ubSector == SGPSector(UB::CRASH_SITE_SECTOR.x + 1, UB::CRASH_SITE_SECTOR.y) &&
					attackers[0]->ubNext == UB::CRASH_SITE_SECTOR,
					ST::format("one group of H8 sets off for the crash site at 7:10, not {} groups", attackers.size()));
				// The battle has tests of its own
				for (GROUP* const g : attackers) RemoveGroup(*g);
			}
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
			SELFTEST_PHASE(LANDING);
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
			SELFTEST_PHASE(BATTLE);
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
			SELFTEST_PHASE(LOADED);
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
			SELFTEST_PHASE(LANDING);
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
			SELFTEST_PHASE(LOST);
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
	static bool landing = false;
	if (!landing)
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

		ReStartingGame();
		StartNewGame();
		HireMercs(0, NUM_HIRED);
		SetPendingNewScreen(MAP_SCREEN);
		landing = true;
		return false;
	}
	if (!Land()) return false;
	SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(0));
	Check(s != nullptr, "the merc has arrived");
	SelfTest::CheckDestinations(*s);
	return true;
}


constexpr Test TESTS[] = {
	{ "boot", BootStep },
	{ "mainmenu", MainMenuStep },
	{ "maps", MapsStep },
	{ "mapsurvey", MapSurveyStep },
	{ "load", LoadStep },
	{ "newgame", NewGameStep },
	{ "history", HistoryStep },
	{ "profiles", ProfilesStep },
	{ "items", ItemsStep },
	// A pile of items flashes once and no longer after it has gone
	{ "flashitems", FlashItemsStep },
	{ "characters", CharactersStep },
	{ "p2rules", RulesStep },
	{ "detailplacements", DetailPlacementsStep },
	{ "shooting", ShootingStep },
	{ "saveload", SaveLoadStep },
	{ "saveload-prelanding", SaveLoadPrelandingStep },
	{ "ubsave", UBSaveStep },
	{ "ubsave-refused", UBSaveRefusedStep },
	// Waits for the squad to get up after the crash, then enters I10 twice
	// and I9, with a talk to Betty
	{ "migration", MigrationStep, 3 * MAX_FRAMES },
	{ "mercleaves", MercLeavesStep },
	// Hires on two sites, waits weeks and lets mercs talk on their way out
	{ "hiring", HiringStep, 3 * MAX_FRAMES },
	// Visits Speck four times, lands, loads a game and waits 41 days in
	// between
	{ "hiring-speck", HiringSpeckStep, 3 * MAX_FRAMES },
	// Goes through the I.M.P. site page by page, the quiz takes 32 clicks
	{ "imp", IMPStep, 2 * MAX_FRAMES },
	{ "emails", EMailsStep },
	{ "files", FilesStep },
	{ "firstbattle", FirstBattleStep },
	{ "world", WorldStep },
	{ "takesector", TakeSectorStep },
	{ "quietweek", QuietWeekStep },
	{ "alldown", AllDownStep },
	{ "economy", EconomyStep, 2 * MAX_FRAMES },
	// Without Unfinished Business waits for the helicopter to drop the squad
	{ "dealers", DealersStep, 2 * MAX_FRAMES },
	{ "dialogue", DialogueStep },
	// Enters 26 sectors one after the other and loads a game
	{ "quotes", QuotesStep, 4 * MAX_FRAMES },
	// Enters I10, waits for the battle with the bloodcats to end and for Betty
	{ "bloodcats-betty", BloodcatsBettyStep, 2 * MAX_FRAMES },
	// Enters I11 and waits for the grenade and the dead, loads twice
	{ "raul-suicide", RaulSuicideStep, 2 * MAX_FRAMES },
	// 23 sectors take more frames than the other tests
	{ "sectors", [] { return SectorsStep(DIF_LEVEL_EASY); }, 3 * MAX_FRAMES },
	{ "sectors-hard", [] { return SectorsStep(DIF_LEVEL_HARD); }, 3 * MAX_FRAMES },
	{ "march", MarchStep },
	{ "counterattack", CounterattackStep, 2 * MAX_FRAMES },
	{ "attack-travelling", AttackWhileTravellingStep },
	{ "attack-saveload", AttackSaveLoadStep },
	{ "attack-edge", AttackFromTheEdgeStep },
	{ "attack-i11", QuietFrontStep },
	{ "h7attack", StartSectorAttackStep, 2 * MAX_FRAMES },
	{ "h7attack-travelling", StartSectorAttackWhileTravellingStep },
	{ "trade-before-battle", TradeBeforeBattleStep, 2 * MAX_FRAMES },
	{ "strength", [] { return StrengthStep(DIF_LEVEL_EASY); } },
	{ "strength-hard", [] { return StrengthStep(DIF_LEVEL_HARD); } },
	// The alarm of the fan rings for some seconds of real time
	{ "fan", [] { return FanStep(DIF_LEVEL_EASY); }, 4 * MAX_FRAMES },
	{ "fan-hard", [] { return FanStep(DIF_LEVEL_HARD); }, 4 * MAX_FRAMES },
	// Waits for the squad to get up after the crash, then for the enemies in
	// the tunnels
	{ "fanblast", [] { return FanBlastStep(DIF_LEVEL_MEDIUM); }, 2 * MAX_FRAMES },
	{ "gate", GateStep, 2 * MAX_FRAMES },
	{ "fortifieddoor", FortifiedDoorStep },
	{ "complex", ComplexStep },
	{ "complexwalk", ComplexWalkStep, 2 * MAX_FRAMES },
	// Waits for the squad to get up after the crash, then for a battle in
	// K15-1
	{ "undergroundgroup", UndergroundGroupStep, 2 * MAX_FRAMES },
	{ "autoresolve-retreat", AutoresolveRetreatStep },
	// Waits for the squad to get up after the crash, then for the dead of two
	// battles to fall, in real time
	{ "attack-k15-1", AttackK15_1Step, 2 * MAX_FRAMES },
	{ "attack-l15-2", AttackL15_2Step },
	{ "attack-underground-empty", AttackUndergroundEmptyStep },
	{ "attack-underground-saveload", AttackUndergroundSaveLoadStep },
	{ "morris", MorrisStep, 4 * MAX_FRAMES },
	{ "controlpanel", ControlPanelStep, 4 * MAX_FRAMES },
	{ "missileswitch", MissileSwitchStep, 2 * MAX_FRAMES },
	{ "ending", [] { return EndingStep(EndingVideoData::Broken); }, 2 * MAX_FRAMES },
	{ "ending-missing", [] { return EndingStep(EndingVideoData::Missing); }, 2 * MAX_FRAMES },
	{ "ending-video", [] { return EndingStep(EndingVideoData::TestClip); }, 2 * MAX_FRAMES },
	{ "helicrash", HeliCrashStep },
	{ "crashscene", CrashSceneStep, 3 * MAX_FRAMES },
	// Waits for Jerry's lines, then for the squad to get up after the crash
	{ "jerrymap", JerryMapStep, 2 * MAX_FRAMES },
	// Waits for the squad to get up after the crash, then for the laptop, the
	// trade screen and four visits to the slowly loading site of M.E.R.C.
	{ "laptopquest", LaptopQuestStep, 4 * MAX_FRAMES },
	// Without Unfinished Business waits for the helicopter to drop the squad
	// and leave; enters H10, I9 and I10, with Unfinished Business in three
	// new games
	{ "recruit", RecruitStep, 6 * MAX_FRAMES },
	// Without Unfinished Business waits for the helicopter to drop the squad;
	// with Unfinished Business plays three new games and waits for Tex to
	// come out of Betty's toilet
	{ "tex", TexStep, 4 * MAX_FRAMES },
	// Waits for the helicopter of Jagged Alliance 2 to drop the squad, with
	// Unfinished Business for 14 bombs, one after the other, two saves and
	// two more sectors
	{ "biggens-bombs", BiggensBombsStep, 6 * MAX_FRAMES },
};


[[noreturn]] void Finish(int const exitCode, ST::string const& result)
{
	// What the game was doing, for a test that fails only now and then
	if (exitCode != 0) SLOGE("Self test failed, state of the game: {}", DescribeState());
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
		int const max_frames = started ? test.max_frames : MAX_FRAMES;
		CountFrame(++frames);
		if (frames > max_frames)
		{
			throw std::runtime_error(ST::format("not finished after {} frames, current screen is {}",
				max_frames, static_cast<int>(guiCurrentScreen)).c_str());
		}
		if (!started)
		{
			RecordBootVideo();
			if (guiCurrentScreen != MAINMENU_SCREEN) return;
			started = true;
			// Splash screen and intro alone take about 2400 frames
			frames = 0;
			CountFrame(frames);
		}
		if (!test.step()) return;
		// How close the test came to its limit
		SLOGI("Self test passed after {} of {} frames", frames, max_frames);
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
