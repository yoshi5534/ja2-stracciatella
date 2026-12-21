#include "SelfTest_Ending.h"
#include "SelfTest_Complex.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Action_Items.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Explosion_Control.h"
#include "FileMan.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Handle_Items.h"
#include "Handle_UI.h"
#include "History.h"
#include "Interface_Items.h"
#include "ItemModel.h"
#include "Items.h"
#include "JAScreens.h"
#include "LOS.h"
#include "Logger.h"
#include "MessageBoxScreen.h"
#include "OppList.h"
#include "Overhead.h"
#include "Queen_Command.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Add.h"
#include "Soldier_Ani.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Profile.h"
#include "Soldier_Tile.h"
#include "StrategicMap.h"
#include "Structure.h"
#include "Structure_Internals.h"
#include "TileDat.h"
#include "TileDef.h"
#include "Timer_Control.h"
#include "UB_MainQuest.h"
#include "UnfinishedBusiness.h"
#include "VObject.h"
#include "WorldMan.h"
#include "World_Items.h"

#include <string_theory/format>

#include <algorithm>
#include <map>
#include <vector>

using namespace SelfTest;

namespace
{

/** Where the squad comes from. The strategic movement needs a neighbour on
 * the same level, K15-3 doesn't exist. The squad arrives at an entry point
 * of the map, there is a message about it in the log. */
SGPSector const FROM(15, 11, 3);
/** Frames the game goes on after Morris has died */
constexpr int FRAMES_AFTER_DEATH = 100;
/** Frames the game goes on after the note has gone to other mercs */
constexpr int FRAMES_WITHOUT_MESSAGE = 100;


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

}


void SelfTest::RemoveEnemiesInL15_3()
{
	UNDERGROUND_SECTORINFO* const u = FindUnderGroundSector(UB::MISSILE_SECTOR);
	Check(u != nullptr, "L15-3 is a sector underground");
	u->ubNumAdmins = 0;
	u->ubNumTroops = 0;
	u->ubNumElites = 0;
}


namespace
{

/** How many notes the soldier carries */
int NotesOf(SOLDIERTYPE const& s)
{
	int notes = 0;
	for (OBJECTTYPE const& o : s.inv)
	{
		if (o.usItem == UB::MORRIS_NOTE_ITEM) notes += o.ubNumberOfObjects;
	}
	return notes;
}


SOLDIERTYPE& Morris()
{
	SOLDIERTYPE* const s = FindSoldierByProfileID(UB::MORRIS_PROFILE);
	Check(s && s->bInSector && s->bLife > 0, "Morris is alive in L15-3");
	return *s;
}


/** Morris stands where he waits and carries one note */
void CheckMorris(ST::string const& when)
{
	SOLDIERTYPE const& s = Morris();
	Check(s.bTeam == CIV_TEAM, ST::format("Morris is a civilian {}", when));
	Check(s.sGridNo == UB::MORRIS_GRIDNO, ST::format("Morris stands on tile {} {}, not on {}", UB::MORRIS_GRIDNO, when, s.sGridNo));
	Check(NotesOf(s) == 1, ST::format("Morris carries one note {}, not {}", when, NotesOf(s)));
	SLOGI("Self test: Morris carries his note in pocket {} {}", FindObj(&s, UB::MORRIS_NOTE_ITEM), when);
}


/** The note has a name and graphics from the data of Unfinished Business */
void CheckNoteItem()
{
	ItemModel const* const item = GCM->getItem(UB::MORRIS_NOTE_ITEM, ItemSystem::nothrow);
	Check(item != nullptr, "item 336 exists");
	Check(!item->getShortName().empty() && !item->getName().empty() && !item->getDescription().empty(),
		"the note has a name and a description");
	SLOGI("Self test: item 336 is \"{}\"", item->getName());

	// The image of Jagged Alliance 2 has too few for this one
	CSubVObject const small = GetSmallInventoryGraphicForItem(item);
	Check(small.first != nullptr && small.second == 144, "the small image of the note is number 144 of mdp1items.sti");

	// Throws if it isn't there
	SGPVObject* const big = AddVideoObjectFromFile(item->getInventoryGraphicBig().getPath());
	bool const big_ok = item->getInventoryGraphicBig().getSubImageIndex() < big->SubregionCount();
	DeleteVideoObject(big);
	Check(big_ok, "the big image of the note is p1item144.sti");

	UINT16 const tile = GetTileGraphicForItem(item);
	Check(tile < NUMBEROFTILES, "the note has a tile on the ground");
	TILE_ELEMENT const& e = gTileDatabase[tile];
	// As in the original: tileset 50 of the start sector has this image, tileset 0 not
	Check(e.fType == P1ITEMS && e.usRegionIndex == 144 && e.hTileSurface && e.usRegionIndex < e.hTileSurface->SubregionCount(),
		"the note shows on the ground as image 144 of P1ITEMS");
}


/** The note lies on Morris' tile, where the squad sees it */
void CheckNoteOnTheGround(ST::string const& when)
{
	INT32 index;
	Check(ItemTypeExistsAtLocation(UB::MORRIS_GRIDNO, UB::MORRIS_NOTE_ITEM, 0, &index),
		ST::format("the note lies on tile {} {}", UB::MORRIS_GRIDNO, when));
	Check(GetWorldItem(index).bVisible == VISIBLE, ST::format("the note is visible {}", when));
}


std::map<SOLDIERTYPE const*, INT8> MoraleOfMercs()
{
	std::map<SOLDIERTYPE const*, INT8> morale;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector) morale[s] = s->bMorale;
	}
	return morale;
}


