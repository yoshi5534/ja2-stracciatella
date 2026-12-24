#include "SelfTest_BiggensBombs.h"
#include "SelfTest_Complex.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Action_Items.h"
#include "Animation_Control.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Exit_Grids.h"
#include "Explosion_Control.h"
#include "FileMan.h"
#include "Finances.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Isometric_Utils.h"
#include "Item_Types.h"
#include "Items.h"
#include "LaptopSave.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "Logger.h"
#include "NPC.h"
#include "NPCQuoteInfo.h"
#include "Overhead.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "SaveLoadMap.h"
#include "ScreenIDs.h"
#include "SGPStrings.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Soldier_Tile.h"
#include "StrategicMap.h"
#include "Tactical_Save.h"
#include "TileDat.h"
#include "TileDef.h"
#include "UB_Companions.h"
#include "UB_Dialogue.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"
#include "WorldMan.h"
#include "World_Items.h"

#include <string_theory/format>

#include <algorithm>
#include <utility>
#include <vector>

using namespace SelfTest;

namespace
{

/** The player's own character of HireMercs() in Unfinished Business, a merc
 * of A.I.M. in Jagged Alliance 2 */
constexpr ProfileID FIRST_MERC = NUM_HIRED - 1;
/** A merc of A.I.M. */
constexpr ProfileID AIM_MERC = 0;
/** Where Biggens' records 3 and 21 send him, and where his record 15 sets
 * off the bombs */
constexpr GridNo BIGGENS_COVER_GRIDNO = 15621;
constexpr UINT8 BIGGENS_RECORD_DETONATES = 15;
/** The exit of I13-1 to I13 and the decorations of the tunnel around it,
 * before and after the collapse */
constexpr GridNo MINE_LEVEL_EXIT_GRIDNO = 12897;
constexpr GridNo MINE_LEVEL_TUNNEL_GRIDNO = 13057;
/** Frames to wait in Jagged Alliance 2 for the helicopter to leave after
 * dropping the squad, about 2600 */
constexpr int HELICOPTER_LEAVE_FRAMES = 5000;
/** Frames to wait for a line, an explosion, a walk */
constexpr int WAIT_FRAMES = 1500;
/** Frames to wait for Biggens' bombs, which go off one after the other, about
 * 160 frames apart */
constexpr int BLAST_FRAMES = 4000;
/** Frames in which a stopped merc would have gone on to his destination */
constexpr int STOPPED_FRAMES = 300;

SGPSector const H13(13, 8);


std::vector<std::pair<UINT8, UINT16>> gQuotes;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}


bool HasSaid(UINT8 const character, UINT16 const quote)
{
	return std::find(gQuotes.begin(), gQuotes.end(), std::make_pair(character, quote)) != gQuotes.end();
}


int CountQuotesOf(UINT8 const character)
{
	return static_cast<int>(std::count_if(gQuotes.begin(), gQuotes.end(), [character](auto const& q) { return q.first == character; }));
}


std::vector<ST::string> gBoxes;

void RecordBox(ST::string const& text)
{
	gBoxes.push_back(text);
}


UINT16 QuoteOfRecord(UINT8 const profile, UINT8 const record)
{
	return GCM->getScriptRecords(profile)[record].ubQuoteNum;
}


/** Load a saved game and go on in tactical, as the load screen does */
void Load(ST::string const& name)
{
	LoadSavedGame(name);
	UnPauseGame();
	EnterTacticalScreen();
}


void Save(ST::string const& name)
{
	Check(SaveGame(name, name), ST::format("the game can be saved as {}", name));
}


bool IsExplosionOver()
{
	return gTacticalStatus.ubAttackBusyCount == 0 && gubElementsOnExplosionQueue == 0 && !gfExplosionQueueActive;
}


/** The tiles of the action items with this action on the loaded map */
std::vector<GridNo> ActionItemTiles(INT8 const action)
{
	std::vector<GridNo> tiles;
	CFOR_EACH_WORLD_BOMB(wb)
	{
		WORLDITEM const& w = GetWorldItem(wb.iItemIndex);
		if (w.o.usItem == ACTION_ITEM && w.o.bActionValue == action) tiles.push_back(w.sGridNo);
	}
	return tiles;
}


