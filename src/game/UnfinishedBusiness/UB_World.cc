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