/** A merc kills Morris, the way the game lets everybody die who has no life
 * left. The merc stands next to him, as a merc who shoots him sees him: what
 * Morris carries shows only where the squad sees it, as in the original. */
void KillMorris()
{
	SOLDIERTYPE& s = Morris();
	SOLDIERTYPE& killer = FirstMerc();
	bool there = false;
	for (GridNo g = 0; g < WORLD_MAX && !there; ++g)
	{
		if (PythSpacesAway(s.sGridNo, g) > 1 || !NewOKDestination(&killer, g, TRUE, 0)) continue;
		there = TeleportSoldier(killer, g, false);
	}
	Check(there, "a merc goes next to Morris");
	s.attacker = &killer;
	s.bLife = 0;
	BOOLEAN made_corpse;
	HandleSoldierDeath(&s, &made_corpse);
	Check(s.uiStatusFlags & SOLDIER_DEAD, "Morris is dead");
}


/** The base structure of the control panel on its tile */
STRUCTURE* ControlPanel()
{
	STRUCTURE* const s = FindStructure(UB::CONTROL_PANEL_GRIDNO, STRUCTURE_GENERIC);
	Check(s != nullptr, ST::format("the control panel stands on tile {}", UB::CONTROL_PANEL_GRIDNO));
	return FindBaseStructure(s);
}


/** The tile graphic of the control panel */
UINT16 ControlPanelGraphic()
{
	LEVELNODE const* const n = FindLevelNodeBasedOnStructure(ControlPanel());
	Check(n != nullptr, "the control panel has a graphic");
	return n->usIndex;
}


/** The switch of the missiles behind the control panel */
WORLDITEM const& MissileSwitch()
{
	INT32 index;
	Check(ItemTypeExistsAtLocation(UB::CONTROL_PANEL_GRIDNO, SWITCH, 0, &index),
		ST::format("the switch lies on tile {}", UB::CONTROL_PANEL_GRIDNO));
	return GetWorldItem(index);
}


/** What the closed control panel looks like when the squad comes */
struct ClosedPanel
{
	DB_STRUCTURE_REF const* structure;
	UINT16 graphic;
	INT8 partner_delta;
};


ClosedPanel LookAtClosedPanel()
{
	STRUCTURE const* const s = ControlPanel();
	ClosedPanel const p{ s->pDBStructureRef, ControlPanelGraphic(), s->pDBStructureRef->pDBStructure->bPartnerDelta };
	Check(p.partner_delta != NO_PARTNER_STRUCTURE, "the control panel can be opened");
	SLOGI("Self test: the control panel is graphic {}, structure flags 0x{x}, partner delta {}", p.graphic, s->fFlags, p.partner_delta);
	return p;
}


void CheckPanelClosed(ClosedPanel const& closed, ST::string const& when)
{
	WORLDITEM const& w = MissileSwitch();
	Check(w.bVisible != VISIBLE, ST::format("the switch is hidden {}", when));
	Check(w.o.bTrap > 0, ST::format("the switch is trapped {}", when));
	Check(ControlPanel()->pDBStructureRef == closed.structure && ControlPanelGraphic() == closed.graphic,
		ST::format("the control panel is closed {}", when));
}