/** The remote bombs of Biggens on the loaded map */
std::vector<OBJECTTYPE const*> BiggensBombs()
{
	std::vector<OBJECTTYPE const*> bombs;
	CFOR_EACH_WORLD_BOMB(wb)
	{
		WORLDITEM const& w = GetWorldItem(wb.iItemIndex);
		OBJECTTYPE const& o = w.o;
		if (o.bDetonatorType == BOMB_REMOTE && o.bFrequency == UB::BIGGENS_BOMB_FREQUENCY) bombs.push_back(&o);
	}
	return bombs;
}


bool HasStruct(GridNo const gridno, UINT32 const type, UINT16 const sub_index)
{
	UINT16 const index = GetTileIndexFromTypeSubIndex(type, sub_index);
	for (LEVELNODE const* n = gpWorldLevelData[gridno].pStructHead; n; n = n->pNext)
	{
		if (n->usIndex == index) return true;
	}
	return false;
}


/** The entries of the map temp file of the sector */
std::vector<MODIFY_MAP> MapChanges(SGPSector const& sector)
{
	ST::string const name = GetMapTempFileName(SF_MAP_MODIFICATIONS_TEMP_FILE_EXISTS, sector);
	if (!GCM->tempFiles()->exists(name)) return {};
	AutoSGPFile f(GCM->tempFiles()->openForReading(name));
	std::vector<MODIFY_MAP> changes(f->size() / sizeof(MODIFY_MAP));
	f->read(changes.data(), changes.size() * sizeof(MODIFY_MAP));
	return changes;
}


/** The tiles of the entries of this type in the map temp file */
std::vector<GridNo> MapChangesOfType(SGPSector const& sector, UINT8 const type)
{
	std::vector<GridNo> tiles;
	for (MODIFY_MAP const& m : MapChanges(sector))
	{
		if (m.ubType == type) tiles.push_back(m.usGridNo);
	}
	std::sort(tiles.begin(), tiles.end());
	return tiles;
}


ST::string Describe(std::vector<GridNo> const& tiles)
{
	ST::string s;
	for (GridNo const g : tiles) s += ST::format(" {}", g);
	return s.empty() ? ST::string(" none") : s;
}


/** Both exits of I13 lead into I13-1 */
void CheckExitsIntoTheMine()
{
	for (GridNo const exit : UB::MINE_EXIT_GRIDNOS)
	{
		EXITGRID e;
		Check(GetExitGrid(exit, &e), ST::format("there is an exit on tile {} of I13", exit));
		Check(e.ubGotoSector == UB::MINE_LEVEL, ST::format("the exit on tile {} leads to I13-1, not to {}", exit, e.ubGotoSector.AsShortString()));
	}
}


void CheckStanding(ST::string const& when)
{
	Check(!UB::IsMineEntranceCollapsed(), "the mine entrance stands " + when);
	CheckExitsIntoTheMine();
	Check(!HasStruct(UB::COLLAPSED_ENTRANCE_GRIDNO, FIRSTOSTRUCT, 1), ST::format("no rubble lies on tile {} {}", UB::COLLAPSED_ENTRANCE_GRIDNO, when));
}


/** In the loaded I13-1 the tunnel ends in the rubble, without the exit up */
void CheckTunnelClosed(ST::string const& when)
{
	Check(!ExitGridAtGridNo(MINE_LEVEL_EXIT_GRIDNO), ST::format("there is no exit on tile {} of I13-1 {}", MINE_LEVEL_EXIT_GRIDNO, when));
	struct Deco { GridNo gridno; UINT16 before, after; };
	for (Deco const d : { Deco{ MINE_LEVEL_TUNNEL_GRIDNO, 1, 5 }, Deco{ MINE_LEVEL_EXIT_GRIDNO, 2, 6 } })
	{
		Check(!HasStruct(d.gridno, FIRSTDECORATIONS, d.before), ST::format("decoration {} is gone from tile {} of I13-1 {}", d.before, d.gridno, when));
		Check(HasStruct(d.gridno, FIRSTDECORATIONS, d.after), ST::format("decoration {} lies on tile {} of I13-1 {}", d.after, d.gridno, when));
	}
}


