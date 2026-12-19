#include "SelfTest_MapSurvey.h"

#include "Action_Items.h"
#include "ContentManager.h"
#include "Exit_Grids.h"
#include "GameInstance.h"
#include "Isometric_Utils.h"
#include "ItemModel.h"
#include "Keys.h"
#include "Map_Information.h"
#include "Overhead.h"
#include "Quests.h"
#include "Soldier_Create.h"
#include "Soldier_Init_List.h"
#include "Soldier_Profile.h"
#include "Structure.h"
#include "Structure_Internals.h"
#include "StrategicMap.h"
#include "TileDat.h"
#include "TileDef.h"
#include "UnfinishedBusiness.h"
#include "World_Items.h"
#include "WorldDef.h"

#include <string_theory/format>
#include <string_theory/iostream>

#include <algorithm>
#include <iostream>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace
{

/** The levels of the main quest, from the power plant to the missile complex */
constexpr SGPSector SECTORS[] = {
	{ 13, MAP_ROW_J, 0 }, { 13, MAP_ROW_J, 1 }, { 13, MAP_ROW_I, 1 }, { 14, MAP_ROW_J, 1 }, { 14, MAP_ROW_K, 1 },
	{ 15, MAP_ROW_K, 0 }, { 15, MAP_ROW_K, 1 }, { 15, MAP_ROW_K, 2 }, { 15, MAP_ROW_L, 2 }, { 15, MAP_ROW_L, 3 }
};

/** Tiles of the tunnel and the complex that the rules of the original use */
struct ComplexTiles
{
	SGPSector sector;
	/** What stands there, and whether it opens like a door */
	std::vector<GridNo> structures;
	/** Whether somebody can stand there */
	std::vector<GridNo> standing;
	/** Which placements start there */
	std::vector<GridNo> placements;
};

std::vector<ComplexTiles> const COMPLEX_TILES = {
	// Doors that the paths of enemies avoid (PATCH171)
	{ { 15, MAP_ROW_K, 0 }, { 13378, 13379 }, {}, {} },
	// The fortified door, where the strategic AI attacks, where enemies wait
	// after noise at the tunnel gate and where they stood before
	{ { 15, MAP_ROW_K, 1 }, { 11418, 11419 },
		{ 11443, 11739, 15705, 15712, 15233, 15706, 15713, 15234 }, { 13959, 13983, 12543 } },
	// Where the strategic AI attacks
	{ { 15, MAP_ROW_K, 2 }, {}, { 19312 }, {} },
	{ { 15, MAP_ROW_L, 2 }, {}, { 17522 }, {} }
};

/** The items of the map that is being loaded, as they are in the file */
std::vector<WORLDITEM> itemsRead;


void Print(ST::string const& map, ST::string const& line)
{
	// tools/selftest.sh shows only the lines with this prefix
	std::cout << "SELFTEST " << map << ": " << line << std::endl;
}


/** "#123 name", or "#123 unknown" for an item that items.json does not define */
ST::string ItemName(UINT16 const id)
{
	ItemModel const* const item = GCM->getItem(id, ItemSystem::nothrow);
	return ST::format("#{} {}", id, item ? item->getInternalName() : ST::string("unknown"));
}


bool IsKey(UINT16 const id)
{
	ItemModel const* const item = GCM->getItem(id, ItemSystem::nothrow);
	return item && item->isKey();
}


/** "K15-1", or "K15" on the surface */
ST::string SectorName(SGPSector const& sector)
{
	ST::string s = sector.AsShortString();
	if (sector.z != 0) s += ST::format("-{}", sector.z);
	return s;
}


ST::string Describe(OBJECTTYPE const& o)
{
	ST::string s = ItemName(o.usItem);
	if (IsKey(o.usItem)) s += ST::format(" key {}", o.ubKeyID);
	return s;
}


/** "at 1, 2, 3", or for many tiles "on 25 tiles from 1 to 99" */
ST::string Tiles(std::vector<GridNo> tiles)
{
	std::sort(tiles.begin(), tiles.end());
	if (tiles.size() > 10)
	{
		return ST::format("on {} tiles from {} to {}", tiles.size(), tiles.front(), tiles.back());
	}
	ST::string s = "at";
	for (GridNo const g : tiles) s += ST::format("{} {}", s == "at" ? "" : ",", g);
	return s;
}


void SurveyExits(ST::string const& map)
{
	// Exit grids come in groups of tiles that lead to the same place
	std::map<std::pair<ST::string, GridNo>, std::vector<GridNo>> exits;
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		EXITGRID e;
		if (!GetExitGrid(g, &e)) continue;
		exits[{ SectorName(e.ubGotoSector), e.usGridNo }].push_back(g);
	}
	for (auto const& [to, tiles] : exits)
	{
		Print(map, ST::format("exit to {} gridno {} {}", to.first, to.second, Tiles(tiles)));
	}
}


