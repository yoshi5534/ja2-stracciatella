#include "SelfTest_Items.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "AmmoTypeModel.h"
#include "Animation_Data.h"
#include "Bullets.h"
#include "CalibreModel.h"
#include "ContentManager.h"
#include "Directories.h"
#include "EncryptedString.h"
#include "ExplosiveModel.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "Isometric_Utils.h"
#include "Interface_Items.h"
#include "ItemModel.h"
#include "Inventory_Choosing.h"
#include "Items.h"
#include "Logger.h"
#include "LOS.h"
#include "MagazineModel.h"
#include "Overhead.h"
#include "Points.h"
#include "ScreenIDs.h"
#include "SGPFile.h"
#include "SmokeEffectModel.h"
#include "SmokeEffects.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "TileDat.h"
#include "TileDef.h"
#include "Tile_Surface.h"
#include "UB_Items.h"
#include "UnfinishedBusiness.h"
#include "VObject.h"
#include "WeaponModels.h"
#include "Weapons.h"
#include "WorldDat.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <string_theory/format>
#include <string_theory/string>

#include <algorithm>
#include <iterator>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace SelfTest;

namespace
{

/** The numbers only Unfinished Business has */
std::vector<uint16_t> const NEW_ITEMS{ 66, 67, 68, 69, 70, 116, 117, 118, 119, 120,
	328, 329, 330, 332, 333, 334, 335, 336 };
/** The highest number of an item in Unfinished Business */
constexpr uint16_t LAST_UB_ITEM = 336;
/** Calibres appended for Unfinished Business: cannon ball, .50, 9mm VAL */
std::vector<uint16_t> const NEW_CALIBRES{ 17, 18, 19 };


/** Unfinished Business leaves these numbers empty (Items.c of the original) */
bool EmptyInUB(uint16_t const index)
{
	return (index >= 121 && index <= 130) || index == 199 || index == 200 ||
		index == 268 || index == 270;
}


/** The original has no name for this gas of the creatures */
constexpr uint16_t VERY_SMALL_CREATURE_GAS = 160;


/** Names of the items in an item text file of the game data, read here and not
 * by the game */
class ItemTexts
{
public:
	explicit ItemTexts(ST::string const& file) : m_file{ GCM->openGameResForReading(file) } {}