void CheckCollapsed(ST::string const& when)
{
	Check(UB::IsMineEntranceCollapsed(), "the mine entrance has collapsed " + when);
	for (GridNo const exit : UB::MINE_EXIT_GRIDNOS)
	{
		Check(!ExitGridAtGridNo(exit), ST::format("there is no exit on tile {} {}", exit, when));
	}
	Check(HasStruct(UB::COLLAPSED_ENTRANCE_GRIDNO, FIRSTOSTRUCT, 1), ST::format("the rubble lies on tile {} {}", UB::COLLAPSED_ENTRANCE_GRIDNO, when));
	std::vector<GridNo> const removed = MapChangesOfType(UB::MINE_SECTOR, SLM_REMOVE_EXIT_GRID);
	Check(removed == std::vector<GridNo>(std::begin(UB::MINE_EXIT_GRIDNOS), std::end(UB::MINE_EXIT_GRIDNOS)),
		ST::format("the map temp file of I13 removes the exits 12422 and 12423 {}, not{}", when, Describe(removed)));
}


/** The merc goes to a tile near the exit from where he finds the way to it,
 * as the player sends him, and is asked whether he may take it */
bool MayTakeExit(SOLDIERTYPE& s, GridNo const exit)
{
	// The search for the way to the exit begins at the merc
	std::vector<GridNo> near;
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		if (PythSpacesAway(g, exit) <= 5 && IsLocationSittable(g, FALSE) && !ExitGridAtGridNo(g)) near.push_back(g);
	}
	std::sort(near.begin(), near.end(), [exit](GridNo const a, GridNo const b) { return PythSpacesAway(a, exit) < PythSpacesAway(b, exit); });
	auto const found = std::find_if(near.begin(), near.end(), [&](GridNo const g)
	{
		return TeleportSoldier(s, g, false) && FindGridNoFromSweetSpotCloseToExitGrid(&s, exit, 10) != NOWHERE;
	});
	Check(found != near.end(), ST::format("{} finds the way to the exit on {} from a tile near it", s.name, exit));
	SelectSoldier(&s, SELSOLDIER_FORCE_RESELECT);
	return OKForSectorExit(-1, exit);
}


/** The merc walks over the tile of the action item in a straight line, as
 * the player sends him, away from the bombs and from Biggens' action items
 * 25, which would send Biggens off to set them off: he comes from the tile
 * before it and walks a few tiles on. Returns where he walks to, NOWHERE if
 * there is no such way (others may stand in it). */
GridNo TryWalkOverActionItem(SOLDIERTYPE& s, GridNo const tile)
{
	constexpr int STEPS = 4;
	std::vector<GridNo> const items = ActionItemTiles(ACTION_ITEM_BIGGENS_BOMBS);
	auto const free = [&](GridNo const from, GridNo const g)
	{
		return g != from && IsLocationSittable(g, FALSE) && std::find(items.begin(), items.end(), g) == items.end();
	};
	struct Way { GridNo from, target; INT16 distance; };
	std::vector<Way> ways;
	for (UINT8 dir = 0; dir != NUM_WORLD_DIRECTIONS; ++dir)
	{
		GridNo const before = NewGridNo(tile, DirectionInc(OppositeDirection(dir)));
		if (!free(tile, before)) continue;
		GridNo g = tile;
		bool ok = true;
		for (int i = 0; i != STEPS && ok; ++i)
		{
			GridNo const next = NewGridNo(g, DirectionInc(dir));
			ok = free(g, next);
			g = next;
		}
		if (!ok) continue;
		INT16 distance = INT16_MAX;
		for (GridNo const item : items)
		{
			distance = std::min(distance, PythSpacesAway(g, item));
		}
		ways.push_back(Way{ before, g, distance });
	}
	std::sort(ways.begin(), ways.end(), [](Way const& a, Way const& b) { return a.distance > b.distance; });
	// The first way the merc takes straight on
	for (Way const& w : ways)
	{
		Check(TeleportSoldier(s, w.from, true), ST::format("{} can go to tile {}", s.name, w.from));
		EVENT_GetNewSoldierPath(&s, w.target, WALKING);
		bool straight = s.ubPathDataSize == STEPS + 1;
		for (UINT8 i = 0; i != s.ubPathDataSize && straight; ++i) straight = s.ubPathingData[i] == s.ubPathingData[0];
		if (straight) return w.target;
	}
	return NOWHERE;
}