void SurveyDoors(ST::string const& map)
{
	for (DOOR const& d : DoorTable)
	{
		Print(map, ST::format("door {}: locked {}, lock {}, trap {} level {}",
			d.sGridNo, d.fLocked ? 1 : 0, d.ubLockID, d.ubTrapID, d.ubTrapLevel));
	}

	// Doors that need no entry in the door table, such as unlocked ones
	std::vector<GridNo> others;
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		STRUCTURE const* const door = FindStructure(g, STRUCTURE_ANYDOOR);
		if (door && door->fFlags & STRUCTURE_BASE_TILE && !FindDoorInfoAtGridNo(g)) others.push_back(g);
	}
	if (!others.empty()) Print(map, ST::format("doors without lock {}", Tiles(others)));
}


void SurveyItems(ST::string const& map)
{
	// Action items and switches come in groups of tiles that do the same
	std::map<ST::string, std::vector<GridNo>> groups;
	for (WORLDITEM const& wi : itemsRead)
	{
		OBJECTTYPE const& o = wi.o;
		ST::string const level = ST::format("level {}, chance to be missing {}%", wi.ubLevel, wi.ubNonExistChance);
		if (o.usItem == ACTION_ITEM || o.usItem == SWITCH || wi.usFlags & WORLD_ITEM_ARMED_BOMB)
		{
			groups[ST::format("{}: action {}, frequency {}, detonator {}, bomb {}, {}",
				ItemName(o.usItem), o.bActionValue, o.bFrequency, o.bDetonatorType, o.usBombItem, level)].push_back(wi.sGridNo);
		}
		else if (IsKey(o.usItem) || !GCM->getItem(o.usItem, ItemSystem::nothrow))
		{
			Print(map, ST::format("item {} at {}, {}", Describe(o), wi.sGridNo, level));
		}
	}
	for (auto const& [what, tiles] : groups)
	{
		Print(map, ST::format("{} {}", what, Tiles(tiles)));
	}
}


void SurveyFans(ST::string const& map)
{
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		for (LEVELNODE const* n = gpWorldLevelData[g].pStructHead; n; n = n->pNext)
		{
			if (n->usIndex >= NUMBEROFTILES || GetTileType(n->usIndex) != FIFTHOSTRUCT) continue;
			Print(map, ST::format("FIFTHOSTRUCT {} at gridno {}",
				GetTypeSubIndexFromTileIndex(FIFTHOSTRUCT, n->usIndex), g));
		}
	}
}


void SurveyPlacements(ST::string const& map)
{
	CFOR_EACH_SOLDIERINITNODE(n)
	{
		SOLDIERCREATE_STRUCT const* const d = n->pDetailedPlacement;
		if (!d) continue;
		bool const profile = d->ubProfile != NO_PROFILE;
		if (profile)
		{
			Print(map, ST::format("placement at gridno {}: profile {}, team {}",
				n->basicPlacement.usStartingGridNo, d->ubProfile, n->basicPlacement.bTeam));
			// A soldier with a profile gets the inventory of the profile, not that of the placement
			for (UINT16 const item : GetProfile(d->ubProfile).inv)
			{
				if (item != NOTHING) Print(map, ST::format("  in the inventory of profile {}: {}", d->ubProfile, ItemName(item)));
			}
		}
		for (OBJECTTYPE const& o : d->Inv)
		{
			if (o.usItem == NOTHING) continue;
			// Of the other placements only what may matter to the quest
			if (!profile && !IsKey(o.usItem) && GCM->getItem(o.usItem, ItemSystem::nothrow)) continue;
			Print(map, ST::format("  carried by the placement at gridno {} (team {}): {}",
				n->basicPlacement.usStartingGridNo, n->basicPlacement.bTeam, Describe(o)));
		}
	}
}


void SurveyEntryPoints(ST::string const& map)
{
	MAPCREATE_STRUCT const& m = gMapInformation;
	Print(map, ST::format("entry points: north {}, east {}, south {}, west {}, center {}, isolated {}",
		m.sNorthGridNo, m.sEastGridNo, m.sSouthGridNo, m.sWestGridNo, m.sCenterGridNo, m.sIsolatedGridNo));
}


/** "0x00080005 base openable door", only the names that matter for doors */
ST::string Flags(StructureFlags const flags)
{
	static constexpr std::pair<StructureFlags, char const*> NAMES[] = {
		{ STRUCTURE_BASE_TILE, "base" }, { STRUCTURE_OPEN, "open" }, { STRUCTURE_OPENABLE, "openable" },
		{ STRUCTURE_GARAGEDOOR, "garagedoor" }, { STRUCTURE_SLIDINGDOOR, "slidingdoor" }, { STRUCTURE_DOOR, "door" },
		{ STRUCTURE_DDOOR_LEFT, "ddoor-left" }, { STRUCTURE_DDOOR_RIGHT, "ddoor-right" }, { STRUCTURE_WALL, "wall" },
		{ STRUCTURE_WALLNWINDOW, "wallnwindow" }, { STRUCTURE_SWITCH, "switch" }, { STRUCTURE_PASSABLE, "passable" }
	};
	ST::string s = ST::format("0x{08x}", static_cast<UINT32>(flags));
	for (auto const& [flag, name] : NAMES)
	{
		if (flags & flag) s += ST::format(" {}", name);
	}
	return s;
}


