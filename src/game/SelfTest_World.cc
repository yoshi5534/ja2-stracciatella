#include "SelfTest_World.h"

#include "CacheSectorsModel.h"
#include "Campaign_Init.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Directories.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameInstance.h"
#include "GameSettings.h"
#include "Loading_Screen.h"
#include "LoadingScreenModel.h"
#include "Map_Screen_Interface_Map.h"
#include "MapScreen.h"
#include "MineModel.h"
#include "NpcPlacementModel.h"
#include "Queen_Command.h"
#include "Radar_Screen.h"
#include "Soldier_Control.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "Strategic_Movement_Costs.h"
#include "Strategic_Pathing.h"
#include "Strategic_Town_Loyalty.h"
#include "Tactical_Save.h"
#include "TownModel.h"
#include "UB_Campaign.h"
#include "UB_World.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <vector>

using SelfTest::Check;
using SelfTest::IsInWorld;

extern PathSt* pTempCharacterPath;

namespace
{

struct SurfaceSector
{
	char const* name;
	/** Directions in which the squad can leave the sector */
	char const* exits;
};

/** The sectors that can be entered on the surface */
constexpr SurfaceSector SURFACE[] = {
	{ "H7",  "E"    },
	{ "H8",  "EW"   },
	{ "H9",  "ESW"  },
	{ "H10", "SW"   },
	{ "H11", "S"    },
	{ "I9",  "NE"   },
	{ "I10", "NEW"  },
	{ "I11", "NESW" },
	{ "I12", "ESW"  },
	{ "I13", "SW"   },
	{ "J11", "NE"   },
	{ "J12", "NEW"  },
	{ "J13", "NW"   },
	{ "K15", ""     },
};

/** From base up to, but not including, base + random. Always base if random is 0. */
struct Range
{
	int base;
	int random;
};

struct Level
{
	char const* sector;
	INT8 z;
	/** By difficulty */
	Range troops[3];
	Range elites[3];
};

constexpr Level UNDERGROUND[] = {
	{ "I13", 1, {}, {} },
	{ "J13", 1, {}, {} },
	{ "J14", 1, {}, {} },
	{ "K14", 1, {}, {} },
	{ "K15", 1, { { 14, 6 }, { 14, 4 }, { 15, 4 } }, { {  0, 0 }, { 4, 3 }, {  6, 4 } } },
	{ "K15", 2, { { 10, 3 }, { 15, 2 }, { 12, 3 } }, { {  0, 0 }, { 5, 2 }, { 10, 2 } } },
	{ "L15", 2, { { 12, 2 }, { 17, 2 }, { 10, 3 } }, { {  1, 2 }, { 5, 2 }, { 14, 2 } } },
	{ "L15", 3, { { 26, 0 }, { 20, 0 }, { 13, 0 } }, { {  2, 0 }, { 8, 0 }, { 15, 0 } } },
};

struct Screens
{
	char const* sector;
	INT8 z;
	/** File names, with an alternative if there is one */
	std::set<ST::string> day;
	std::set<ST::string> night;
};

/** Loading screens once H8 has been visited */
std::vector<Screens> const LOADING_SCREENS = {
	{ "H7",  0, { "/ls_snow_day1.sti"     }, { "/ls_snow_night1.sti"     } },
	{ "H8",  0, { "/ls_snow_day1.sti"     }, { "/ls_snow_night1.sti"     } },
	{ "H9",  0, { "/ls_guardpostday.sti"  }, { "/ls_guardpostnight.sti"  } },
	{ "H10", 0, { "/ls_daypine.sti"       }, { "/ls_nightpine.sti"       } },
	{ "H11", 0, { "/ls_daygeneric.sti"    }, { "/ls_nightgeneric.sti"    } },
	{ "I9",  0, { "/ls_daypine.sti"       }, { "/ls_nightpine.sti"       } },
	{ "I10", 0, { "/ls_daytown1.sti", "/ls_daytown2.sti" }, { "/ls_nighttown1.sti", "/ls_nighttown2.sti" } },
	{ "I11", 0, { "/ls_daytown1.sti", "/ls_daytown2.sti" }, { "/ls_nighttown1.sti", "/ls_nighttown2.sti" } },
	{ "I12", 0, { "/ls_daywild.sti"       }, { "/ls_nightwild.sti"       } },
	{ "I13", 0, { "/ls_mineday.sti"       }, { "/ls_minenight.sti"       } },
	{ "J11", 0, { "/ls_daywild.sti"       }, { "/ls_nightwild.sti"       } },
	{ "J12", 0, { "/ls_dayforest.sti"     }, { "/ls_nightforest.sti"     } },
	{ "J13", 0, { "/ls_powerplantday.sti" }, { "/ls_powerplantnight.sti" } },
	{ "K15", 0, { "/ls_missleday.sti"     }, { "/ls_misslenight.sti"     } },
	{ "K16", 0, { "/ls_daypine.sti"       }, { "/ls_nightpine.sti"       } },
	{ "I13", 1, { "/ls_mine.sti" }, { "/ls_mine.sti" } },
	{ "J13", 1, { "/ls_mine.sti" }, { "/ls_mine.sti" } },
	{ "J14", 1, { "/ls_tunnels.sti" }, { "/ls_tunnels.sti" } },
	{ "K14", 1, { "/ls_tunnels.sti" }, { "/ls_tunnels.sti" } },
	{ "K15", 1, { "/ls_basement_generic.sti" }, { "/ls_basement_generic.sti" } },
	{ "K15", 2, { "/ls_complexbsmnt.sti" }, { "/ls_complexbsmnt.sti" } },
	{ "L15", 2, { "/ls_complexbsmnt.sti" }, { "/ls_complexbsmnt.sti" } },
	{ "L15", 3, { "/ls_basement_generic.sti" }, { "/ls_basement_generic.sti" } },
};


SurfaceSector const* FindSurfaceSector(SGPSector const& sector)
{
	for (auto const& s : SURFACE)
	{
		if (SGPSector::FromShortString(s.name) == sector) return &s;
	}
	return nullptr;
}


void CheckMovement()
{
	struct Direction
	{
		char name;
		int move;
		SGPSector offset;
	};
	Direction const directions[] = {
		{ 'N', NORTH_STRATEGIC_MOVE, SGPSector( 0, -1) },
		{ 'E', EAST_STRATEGIC_MOVE,  SGPSector( 1,  0) },
		{ 'S', SOUTH_STRATEGIC_MOVE, SGPSector( 0,  1) },
		{ 'W', WEST_STRATEGIC_MOVE,  SGPSector(-1,  0) },
	};
	auto const isOpen = [&](SGPSector const& sector, Direction const& d)
	{
		UINT8 const t = SectorInfo[sector.AsByte()].ubTraversability[d.move];
		return t != GROUNDBARRIER && t != EDGEOFWORLD;
	};

	for (int i = 0; i < 256; ++i)
	{
		SGPSector const sector(i);
		SurfaceSector const* const s = FindSurfaceSector(sector);
		Check(SectorIsPassable(i) == (s != nullptr), ST::format("{} is {}", sector, s ? "passable" : "blocked"));
		for (auto const& d : directions)
		{
			bool const open = s && ST::string(s->exits).contains(d.name);
			Check(isOpen(sector, d) == open, ST::format("{} is {} to the {c}", sector, open ? "open" : "closed", d.name));
		}
	}

	std::vector<SGPSector> reached{ SGPSector::FromShortString("H7") };
	for (size_t i = 0; i < reached.size(); ++i)
	{
		for (auto const& d : directions)
		{
			if (!isOpen(reached[i], d)) continue;
			SGPSector const next = reached[i] + d.offset;
			if (std::find(reached.begin(), reached.end(), next) == reached.end()) reached.push_back(next);
		}
	}
	Check(reached.size() == std::size(SURFACE) - 1, ST::format("13 sectors can be reached from H7, not {}", reached.size()));
	for (auto const& sector : reached)
	{
		Check(FindSurfaceSector(sector) && sector != SGPSector(15, 11), ST::format("{} cannot be reached", sector));
	}
}


bool HasLevel(SGPSector const& sector)
{
	return std::any_of(std::begin(UNDERGROUND), std::end(UNDERGROUND),
		[&](Level const& l) { return SGPSector::FromShortString(l.sector, l.z) == sector; });
}


/** The map shows the icon of the power plant in J13 once the sector has been
 * loaded, only in Unfinished Business */
void CheckPowerPlantIcon(bool const ub)
{
	UINT32& loaded = SectorInfo[SGPSector(13, 10).AsByte()].uiTimeCurrentSectorWasLastLoaded;
	UINT32 const before = loaded;
	loaded = 0;
	Check(!IsPowerPlantIconShown(), "the map does not show the power plant before J13 has been loaded");
	loaded = 1;
	Check(IsPowerPlantIconShown() == ub, ST::format("the map {} the power plant once J13 has been loaded", ub ? "shows" : "does not show"));
	loaded = before;
	if (ub) Check(GCM->doesGameResExists(INTERFACEDIR "/powergenicon.sti"), "the icon of the power plant exists");
}


/** Only the sectors of Unfinished Business can be selected, those below the
 * surface only on their own level. */
void CheckMapSelection()
{
	for (int i = 0; i < 256; ++i)
	{
		for (INT8 z = 0; z <= 3; ++z)
		{
			SGPSector const sector(SGPSector(i).x, SGPSector(i).y, z);
			bool const selectable = FindSurfaceSector(SGPSector(i)) || (z != 0 && HasLevel(sector));
			Check(IsTheCursorAllowedToHighLightThisSector(sector) == selectable,
				ST::format("{} {} be selected on the map", sector.AsLongString(), selectable ? "can" : "cannot"));
		}
	}

	SGPSector const selected = sSelMap;
	SGPSector const h7(7, 8);
	ChangeSelectedMapSector(h7);
	Check(sSelMap == h7, "H7 can be selected");
	for (char const* const name : { "J14", "K14", "L15", "K13", "K16", "G8", "A9" })
	{
		ChangeSelectedMapSector(SGPSector::FromShortString(name));
		Check(sSelMap == h7, ST::format("selecting {} on the surface leaves H7 selected", name));
	}
	SGPSector const j14_b1 = SGPSector::FromShortString("J14", 1);
	ChangeSelectedMapSector(j14_b1);
	Check(sSelMap == j14_b1, "J14 can be selected on level 1");
	sSelMap = selected;

	for (UINT8 mine = 0; mine < GCM->getMines().size(); ++mine)
	{
		Check(!IsMineShownOnMap(mine), ST::format("the map does not show mine {}", mine));
	}

	CheckPowerPlantIcon(true);
}


/** Enemies below the surface show up on the map like those on the surface. */
void CheckEnemiesOnMap()
{
	for (auto const& level : UNDERGROUND)
	{
		SGPSector const sector = SGPSector::FromShortString(level.sector, level.z);
		Check(NumEnemiesShownOnMap(sector) == NumEnemiesInAnySector(sector),
			ST::format("the map can show the {} enemies in {}", NumEnemiesInAnySector(sector), sector.AsLongString()));
	}
	Check(NumEnemiesShownOnMap(SGPSector::FromShortString("K15", 1)) > 0, "the map can show enemies in K15 on level 1");
}


/** K16 has no radar image of its own, and Arulco has none either. */
void CheckRadarImages()
{
	Check(!GCM->doesGameResExists("radarmaps/k16.sti"), "there is no radar image for K16");
	for (auto const& screens : LOADING_SCREENS)
	{
		ST::string const map = GetMapFileName(SGPSector::FromShortString(screens.sector, screens.z), TRUE);
		try
		{
			LoadRadarScreenBitmap(map);
		}
		catch (std::exception const& e)
		{
			Check(false, ST::format("the radar of {} can be shown, not: {}", map, e.what()));
		}
	}
	ClearOutRadarMapImage();
}


/** All values of the range turn up in the given counts, and no other ones. */
void CheckCounts(std::set<int> const& counts, Range const& range, ST::string const& what)
{
	std::set<int> expected{ range.base };
	for (int i = 1; i < range.random; ++i) expected.insert(range.base + i);
	Check(counts == expected, ST::format("{}: {} to {}, not {} to {}", what,
		*expected.begin(), *expected.rbegin(), *counts.begin(), *counts.rbegin()));
}


void CheckUnderground()
{
	UINT8 const difficulty = gGameOptions.ubDifficultyLevel;
	for (int d = DIF_LEVEL_EASY; d <= DIF_LEVEL_HARD; ++d)
	{
		gGameOptions.ubDifficultyLevel = d;
		std::map<ST::string, std::set<int>> troops;
		std::map<ST::string, std::set<int>> elites;
		for (int i = 0; i < 300; ++i)
		{
			BuildUndergroundSectorInfoList();
			for (auto const& level : UNDERGROUND)
			{
				SGPSector const sector = SGPSector::FromShortString(level.sector, level.z);
				UNDERGROUND_SECTORINFO const* const info = FindUnderGroundSector(sector);
				Check(info != nullptr, ST::format("{} exists", sector));
				Check(info->ubNumAdmins == 0 && info->ubNumCreatures == 0, ST::format("there are only soldiers in {}", sector));
				troops[sector.AsLongString()].insert(info->ubNumTroops);
				elites[sector.AsLongString()].insert(info->ubNumElites);
			}
		}
		for (auto const& level : UNDERGROUND)
		{
			ST::string const name = SGPSector::FromShortString(level.sector, level.z).AsLongString();
			CheckCounts(troops[name], level.troops[d - 1], ST::format("troops in {} on difficulty {}", name, d));
			CheckCounts(elites[name], level.elites[d - 1], ST::format("elites in {} on difficulty {}", name, d));
		}
	}
	gGameOptions.ubDifficultyLevel = difficulty;
	BuildUndergroundSectorInfoList();
}


bool IsQueenPlanning()
{
	for (STRATEGICEVENT const* i = gpEventList; i; i = i->next)
	{
		if (i->ubCallbackID == EVENT_EVALUATE_QUEEN_SITUATION) return true;
		if (i->ubCallbackID == EVENT_CHECK_ENEMY_CONTROLLED_SECTOR) return true;
	}
	return false;
}


void CheckTowns()
{
	for (int i = 0; i < 256; ++i)
	{
		SGPSector const sector(i);
		ST::string const name = sector.AsShortString();
		bool const varrez = name == "H11" || name == "I10" || name == "I11";
		UINT8 const town = varrez ? 8 : name == "I13" ? 10 : 0;
		Check(GetTownIdForSector(sector) == town, ST::format("the town of {} is {}, not {}", sector, town, GetTownIdForSector(sector)));
	}
	for (INT8 town = FIRST_TOWN; town < NUM_TOWNS; ++town)
	{
		Check(IsTownNameShown(town) == (town == 8), ST::format("the map shows only the name of town 8, not of {}", town));
		Check(!GCM->getTown(town)->isMilitiaTrainingAllowed, ST::format("there is no militia in town {}", town));
	}
	Check(GetNumberOfWholeTownsUnderControl() == 0, "the player controls no town");
	Check(GCM->getTown(8)->nameLocative == "Varrez", "town 8 is Varrez");

	struct { char const* sector; INT8 z; char const* name; } const names[] = {
		{ "H7",  0, "Crash Site" },
		{ "H8",  0, "Mountains" },
		{ "H9",  0, "Guard Post" },
		{ "H10", 0, "Woods" },
		{ "H11", 0, "Varrez" },
		{ "I10", 0, "Varrez" },
		{ "I11", 0, "Varrez" },
		{ "I13", 0, "Abandoned Mine" },
		{ "J13", 0, "PowerPlant" },
		{ "K15", 0, "Complex" },
		{ "K16", 0, "Woods" },
		{ "I13", 1, "Abandoned Mine" },
		{ "J13", 1, "Abandoned Mine" },
		{ "J14", 1, "Tunnel" },
		{ "K14", 1, "Tunnel" },
		{ "K15", 1, "Complex" },
		{ "K15", 2, "Complex" },
		{ "L15", 2, "Complex" },
		{ "L15", 3, "Complex" },
	};
	for (auto const& n : names)
	{
		SGPSector const sector = SGPSector::FromShortString(n.sector, n.z);
		for (bool const detailed : { false, true })
		{
			ST::string const name = GetSectorLandTypeString(sector.AsByte(), sector.z, detailed);
			Check(name == n.name, ST::format("{} is called {}, not {}", sector, n.name, name));
		}
	}
}


/** Nothing of the Arulco campaign is left in the sectors of Unfinished Business. */
void CheckNoArulco()
{
	for (auto const* const mine : GCM->getMines())
	{
		Check(!IsInWorld(SGPSector(mine->entranceSector)), ST::format("there is no mine in {}", SGPSector(mine->entranceSector)));
		for (auto const& s : mine->mineSectors)
		{
			Check(!IsInWorld(SGPSector(s[0])), ST::format("{} does not belong to a mine", SGPSector(s[0])));
		}
	}
	for (auto const& [profile, placement] : GCM->listNpcPlacements())
	{
		Check(!placement->sectorIds.empty(), ST::format("there are sectors for profile {}", profile));
		for (UINT8 const s : placement->sectorIds)
		{
			Check(!IsInWorld(SGPSector(s)), ST::format("profile {} is not in {}", profile, SGPSector(s)));
		}
	}
	for (int i = 0; i < 256; ++i)
	{
		SGPSector const sector(i);
		Check(GCM->getControllingSamSite(i) == -1, ST::format("no SAM site controls {}", sector));
		bool const cats = sector == SGPSector(10, 9);
		// On the easiest level. -1 means that there may be an ambush, but not without placements.
		INT8 const n_cats = std::max<INT8>(SectorInfo[i].bBloodCats, 0);
		Check(n_cats == (cats ? 3 : 0), ST::format("the right number of bloodcats in {}, not {}", sector, n_cats));
		Check(SectorInfo[i].bBloodCatPlacements == (cats ? 5 : 0), ST::format("the right number of bloodcat placements in {}, not {}", sector, SectorInfo[i].bBloodCatPlacements));
	}
	Check(GCM->getGarrisonGroups().empty(), "there are no garrisons");
	Check(GCM->getPatrolGroups().empty(), "there are no patrols");
	Check(GCM->getCacheSectors()->sectors.empty(), "there are no weapon caches");
	Check(GCM->getCreatureLairs().empty(), "there are no creature lairs");
}


void CheckLoadingScreen(Screens const& screens, bool const night)
{
	SGPSector const sector = SGPSector::FromShortString(screens.sector, screens.z);
	guiHour = night ? 0 : 12;
	std::set<ST::string> const& expected = night ? screens.night : screens.day;
	std::set<ST::string> shown;
	// Towns choose between two screens
	for (int i = 0; i < 100; ++i) shown.insert(GCM->getLoadingScreen(GetLoadScreenID(sector))->filename);
	Check(shown == expected, ST::format("{} has the loading screen {} {}, not {}", sector,
		*expected.begin(), night ? "at night" : "during the day", *shown.begin()));
	for (auto const& file : shown)
	{
		Check(GCM->doesGameResExists(LOADSCREENSDIR + file), ST::format("{} exists", file));
	}
}


void CheckLoadingScreens()
{
	UINT32 const hour = guiHour;
	SGPSector const h8(8, 8);
	Check(!GetSectorFlagStatus(h8, SF_ALREADY_VISITED), "H8 has not been visited");
	for (bool const night : { false, true })
	{
		CheckLoadingScreen({ "H7", 0, { "/ls_helicrash.sti" }, { "/ls_helicrash.sti" } }, night);
	}
	SetSectorFlag(h8, SF_ALREADY_VISITED);
	for (auto const& screens : LOADING_SCREENS)
	{
		for (bool const night : { false, true }) CheckLoadingScreen(screens, night);
	}

	// The stairs in the complex (Loading Screen.c of the original)
	struct StairsScreen { char const* sector; INT8 z; UB::Stairs stairs; char const* file; };
	StairsScreen const STAIRS[] = {
		{ "K15", 1, UB::Stairs::Up,   "/ls_upstairs.sti" },
		{ "K15", 1, UB::Stairs::Down, "/ls_basement.sti" },
		{ "K15", 2, UB::Stairs::Up,   "/ls_upstairs.sti" },
		{ "K15", 2, UB::Stairs::Down, "/ls_basement.sti" },
		{ "L15", 2, UB::Stairs::Up,   "/ls_upstairs.sti" },
		{ "L15", 2, UB::Stairs::Down, "/ls_complexbsmnt.sti" },
		{ "L15", 3, UB::Stairs::Down, "/ls_basement.sti" },
		{ "L15", 3, UB::Stairs::Up,   "/ls_basement_generic.sti" },
		{ "K14", 1, UB::Stairs::Up,   "/ls_tunnels.sti" },
	};
	for (bool const night : { false, true })
	{
		guiHour = night ? 0 : 12;
		for (StairsScreen const& st : STAIRS)
		{
			SGPSector const sector = SGPSector::FromShortString(st.sector, st.z);
			UB::SetStairs(st.stairs);
			ST::string const shown = GCM->getLoadingScreen(GetLoadScreenID(sector))->filename;
			Check(shown == st.file, ST::format("{} on the stairs {} has the loading screen {}, not {}",
				sector, static_cast<int>(st.stairs), st.file, shown));
			Check(GCM->doesGameResExists(LOADSCREENSDIR + shown), ST::format("{} exists", shown));
		}
	}
	UB::SetStairs(UB::Stairs::None);
	guiHour = hour;
}


void CheckArulco()
{
	Check(GetTownIdForSector(SGPSector(8, 8)) == CAMBRIA, "H8 belongs to Cambria");
	Check(SectorIsPassable(SGPSector(9, 1).AsByte()), "A9 is passable");
	Check(!GCM->getGarrisonGroups().empty(), "there are garrisons");
	Check(SectorInfo[SEC_P3].ubGarrisonID != NO_GARRISON && SectorInfo[SEC_P3].ubNumElites > 0, "there is a garrison in P3");
	Check(IsQueenPlanning(), "the queen makes plans");
	Check(GetLoadScreenID(SGPSector(9, 1)) == LOADINGSCREEN_HELI, "the squad arrives by helicopter");
	CheckPowerPlantIcon(false);
	for (INT8 town = FIRST_TOWN; town < NUM_TOWNS; ++town)
	{
		bool const hidden = town == TIXA || town == ORTA;
		Check(IsTownNameShown(town) == !hidden, ST::format("the name of town {} is {}", town, hidden ? "hidden" : "shown"));
	}
	Check(IsTheCursorAllowedToHighLightThisSector(SGPSector(9, 1)), "A9 can be selected on the map");
	Check(IsTheCursorAllowedToHighLightThisSector(SGPSector(9, 1, 1)), "A9 can be selected on level 1");
	for (UINT8 mine = 0; mine < GCM->getMines().size(); ++mine)
	{
		Check(IsMineShownOnMap(mine), ST::format("the map shows mine {}", mine));
	}
	bool underground_enemies = false;
	for (UNDERGROUND_SECTORINFO const* i = gpUndergroundSectorInfoHead; i; i = i->next)
	{
		underground_enemies |= NumEnemiesInAnySector(i->ubSector) > 0;
		Check(NumEnemiesShownOnMap(i->ubSector) == 0, ST::format("the map shows no enemies in {}", i->ubSector.AsLongString()));
	}
	Check(underground_enemies, "there are enemies underground");
	Check(GetSectorLandTypeString(SEC_B13, 0, false) == "Drassen", "B13 is called Drassen");
	Check(GetSectorLandTypeString(SEC_B13, 0, true) == "Drassen Airport", "B13 is called Drassen Airport in detail");
	// The lair, on the easiest level
	Check(SectorInfo[SEC_I16].bBloodCats == 14 && SectorInfo[SEC_I16].bBloodCatPlacements == 14, "14 bloodcats in I16");
}

}