/** TryWalkOverActionItem() over the first of the tiles where the merc can,
 * which `tile` gets. Returns where he walks to. */
GridNo WalkOverActionItem(SOLDIERTYPE& s, std::vector<GridNo> const& tiles, GridNo& tile)
{
	for (GridNo const t : tiles)
	{
		GridNo const target = TryWalkOverActionItem(s, t);
		if (target == NOWHERE) continue;
		tile = t;
		return target;
	}
	Check(false, ST::format("{} can walk straight over one of the tiles{}", s.name, Describe(tiles)));
	return NOWHERE;
}


/** The maps of Jagged Alliance 2 have no action items of Biggens: one on
 * the tile */
void PlaceActionItem(GridNo const tile, INT8 const action)
{
	OBJECTTYPE o;
	CreateItem(ACTION_ITEM, 100, &o);
	o.bActionValue   = action;
	o.bDetonatorType = BOMB_PRESSURE;
	o.fFlags        |= OBJECT_ARMED_BOMB;
	// Out of sight, as on the maps: the merc does not stop for the suspicious ground
	o.bTrap          = INT8_MAX;
	AddItemToPool(tile, &o, INVISIBLE, 0, WORLD_ITEM_ARMED_BOMB, 0);
}


enum class Walk { Going, Stopped, Arrived };

/** Follow the merc on his way over the action item. The item goes off while
 * he is on his way, and he may be on the next tile then: he stops on an
 * action item of the same kind, as in the original. */
Walk FollowWalk(SOLDIERTYPE const& s, INT8 const action, GridNo const target, int& frames)
{
	SkipLine();
	if (s.sGridNo == target) return Walk::Arrived;
	if (++frames < STOPPED_FRAMES || !IsExplosionOver()) return Walk::Going;
	std::vector<GridNo> const tiles = ActionItemTiles(action);
	bool const on_item = std::find(tiles.begin(), tiles.end(), s.sGridNo) != tiles.end();
	return on_item && s.ubPathDataSize == 0 ? Walk::Stopped : Walk::Going;
}

}