void CheckPanelOpen(ClosedPanel const& closed, ST::string const& when)
{
	WORLDITEM const& w = MissileSwitch();
	Check(w.bVisible == VISIBLE, ST::format("the switch shows {}", when));
	Check(w.o.bTrap == 0, ST::format("the switch has no trap {}", when));
	Check(ControlPanel()->pDBStructureRef == closed.structure + closed.partner_delta,
		ST::format("the control panel is open {}", when));
	Check(ControlPanelGraphic() == closed.graphic + closed.partner_delta,
		ST::format("the open control panel shows its own graphic {}, not {}", when, ControlPanelGraphic()));
}


/** Another merc of the squad in the sector than this one */
SOLDIERTYPE& OtherMerc(SOLDIERTYPE const& than)
{
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s != &than && s->bInSector && s->bLife >= OKLIFE) return *s;
	}
	Check(false, "there is another merc in the sector");
	return FirstMerc();
}


/** The merc picks up the note where it lies, as after walking there */
void PickUpNote(SOLDIERTYPE& s, GridNo const gridno)
{
	INT32 index;
	Check(ItemTypeExistsAtLocation(gridno, UB::MORRIS_NOTE_ITEM, 0, &index), ST::format("the note lies on tile {}", gridno));
	SoldierGetItemFromWorld(&s, index, gridno, 0, nullptr);
	Check(NotesOf(s) == 1, ST::format("{} carries the note", s.name));
}


/** The merc who carries the note gives it on to another one, who drops it.
 * A third merc picks it up from the ground. */
void PassTheNoteOn()
{
	SOLDIERTYPE* from = nullptr;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && NotesOf(*s) == 1) from = s;
	}
	Check(from != nullptr, "a merc carries the note");
	INT8 const slot = FindObj(from, UB::MORRIS_NOTE_ITEM);
	OBJECTTYPE note = from->inv[slot];
	DeleteObj(&from->inv[slot]);

	SOLDIERTYPE& to = OtherMerc(*from);
	Check(AutoPlaceObject(&to, &note, FALSE), "the note goes to another merc");
	Check(NotesOf(to) == 1, "the other merc carries the note");

	INT8 const slot2 = FindObj(&to, UB::MORRIS_NOTE_ITEM);
	OBJECTTYPE dropped = to.inv[slot2];
	DeleteObj(&to.inv[slot2]);
	AddItemToPool(to.sGridNo, &dropped, VISIBLE, 0, 0, 0);
	PickUpNote(*from, to.sGridNo);
}

}


bool SelfTest::MorrisStep()
{
	static enum { START, LANDING, IN_L15_3, LOADED_ALIVE, AGAIN_IN_L15_3, DEAD, LOADED_DEAD, BACK_IN_L15_3 } phase = START;
	static Entry entry;
	static int frames = 0;
	static std::map<SOLDIERTYPE const*, INT8> morale;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			if (!UB::IsActive())
			{
				Check(!GCM->getItem(UB::MORRIS_NOTE_ITEM, ItemSystem::nothrow), "Jagged Alliance 2 has no item 336");
				Check(GetProfile(UB::MORRIS_PROFILE).sSector != UB::MISSILE_SECTOR, "profile 75 is not in L15-3");
				Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
				return true;
			}
			CheckNoteItem();
			RemoveEnemiesInL15_3();
			entry.Leave();
			phase = IN_L15_3;
			return false;

		case IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			CheckMorris("when the squad comes");
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::NotPickedUp, "nobody has picked up the note");
			Save("alive");
			Load("alive");
			phase = LOADED_ALIVE;
			return false;

		case LOADED_ALIVE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckMorris("after loading");
			entry.Leave();
			phase = AGAIN_IN_L15_3;
			return false;

		case AGAIN_IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			CheckMorris("when the squad comes again");
			morale = MoraleOfMercs();
			KillMorris();
			CheckNoteOnTheGround("when Morris has died");
			frames = 0;
			phase = DEAD;
			return false;

		case DEAD:
			// The game goes on, the end of Jagged Alliance 2 doesn't begin
			Check(!(gTacticalStatus.uiFlags & (IN_ENDGAME_SEQUENCE | IN_DEIDRANNA_ENDGAME)), "no end game begins");
			Check(guiCurrentScreen == GAME_SCREEN, "the game stays in the tactical view");
			if (++frames < FRAMES_AFTER_DEATH) return false;
			Check(MoraleOfMercs() == morale, "the death of Morris doesn't change the morale of the mercs");
			CheckNoteOnTheGround("a while after Morris has died");
			Save("dead");
			Load("dead");
			phase = LOADED_DEAD;
			return false;

		case LOADED_DEAD:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckNoteOnTheGround("after loading");
			entry.Leave();
			phase = BACK_IN_L15_3;
			return false;

		case BACK_IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			Check(!FindSoldierByProfileID(UB::MORRIS_PROFILE), "Morris doesn't come back");
			CheckNoteOnTheGround("when the squad comes back");
			return true;
	}
	return false;
}


