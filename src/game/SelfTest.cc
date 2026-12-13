#include "SelfTest.h"

#include "ContentManager.h"
#include "FileMan.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Map_Information.h"
#include "SaveLoadGame.h"
#include "ScreenIDs.h"
#include "StrategicMap.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"

#include <string_theory/format>
#include <string_theory/iostream>
#include <string_theory/string>

#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>

namespace
{

/** Limit for reaching the main menu, and again for the test itself */
constexpr int MAX_FRAMES = 3000;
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


/** The savegame named by JA2_SELFTEST_SAVE can be loaded. */
bool LoadStep()
{
	static bool loaded = false;
	if (!loaded)
	{
		char const* const save = std::getenv("JA2_SELFTEST_SAVE");
		if (!save || !*save) throw std::runtime_error("JA2_SELFTEST_SAVE is not set");
		LoadSavedGame(save);
		SetPendingNewScreen(guiScreenToGotoAfterLoadingSavedGame);
		loaded = true;
		return false;
	}
	return guiCurrentScreen == MAP_SCREEN || guiCurrentScreen == GAME_SCREEN;
}


constexpr Test TESTS[] = {
	{ "maps", MapsStep },
	{ "load", LoadStep },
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