bool SelfTest::BiggensBombsStep()
{
	static enum {
		START, LAND, SELECT, HELICOPTER, ENTER,
		WARNING, WARNED, WARNING_AGAIN, BLASTING, SECOND_BLAST, BACK, LOADED, IN_MINE, MINE_LOADED,
		BEFORE_LOADED, MERC_BLAST, OTHER_BOX, POOR_BOX, FEE_LOADED, PAYING,
		JA2_WARNING, JA2_QUIET, JA2_BOMBS, JA2_BLAST
	} phase = START;
	static Visit visit;
	static int frames = 0;
	static GridNo item_tile = NOWHERE;
	static GridNo target = NOWHERE;
	static GridNo start = NOWHERE;
	static UINT16 bomb_item = NOTHING;
	static std::vector<GridNo> structs_i13;
	static size_t changes_i13_1 = 0;
	bool const ub = UB::IsActive();
	SOLDIERTYPE* const merc = FindSoldierByProfileIDOnPlayerTeam(FIRST_MERC);

	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(FIRST_MERC, FIRST_MERC + 1);
			HireMercs(AIM_MERC, AIM_MERC + 1);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LAND);
			return false;

		case LAND:
			if (!Land(HeliCrashVideo::Broken, 2)) return false;
			frames = 0;
			SELFTEST_PHASE(SELECT);
			return false;

		case SELECT:
			if (!SelectMerc(FIRST_MERC, frames)) return false;
			frames = 0;
			SELFTEST_PHASE(HELICOPTER);
			return false;

		case HELICOPTER:
			// In Jagged Alliance 2 the helicopter leaves, which ends the pause of its drop
			if (PauseStateLocked() || GamePaused())
			{
				Check(++frames < HELICOPTER_LEAVE_FRAMES, "the helicopter has dropped the squad and left");
				return false;
			}
			SELFTEST_PHASE(ENTER);
			return false;

		case ENTER:
		{
			if (!visit.Step(UB::MINE_SECTOR, H13)) return false;
			start = merc->sGridNo;
			if (!ub)
			{
				// No lock on any exit of I13 in Jagged Alliance 2
				int exits = 0;
				for (GridNo g = 0; g != WORLD_MAX; ++g)
				{
					if (!ExitGridAtGridNo(g)) continue;
					++exits;
					Check(MayTakeExit(*merc, g), ST::format("the squad may take the exit on {} of I13 in Jagged Alliance 2", g));
				}
				SLOGI("Self test: I13 of Jagged Alliance 2 has {} exits", exits);
				TeleportSoldier(*merc, start, true);
				gQuotes.clear();
				gOnCharacterDialogue = RecordQuote;
				PlaceActionItem(start, ACTION_ITEM_BIGGENS_WARNING);
				target = WalkOverActionItem(*merc, { start }, item_tile);
				frames = 0;
				SELFTEST_PHASE(JA2_WARNING);
				return false;
			}

			CheckCharacterOnMap(UB::BIGGENS, "Biggens");
			CheckStanding("when the squad comes to I13");
			std::vector<OBJECTTYPE const*> const bombs = BiggensBombs();
			Check(!bombs.empty(), ST::format("remote bombs with frequency {} lie in I13", UB::BIGGENS_BOMB_FREQUENCY));
			bomb_item = bombs.front()->usBombItem;
			SLOGI("Self test: {} bombs of Biggens in I13, the first of item {}; action items 25 on{}, 26 on{}", bombs.size(), bomb_item,
				Describe(ActionItemTiles(ACTION_ITEM_BIGGENS_BOMBS)), Describe(ActionItemTiles(ACTION_ITEM_BIGGENS_WARNING)));
			Check(gpWorldLevelData[UB::MINE_ENTRANCE_BLAST_GRIDNO].pStructureHead != nullptr,
				ST::format("a structure stands on tile {} by the mine entrance", UB::MINE_ENTRANCE_BLAST_GRIDNO));
			for (GridNo const exit : UB::MINE_EXIT_GRIDNOS)
			{
				Check(!MayTakeExit(*merc, exit), ST::format("the bombs keep the squad from the exit on {}", exit));
			}
			Check(MapChangesOfType(UB::MINE_SECTOR, SLM_REMOVE_EXIT_GRID).empty(), "the map temp file of I13 removes no exit yet");
			TeleportSoldier(*merc, start, true);
			Save("i13");

			std::vector<GridNo> const warnings = ActionItemTiles(ACTION_ITEM_BIGGENS_WARNING);
			Check(!warnings.empty(), "Biggens' warning (action item 26) lies in I13");
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			target = WalkOverActionItem(*merc, warnings, item_tile);
			frames = 0;
			SELFTEST_PHASE(WARNING);
			return false;
		}

		case WARNING:
		{
			Walk const walk = FollowWalk(*merc, ACTION_ITEM_BIGGENS_WARNING, target, frames);
			if (walk == Walk::Going)
			{
				Check(frames < WAIT_FRAMES, ST::format("{} stops or arrives (on {}, path {}/{}, explosion over {}, said{})", merc->name,
					merc->sGridNo, merc->ubPathIndex, merc->ubPathDataSize, IsExplosionOver(), CountQuotesOf(UB::BIGGENS)));
				return false;
			}
			Check(walk == Walk::Stopped, ST::format("{} stops on Biggens' warning, not on {}", merc->name, merc->sGridNo));
			SLOGI("Self test: {} walks over the warning on {} and stops on {}", merc->name, item_tile, merc->sGridNo);
			frames = 0;
			SELFTEST_PHASE(WARNED);
			return false;
		}

		case WARNED:
		{
			UINT16 const quote = QuoteOfRecord(UB::BIGGENS, UB::BIGGENS_RECORD_WARNING);
			if (!HasSaid(UB::BIGGENS, quote) || !TalkIsOver())
			{
				SkipLine();
				Check(++frames < WAIT_FRAMES, ST::format("Biggens warns about the bombs with his record 16, quote {}", quote));
				return false;
			}
			Check(HasNpcSaidQuoteBefore(UB::BIGGENS, UB::BIGGENS_RECORD_WARNING), "Biggens' record 16 counts as said");
			Check(!UB::ShouldStopOnBiggensActionItem(UB::BIGGENS_RECORD_WARNING), "nobody stops on the warning once Biggens has given it");
			// Once more: the merc goes on
			gQuotes.clear();
			target = WalkOverActionItem(*merc, ActionItemTiles(ACTION_ITEM_BIGGENS_WARNING), item_tile);
			frames = 0;
			SELFTEST_PHASE(WARNING_AGAIN);
			return false;
		}

		case WARNING_AGAIN:
		{
			Walk const walk = FollowWalk(*merc, ACTION_ITEM_BIGGENS_WARNING, target, frames);
			if (walk == Walk::Going)
			{
				Check(frames < WAIT_FRAMES, ST::format("{} walks on to {}", merc->name, target));
				return false;
			}
			Check(walk == Walk::Arrived, ST::format("{} walks over the warning a second time, stands on {}", merc->name, merc->sGridNo));
			Check(CountQuotesOf(UB::BIGGENS) == 0, "Biggens warns only once");

			// Biggens has run for cover and sets off the bombs (action 305)
			TeleportSoldier(*merc, start, true);
			NPCQuoteInfo const& record = GCM->getScriptRecords(UB::BIGGENS)[BIGGENS_RECORD_DETONATES];
			Check(record.sActionData == UB::NPC_ACTION_BIGGENS_DETONATES_BOMBS, ST::format("Biggens' record 15 has action 305, not {}", record.sActionData));
			SOLDIERTYPE* const biggens = CharacterOnMap(UB::BIGGENS);
			Check(biggens != nullptr, "Biggens is in I13");
			Check(TeleportSoldier(*biggens, BIGGENS_COVER_GRIDNO, true), ST::format("Biggens can go to tile {}", BIGGENS_COVER_GRIDNO));
			TriggerNPCRecord(UB::BIGGENS, BIGGENS_RECORD_DETONATES);
			frames = 0;
			SELFTEST_PHASE(BLASTING);
			return false;
		}

		case BLASTING:
			SkipLine();
			if (!UB::IsMineEntranceCollapsed() || !IsExplosionOver() || !TalkIsOver())
			{
				Check(++frames < BLAST_FRAMES, ST::format("Biggens sets off the bombs, the entrance collapses ({} bombs left, collapsed {}, explosion over {}, talk over {})",
					BiggensBombs().size(), UB::IsMineEntranceCollapsed(), IsExplosionOver(), TalkIsOver()));
				return false;
			}
			gOnCharacterDialogue = nullptr;
			Check(BiggensBombs().empty(), "all bombs of Biggens have gone off");
			CheckCollapsed("after the explosions");
			{
				std::vector<GridNo> const removed = MapChangesOfType(UB::MINE_LEVEL, SLM_REMOVE_EXIT_GRID);
				Check(removed == std::vector<GridNo>{ MINE_LEVEL_EXIT_GRIDNO },
					ST::format("the map temp file of I13-1 removes the exit 12897, not{}", Describe(removed)));
			}
			// A second explosion on the tile changes nothing
			structs_i13 = MapChangesOfType(UB::MINE_SECTOR, SLM_STRUCT);
			Check(std::count(structs_i13.begin(), structs_i13.end(), UB::COLLAPSED_ENTRANCE_GRIDNO) == 1,
				ST::format("the map temp file of I13 adds the rubble on {} once:{}", UB::COLLAPSED_ENTRANCE_GRIDNO, Describe(structs_i13)));
			changes_i13_1 = MapChanges(UB::MINE_LEVEL).size();
			IgniteExplosion(nullptr, 0, UB::MINE_ENTRANCE_BLAST_GRIDNO, bomb_item, 0);
			UB::CollapseMineEntrance();
			frames = 0;
			SELFTEST_PHASE(SECOND_BLAST);
			return false;

		case SECOND_BLAST:
			if (!IsExplosionOver())
			{
				Check(++frames < WAIT_FRAMES, "the second explosion is over");
				return false;
			}
			CheckCollapsed("after a second explosion");
			Check(MapChangesOfType(UB::MINE_SECTOR, SLM_STRUCT) == structs_i13, ST::format("the second explosion adds no structure to the map temp file of I13:{}",
				Describe(MapChangesOfType(UB::MINE_SECTOR, SLM_STRUCT))));
			Check(MapChanges(UB::MINE_LEVEL).size() == changes_i13_1, "the second explosion adds nothing to the map temp file of I13-1");
			SELFTEST_PHASE(BACK);
			return false;

		case BACK:
			if (!visit.Step(UB::MINE_SECTOR, H13)) return false;
			CheckCollapsed("when the squad comes back to I13");
			Save("collapsed");
			Load("collapsed");
			SELFTEST_PHASE(LOADED);
			return false;

		case LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckCollapsed("after loading");
			SELFTEST_PHASE(IN_MINE);
			return false;

		case IN_MINE:
		{
			// From the north: the way in from I13 is gone, and the strategic
			// move needs another sector before
			if (!visit.Step(UB::MINE_LEVEL, SGPSector(13, 8, 1))) return false;
			CheckTunnelClosed("when the squad enters I13-1");
			Save("i13-1");
			Load("i13-1");
			SELFTEST_PHASE(MINE_LOADED);
			return false;
		}

		case MINE_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckTunnelClosed("after loading in I13-1");
			Load("i13");
			SELFTEST_PHASE(BEFORE_LOADED);
			return false;

		case BEFORE_LOADED:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckStanding("after loading the game from before the explosions");
			// A merc's explosive on the tile, from where the squad stands
			Check(gpWorldLevelData[UB::MINE_ENTRANCE_BLAST_GRIDNO].pStructureHead != nullptr,
				ST::format("a structure stands on tile {}", UB::MINE_ENTRANCE_BLAST_GRIDNO));
			IgniteExplosion(merc, 0, UB::MINE_ENTRANCE_BLAST_GRIDNO, bomb_item, 0);
			frames = 0;
			SELFTEST_PHASE(MERC_BLAST);
			return false;
		}

		case MERC_BLAST:
		{
			if (!IsExplosionOver())
			{
				Check(++frames < WAIT_FRAMES, "the merc's explosion is over");
				return false;
			}
			CheckStanding("after a merc's explosion on its tile");

			// The player agrees to the fee without the money while another box
			// is up: the box about the money waits for it
			AddTransactionToPlayersBook(TRANSFER_FUNDS_TO_MERC, FIRST_MERC, GetWorldTotalMin(), -LaptopSaveInfo.iCurrentBalance);
			Check(LaptopSaveInfo.iCurrentBalance < GetProfile(UB::BIGGENS).sSalary, "the player cannot pay Biggens");
			gBoxes.clear();
			gOnMessageBox = RecordBox;
			UB::OnPayingRPCAnswered(UB::BIGGENS, true);
			DoMessageBox(MSG_BOX_BASIC_STYLE, "another box", GAME_SCREEN, MSG_BOX_FLAG_OK);
			UB::ShowPendingCannotAffordBox();
			Check(gBoxes == std::vector<ST::string>{ "another box" }, ST::format("the box about the money waits, {} boxes", gBoxes.size()));
			frames = 0;
			SELFTEST_PHASE(OTHER_BOX);
			return false;
		}

		case OTHER_BOX:
			if (!IsSettledIn(MSG_BOX_SCREEN))
			{
				Check(++frames < WAIT_FRAMES, "the other box comes");
				return false;
			}
			gMsgBox.bHandled = MSG_BOX_RETURN_OK;
			frames = 0;
			SELFTEST_PHASE(POOR_BOX);
			return false;

		case POOR_BOX:
		{
			ST::string const text = st_format_printf(*GCM->getNewString(NS_UB_CANNOT_AFFORD_NPC), GetProfile(UB::BIGGENS).zNickname);
			if (gBoxes.size() < 2 || !IsSettledIn(MSG_BOX_SCREEN))
			{
				Check(++frames < WAIT_FRAMES, "the box about the money comes once the other one has closed");
				return false;
			}
			Check(gBoxes.back() == text, ST::format("the box says \"{}\", not \"{}\"", text, gBoxes.back()));
			gMsgBox.bHandled = MSG_BOX_RETURN_OK;
			gOnMessageBox = nullptr;
			// Again, now with the money
			Load("i13");
			SELFTEST_PHASE(FEE_LOADED);
			return false;
		}

		case FEE_LOADED:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			// Biggens joins for his fee
			INT16 const fee = GetProfile(UB::BIGGENS).sSalary;
			if (LaptopSaveInfo.iCurrentBalance < fee)
			{
				AddTransactionToPlayersBook(ANONYMOUS_DEPOSIT, 0, GetWorldTotalMin(), fee);
			}
			UB::OnPayingRPCAnswered(UB::BIGGENS, true);
			frames = 0;
			SELFTEST_PHASE(PAYING);
			return false;
		}

		case PAYING:
			SkipLine();
			if (!FindSoldierByProfileIDOnPlayerTeam(UB::BIGGENS) || !TalkIsOver())
			{
				Check(++frames < WAIT_FRAMES, "Biggens joins the team for his fee");
				return false;
			}
			for (GridNo const exit : UB::MINE_EXIT_GRIDNOS)
			{
				Check(MayTakeExit(*merc, exit), ST::format("with Biggens on the team the squad may take the exit on {}", exit));
			}
			return true;

		case JA2_WARNING:
		case JA2_BOMBS:
		{
			Walk const walk = FollowWalk(*merc, phase == JA2_WARNING ? ACTION_ITEM_BIGGENS_WARNING : ACTION_ITEM_BIGGENS_BOMBS, target, frames);
			if (walk == Walk::Going)
			{
				Check(frames < WAIT_FRAMES, ST::format("{} walks on to {} (on {}, path {}/{})", merc->name, target,
					merc->sGridNo, merc->ubPathIndex, merc->ubPathDataSize));
				return false;
			}
			Check(walk == Walk::Arrived, ST::format("{} walks over action item {} of Jagged Alliance 2, stands on {}",
				merc->name, phase == JA2_WARNING ? 26 : 25, merc->sGridNo));
			// Devin has the slot of Biggens
			Check(CountQuotesOf(UB::BIGGENS) == 0, "Devin says nothing on the action item");
			if (phase == JA2_WARNING)
			{
				frames = 0;
				SELFTEST_PHASE(JA2_QUIET);
				return false;
			}
			gOnCharacterDialogue = nullptr;
			// An explosion without owner by the mine of Unfinished Business
			IgniteExplosion(nullptr, 0, UB::MINE_ENTRANCE_BLAST_GRIDNO, HAND_GRENADE, 0);
			frames = 0;
			SELFTEST_PHASE(JA2_BLAST);
			return false;
		}

		case JA2_QUIET:
			// The mercs say what they see on the way
			if (!TalkIsOver())
			{
				SkipLine();
				Check(++frames < WAIT_FRAMES, "the mercs stop talking");
				return false;
			}
			PlaceActionItem(merc->sGridNo, ACTION_ITEM_BIGGENS_BOMBS);
			target = WalkOverActionItem(*merc, { merc->sGridNo }, item_tile);
			frames = 0;
			SELFTEST_PHASE(JA2_BOMBS);
			return false;

		case JA2_BLAST:
			if (!IsExplosionOver())
			{
				Check(++frames < WAIT_FRAMES, "the explosion is over");
				return false;
			}
			// Leaving the sector writes its map temp file
			LeaveSector();
			for (MODIFY_MAP const& m : MapChanges(UB::MINE_SECTOR))
			{
				Check(m.ubType != SLM_REMOVE_EXIT_GRID, ST::format("the map temp file of I13 removes no exit, not the one on tile {}", m.usGridNo));
			}
			SLOGI("Self test: the map temp file of I13 has {} entries", MapChanges(UB::MINE_SECTOR).size());
			Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
			return true;
	}
	return false;
}