bool SelfTest::IsInWorld(SGPSector const& sector)
{
	return std::any_of(LOADING_SCREENS.begin(), LOADING_SCREENS.end(),
		[&](Screens const& s) { return sector.AsShortString() == s.sector; });
}


void SelfTest::CheckSurfaceEnemies()
{
	size_t const d = gGameOptions.ubDifficultyLevel - 1;
	auto const isIn = [](int const n, UB::EnemyRange const& r)
	{
		return n == r.base || (r.base < n && n < r.base + r.random);
	};
	Check(!IsQueenPlanning(), "the queen makes no plans");
	for (int i = 0; i < 256; ++i)
	{
		SGPSector const sector(i);
		SECTORINFO const& info = SectorInfo[i];
		UB::SectorEnemies expected{};
		for (auto const& e : UB::SurfaceEnemies())
		{
			if (e.sector == sector) expected = e;
		}
		Check(info.ubGarrisonID == NO_GARRISON, ST::format("there is no garrison in {}", sector));
		Check(isIn(info.ubNumAdmins, expected.admins[d]) && isIn(info.ubNumTroops, expected.troops[d]) &&
			isIn(info.ubNumElites, expected.elites[d]), ST::format("the right enemies in {} on difficulty {}, not {}/{}/{}",
			sector, d + 1, info.ubNumAdmins, info.ubNumTroops, info.ubNumElites));
	}

	std::map<ST::string, std::array<std::set<int>, 3>> counts;
	for (int i = 0; i < 300; ++i)
	{
		UB::InitSurfaceEnemies();
		for (auto const& e : UB::SurfaceEnemies())
		{
			SECTORINFO const& info = SectorInfo[e.sector.AsByte()];
			auto& c = counts[e.sector.AsShortString()];
			c[0].insert(info.ubNumAdmins);
			c[1].insert(info.ubNumTroops);
			c[2].insert(info.ubNumElites);
		}
	}
	for (auto const& e : UB::SurfaceEnemies())
	{
		auto const& c = counts[e.sector.AsShortString()];
		CheckCounts(c[0], { e.admins[d].base, e.admins[d].random }, ST::format("admins in {} on difficulty {}", e.sector, d + 1));
		CheckCounts(c[1], { e.troops[d].base, e.troops[d].random }, ST::format("troops in {} on difficulty {}", e.sector, d + 1));
		CheckCounts(c[2], { e.elites[d].base, e.elites[d].random }, ST::format("elites in {} on difficulty {}", e.sector, d + 1));
	}
}


void SelfTest::CheckDestinations(SOLDIERTYPE const& s)
{
	SGPSector const h7(7, 8);
	Check(s.sSector == h7, "the merc is in H7");
	for (int i = 0; i < 256; ++i)
	{
		SGPSector const sector(i);
		if (sector == h7) continue;
		// K15 has no way in on the surface
		bool const reachable = FindSurfaceSector(sector) && sector != SGPSector::FromShortString("K15");
		PlotATemporaryPathForCharacter(&s, sector);
		Check((GetLengthOfPath(pTempCharacterPath) > 0) == reachable,
			ST::format("{} {} a destination", sector, reachable ? "is" : "is not"));
	}
	pTempCharacterPath = ClearStrategicPathList(pTempCharacterPath, 0);
}


void SelfTest::CheckWorld()
{
	if (!UB::IsActive())
	{
		CheckArulco();
		return;
	}
	CheckMovement();
	CheckMapSelection();
	CheckEnemiesOnMap();
	CheckRadarImages();
	CheckTowns();
	CheckUnderground();
	CheckNoArulco();
	CheckLoadingScreens();
}