bool SelfTest::ControlPanelStep()
{
	static enum { START, LANDING, JA2_POCKET, IN_L15_3, NOTE_MESSAGE, PANEL_OPEN, PASSED_ON, LOADED, AGAIN_IN_L15_3 } phase = START;
	static Entry entry;
	static int frames = 0;
	static ClosedPanel closed;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			if (!UB::IsActive())
			{
				OBJECTTYPE o;
				CreateItem(CANTEEN, 100, &o);
				Check(AutoPlaceObject(&FirstMerc(), &o, TRUE), "a merc takes up a canteen");
				frames = 0;
				phase = JA2_POCKET;
				return false;
			}
			RemoveEnemiesInL15_3();
			entry.Leave();
			phase = IN_L15_3;
			return false;

		case JA2_POCKET:
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "Jagged Alliance 2 shows no message for an item in a pocket");
			if (++frames < FRAMES_WITHOUT_MESSAGE) return false;
			Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
			return true;

		case IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			closed = LookAtClosedPanel();
			CheckPanelClosed(closed, "before the note is picked up");
			KillMorris();
			CheckNoteOnTheGround("when Morris has died");
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::NotPickedUp, "nobody has picked up the note");
			PickUpNote(FirstMerc(), UB::MORRIS_GRIDNO);
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::PickedUp, "the note is picked up");
			phase = NOTE_MESSAGE;
			return false;

		case NOTE_MESSAGE:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gMsgBox.usFlags == MSG_BOX_FLAG_OK, "the player is told what the note says, not asked");
			CheckPanelClosed(closed, "while the message is open");
			PressKey(SDLK_RETURN);
			phase = PANEL_OPEN;
			return false;

		case PANEL_OPEN:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckPanelOpen(closed, "once the message is closed");
			UB::RevealControlPanel();
			CheckPanelOpen(closed, "when it is revealed once more");
			PassTheNoteOn();
			frames = 0;
			phase = PASSED_ON;
			return false;

		case PASSED_ON:
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "the note shows no other message");
			if (++frames < FRAMES_WITHOUT_MESSAGE) return false;
			CheckPanelOpen(closed, "after the note has gone to other mercs");
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::PickedUp, "the note stays picked up");
			Save("open");
			Load("open");
			phase = LOADED;
			return false;

		case LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckPanelOpen(closed, "after loading");
			entry.Leave();
			phase = AGAIN_IN_L15_3;
			return false;

		case AGAIN_IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			CheckPanelOpen(closed, "when the squad comes again");
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "entering L15-3 again shows no message");
			return true;
	}
	return false;
}