void SurveyStructures(ST::string const& map, std::vector<GridNo> const& tiles)
{
	for (GridNo const g : tiles)
	{
		if (!gpWorldLevelData[g].pStructureHead) Print(map, ST::format("no structure at gridno {}", g));
		for (STRUCTURE const* s = gpWorldLevelData[g].pStructureHead; s; s = s->pNext)
		{
			Print(map, ST::format("structure at gridno {}: flags {}, base at {}, partner {}",
				g, Flags(s->fFlags), s->fFlags & STRUCTURE_BASE_TILE ? s->sGridNo : s->sBaseGridNo,
				s->pDBStructureRef->pDBStructure->bPartnerDelta));
		}
		DOOR const* const door = FindDoorInfoAtGridNo(g);
		Print(map, ST::format("gridno {}: interactive tile {}, door table {}", g,
			gpWorldLevelData[g].uiFlags & MAPELEMENT_INTERACTIVETILE ? 1 : 0,
			door ? ST::format("locked {}, lock {}", door->fLocked ? 1 : 0, door->ubLockID) : ST::string("none")));
	}

	// A merc opens a door without a lock in the end by swapping its structure
	// for the partner (HandleDoorChangeFromGridNo()), try that
	for (GridNo const g : tiles)
	{
		STRUCTURE* const door = FindStructure(g, STRUCTURE_ANYDOOR);
		if (!door) continue;
		if (door->fFlags & STRUCTURE_OPEN)
		{
			Print(map, ST::format("door at gridno {} is open now", g));
			continue;
		}
		STRUCTURE const* const opened = SwapStructureForPartner(door);
		Print(map, ST::format("door at gridno {} opened: {}", g,
			opened ? ST::format("flags {}", Flags(opened->fFlags)) : ST::string("no, it has no partner")));
	}
}


void SurveyStanding(ST::string const& map, std::vector<GridNo> const& tiles)
{
	for (GridNo const g : tiles)
	{
		// As UB::AttackGridNo() checks it
		bool const standing = GridNoOnVisibleWorldTile(g) && IsLocationSittableExcludingPeople(g, FALSE);
		Print(map, ST::format("gridno {}: somebody can stand there {}", g, standing ? 1 : 0));
	}
}


void SurveyPlacementsAt(ST::string const& map, std::vector<GridNo> const& tiles)
{
	int enemies = 0;
	CFOR_EACH_SOLDIERINITNODE(n)
	{
		BASIC_SOLDIERCREATE_STRUCT const& b = n->basicPlacement;
		if (b.bTeam == ENEMY_TEAM) ++enemies;
		if (std::find(tiles.begin(), tiles.end(), b.usStartingGridNo) == tiles.end()) continue;
		Print(map, ST::format("placement at gridno {}: team {}, class {}, orders {}, priority {}, detailed {}",
			b.usStartingGridNo, b.bTeam, b.ubSoldierClass, b.bOrders, b.fPriorityExistance ? 1 : 0, b.fDetailedPlacement ? 1 : 0));
	}
	Print(map, ST::format("{} enemy placements, looked for placements {}", enemies, Tiles(tiles)));
}


void SurveyComplex(SGPSector const& sector, ST::string const& map)
{
	for (ComplexTiles const& c : COMPLEX_TILES)
	{
		if (c.sector != sector) continue;
		SurveyStanding(map, c.standing);
		if (!c.placements.empty()) SurveyPlacementsAt(map, c.placements);
		// Last, because it opens doors
		SurveyStructures(map, c.structures);
	}
}

}


bool SelfTest::MapSurveyStep()
{
	if (!UB::IsActive()) throw std::runtime_error("Unfinished Business is not active");

	gOnMapItemRead = [](WORLDITEM const& wi) { itemsRead.push_back(wi); };
	for (SGPSector const& sector : SECTORS)
	{
		ST::string const s = SectorName(sector);
		ST::string const file = GetMapFileName(sector, FALSE);

		itemsRead.clear();
		TrashWorld();
		// LoadWorld() relies on the sector, see MapsStep()
		gWorldSector = sector;
		LoadWorld(file);
		if (!gfWorldLoaded) throw std::runtime_error(ST::format("{} is not loaded", file).c_str());

		Print(s, ST::format("map {}", file));
		SurveyEntryPoints(s);
		SurveyExits(s);
		SurveyDoors(s);
		SurveyItems(s);
		SurveyFans(s);
		SurveyPlacements(s);
		SurveyComplex(sector, s);
	}
	gOnMapItemRead = nullptr;
	return true;
}