	ST::string Name(uint16_t const index) const
	{
		// Short name, name and description of 80, 80 and 240 characters
		return LoadEncryptedString(m_file, index * 400 + 80, 80);
	}

private:
	AutoSGPFile m_file;
};


/** The small and the big image of an item exist */
void CheckImages(ItemModel const& item, std::map<ST::string, SGPVObject*>& small_images)
{
	GraphicModel const& small = item.getInventoryGraphicSmall();
	auto i = small_images.find(small.getPath());
	if (i == small_images.end()) i = small_images.emplace(small.getPath(), AddVideoObjectFromFile(small.getPath())).first;
	Check(small.getSubImageIndex() < i->second->SubregionCount(), ST::format("{} has its small image {} in {}",
		item.getInternalName(), small.getSubImageIndex(), small.getPath()));

	GraphicModel const& big = item.getInventoryGraphicBig();
	// Throws if it isn't there
	SGPVObject* const image = AddVideoObjectFromFile(big.getPath());
	bool const ok = big.getSubImageIndex() < image->SubregionCount();
	DeleteVideoObject(image);
	Check(ok, ST::format("{} has its big image {}", item.getInternalName(), big.getPath()));
}


struct GunValues
{
	uint16_t index;
	char const* name;
	char const* type;
	char const* calibre;
	uint8_t ready, shots, burst, burst_penalty, speed, impact, deadliness, mag;
	uint16_t range;
	uint8_t attack_volume, hit_volume, weight;
	uint16_t price;
	uint8_t image;
};

/** Weapons.c and Items.c of the original */
GunValues const GUNS[]{
	{ 43, "BARRETT",            "SN_RIFLE", "AMMO50",    7, 10, 0,  0, 20, 44, 166, 11, 1500, 100, 10, 122, 6200, 50 },
	{ 47, "TAR21",              "ASRIFLE",  "AMMO556",   2, 17, 5,  6, 21, 30,  43, 30,  350,  75,  8,  24, 2100, 54 },
	{ 48, "VAL_SILENT",         "SN_RIFLE", "AMMO9_VAL", 3, 12, 0,  0, 20, 29,  37, 20,  400,  30,  8,  25, 4100, 55 },
	{ 57, "MICRO_UZI",          "SMG",      "AMMO9",     1, 17, 6, 11, 22, 23,  16, 30,  140,  65,  5,  19,  300, 58 },
	{ 63, "HAND_CANNON",        "SHOTGUN",  "AMMO_CB",   2,  9, 0,  0, 30, 50,  23,  1,  100,  90, 30,  24,  500, 59 },
	// The original burst penalty of the Calico 950 is 4; the fork's PISTOL has no such field, so 0 here
	{ 66, "CALICO_950",         "PISTOL",   "AMMO9",     0, 15, 0,  0, 23, 22,  11, 50,  150,  65,  7,  10,  400, 56 },
	{ 68, "HARTFORD_6_SHOOTER", "PISTOL",   "AMMO357",   0, 11, 0,  0, 27, 25,  10,  6,  175,  75, 10,  16, 2250, 65 },
};


void CheckGun(GunValues const& v)
{
	ItemModel const* const item = GCM->getItem(v.index, ItemSystem::nothrow);
	Check(item && item->getInternalName() == v.name, ST::format("item {} is {}", v.index, v.name));
	WeaponModel const* const w = item->asWeapon();
	Check(w && item->getItemClass() == IC_GUN && w->internalType == v.type,
		ST::format("{} is a gun of type {}", v.name, v.type));
	Check(w->calibre->getInternalName() == v.calibre, ST::format("{} takes {}", v.name, v.calibre));
	Check(w->ubReadyTime == v.ready && w->ubShotsPer4Turns == v.shots && w->ubShotsPerBurst == v.burst &&
		w->ubBurstPenalty == v.burst_penalty && w->ubBulletSpeed == v.speed && w->ubImpact == v.impact &&
		w->ubDeadliness == v.deadliness && w->ubMagSize == v.mag && w->usRange == v.range &&
		w->ubAttackVolume == v.attack_volume && w->ubHitVolume == v.hit_volume,
		ST::format("{} shoots with the values of the table", v.name));
	Check(item->getWeight() == v.weight && item->getPrice() == v.price,
		ST::format("{} weighs {} and costs {}", v.name, v.weight, v.price));
	Check(item->getInventoryGraphicSmall().getPath() == "interface/mdguns.sti" &&
		item->getInventoryGraphicSmall().getSubImageIndex() == v.image &&
		item->getInventoryGraphicBig().getPath() == ST::format("bigitems/gun{02d}.sti", v.image),
		ST::format("{} has the images {} of the guns", v.name, v.image));
}


struct MagazineValues
{
	uint16_t index;
	char const* name;
	char const* calibre;
	uint16_t capacity;
	char const* ammo;
	uint16_t gun;
};

MagazineValues const MAGAZINES[]{
	{ 115, "CLIP_CANNON_BALL", "AMMO_CB",   1,  "AMMO_REGULAR",  63 },
	{ 116, "CLIP50_11_SAP",    "AMMO50",    11, "AMMO_SUPER_AP", 43 },
	{ 117, "CLIP9_50",         "AMMO9",     50, "AMMO_REGULAR",  66 },
	{ 120, "CLIP9_20",         "AMMO9_VAL", 20, "AMMO_SUPER_AP", 48 },
};


void CheckMagazine(MagazineValues const& v)
{
	ItemModel const* const item = GCM->getItem(v.index, ItemSystem::nothrow);
	Check(item && item->getInternalName() == v.name, ST::format("item {} is {}", v.index, v.name));
	MagazineModel const* const m = item->asAmmo();
	Check(m && m->calibre->getInternalName() == v.calibre && m->capacity == v.capacity &&
		m->ammoType->getInternalName() == v.ammo,
		ST::format("{} holds {} rounds of {} {}", v.name, v.capacity, v.calibre, v.ammo));
	Check(DefaultMagazine(v.gun) == v.index, ST::format("{} is the magazine of item {}", v.name, v.gun));
}


/** Unfinished Business: every item of the original exists, with the values,
 * names and images of the original */
void CheckUBItems()
{
	// Even the items of Jagged Alliance 2 take their names from the item texts of Unfinished Business
	ItemTexts const ub_texts(BINARYDATADIR "/itmdsc25.edt");
	Check(ub_texts.Name(43) != ItemTexts(BINARYDATADIR "/itemdesc.edt").Name(43),
		"item 43 has another name in itmdsc25.edt than in itemdesc.edt");

	std::map<ST::string, SGPVObject*> small_images;
	for (uint16_t index = 1; index <= LAST_UB_ITEM; ++index)
	{
		ItemModel const* const item = GCM->getItem(index, ItemSystem::nothrow);
		if (EmptyInUB(index)) continue;
		Check(item != nullptr, ST::format("item {} exists", index));
		Check(item->getName() == ub_texts.Name(index), ST::format("the name of {} comes from itmdsc25.edt", item->getInternalName()));
		Check(index == VERY_SMALL_CREATURE_GAS || (!item->getName().empty() && !item->getShortName().empty()),
			ST::format("{} has a name", item->getInternalName()));
		CheckImages(*item, small_images);
	}
	for (auto const& [path, image] : small_images) DeleteVideoObject(image);

	for (GunValues const& v : GUNS) CheckGun(v);
	for (MagazineValues const& v : MAGAZINES) CheckMagazine(v);

	ItemModel const* const flare = GCM->getItem(154);
	Check(flare->getInternalName() == "GL_FLARE" && flare->getItemClass() == IC_GRENADE && flare->getWeight() == 10 &&
		flare->getPrice() == 100, "item 154 is the flare for the grenade launcher");
	ItemModel const* const transmitter = GCM->getItem(331);
	Check(transmitter->getInternalName() == "LAPTOP_TRANSMITTER" && transmitter->getItemClass() == IC_MISC &&
		transmitter->getWeight() == 1 && transmitter->getPrice() == 100, "item 331 is the laptop transmitter");

	// Sounds of the original
	std::pair<uint16_t, char const*> const sounds[]{
		{ 43, "sounds/weapons/50cal.wav" },
		{ 48, "sounds/weapons/valsilent.wav" },
		{ 63, "sounds/weapons/handcannon.wav" },
	};
	for (auto const& [index, sound] : sounds)
	{
		Check(GCM->getWeapon(index)->sound == sound, ST::format("item {} sounds like {}", index, sound));
		Check(GCM->doesGameResExists(sound), ST::format("{} is in the game data", sound));
	}

	for (uint16_t const id : NEW_CALIBRES)
	{
		CalibreModel const* const calibre = GCM->calibres()->optionalById(id);
		Check(calibre && !calibre->getName().empty(), ST::format("calibre {} exists and has a name", id));
		SLOGI("Self test: calibre {} {} is \"{}\"", id, calibre->getInternalName(), calibre->getName());
	}
}


/** Type and image of a ground tile as the original computed it (GetTileGraphicForItem
 * in Interface Items.c): a number past the tiles of its type counts on into the
 * next types, and a tile without an image of its own shows the first image of
 * its type. Worked out here from the counts, not from the start indices of the
 * tile database. */
std::pair<UINT32, UINT16> OriginalGroundTile(UINT32 type, UINT16 subIndex)
{
	while (type < NUMBEROFTILETYPES && subIndex > gNumTilesPerType[type]) subIndex -= gNumTilesPerType[type++];
	Check(type < NUMBEROFTILETYPES && gTileSurfaceArray[type],
		ST::format("the tile type {} the original counts into has images", type));
	UINT32 const images = gTileSurfaceArray[type]->vo->SubregionCount();
	return { type, static_cast<UINT16>(subIndex <= images ? subIndex - 1 : 0) };
}


/** The ground tile of an item in the tile database of a tileset */
std::pair<UINT32, UINT16> GroundTile(ItemModel const& item)
{
	UINT16 const tile = GetTileGraphicForItem(&item);
	Check(tile < NUMBEROFTILES, ST::format("{} has a tile on the ground", item.getInternalName()));
	TILE_ELEMENT const& e = gTileDatabase[tile];
	Check(e.hTileSurface && e.usRegionIndex < e.hTileSurface->SubregionCount(),
		ST::format("{} has an image on the ground", item.getInternalName()));
	return { e.fType, e.usRegionIndex };
}


/** Every item has the ground tile the original showed in this tileset */
void CheckGroundTiles(TileSetID const tileset)
{
	LoadMapTileset(tileset);
	for (ItemModel const* const item : *GCM->items())
	{
		if (item->getItemIndex() == NOTHING) continue;
		TilesetTileIndexModel const& graphic = item->getTileGraphic();
		Check(GroundTile(*item) == OriginalGroundTile(graphic.tileType, graphic.subIndex),
			ST::format("{} lies on the ground as in the original", item->getInternalName()));
	}
}


/** Unfinished Business: the ground tiles of the original in tileset 50 of the
 * start sector, whose images of guns and items (66 and 145) go past those of
 * tileset 0 (50 and 138) */
void CheckUBGroundTiles()
{
	CheckGroundTiles(DEFAULT_JA25_TILESET);
	Check(gTileSurfaceArray[::GUNS]->vo->SubregionCount() == 66 && gTileSurfaceArray[P1ITEMS]->vo->SubregionCount() == 145,
		"tileset 50 has 66 images of guns and 145 of items");
	struct { uint16_t index; UINT32 type; UINT16 image; } const tiles[]{
		{ 43, ::GUNS, 50 },    // Barrett: gun 50, an image of tileset 50
		{ 63, ::GUNS, 59 },    // Hand cannon: gun 59
		{ 154, P1ITEMS, 143 }, // Flare: item 143
		{ 328, P1ITEMS, 1 },   // Video: gun 61 counts on past the 60 tiles of the guns
		{ 333, P1ITEMS, 7 },   // Wristwatch: gun 67
		{ 336, P1ITEMS, 144 }, // Morris' note: item 144
	};
	for (auto const& [index, type, image] : tiles)
	{
		Check(GroundTile(*GCM->getItem(index)) == std::pair{ type, image },
			ST::format("item {} lies on the ground as tile {} of type {}", index, image, type));
	}
}


/** The tileset gives a map of the given tileset the images of every tile
 * type it has none of. Returns the number of such tile types. */
int CheckFallback(TileSetID const tileset, TileSetID const fallback, TileSetID const special)
{
	int missing = 0;
	for (UINT32 type = 0; type != NUMBEROFTILETYPES; ++type)
	{
		if (!gTilesets[tileset].zTileSurfaceFilenames[type].empty()) continue;
		++missing;
		TileSetID const expected = type == SPECIALTILES ? special : fallback;
		TileSetID const got = GetAdjustedTilesetResource(tileset, type).tilesetID;
		Check(got == expected, ST::format("a map of tileset {} takes the images of tile type {} from tileset {}, not {}",
			tileset, type, expected, got));
	}
	return missing;
}


/** The images of the items on the ground in the loaded tileset: guns, P1ITEMS and P2ITEMS */
void CheckItemImages(TileSetID const tileset, UINT32 const guns, UINT32 const p1, UINT32 const p2)
{
	LoadMapTileset(tileset);
	UINT32 const got[]{ gTileSurfaceArray[::GUNS]->vo->SubregionCount(), gTileSurfaceArray[P1ITEMS]->vo->SubregionCount(),
		gTileSurfaceArray[P2ITEMS]->vo->SubregionCount() };
	Check(got[0] == guns && got[1] == p1 && got[2] == p2, ST::format("tileset {} has {}, {} and {} images of guns, items and more items, not {}, {} and {}",
		tileset, guns, p1, p2, got[0], got[1], got[2]));
}


/** Unfinished Business: I13-1 and J13-1 have tileset 1 of Jagged Alliance 2.
 * As in the original they take the images they lack from tileset 0, the
 * special tiles from tileset 50. All other maps take them from tileset 50,
 * as J13 with tileset 55. */
void CheckUBTilesetFallback()
{
	Check(gTilesets[CAVES_1].zTileSurfaceFilenames[P2ITEMS].empty(), "tileset 1 has no images of P2ITEMS");
	Check(CheckFallback(CAVES_1, GENERIC_1, DEFAULT_JA25_TILESET) > 0, "tileset 1 lacks images");
	// Tileset 50 of H7 is the fallback itself. J13 has tileset 55.
	Check(CheckFallback(static_cast<TileSetID>(55), DEFAULT_JA25_TILESET, DEFAULT_JA25_TILESET) > 0, "tileset 55 lacks images");
	// Tileset 0 has 50 images of guns, 138 of P1ITEMS and 43 of P2ITEMS, tileset 50 66, 145 and 37
	CheckItemImages(CAVES_1, 50, 138, 43);
	CheckGroundTiles(CAVES_1);
	// The images of tileset 50 come back after those of tileset 0
	CheckItemImages(DEFAULT_JA25_TILESET, 66, 145, 37);
}


/** Jagged Alliance 2 takes the images a tileset lacks from tileset 0 */
void CheckJA2TilesetFallback()
{
	Check(CheckFallback(CAVES_1, GENERIC_1, GENERIC_1) > 0, "tileset 1 lacks images");
	CheckItemImages(CAVES_1, 50, 138, 43);
}


/** Jagged Alliance 2 keeps its items */
void CheckJA2Items()
{
	std::pair<uint16_t, char const*> const ja2_items[]{
		{ 43, "CREATURE_YOUNG_MALE_CLAWS" },
		{ 44, "CREATURE_OLD_MALE_CLAWS" },
		{ 45, "CREATURE_YOUNG_FEMALE_CLAWS" },
		{ 46, "CREATURE_OLD_FEMALE_CLAWS" },
		{ 47, "CREATURE_QUEEN_TENTACLES" },
		{ 48, "CREATURE_QUEEN_SPIT" },
		{ 57, "CREATURE_INFANT_SPIT" },
		{ 63, "FLAMETHROWER" },
		{ 115, "CLIPFLAME" },
		{ 154, "CREATURE_COCKTAIL" },
		{ 331, "M14COPY" },
	};
	for (auto const& [index, name] : ja2_items)
	{
		ItemModel const* const item = GCM->getItem(index, ItemSystem::nothrow);
		Check(item && item->getInternalName() == name, ST::format("item {} is {}", index, name));
	}
	for (uint16_t const index : NEW_ITEMS)
	{
		Check(!GCM->getItem(index, ItemSystem::nothrow), ST::format("Jagged Alliance 2 has no item {}", index));
	}
	Check(GCM->getWeapon(63)->calibre->getInternalName() == "AMMOFLAME", "the flamethrower burns");
	Check(GCM->getItem(1)->getName() == ItemTexts(BINARYDATADIR "/itemdesc.edt").Name(1),
		"the name of item 1 comes from itemdesc.edt");
	for (uint16_t const id : NEW_CALIBRES)
	{
		Check(!GCM->calibres()->optionalById(id), ST::format("Jagged Alliance 2 has no calibre {}", id));
	}
}


/** Guns of Unfinished Business at the numbers of creature attacks and of the
 * flamethrower of Jagged Alliance 2 */
uint16_t const UB_GUNS_AT_JA2_NUMBERS[]{ 43, 47, 48, 57, 63 };


/** Does any weapon leave the large gas of the creature queen where it misses? */
bool AnyWeaponLeavesLargeCreatureGas()
{
	for (uint16_t index = 1; index != MAXITEMS; ++index)
	{
		ItemModel const* const item = GCM->getItem(index, ItemSystem::nothrow);
		WeaponModel const* const w = item ? item->asWeapon() : nullptr;
		if (w && w->usSmokeEffect == LARGE_CREATURE_GAS) return true;
	}
	return false;
}


/** What the guns at these numbers fire, without a merc */
void CheckBullets()
{
	if (UB::IsActive())
	{
		for (uint16_t const gun : UB_GUNS_AT_JA2_NUMBERS)
		{
			Check(BulletFlagsOfWeapon(gun) == 0, ST::format("item {} fires ordinary bullets", gun));
		}
		Check(!AnyWeaponLeavesLargeCreatureGas(), "no weapon leaves the large gas of the creatures");
	}
	else
	{
		Check(BulletFlagsOfWeapon(FLAMETHROWER) == BULLET_FLAG_FLAME, "the flamethrower fires flames");
		Check(BulletFlagsOfWeapon(CREATURE_QUEEN_SPIT) == BULLET_FLAG_CREATURE_SPIT, "the queen spits");
		Check(BulletFlagsOfWeapon(CREATURE_INFANT_SPIT) == BULLET_FLAG_CREATURE_SPIT, "the infant spits");
		Check(AnyWeaponLeavesLargeCreatureGas(), "the spit of the queen leaves the large gas of the creatures");
	}
}


/** A gun of the given item with the status, with a silencer of the status
 * attached if silencer is not 0 */
OBJECTTYPE Gun(uint16_t const item, INT8 const status, INT8 const silencer = 0)
{
	OBJECTTYPE o;
	CreateItem(item, status, &o);
	if (silencer != 0)
	{
		o.usAttachItem[0]  = SILENCER;
		o.bAttachStatus[0] = silencer;
	}
	return o;
}


/** The rules of the items in the patches of Unfinished Business that need no
 * game; Jagged Alliance 2 keeps its own. */
void CheckItemRules()
{
	constexpr UINT8 VOLUME = 30;
	OBJECTTYPE const item48 = Gun(CREATURE_QUEEN_SPIT, 100);
	SOLDIERTYPE ai{};
	CreateItem(UNDER_GLAUNCHER, 100, &ai.inv[BIGPOCK1POS]);
	auto const* const breakLight = GCM->getExplosive(BREAK_LIGHT)->getLightEffect();

	if (!UB::IsActive())
	{
		Check(SilencedVolume(item48, VOLUME) == VOLUME, "item 48 makes its full noise");
		Check(!ValidLaunchable(UB::GL_FLARE, GLAUNCHER), "item 154 is no grenade for the grenade launcher");
		Check(GCM->getNormalGunChoice()[10][0]->getInternalName() == "ROCKET_RIFLE",
			"the best guns of the army start with the rocket rifle");
		Check(ChanceToGoThrough(FLAMETHROWER, 50) == 30, "a bullet with impact 50 goes through with 30%");
		Check(!ValidAttachment(COPPER_WIRE, UB::MERC_WRISTWATCH), "copper wire attaches to no item 333");
		Check(breakLight->sound.empty(), "a break light makes no sound");
		Check(FindAIUsableObjClass(&ai, IC_LAUNCHER) == BIGPOCK1POS, "the AI uses an underslung grenade launcher");
		return;
	}

	// PATCH177: the VAL is silenced without a silencer, and silencers work as in the original
	OBJECTTYPE const val = Gun(UB::VAL_SILENT, 100);
	UINT8 const valVolume = SilencedVolume(val, VOLUME);
	Check(valVolume == 1, ST::format("the VAL makes as little noise as a silenced gun, not {}", valVolume));
	UINT8 const wornVal = SilencedVolume(Gun(UB::VAL_SILENT, 50), VOLUME);
	Check(wornVal > 1 && wornVal < VOLUME, ST::format("a worn VAL makes some noise, not {}", wornVal));
	Check(SilencedVolume(Gun(GLOCK_17, 100, 50), VOLUME) == wornVal,
		"a worn silencer lets through as much noise as a VAL as worn");
	Check(SilencedVolume(Gun(GLOCK_17, 100), VOLUME) == VOLUME, "a gun without a silencer makes its full noise");

	// PATCH060: the flare fits into both grenade launchers
	Check(ValidLaunchable(UB::GL_FLARE, GLAUNCHER) && ValidLaunchable(UB::GL_FLARE, UNDER_GLAUNCHER),
		"the flare fits into the grenade launchers");
	OBJECTTYPE launcher = Gun(GLAUNCHER, 100);
	OBJECTTYPE flare;
	CreateItem(UB::GL_FLARE, 100, &flare);
	Check(AttachObject(nullptr, &launcher, &flare) && FindAttachment(&launcher, UB::GL_FLARE) != NO_SLOT,
		"the grenade launcher loads the flare");

	// The best guns of the army are the PSG1 (Inventory Choosing.c of the original)
	for (auto const* const choice : { &GCM->getNormalGunChoice(), &GCM->getExtendedGunChoice() })
	{
		auto const& best = (*choice)[10];
		Check(best.size() == 1 && best[0]->getInternalName() == "PSG1", "the best guns of the army are the PSG1");
	}

	// PATCH161: the hand cannon takes long to reload and its balls go through more often
	OBJECTTYPE cannon = Gun(UB::HAND_CANNON, 100);
	OBJECTTYPE ball;
	CreateItem(UB::CLIP_CANNON_BALL, 100, &ball);
	Check(GetAPsToReloadGunWithAmmo(&cannon, &ball) == 2 * AP_RELOAD_GUN, "the hand cannon takes twice as long to reload");
	Check(ChanceToGoThrough(UB::HAND_CANNON, 50) == 70, "a cannon ball with impact 50 goes through with 70%");
	Check(ChanceToGoThrough(GLOCK_17, 50) == 30, "a bullet with impact 50 goes through with 30%");

	// Items.c of the original: copper wire turns the wristwatch into a detonator
	OBJECTTYPE watch;
	OBJECTTYPE wire;
	CreateItem(UB::MERC_WRISTWATCH, 100, &watch);
	CreateItem(COPPER_WIRE, 100, &wire);
	Check(AttachObject(nullptr, &watch, &wire) && watch.usItem == DETONATOR,
		"copper wire turns the wristwatch into a detonator");

	// PATCH033, PATCH006: every light makes a sound when it lights up
	for (uint16_t const index : { uint16_t(BREAK_LIGHT), uint16_t(TRIP_FLARE), UB::GL_FLARE })
	{
		auto const* const light = GCM->getExplosive(index)->getLightEffect();
		Check(light && light->sound == "sounds/breaklight.wav", ST::format("item {} sounds like a break light", index));
	}
	Check(GCM->doesGameResExists(breakLight->sound), "the sound of the break light is in the game data");

	// PATCH174: the AI does not use the underslung grenade launcher
	Check(FindAIUsableObjClass(&ai, IC_LAUNCHER) == NO_SLOT, "the AI does not use an underslung grenade launcher");
	CreateItem(GLAUNCHER, 100, &ai.inv[BIGPOCK2POS]);
	Check(FindAIUsableObjClass(&ai, IC_LAUNCHER) == BIGPOCK2POS, "the AI uses a grenade launcher");
}


/** The miscellaneous items of ChooseMiscGearForSoldierCreateStruct(), without
 * the canteen, which enemies also get as a kit */
bool IsMiscGear(uint16_t const item)
{
	static uint16_t const misc[]{ ALCOHOL, ADRENALINE_BOOSTER, REGEN_BOOSTER,
		BRASS_KNUCKLES, CHEWING_GUM, CIGARS, GOLDWATCH };
	return std::find(std::begin(misc), std::end(misc), item) != std::end(misc);
}


/** PATCH179: the game gives enemies and militia no knives and no miscellaneous
 * items in Unfinished Business, in Jagged Alliance 2 some get them. */
void CheckRandomEquipment()
{
	bool knife = false;
	bool misc = false;
	for (INT8 const soldierClass : { SOLDIER_CLASS_ADMINISTRATOR, SOLDIER_CLASS_ARMY, SOLDIER_CLASS_ELITE })
	{
		for (INT8 rating = 0; rating <= 4; ++rating)
		{
			for (int i = 0; i != 20; ++i)
			{
				SOLDIERCREATE_STRUCT pp{};
				pp.bBodyType = REGMALE;
				GenerateRandomEquipment(&pp, soldierClass, rating);
				for (OBJECTTYPE const& o : pp.Inv)
				{
					if (o.usItem == NOTHING) continue;
					UINT32 const itemClass = GCM->getItem(o.usItem)->getItemClass();
					knife |= itemClass == IC_BLADE || itemClass == IC_THROWING_KNIFE;
					misc  |= IsMiscGear(o.usItem);
				}
			}
		}
	}
	bool const ub = UB::IsActive();
	Check(knife != ub, ub ? "enemies get no knives" : "some enemies get knives");
	Check(misc != ub, ub ? "enemies get no miscellaneous items" : "some enemies get miscellaneous items");
}


/** PATCH060: the canteen of Che Guevara quenches thirst like a canteen */
void CheckCheCanteen(SOLDIERTYPE& s)
{
	OBJECTTYPE canteen;
	CreateItem(UB::CHE_GUEVARA_CANTEEN, 100, &canteen);
	// Half out of breath
	s.sBreathRed = 5000;
	s.bBreath    = s.bBreathMax - 50;
	BOOLEAN goodAPs = FALSE;
	Check(ApplyCanteen(&s, &canteen, &goodAPs) && goodAPs, "a merc drinks from the canteen of Che Guevara");
	Check(s.sBreathRed < 5000, ST::format("the canteen of Che Guevara gives breath, {} breath lost", s.sBreathRed));
	Check(canteen.bStatus[0] < 100, "the canteen of Che Guevara is less full");
	s.sBreathRed = 0;
	s.bBreath    = s.bBreathMax;
}


/** The n-th merc of the squad who can fire */
SOLDIERTYPE* Shooter(size_t const n)
{
	size_t i = 0;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE && i++ == n) return s;
	}
	throw std::runtime_error(ST::format("no merc {} in the sector to fire", n).c_str());
}


