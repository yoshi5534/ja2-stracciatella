#include "UB_World.h"

#include "TileDat.h"
#include "UB_GameStart.h"

SGPSector UB::LoadingScreenSector(SGPSector const& sector, bool const visited_h8)
{
	return visited_h8 && sector == CRASH_SITE_SECTOR ? SGPSector(8, 8) : sector;
}


TileSetID UB::FallbackTileset(TileSetID const map_tileset, UINT32 const tile_type)
{
	// worlddef.c LoadTileSurfaces()
	return map_tileset < DEFAULT_JA25_TILESET && tile_type != SPECIALTILES ? GENERIC_1 : DEFAULT_JA25_TILESET;
}


UB::Stairs UB::StairsBetween(INT8 const from_z, INT8 const to_z)
{
	// strategicmap.c HandleGoingUpOrDownStairsForLoadScreensPurposes()
	if (from_z == to_z) return Stairs::None;
	return from_z < to_z ? Stairs::Down : Stairs::Up;
}


char const* UB::StairsLoadingScreen(SGPSector const& sector, Stairs const stairs)
{
	// Loading Screen.c GetLoadScreenID(): LOADINGSCREEN_UP_STAIRS is
	// LS_UpStairs.sti, LOADINGSCREEN_DOWN_STAIRS LS_Basement.sti
	static constexpr char UP[]   = "UPSTAIRS";
	static constexpr char DOWN[] = "BASEMENT";
	SGPSector const k15(15, 11, sector.z);
	SGPSector const l15(15, 12, sector.z);
	if (sector == k15 && (sector.z == 1 || sector.z == 2))
	{
		if (stairs == Stairs::Up)   return UP;
		if (stairs == Stairs::Down) return DOWN;
	}
	if (sector == l15 && sector.z == 2 && stairs == Stairs::Up)   return UP;
	if (sector == l15 && sector.z == 3 && stairs == Stairs::Down) return DOWN;
	return nullptr;
}


static UB::Stairs g_stairs = UB::Stairs::None;

void UB::SetStairs(Stairs const stairs)
{
	g_stairs = stairs;
}


UB::Stairs UB::GetStairs()
{
	return g_stairs;
}


bool UB::ShowsPowerPlantIcon(UINT32 const j13_last_loaded)
{
	return j13_last_loaded != 0;
}
