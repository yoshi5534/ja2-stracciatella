#pragma once

#include "Types.h"
#include "World_Tileset_Enums.h"

/** What the JSON files of the mod cannot express about the world of Unfinished Business. */
namespace UB
{
	/** The sector whose loading screen is shown for the given one.
	 *
	 * The loading screen of H7 is the crashed helicopter until the squad has been
	 * to H8. After that it is the same one as for H8. */
	SGPSector LoadingScreenSector(SGPSector const& sector, bool visited_h8);

	/** The tileset that gives a map of the tileset the images of the tile type
	 * it has none of, with the tilesets of Unfinished Business: as in the
	 * original, tileset 0 for a map of a tileset of Jagged Alliance 2 (I13-1
	 * and J13-1 have tileset 1), except for the special tiles, which come
	 * from tileset 50 as for all other maps. */
	TileSetID FallbackTileset(TileSetID map_tileset, UINT32 tile_type);
}