namespace
{

/** Frames the game goes on after action 29, where it does nothing */
constexpr int FRAMES_AFTER_ACTION = 100;
/** Frames the explosion queue may take to set off what a switch triggers */
constexpr int MAX_FRAMES_FOR_SWITCH = 100;
constexpr INT8 MINE_CORRIDOR_FREQUENCY = 56;
/** The doors of the elevator, which the missile switch opens */
constexpr GridNo ELEVATOR_DOORS[] = { 14267, 15707 };
/** Game clock time from the switch to the frame in which the test sees it, at most */
constexpr UINT32 MAX_FRAME_MS = 500;


/** How often the history says that the quest to destroy the missiles ended */
int QuestEndsInHistory()
{
	AutoSGPFile f(GCM->tempFiles()->openForReading(HISTORY_DATA_FILE));
	int ends = 0;
	// Code, second code, date, sector x, y, z and a byte of padding
	BYTE record[12];
	for (auto left = f->size(); left >= sizeof(record); left -= sizeof(record))
	{
		f->read(record, sizeof(record));
		if (record[0] == HISTORY_QUEST_FINISHED && record[1] == QUEST_DESTROY_MISSLES) ++ends;
	}
	return ends;
}


/** The world bombs of action items with this action */
std::vector<WORLDBOMB const*> ActionItems(INT8 const action)
{
	std::vector<WORLDBOMB const*> items;
	CFOR_EACH_WORLD_BOMB(wb)
	{
		OBJECTTYPE const& o = GetWorldItem(wb.iItemIndex).o;
		if (o.usItem == ACTION_ITEM && o.bActionValue == action) items.push_back(&wb);
	}
	return items;
}


/** Has the explosion queue set off all it had? */
bool IsQueueDone()
{
	return !gfExplosionQueueActive;
}


/** Nothing of the end has happened */
void CheckNoEnding(ST::string const& when)
{
	Check(gubQuest[QUEST_DESTROY_MISSLES] != QUESTDONE, ST::format("the quest to destroy the missiles goes on {}", when));
	Check(!UB::EndingBeginsAt(), ST::format("no end waits {}", when));
	Check(UB::LoadMainQuestState().ending == UB::Ending::None, ST::format("the end has not begun {}", when));
}


/** Nothing of the end has happened in Unfinished Business, and the squad can act */
void CheckNoEndingAndUnlocked(ST::string const& when)
{
	CheckNoEnding(when);
	Check(!gfDisableRegionActive, ST::format("the interface is not locked {}", when));
}


/** Jagged Alliance 2 has no action item 29 on its maps: one in the middle of
 * the map is set off. The helicopter is still dropping the squad. */
void SetOffAction29InJA2()
{
	GridNo const gridno = WORLD_MAX / 2 + WORLD_COLS / 2;
	Check(GridNoOnVisibleWorldTile(gridno), "the middle of the map is on it");
	OBJECTTYPE o;
	CreateItem(ACTION_ITEM, 100, &o);
	o.bActionValue   = ACTION_ITEM_SEE_POWER_GEN_FAN;
	o.bDetonatorType = BOMB_PRESSURE;
	o.fFlags        |= OBJECT_ARMED_BOMB;
	AddItemToPool(gridno, &o, INVISIBLE, 0, WORLD_ITEM_ARMED_BOMB, 0);
	SetOffBombsInGridNo(&FirstMerc(), gridno, TRUE, 0);
}


/** Set off every action item 29 of the map, as if mercs saw the fan */
void SetOffAction29InJ13()
{
	std::vector<WORLDBOMB const*> const items = ActionItems(ACTION_ITEM_SEE_POWER_GEN_FAN);
	Check(!items.empty(), "J13 has action items 29");
	std::vector<std::pair<GridNo, UINT8>> tiles;
	for (WORLDBOMB const* wb : items)
	{
		WORLDITEM const& w = GetWorldItem(wb->iItemIndex);
		tiles.emplace_back(w.sGridNo, w.ubLevel);
	}
	SLOGI("Self test: {} action items 29 in J13", tiles.size());
	for (auto const& [gridno, level] : tiles)
	{
		SetOffBombsInGridNo(&FirstMerc(), gridno, TRUE, level);
	}
}


/** The pressure items that the switch on 12068 arms, and whether they are disabled */
std::map<INT32, bool> MinesOfTheCorridor()
{
	std::vector<GridNo> tiles;
	for (WORLDBOMB const* wb : ActionItems(ACTION_ITEM_TOGGLE_PRESSURE_ITEMS))
	{
		WORLDITEM const& w = GetWorldItem(wb->iItemIndex);
		if (w.o.bFrequency == MINE_CORRIDOR_FREQUENCY) tiles.push_back(w.sGridNo);
	}
	std::map<INT32, bool> mines;
	CFOR_EACH_WORLD_BOMB(wb)
	{
		WORLDITEM const& w = GetWorldItem(wb.iItemIndex);
		if (w.o.bDetonatorType != BOMB_PRESSURE) continue;
		if (std::find(tiles.begin(), tiles.end(), w.sGridNo) == tiles.end()) continue;
		mines[wb.iItemIndex] = w.o.fFlags & OBJECT_DISABLED_BOMB;
	}
	return mines;
}


/** The switch on 12068 */
OBJECTTYPE const& MineCorridorSwitch()
{
	INT32 index;
	Check(ItemTypeExistsAtLocation(UB::MINE_CORRIDOR_SWITCH_GRIDNO, SWITCH, 0, &index),
		ST::format("a switch lies on tile {}", UB::MINE_CORRIDOR_SWITCH_GRIDNO));
	OBJECTTYPE const& o = GetWorldItem(index).o;
	Check(o.bDetonatorType == BOMB_PRESSURE && o.bFrequency == MINE_CORRIDOR_FREQUENCY,
		"the switch on 12068 is a pressure switch for the mines");
	return o;
}


/** A merc steps onto the switch on 12068, as the game does when he walks over it */
void StepOnMineCorridorSwitch()
{
	SetOffBombsInGridNo(&FirstMerc(), UB::MINE_CORRIDOR_SWITCH_GRIDNO, FALSE, 0);
}

}


