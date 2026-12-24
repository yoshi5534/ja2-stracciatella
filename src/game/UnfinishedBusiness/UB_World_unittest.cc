#include "gtest/gtest.h"

#include "Json.h"
#include "MovementCostsModel.h"
#include "RustInterface.h"
#include "SectorLandTypes.h"
#include "TileDat.h"
#include "TestUtils.h"
#include "TraversibilityMapping.h"
#include "UB_World.h"

#include <memory>
#include <set>

TEST(UBWorld, crashSiteKeepsItsLoadingScreenUntilH8IsVisited)
{
	SGPSector const h7(7, 8);
	SGPSector const h8(8, 8);
	EXPECT_EQ(UB::LoadingScreenSector(h7, false), h7);
	EXPECT_EQ(UB::LoadingScreenSector(h7, true), h8);
}

TEST(UBWorld, otherSectorsHaveTheirOwnLoadingScreen)
{
	for (SGPSector const& sector : {SGPSector(8, 8), SGPSector(9, 8), SGPSector(15, 11, 2)})
	{
		EXPECT_EQ(UB::LoadingScreenSector(sector, false), sector);
		EXPECT_EQ(UB::LoadingScreenSector(sector, true), sector);
	}
}

TEST(UBWorld, mapsOfTilesetsOfJA2TakeMissingImagesFromTileset0)
{
	EXPECT_EQ(UB::FallbackTileset(CAVES_1, P2ITEMS), GENERIC_1);
	EXPECT_EQ(UB::FallbackTileset(GENERIC_1, ::GUNS), GENERIC_1);
}

TEST(UBWorld, specialTilesAndMapsOfUBTakeMissingImagesFromTileset50)
{
	EXPECT_EQ(UB::FallbackTileset(CAVES_1, SPECIALTILES), DEFAULT_JA25_TILESET);
	EXPECT_EQ(UB::FallbackTileset(DEFAULT_JA25_TILESET, P2ITEMS), DEFAULT_JA25_TILESET);
	EXPECT_EQ(UB::FallbackTileset(static_cast<TileSetID>(55), P2ITEMS), DEFAULT_JA25_TILESET);
	EXPECT_EQ(UB::FallbackTileset(static_cast<TileSetID>(55), SPECIALTILES), DEFAULT_JA25_TILESET);
}

// A missing text ends the program as soon as the map shows the sector
TEST(UBWorld, landTypesHaveANameInEveryLanguage)
{
	ST::string const data = GetExtraDataDir();
	RustPointer<Vfs> const vfs(Vfs_create());
	// The first one has the highest priority
	ASSERT_TRUE(Vfs_addDir(vfs.get(), (data + "/mods/unfinished-business/data").c_str()));
	ASSERT_TRUE(Vfs_addDir(vfs.get(), (data + "/externalized").c_str()));

	auto const ratings = TraversibilityMapping::deserialize(JsonValue::readFromFile(vfs.get(), "strategic-map-traversibility-ratings.json"));
	std::set<uint8_t> used;
	for (auto const& i : SectorLandTypes::deserialize(JsonValue::readFromFile(vfs.get(), "strategic-map-sectors-descriptions.json"), ratings))
	{
		used.insert(i.second);
	}
	std::unique_ptr<MovementCostsModel> const costs(MovementCostsModel::deserialize(JsonValue::readFromFile(vfs.get(), "strategic-map-movement-costs.json"), ratings));
	for (int i = 0; i < 256; ++i) used.insert(costs->getTraversibilityThrough(SGPSector(i)));

	ST::string const prefix = "strategic-map-land-types-";
	int languages = 0;
	RustPointer<VecCString> const files(Vfs_readDir(vfs.get(), "strings", "json"));
	ASSERT_TRUE(files);
	for (size_t i = 0; i < VecCString_len(files.get()); ++i)
	{
		RustPointer<char> const name(VecCString_get(files.get(), i));
		ST::string const file = name.get();
		// Patches are in this list, too
		if (!file.contains(prefix) || file.contains(".patch.")) continue;

		++languages;
		auto const texts = JsonValue::readFromFile(vfs.get(), "strings/" + file.substr(file.find(prefix))).toVec();
		for (uint8_t const landType : used)
		{
			EXPECT_TRUE(landType < texts.size() && !texts[landType].toString().empty())
				<< file.c_str() << " has no text for land type " << int(landType);
		}
	}
	EXPECT_EQ(languages, 8);
}

TEST(UBWorld, stairsBetweenLevels)
{
	EXPECT_EQ(UB::StairsBetween(1, 1), UB::Stairs::None);
	EXPECT_EQ(UB::StairsBetween(0, 1), UB::Stairs::Down);
	EXPECT_EQ(UB::StairsBetween(1, 2), UB::Stairs::Down);
	EXPECT_EQ(UB::StairsBetween(2, 1), UB::Stairs::Up);
	EXPECT_EQ(UB::StairsBetween(1, 0), UB::Stairs::Up);
}

TEST(UBWorld, stairsInTheComplexHaveTheirLoadingScreens)
{
	using UB::Stairs;
	SGPSector const k15_1(15, 11, 1);
	SGPSector const k15_2(15, 11, 2);
	SGPSector const l15_2(15, 12, 2);
	SGPSector const l15_3(15, 12, 3);
	auto const screen = [](SGPSector const& s, Stairs st) {
		char const* const name = UB::StairsLoadingScreen(s, st);
		return name ? ST::string(name) : ST::string("mapping");
	};
	// Loading Screen.c of the original
	EXPECT_EQ(screen(k15_1, Stairs::Up),   "UPSTAIRS");
	EXPECT_EQ(screen(k15_1, Stairs::Down), "BASEMENT");
	EXPECT_EQ(screen(k15_1, Stairs::None), "mapping");
	EXPECT_EQ(screen(k15_2, Stairs::Up),   "UPSTAIRS");
	EXPECT_EQ(screen(k15_2, Stairs::Down), "BASEMENT");
	EXPECT_EQ(screen(k15_2, Stairs::None), "mapping");
	EXPECT_EQ(screen(l15_2, Stairs::Up),   "UPSTAIRS");
	EXPECT_EQ(screen(l15_2, Stairs::Down), "mapping");
	EXPECT_EQ(screen(l15_2, Stairs::None), "mapping");
	EXPECT_EQ(screen(l15_3, Stairs::Up),   "mapping");
	EXPECT_EQ(screen(l15_3, Stairs::Down), "BASEMENT");
	EXPECT_EQ(screen(l15_3, Stairs::None), "mapping");
	// Everywhere else the mapping decides
	EXPECT_EQ(screen(SGPSector(15, 11), Stairs::Up), "mapping");
	EXPECT_EQ(screen(SGPSector(14, 10, 1), Stairs::Down), "mapping");
	EXPECT_EQ(screen(SGPSector(14, 11, 1), Stairs::Up), "mapping");
}

TEST(UBWorld, powerPlantIconOnceJ13HasBeenLoaded)
{
	EXPECT_FALSE(UB::ShowsPowerPlantIcon(0));
	EXPECT_TRUE(UB::ShowsPowerPlantIcon(1));
	EXPECT_TRUE(UB::ShowsPowerPlantIcon(60 * 24 * 3));
}

TEST(UBWorld, mainMenuBackground)
{
	EXPECT_EQ(ST::string(UB::MAIN_MENU_BACKGROUND), "interface/mm24background.sti");
}
