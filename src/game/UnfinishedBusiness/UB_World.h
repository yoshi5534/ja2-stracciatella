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

	/** Which way the squad goes when it moves to another level of the same
	 * sector (HandleGoingUpOrDownStairsForLoadScreensPurposes of the
	 * original). */
	enum class Stairs : UINT8 { None, Up, Down };
	Stairs StairsBetween(INT8 from_z, INT8 to_z);

	/** The loading screen of the stairs in the complex by its internal name,
	 * or nullptr where the mapping of the mod decides: up to K15-1, K15-2 and
	 * L15-2 the stairs up, down to K15-1, K15-2 and L15-3 the basement
	 * (Loading Screen.c of the original). */
	char const* StairsLoadingScreen(SGPSector const& sector, Stairs stairs);

	/** The stairs of the squad's last move to another level of the same
	 * sector, until its loading screen has been shown. Not saved: like the
	 * original, a loaded game shows the screen of the saved game. */
	void SetStairs(Stairs stairs);
	Stairs GetStairs();

	/** The map shows the icon of the power plant in J13 once the sector has
	 * been loaded (Map Screen Interface Map.c of the original), given the
	 * time J13 was last loaded. */
	bool ShowsPowerPlantIcon(UINT32 j13_last_loaded);

	/** The background of the main menu, a 16 bit image of 640x480 pixels
	 * that replaces the background and the logo of Jagged Alliance 2
	 * (MainMenuScreen.c of the original). */
	constexpr char MAIN_MENU_BACKGROUND[] = "interface/mm24background.sti";
}