void SelfTest::OpenControlPanel()
{
	UB::MainQuestState state = UB::LoadMainQuestState();
	state.note = UB::MorrisNote::PickedUp;
	UB::SaveMainQuestState(state);
	UB::RevealControlPanel();
	Check(MissileSwitch().bVisible == VISIBLE && MissileSwitch().o.bTrap == 0, "the switch shows");
}


namespace
{

/** All mercs but one go to the switch, as the player needs to. The one who
 * stays where the squad arrived finds no way to the elevator. Returns him. */
SOLDIERTYPE const& GatherAtTheSwitch()
{
	std::vector<SOLDIERTYPE*> squad;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE) squad.push_back(s);
	}
	Check(squad.size() > 1, "the squad is in L15-3");
	SOLDIERTYPE const& left = *squad.back();
	squad.pop_back();
	for (SOLDIERTYPE* const s : squad)
	{
		bool there = false;
		for (GridNo g = 0; g < WORLD_MAX && !there; ++g)
		{
			if (PythSpacesAway(UB::CONTROL_PANEL_GRIDNO, g) > 4 || !NewOKDestination(s, g, TRUE, 0)) continue;
			there = TeleportSoldier(*s, g, false);
		}
		Check(there, ST::format("{} goes to the switch", s->name));
	}
	return left;
}


/** Where the mercs stand who run to the elevator */
std::map<SOLDIERTYPE const*, GridNo> MercsWhoRun()
{
	std::map<SOLDIERTYPE const*, GridNo> mercs;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE && s->sSector == UB::MISSILE_SECTOR) mercs[s] = s->sGridNo;
	}
	return mercs;
}

}


void SelfTest::UseMissileSwitch()
{
	INT32 index;
	Check(ItemTypeExistsAtLocation(UB::CONTROL_PANEL_GRIDNO, SWITCH, 0, &index), "the switch lies behind the panel");
	SoldierGetItemFromWorld(&FirstMerc(), index, UB::CONTROL_PANEL_GRIDNO, 0, nullptr);
}


SOLDIERTYPE& SelfTest::EnemyInSight()
{
	UNDERGROUND_SECTORINFO* const u = FindUnderGroundSector(UB::MISSILE_SECTOR);
	u->ubNumTroops = 1;
	u->ubTroopsInBattle = 1;
	SOLDIERTYPE* const enemy = TacticalCreateEnemySoldier(SOLDIER_CLASS_ARMY);
	Check(enemy != nullptr, "an enemy can be created");
	GridNo const squad = FirstMerc().sGridNo;
	GridNo tile = NOWHERE;
	for (GridNo g = 0; g < WORLD_MAX; ++g)
	{
		INT16 const d = PythSpacesAway(squad, g);
		if (d < 3 || d > 5 || !GridNoOnVisibleWorldTile(g) || !IsLocationSittableExcludingPeople(g, FALSE)) continue;
		if (!SoldierTo3DLocationLineOfSightTest(&FirstMerc(), g, 0, 3, 6, TRUE)) continue;
		tile = g;
		break;
	}
	Check(tile != NOWHERE, "there is a tile near the squad in its sight");
	enemy->sInsertionGridNo = tile;
	enemy->bOrders = STATIONARY;
	AddSoldierToSector(enemy);
	AllTeamsLookForAll(FALSE);
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) EnterCombatMode(OUR_TEAM);
	Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle is turn-based");
	Check(gTacticalStatus.ubCurrentTeam == OUR_TEAM, "it is the turn of the squad");
	Check(FirstMerc().bOppList[enemy->ubID] == SEEN_CURRENTLY, "the squad sees the enemy");
	SLOGI("Self test: an enemy on tile {}, the first merc on {}", enemy->sGridNo, squad);
	return *enemy;
}