/** The n-th merc of the team, wherever they are */
SOLDIERTYPE* TeamMember(size_t const n)
{
	size_t i = 0;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (i++ == n) return s;
	}
	throw std::runtime_error(ST::format("no merc {} on the team", n).c_str());
}


/** Tile a few steps ahead of the merc */
GridNo TileAhead(SOLDIERTYPE const& s)
{
	GridNo g = s.sGridNo;
	for (int i = 0; i != 4; ++i) g = NewGridNo(g, DirectionInc(s.bDirection));
	return g;
}


/** The merc fires the gun once, as HandleItem() fires a tossed weapon,
 * without the animation */
void Fire(SOLDIERTYPE& s, uint16_t const gun, GridNo const target)
{
	CreateItem(gun, 100, &s.inv[HANDPOS]);
	s.ubAttackingHand   = HANDPOS;
	s.usAttackingWeapon = gun;
	s.bTargetLevel      = 0;
	s.bDoBurst          = 0;
	s.bAimTime          = 0;
	s.target            = WhoIsThere2(target, 0);
	gTacticalStatus.ubAttackBusyCount++;
	Check(FireWeapon(&s, target) == FireWeaponResult::FIRED, ST::format("item {} fires", gun));
}


/** Chance of the attacker to stab a dying defender with the item */
UINT32 ChanceToStabDying(SOLDIERTYPE& attacker, SOLDIERTYPE& defender, uint16_t const item)
{
	INT8 const life = defender.bLife;
	UINT16 const weapon = attacker.usAttackingWeapon;
	defender.bLife = OKLIFE - 1;
	attacker.usAttackingWeapon = item;
	UINT32 const chance = CalcChanceToStab(&attacker, &defender, 0);
	defender.bLife = life;
	attacker.usAttackingWeapon = weapon;
	return chance;
}


