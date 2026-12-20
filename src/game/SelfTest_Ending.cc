#include "SelfTest_Ending.h"
#include "SelfTest_Complex.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Handle_Items.h"
#include "Interface_Items.h"
#include "ItemModel.h"
#include "Items.h"
#include "JAScreens.h"
#include "Logger.h"
#include "MessageBoxScreen.h"
#include "Overhead.h"
#include "Queen_Command.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Ani.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "StrategicMap.h"
#include "Structure.h"
#include "Structure_Internals.h"
#include "TileDat.h"
#include "TileDef.h"
#include "UB_MainQuest.h"
#include "UnfinishedBusiness.h"
#include "VObject.h"
#include "WorldMan.h"
#include "World_Items.h"

#include <string_theory/format>

#include <map>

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


/** Nobody but Morris waits for the squad in L15-3 */
void RemoveEnemiesInL15_3()
{
	UNDERGROUND_SECTORINFO* const u = FindUnderGroundSector(UB::MISSILE_SECTOR);
	Check(u != nullptr, "L15-3 is a sector underground");
	u->ubNumAdmins = 0;
	u->ubNumTroops = 0;
	u->ubNumElites = 0;
}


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
	Check(e.fType == P2ITEMS && e.hTileSurface && e.usRegionIndex < e.hTileSurface->SubregionCount(),
		"the note shows on the ground as P2ITEMS 7");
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


/** A merc kills Morris, the way the game lets everybody die who has no life left */
void KillMorris()
{
	SOLDIERTYPE& s = Morris();
	s.attacker = &FirstMerc();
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