namespace
{

/** From the switch to the begin of the end, step by step. Called once per
 * frame from the moment the player answers yes, returns true once the end
 * has begun. */
class MissileSwitchUse
{
public:
	void Start(ST::string const& how, SOLDIERTYPE const& left_behind)
	{
		when = how;
		phase = WAITING_FOR_SWITCH;
		frames = 0;
		mercs = MercsWhoRun();
		left = &left_behind;
		left_on = left->sGridNo;
		mercs.erase(left);
		Check(!mercs.empty(), "mercs are at the switch");
		Check(QuestEndsInHistory() == 0, "the history has no end of quest 23 yet");
	}

	bool Step()
	{
		switch (phase)
		{
			case WAITING_FOR_SWITCH:
				if (!UB::EndingBeginsAt())
				{
					Check(++frames < MAX_FRAMES_FOR_SWITCH, ST::format("the switch sets off action 29 {}", when));
					Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTINPROGRESS, ST::format("the quest goes on until action 29 {}", when));
					return false;
				}
				pressed_at = GetJA2Clock();
				begins_at = *UB::EndingBeginsAt();
				// The switch was pressed in this frame or the one before
				Check(begins_at > pressed_at && begins_at - pressed_at <= UB::ENDING_DELAY_MS && begins_at - pressed_at + MAX_FRAME_MS >= UB::ENDING_DELAY_MS,
					ST::format("the end is to begin 2 s after the switch {}, not {} ms", when, begins_at - pressed_at));
				Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTDONE, ST::format("the quest to destroy the missiles is done {}", when));
				Check(QuestEndsInHistory() == 1, ST::format("the history notes the end of quest 23 once {}", when));
				CheckMercsRun();
				phase = WAITING_FOR_END;
				return false;

			case WAITING_FOR_END:
				if (UB::EndingBeginsAt())
				{
					Check(*UB::EndingBeginsAt() == begins_at, ST::format("the end keeps its time {}", when));
					Check(gfDisableRegionActive, ST::format("the interface stays locked while the end waits {}", when));
					Check(UB::LoadMainQuestState().ending == UB::Ending::None, ST::format("the end waits {}", when));
					return false;
				}
				Check(GetJA2Clock() >= begins_at, ST::format("the end begins 2 s after the switch {}, not before", when));
				Check(UB::LoadMainQuestState().ending == UB::Ending::Running, ST::format("the end has begun {}", when));
				for (GridNo const door : ELEVATOR_DOORS)
				{
					STRUCTURE const* const s = FindStructure(door, STRUCTURE_ANYDOOR);
					Check(s && s->fFlags & STRUCTURE_OPEN, ST::format("the elevator door on {} is open {}", door, when));
				}
				Check(left->sGridNo == left_on, ST::format("{}, who finds no way, stays on {} {}", left->name, left_on, when));
				SLOGI("Self test: the end began {} ms after the switch {}", GetJA2Clock() - pressed_at, when);
				return true;
		}
		return false;
	}

private:
	/** Every merc in L15-3 who can runs to the elevator door nearer to him */
	void CheckMercsRun() const
	{
		for (auto const& [s, from] : mercs)
		{
			GridNo const to = UB::NearestElevator(from);
			Check(s->sFinalDestination == to,
				ST::format("{} goes from {} to the elevator on {} {}, not to {}", s->name, from, to, when, s->sFinalDestination));
		}
	}

	enum { WAITING_FOR_SWITCH, WAITING_FOR_END } phase = WAITING_FOR_SWITCH;
	ST::string when;
	int frames = 0;
	std::map<SOLDIERTYPE const*, GridNo> mercs;
	SOLDIERTYPE const* left = nullptr;
	GridNo left_on = NOWHERE;
	UINT32 pressed_at = 0;
	UINT32 begins_at = 0;
};

}