/** Jagged Alliance 2 hits a dying enemy for sure, except with the tentacles of
 * the queen. Unfinished Business has no such sure hit (Weapons.c of the
 * original), and its item 47 is the TAR21, no knife, which cannot stab. */
void CheckStabbingTheDying(SOLDIERTYPE& attacker, SOLDIERTYPE& defender)
{
	UINT32 const knife = ChanceToStabDying(attacker, defender, COMBAT_KNIFE);
	UINT32 const item47 = ChanceToStabDying(attacker, defender, CREATURE_QUEEN_TENTACLES);
	if (UB::IsActive())
	{
		Check(knife < 100, ST::format("a knife does not hit a dying merc for sure, not {}%", knife));
		Check(item47 == 0, ST::format("item 47 cannot stab, not {}%", item47));
	}
	else
	{
		Check(knife == 100, ST::format("a knife hits a dying merc for sure, not {}%", knife));
		Check(item47 < 100, ST::format("the tentacles do not hit a dying merc for sure, not {}%", item47));
	}
}

}


/** Mercs fire the guns of Unfinished Business at the numbers of the creature
 * attacks and the flamethrower: ordinary bullets, no flames, no creature gas.
 * Jagged Alliance 2 keeps the flamethrower and the creature attacks. */
bool SelfTest::ShootingStep()
{
	static enum { START, LANDING, FIRING, FLYING } phase = START;
	static size_t next = 0;
	static SOLDIERTYPE* shooter = nullptr;
	static GridNo target = NOWHERE;
	static int frames = 0;
	switch (phase)
	{
		case START:
			CheckBullets();
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			// In Jagged Alliance 2 the helicopter is still on its way, the
			// mercs need not be in the sector for this
			CheckStabbingTheDying(*TeamMember(0), *TeamMember(1));
			CheckRandomEquipment();
			if (!UB::IsActive()) return true;
			CheckCheCanteen(*Shooter(0));
			SELFTEST_PHASE(FIRING);
			return false;

		case FIRING:
		{
			if (next == std::size(UB_GUNS_AT_JA2_NUMBERS)) return true;
			shooter = Shooter(next);
			target = TileAhead(*shooter);
			Check(target != shooter->sGridNo, ST::format("there is a tile ahead of {}", shooter->name));
			Fire(*shooter, UB_GUNS_AT_JA2_NUMBERS[next], target);
			frames = 0;
			SELFTEST_PHASE(FLYING);
			return false;
		}

		case FLYING:
		{
			if (gTacticalStatus.ubAttackBusyCount != 0 || guiNumBullets != 0)
			{
				Check(++frames < 500, "the shot is over");
				return false;
			}
			uint16_t const gun = UB_GUNS_AT_JA2_NUMBERS[next];
			OBJECTTYPE const& o = shooter->inv[HANDPOS];
			Check(o.usItem == gun && o.ubGunShotsLeft == GCM->getWeapon(gun)->ubMagSize - 1,
				ST::format("item {} has fired one round", gun));
			Check(o.ubGunAmmoType != AMMO_MONSTER, ST::format("item {} fires no creature spit", gun));
			Check(GetSmokeEffectOnTile(target, 0) == SmokeEffectID::NOTHING,
				ST::format("item {} leaves no gas", gun));
			++next;
			SELFTEST_PHASE(FIRING);
			return false;
		}
	}
	return false;
}


bool SelfTest::ItemsStep()
{
	if (UB::IsActive())
	{
		CheckUBItems();
		CheckUBGroundTiles();
		CheckUBTilesetFallback();
	}
	else
	{
		CheckJA2Items();
		CheckGroundTiles(GENERIC_1);
		CheckJA2TilesetFallback();
	}
	CheckItemRules();
	return true;
}