bool SelfTest::MissileSwitchStep()
{
	static enum { START, LANDING, JA2_ACTION, IN_J13, J13_ACTION, IN_L15_3, MINES_ONCE, MINES_TWICE,
		BEFORE_SWITCH, SWITCH_QUESTION, RUNNING, TO_MAIN_MENU, LOADED_FOR_COMBAT, COMBAT_QUESTION, COMBAT_RUNNING } phase = START;
	static Entry entry;
	static int frames = 0;
	static std::map<INT32, bool> mines;
	static MissileSwitchUse use;
	static SOLDIERTYPE const* left = nullptr;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			if (!UB::IsActive())
			{
				SetOffAction29InJA2();
				frames = 0;
				phase = JA2_ACTION;
				return false;
			}
			// Nobody but the squad in J13 and L15-3
			{
				SECTORINFO& j13 = SectorInfo[UB::POWER_PLANT_SECTOR.AsByte()];
				j13.ubNumAdmins = 0;
				j13.ubNumTroops = 0;
				j13.ubNumElites = 0;
			}
			RemoveEnemiesInL15_3();
			entry.Leave();
			phase = IN_J13;
			return false;

		case JA2_ACTION:
			if (++frames < FRAMES_AFTER_ACTION) return false;
			Check(IsQueueDone(), "the action item has been set off");
			CheckNoEnding("after action 29 in Jagged Alliance 2");
			Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTNOTSTARTED, "Jagged Alliance 2 has not started quest 23");
			Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
			return true;

		case IN_J13:
			if (!entry.Step(UB::POWER_PLANT_SECTOR, SGPSector(12, UB::POWER_PLANT_SECTOR.y))) return false;
			SetOffAction29InJ13();
			frames = 0;
			phase = J13_ACTION;
			return false;

		case J13_ACTION:
			if (++frames < FRAMES_AFTER_ACTION) return false;
			Check(IsQueueDone(), "the action items in J13 have been set off");
			CheckNoEndingAndUnlocked("after action 29 in J13");
			entry.Leave();
			phase = IN_L15_3;
			return false;

		case IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			OpenControlPanel();
			left = &GatherAtTheSwitch();
			Save("before");
			mines = MinesOfTheCorridor();
			Check(mines.size() == 16, ST::format("16 mines lie in the corridor, not {}", mines.size()));
			Check(!(MineCorridorSwitch().fFlags & OBJECT_DISABLED_BOMB), "the switch on 12068 works");
			StepOnMineCorridorSwitch();
			frames = 0;
			phase = MINES_ONCE;
			return false;

		case MINES_ONCE:
			if (!IsQueueDone())
			{
				Check(++frames < MAX_FRAMES_FOR_SWITCH, "the switch on 12068 sets off its action items");
				return false;
			}
			for (auto const& [index, disabled] : MinesOfTheCorridor())
			{
				Check(disabled != mines[index], ST::format("the switch on 12068 toggles the mine on {}", GetWorldItem(index).sGridNo));
			}
			Check(MineCorridorSwitch().fFlags & OBJECT_DISABLED_BOMB, "the switch on 12068 works no more");
			mines = MinesOfTheCorridor();
			StepOnMineCorridorSwitch();
			frames = 0;
			phase = MINES_TWICE;
			return false;

		case MINES_TWICE:
			if (++frames < FRAMES_AFTER_ACTION) return false;
			Check(MinesOfTheCorridor() == mines, "walking over 12068 again leaves the mines as they are");
			CheckNoEndingAndUnlocked("after the switch on 12068");
			// The mines as before, the mercs are going to run
			Load("before");
			phase = BEFORE_SWITCH;
			return false;

		case BEFORE_SWITCH:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckNoEndingAndUnlocked("before the switch");
			UseMissileSwitch();
			frames = 0;
			phase = SWITCH_QUESTION;
			return false;

		case SWITCH_QUESTION:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gMsgBox.usFlags == MSG_BOX_FLAG_YESNO, "the player is asked whether to use the switch");
			use.Start("out of combat", *left);
			PressKey(SDLK_RETURN);
			phase = RUNNING;
			return false;

		case RUNNING:
			if (!use.Step()) return false;
			// Pressing it again does nothing. Once the screen has faded out
			// L15-3 is gone, so it is now, before that.
			UB::OnMissileSwitch();
			Check(!UB::EndingBeginsAt(), "the switch pressed again starts no other end");
			Check(QuestEndsInHistory() == 1, "the history notes the end of quest 23 only once");
			phase = TO_MAIN_MENU;
			return false;

		case TO_MAIN_MENU:
			// The test ending follows the end to the credits
			if (guiCurrentScreen == CREDIT_SCREEN) PressKey(SDLK_ESCAPE);
			if (guiCurrentScreen != MAINMENU_SCREEN) return false;
			Load("before");
			phase = LOADED_FOR_COMBAT;
			return false;

		case LOADED_FOR_COMBAT:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckNoEndingAndUnlocked("after loading");
			EnemyInSight();
			UseMissileSwitch();
			phase = COMBAT_QUESTION;
			return false;

		case COMBAT_QUESTION:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle goes on");
			use.Start("in turn-based combat", *left);
			PressKey(SDLK_RETURN);
			phase = COMBAT_RUNNING;
			return false;

		case COMBAT_RUNNING:
			if (!use.Step()) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the end begins in the battle");
			return true;
	}
	return false;
}
