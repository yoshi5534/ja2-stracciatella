#include "SelfTest_Ending.h"
#include "SelfTest_Complex.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Action_Items.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Explosion_Control.h"
#include "Faces.h"
#include "FileMan.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "Game_Init.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Handle_Items.h"
#include "Handle_UI.h"
#include "History.h"
#include "Interface_Dialogue.h"
#include "Interface_Items.h"
#include "ItemModel.h"
#include "Items.h"
#include "JAScreens.h"
#include "LOS.h"
#include "Logger.h"
#include "MessageBoxScreen.h"
#include "NPC.h"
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
#include "TeamTurns.h"
#include "TileDat.h"
#include "TileDef.h"
#include "Timer_Control.h"
#include "UB_Dialogue.h"
#include "UB_MainQuest.h"
#include "UB_Morris.h"
#include "UnfinishedBusiness.h"
#include "VObject.h"
#include "WorldMan.h"
#include "World_Items.h"

#include <string_theory/format>

#include <algorithm>
#include <map>
#include <optional>
#include <utility>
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
void GoNextToMorris(SOLDIERTYPE& merc)
{
	SOLDIERTYPE const& s = Morris();
	bool there = false;
	for (GridNo g = 0; g < WORLD_MAX && !there; ++g)
	{
		if (PythSpacesAway(s.sGridNo, g) > 1 || !NewOKDestination(&merc, g, TRUE, 0)) continue;
		there = TeleportSoldier(merc, g, false);
	}
	Check(there, ST::format("{} goes next to Morris", merc.name));
}


void KillMorris()
{
	SOLDIERTYPE& s = Morris();
	SOLDIERTYPE& killer = FirstMerc();
	GoNextToMorris(killer);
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


namespace
{

/** The player's own character of HireMercs(), who has the quotes of
 * Unfinished Business. He stands in for Gaston, for whom the same rules
 * hold here. Not in the first squad unless swapped in. */
constexpr ProfileID IMP = NUM_HIRED - 1;
/** A merc of A.I.M. in the first squad, who is not FirstMerc() */
constexpr ProfileID AIM = 1;
/** How long the test waits for the mercs to finish talking or for a turn,
 * in real time. A skipped line still lasts 300 ms. */
constexpr UINT32 MAX_MS_WAITING = 60000;
char const SAY_HI_KEY[]    = "ub.morris.say_hi";
char const HURT_KEY[]      = "ub.morris.hurt";
char const NOTE_MERC_KEY[] = "ub.morris.note_merc";
char const NOTE_KEY[]      = "ub.quest.note";

/** The quotes since the test began to listen */
std::vector<std::pair<ProfileID, UINT16>> gQuotes;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}


void Listen()
{
	gQuotes.clear();
	gOnCharacterDialogue = RecordQuote;
}


/** Who has said the quote */
std::vector<ProfileID> SaidBy(UINT16 const quote)
{
	std::vector<ProfileID> who;
	for (auto const& [merc, q] : gQuotes)
	{
		if (q == quote) who.push_back(merc);
	}
	return who;
}


/** How many lines the character has said */
size_t LinesOf(ProfileID const character)
{
	return std::count_if(gQuotes.begin(), gQuotes.end(), [=](auto const& q) { return q.first == character; });
}


ST::string Heard()
{
	ST::string s;
	for (auto const& [merc, q] : gQuotes) s += ST::format(" {}:{}", merc, q);
	return s.empty() ? ST::string(" none") : s;
}


SOLDIERTYPE& Merc(ProfileID const id)
{
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(id);
	Check(s != nullptr, ST::format("merc {} is on the team", id));
	return *s;
}


bool SaysHi()
{
	return g_gameStates.HasKey(SAY_HI_KEY) && g_gameStates.Get<bool>(SAY_HI_KEY);
}


ProfileID ProfileIn(char const* const key)
{
	return g_gameStates.HasKey(key) ? static_cast<ProfileID>(g_gameStates.Get<int32_t>(key)) : NO_PROFILE;
}


bool MorrisHasGreeted()
{
	return GetProfile(UB::MORRIS_PROFILE).ubMiscFlags2 & PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE;
}


/** The seconds until the delayed quote of event 80 comes, if it waits */
std::optional<UINT32> DelayedIn(UINT16 const quote)
{
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID == EVENT_UB_DELAYED_MERC_QUOTE && e->uiParam >> 16 == quote) return e->uiTimeStamp - GetWorldTotalSeconds();
	}
	return std::nullopt;
}


/** Fails once a wait that began at since (0 until it begins) has lasted
 * MAX_MS_WAITING */
void CheckInTime(UINT32& since, ST::string const& what)
{
	UINT32 const now = GetJA2Clock();
	if (since == 0) since = std::max(now, 1u);
	Check(now - since < MAX_MS_WAITING, what);
}


/** Returns true once nobody talks anymore and no talk menu is open or about
 * to open. Lines are skipped and a talk menu that waits is closed, as the
 * player can. */
bool Quiet(UINT32& since, ST::string const& what)
{
	if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
	if (TalkMenuWaits()) DeleteTalkingMenu();
	if (!DialogueQueueIsEmptyAndNobodyIsTalking() || gfInTalkPanel || gfWaitingForTriggerTimer || gTacticalStatus.uiFlags & ENGAGED_IN_CONV)
	{
		CheckInTime(since, what);
		return false;
	}
	since = 0;
	return true;
}


/** The merc turns to the tile, so that he sees what is there */
void Face(SOLDIERTYPE& merc, GridNo const gridno)
{
	UINT8 const dir = static_cast<UINT8>(GetDirectionFromGridNo(gridno, &merc));
	EVENT_SetSoldierDirection(&merc, dir);
	merc.bDesiredDirection = dir;
}


/** A soldier of the profile stands next to the merc, who turns to him and
 * sees him, on the civilians' team */
SOLDIERTYPE& CreateCharacterInSightOf(ProfileID const profile, SOLDIERTYPE& merc)
{
	GridNo tile = NOWHERE;
	for (GridNo g = 0; g < WORLD_MAX && tile == NOWHERE; ++g)
	{
		INT16 const d = PythSpacesAway(merc.sGridNo, g);
		if (d < 1 || d > 2 || !GridNoOnVisibleWorldTile(g) || !IsLocationSittableExcludingPeople(g, FALSE) || WhoIsThere2(g, 0)) continue;
		if (SoldierTo3DLocationLineOfSightTest(&merc, g, 0, 3, 6, TRUE)) tile = g;
	}
	Check(tile != NOWHERE, ST::format("there is a tile in the sight of {}", merc.name));
	SOLDIERCREATE_STRUCT c{};
	c.bTeam            = CIV_TEAM;
	c.ubProfile        = profile;
	c.sSector          = gWorldSector;
	SOLDIERTYPE* const s = TacticalCreateSoldier(c);
	Check(s != nullptr, ST::format("profile {} can be created", profile));
	s->sInsertionGridNo = tile;
	s->bOrders = STATIONARY;
	AddSoldierToSector(s);
	Face(merc, s->sGridNo);
	AllTeamsLookForAll(FALSE);
	return *s;
}


/** Morris carries nothing but his note, so that he can hurt nobody badly in
 * his turns */
void DisarmMorris()
{
	for (OBJECTTYPE& o : Morris().inv)
	{
		if (o.usItem != NOTHING && o.usItem != UB::MORRIS_NOTE_ITEM) DeleteObj(&o);
	}
}


/** Morris hurts the merc, as a hit does */
void MorrisHurts(SOLDIERTYPE& merc, INT16 const damage)
{
	SoldierTakeDamage(&merc, damage, 0, TAKE_DAMAGE_HANDTOHAND, &Morris());
}


/** The turns of turn-based combat so far */
INT32 Turns()
{
	return UB::LoadMainQuestState().turns;
}


/** The squad ends its turn, as with the button. Returns the turn. The mercs
 * who are alive are healed first, Morris' fists would kill them in the end. */
INT32 EndSquadTurn()
{
	Check(gTacticalStatus.uiFlags & INCOMBAT && gTacticalStatus.ubCurrentTeam == OUR_TEAM, "it is the turn of the squad");
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!s->bInSector || s->bLife == 0) continue;
		s->bLife     = s->bLifeMax;
		s->bBleeding = 0;
	}
	INT32 const turn = Turns();
	EndTurn(OUR_TEAM + 1);
	return turn;
}


/** The other teams have had their turn after the given one. Returns true
 * once it is the squad's turn again and nobody talks anymore. */
bool SquadsTurnAgain(INT32 const turn, UINT32& since)
{
	bool const quiet = Quiet(since, "the other teams end their turn");
	if (!quiet || Turns() == turn || gTacticalStatus.ubCurrentTeam != OUR_TEAM)
	{
		CheckInTime(since, "the other teams end their turn");
		return false;
	}
	since = 0;
	return true;
}


std::map<ProfileID, INT8> LifeOfMercs()
{
	std::map<ProfileID, INT8> life;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector) life[s->ubProfile] = s->bLife;
	}
	return life;
}


/** Morris has forgotten whom he had hurt before his turn. Unless he has hurt
 * a merc in it, with his fists. */
void CheckHurtInHisTurn(std::map<ProfileID, INT8> const& before)
{
	ProfileID const hurt = ProfileIn(HURT_KEY);
	if (hurt == NO_PROFILE) return;
	auto const i = before.find(hurt);
	Check(i != before.end() && Merc(hurt).bLife < i->second,
		ST::format("Morris forgets whom he has hurt in his turn, unless he hurts him again, not {}", hurt));
	SLOGI("Self test: Morris has hurt merc {} in his turn", hurt);
}


/** The merc goes next to Morris and sees him */
void LookAtMorris(SOLDIERTYPE& merc)
{
	GoNextToMorris(merc);
	Face(merc, Morris().sGridNo);
	AllTeamsLookForAll(FALSE);
	Check(merc.bOppList[Morris().ubID] == SEEN_CURRENTLY, ST::format("{} sees Morris", merc.name));
}

}


bool SelfTest::MorrisStep()
{
	static enum { START, LANDING, IN_L15_3, LOADED_ALIVE, AGAIN_IN_L15_3, DEAD, DEAD_HI, LOADED_DEAD, BACK_IN_L15_3,
		JA2_DROPPED, JA2_QUEEN, JA2_MIKE,
		START_QUALIFIED, LANDING_QUALIFIED, GREETED, GREETING, ANSWERED, HURT_LOADED, FIRST_TURN, SECOND_TURN, THIRD_TURN, MORRIS_DIED } phase = START;
	static Entry entry;
	static int frames = 0;
	static UINT32 since = 0;
	static std::map<SOLDIERTYPE const*, INT8> morale;
	static size_t morris_lines = 0;
	static INT32 turn = 0;
	static SOLDIERTYPE* character = nullptr;
	static std::map<ProfileID, INT8> life;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			Listen();
			if (!UB::IsActive())
			{
				Check(!GCM->getItem(UB::MORRIS_NOTE_ITEM, ItemSystem::nothrow), "Jagged Alliance 2 has no item 336");
				Check(GetProfile(UB::MORRIS_PROFILE).sSector != UB::MISSILE_SECTOR, "profile 75 is not in L15-3");
				frames = 0;
				SELFTEST_PHASE(JA2_DROPPED);
				return false;
			}
			CheckNoteItem();
			RemoveEnemiesInL15_3();
			entry.Leave();
			SELFTEST_PHASE(IN_L15_3);
			return false;

		case JA2_DROPPED:
			if (!SelectMerc(0, frames)) return false;
			// Deidranna, profile 75
			character = &CreateCharacterInSightOf(QUEEN, FirstMerc());
			since = 0;
			SELFTEST_PHASE(JA2_QUEEN);
			return false;

		case JA2_QUEEN:
			if (FirstMerc().bOppList[character->ubID] != SEEN_CURRENTLY)
			{
				CheckInTime(since, "a merc sees profile 75");
				return false;
			}
			// She is seen and hurts a merc
			SoldierTakeDamage(&FirstMerc(), 2, 0, TAKE_DAMAGE_HANDTOHAND, character);
			Check(gQuotes.empty(), ST::format("nobody says anything about profile 75, heard:{}", Heard()));
			Check(!gfInTalkPanel, "profile 75 doesn't talk to the squad");
			// Mike as ever
			CreateCharacterInSightOf(MIKE, FirstMerc());
			since = 0;
			SELFTEST_PHASE(JA2_MIKE);
			return false;

		case JA2_MIKE:
			if (!TalkMenuWaits())
			{
				CheckInTime(since, "Mike greets the squad");
				return false;
			}
			Check(!SaidBy(QUOTE_AIM_SEEN_MIKE).empty(), ST::format("a merc of A.I.M. says that he sees Mike, heard:{}", Heard()));
			Check(gTalkPanel.ubCharNum == MIKE, "Mike greets the squad in the talk menu");
			Check(GetProfile(MIKE).ubMiscFlags2 & PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE, "Mike has greeted the squad");
			DeleteTalkingMenu();
			Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
			gOnCharacterDialogue = nullptr;
			return true;

		case IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			CheckMorris("when the squad comes");
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::NotPickedUp, "nobody has picked up the note");
			// Only mercs of A.I.M.: Morris doesn't greet them
			LookAtMorris(FirstMerc());
			Check(!SaysHi() && !gfInTalkPanel && !MorrisHasGreeted(), "Morris doesn't greet a squad of mercs of A.I.M.");
			Save("alive");
			Load("alive");
			SELFTEST_PHASE(LOADED_ALIVE);
			return false;

		case LOADED_ALIVE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckMorris("after loading");
			entry.Leave();
			SELFTEST_PHASE(AGAIN_IN_L15_3);
			return false;

		case AGAIN_IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			CheckMorris("when the squad comes again");
			LookAtMorris(FirstMerc());
			Check(!SaysHi() && !gfInTalkPanel, "Morris doesn't greet a squad of mercs of A.I.M. the second time");
			morale = MoraleOfMercs();
			KillMorris();
			CheckNoteOnTheGround("when Morris has died");
			frames = 0;
			SELFTEST_PHASE(DEAD);
			return false;

		case DEAD:
			// The game goes on, the end of Jagged Alliance 2 doesn't begin
			Check(!(gTacticalStatus.uiFlags & (IN_ENDGAME_SEQUENCE | IN_DEIDRANNA_ENDGAME)), "no end game begins");
			Check(guiCurrentScreen == GAME_SCREEN, "the game stays in the tactical view");
			if (++frames < FRAMES_AFTER_DEATH) return false;
			Check(MoraleOfMercs() == morale, "the death of Morris doesn't change the morale of the mercs");
			Check(gQuotes.empty(), ST::format("mercs of A.I.M. say nothing about Morris, heard:{}", Heard()));
			CheckNoteOnTheGround("a while after Morris has died");
			// As if a merc had seen him just before he died
			g_gameStates.Set(SAY_HI_KEY, true);
			since = 0;
			SELFTEST_PHASE(DEAD_HI);
			return false;

		case DEAD_HI:
			// The greeting waits for the dialogue queue to run empty
			if (!Quiet(since, "the mercs are quiet after Morris' death")) return false;
			if (SaysHi())
			{
				CheckInTime(since, "the greeting of a dead Morris is forgotten");
				return false;
			}
			Save("dead");
			Load("dead");
			SELFTEST_PHASE(LOADED_DEAD);
			return false;

		case LOADED_DEAD:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckNoteOnTheGround("after loading");
			entry.Leave();
			SELFTEST_PHASE(BACK_IN_L15_3);
			return false;

		case BACK_IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			Check(!FindSoldierByProfileID(UB::MORRIS_PROFILE), "Morris doesn't come back");
			CheckNoteOnTheGround("when the squad comes back");
			SELFTEST_PHASE(START_QUALIFIED);
			return false;

		// A new game, with a merc with the quotes of Unfinished Business
		case START_QUALIFIED:
			// As the main menu starts a new game from a game in progress
			ReStartingGame();
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING_QUALIFIED);
			return false;

		case LANDING_QUALIFIED:
			if (!Land()) return false;
			Check(!MorrisHasGreeted(), "Morris hasn't greeted anybody in the new game");
			RemoveEnemiesInL15_3();
			SwapIntoFirstSquad(IMP);
			entry.Leave();
			since = 0;
			SELFTEST_PHASE(GREETED);
			return false;

		case GREETED:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			SLOGI("Self test: on entering L15-3 Morris is to greet the squad: {}, has greeted it: {}", SaysHi(), MorrisHasGreeted());
			// Unless the squad has seen him on entering
			if (!SaysHi() && !MorrisHasGreeted()) LookAtMorris(Merc(IMP));
			SELFTEST_PHASE(GREETING);
			return false;

		case GREETING:
			if (!TalkMenuWaits())
			{
				CheckInTime(since, "Morris greets the squad in the talk menu");
				return false;
			}
			Check(gTalkPanel.ubCharNum == UB::MORRIS_PROFILE, "Morris greets the squad in the talk menu");
			Check(MorrisHasGreeted(), "Morris has greeted the squad");
			Check(SaysHi(), "the mercs are still to answer");
			Check(SaidBy(QUOTE_JOINING_CAUSE_LEARNED_TO_LIKE_BUDDY_ON_TEAM).empty(), "nobody answers Morris while the talk menu is open");
			DeleteTalkingMenu();
			Listen();
			since = 0;
			SELFTEST_PHASE(ANSWERED);
			return false;

		case ANSWERED:
		{
			if (!Quiet(since, "the mercs answer Morris")) return false;
			Check(SaidBy(QUOTE_JOINING_CAUSE_LEARNED_TO_LIKE_BUDDY_ON_TEAM) == std::vector<ProfileID>{ IMP },
				ST::format("the merc with the quotes of Unfinished Business answers Morris, the others don't, heard:{}", Heard()));
			Check(Merc(IMP).usQuoteSaidExtFlags & UB::SOLDIER_QUOTE_SAID_EXT_MORRIS, "the merc who answered Morris is marked");
			Check(!(Merc(AIM).usQuoteSaidExtFlags & UB::SOLDIER_QUOTE_SAID_EXT_MORRIS), "the merc of A.I.M. is not marked");
			// Record 2 is not one that is said once, the profile remembers it as the last one
			Check(GetProfile(UB::MORRIS_PROFILE).ubLastQuoteSaid == 2, ST::format("Morris has said his record 2, not {}, heard:{}", GetProfile(UB::MORRIS_PROFILE).ubLastQuoteSaid, Heard()));
			Check(!Morris().bNeutral, "Morris is hostile");
			Check(!SaysHi(), "Morris has nothing more to say to the squad");
			// Seeing him again brings nothing
			UB::OnMercSeesMorris(Merc(AIM));
			Check(!SaysHi(), "Morris doesn't greet the squad again");

			// He hurts the merc in turn-based combat
			if (!(gTacticalStatus.uiFlags & INCOMBAT)) EnterCombatMode(OUR_TEAM);
			Check(gTacticalStatus.uiFlags & INCOMBAT && gTacticalStatus.ubCurrentTeam == OUR_TEAM, "it is the squad's turn in turn-based combat");
			DisarmMorris();
			MorrisHurts(Merc(IMP), 2);
			Check(ProfileIn(HURT_KEY) == IMP, ST::format("Morris is to threaten the merc he has hurt, not {}", ProfileIn(HURT_KEY)));
			Save("hurt");
			Load("hurt");
			SELFTEST_PHASE(HURT_LOADED);
			return false;
		}

		case HURT_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle goes on after loading");
			Check(ProfileIn(HURT_KEY) == IMP, "Morris is to threaten the merc after loading");
			Listen();
			turn = EndSquadTurn();
			life = LifeOfMercs();
			since = 0;
			SELFTEST_PHASE(FIRST_TURN);
			return false;

		case FIRST_TURN:
			if (!SquadsTurnAgain(turn, since)) return false;
			Check(HasNpcSaidQuoteBefore(UB::MORRIS_PROFILE, 6) && GetProfile(UB::MORRIS_PROFILE).ubLastQuoteSaid == 6, "Morris has said his record 6 in his turn");
			CheckHurtInHisTurn(life);
			morris_lines = LinesOf(UB::MORRIS_PROFILE);
			Check(morris_lines > 0, ST::format("Morris threatens the merc, heard:{}", Heard()));
			// Hurt again: the record is said once
			MorrisHurts(Merc(IMP), 2);
			Check(ProfileIn(HURT_KEY) == IMP, "Morris is to threaten the merc he has hurt again");
			turn = EndSquadTurn();
			life = LifeOfMercs();
			SELFTEST_PHASE(SECOND_TURN);
			return false;

		case SECOND_TURN:
			if (!SquadsTurnAgain(turn, since)) return false;
			Check(LinesOf(UB::MORRIS_PROFILE) == morris_lines, ST::format("Morris doesn't threaten a merc a second time, heard:{}", Heard()));
			CheckHurtInHisTurn(life);
			// He hurts a merc and kills him before his turn
			MorrisHurts(Merc(AIM), 2);
			Check(ProfileIn(HURT_KEY) == AIM, "Morris is to threaten the merc of A.I.M.");
			MorrisHurts(Merc(AIM), 100);
			Check(ProfileIn(HURT_KEY) == NO_PROFILE, "Morris doesn't threaten the merc he has killed");
			turn = EndSquadTurn();
			SELFTEST_PHASE(THIRD_TURN);
			return false;

		case THIRD_TURN:
			if (!SquadsTurnAgain(turn, since)) return false;
			Check(LinesOf(UB::MORRIS_PROFILE) == morris_lines, ST::format("Morris says nothing to a merc he has killed, heard:{}", Heard()));
			Listen();
			KillMorris();
			SELFTEST_PHASE(MORRIS_DIED);
			return false;

		case MORRIS_DIED:
			if (!Quiet(since, "the mercs talk about Morris' death")) return false;
			Check(SaidBy(QUOTE_LEARNED_TO_HATE_MERC_1_ON_TEAM_WONT_RENEW) == std::vector<ProfileID>{ IMP },
				ST::format("the merc with the quotes of Unfinished Business says something about Morris' death, heard:{} (his life {}, in sector {})", Heard(), Merc(IMP).bLife, Merc(IMP).bInSector));
			gOnCharacterDialogue = nullptr;
			return true;
	}
	return false;
}


namespace
{

bool IsPanelOpen(ClosedPanel const& closed)
{
	return ControlPanel()->pDBStructureRef == closed.structure + closed.partner_delta;
}


/** The merc who carries the note drops it and picks it up again */
void DropAndPickUpNote(SOLDIERTYPE& s)
{
	INT8 const slot = FindObj(&s, UB::MORRIS_NOTE_ITEM);
	Check(slot != NO_SLOT, ST::format("{} carries the note", s.name));
	OBJECTTYPE note = s.inv[slot];
	DeleteObj(&s.inv[slot]);
	AddItemToPool(s.sGridNo, &note, VISIBLE, 0, 0, 0);
	PickUpNote(s, s.sGridNo);
}


/** The merc who carries the note gives it to the other one */
void GiveNote(SOLDIERTYPE& from, SOLDIERTYPE& to)
{
	INT8 const slot = FindObj(&from, UB::MORRIS_NOTE_ITEM);
	Check(slot != NO_SLOT, ST::format("{} carries the note", from.name));
	OBJECTTYPE note = from.inv[slot];
	DeleteObj(&from.inv[slot]);
	Check(AutoPlaceObject(&to, &note, FALSE), ST::format("{} takes the note", to.name));
}

}


bool SelfTest::ControlPanelStep()
{
	static enum { START, LANDING, JA2_POCKET, IN_L15_3, NOTE_MESSAGE, PANEL_OPEN, PASSED_ON, LOADED, AGAIN_IN_L15_3,
		START_QUALIFIED, LANDING_QUALIFIED, IN_L15_3_QUALIFIED, ASKED, ASKED_LOADED, READING, NOTE_LOADED } phase = START;
	static Entry entry;
	static int frames = 0;
	static UINT32 since = 0;
	static ClosedPanel closed;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			if (!UB::IsActive())
			{
				OBJECTTYPE o;
				CreateItem(CANTEEN, 100, &o);
				Check(AutoPlaceObject(&FirstMerc(), &o, TRUE), "a merc takes up a canteen");
				frames = 0;
				SELFTEST_PHASE(JA2_POCKET);
				return false;
			}
			RemoveEnemiesInL15_3();
			entry.Leave();
			SELFTEST_PHASE(IN_L15_3);
			return false;

		case JA2_POCKET:
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "Jagged Alliance 2 shows no message for an item in a pocket");
			if (++frames < FRAMES_WITHOUT_MESSAGE) return false;
			Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
			return true;

		// Only mercs of A.I.M. in L15-3: the message tells what the note says
		case IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			closed = LookAtClosedPanel();
			CheckPanelClosed(closed, "before the note is picked up");
			KillMorris();
			CheckNoteOnTheGround("when Morris has died");
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::NotPickedUp, "nobody has picked up the note");
			PickUpNote(FirstMerc(), UB::MORRIS_GRIDNO);
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::Finished, "the note counts as shown");
			Check(DelayedIn(UB::DQ_MORRIS_NOTE_DISPLAY_NOTE_1) == 1u, "the message comes in 1 s");
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "the message doesn't come at once");
			// The world clock of the test stands still in the tactical view
			WarpGameTime(1, WARPTIME_PROCESS_EVENTS_NORMALLY);
			SELFTEST_PHASE(NOTE_MESSAGE);
			return false;

		case NOTE_MESSAGE:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gMsgBox.usFlags == MSG_BOX_FLAG_OK, "the player is told what the note says, not asked");
			CheckPanelClosed(closed, "while the message is open");
			PressKey(SDLK_RETURN);
			SELFTEST_PHASE(PANEL_OPEN);
			return false;

		case PANEL_OPEN:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckPanelOpen(closed, "once the message is closed");
			UB::RevealControlPanel();
			CheckPanelOpen(closed, "when it is revealed once more");
			PassTheNoteOn();
			frames = 0;
			SELFTEST_PHASE(PASSED_ON);
			return false;

		case PASSED_ON:
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "the note shows no other message");
			if (++frames < FRAMES_WITHOUT_MESSAGE) return false;
			CheckPanelOpen(closed, "after the note has gone to other mercs");
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::Finished, "the note stays shown");
			// The value a game of stage 3c has for a note picked up
			Check(g_gameStates.Get<int32_t>(NOTE_KEY) == 1, "the state of the note is 1, as in stage 3c");
			Save("open");
			Load("open");
			SELFTEST_PHASE(LOADED);
			return false;

		case LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckPanelOpen(closed, "after loading");
			entry.Leave();
			SELFTEST_PHASE(AGAIN_IN_L15_3);
			return false;

		case AGAIN_IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			CheckPanelOpen(closed, "when the squad comes again");
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "entering L15-3 again shows no message");
			SELFTEST_PHASE(START_QUALIFIED);
			return false;

		// A new game, with a merc with the quotes of Unfinished Business
		case START_QUALIFIED:
			// As the main menu starts a new game from a game in progress
			ReStartingGame();
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING_QUALIFIED);
			return false;

		case LANDING_QUALIFIED:
			if (!Land()) return false;
			RemoveEnemiesInL15_3();
			SwapIntoFirstSquad(IMP);
			// Not about the greeting, see the test morris
			GetProfile(UB::MORRIS_PROFILE).ubMiscFlags2 |= PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE;
			entry.Leave();
			SELFTEST_PHASE(IN_L15_3_QUALIFIED);
			return false;

		case IN_L15_3_QUALIFIED:
			if (!entry.Step(UB::MISSILE_SECTOR, FROM)) return false;
			closed = LookAtClosedPanel();
			KillMorris();
			Save("note");
			Listen();
			// A merc of A.I.M. picks it up, the other one asks for it
			PickUpNote(FirstMerc(), UB::MORRIS_GRIDNO);
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::OldMercSaidQuote, "a merc of A.I.M. has the note");
			Check(SaidBy(QUOTE_RENEWING_CAUSE_BUDDY_1_ON_TEAM) == std::vector<ProfileID>{ IMP },
				ST::format("the merc with the quotes of Unfinished Business asks for the note, heard:{}", Heard()));
			Check(ProfileIn(NOTE_MERC_KEY) == IMP, "the merc who asked for the note is remembered by his profile");
			Check(DelayedIn(UB::DQ_MORRIS_NOTE_NEW_MERC_DELAY) == 10u, "he asks again in 10 s");
			WarpGameTime(10, WARPTIME_PROCESS_EVENTS_NORMALLY);
			since = 0;
			SELFTEST_PHASE(ASKED);
			return false;

		case ASKED:
			if (!Quiet(since, "the merc asks for the note")) return false;
			Check(SaidBy(QUOTE_RENEWING_CAUSE_BUDDY_1_ON_TEAM) == std::vector<ProfileID>{ IMP, IMP },
				ST::format("the merc asks again for the note, heard:{}", Heard()));
			CheckPanelClosed(closed, "while a merc of A.I.M. has the note");
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "no message tells what the note says");
			Save("asked");
			Load("asked");
			SELFTEST_PHASE(ASKED_LOADED);
			return false;

		case ASKED_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::OldMercSaidQuote, "a merc of A.I.M. has the note after loading");
			Check(ProfileIn(NOTE_MERC_KEY) == IMP, "the merc who asked for the note is remembered after loading");
			Listen();
			DropAndPickUpNote(FirstMerc());
			Check(gQuotes.empty() && !DelayedIn(UB::DQ_MORRIS_NOTE_NEW_MERC_DELAY), ST::format("taking it up again brings nothing, heard:{}", Heard()));
			// He gives it to the merc who reads it out
			GiveNote(FirstMerc(), Merc(IMP));
			Check(UB::LoadMainQuestState().note == UB::MorrisNote::NewMerc, "the merc with the quotes of Unfinished Business has the note");
			Check(DelayedIn(UB::DQ_NEW_MERC_SAY_NOTE_QUOTES) == 1u, "he reads it out in 1 s");
			CheckPanelClosed(closed, "before he reads it out");
			WarpGameTime(1, WARPTIME_PROCESS_EVENTS_NORMALLY);
			since = 0;
			SELFTEST_PHASE(READING);
			return false;

		case READING:
			if (!IsPanelOpen(closed))
			{
				CheckInTime(since, "the control panel opens once the note has been read out");
				if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
				return false;
			}
			Check(SaidBy(QUOTE_MERC_LEAVING_ALSUCO_SOON) == std::vector<ProfileID>{ IMP } && SaidBy(QUOTE_MERC_GONE_UP_IN_PRICE) == std::vector<ProfileID>{ IMP },
				ST::format("the merc reads out the note before the panel opens, heard:{}", Heard()));
			Check(DialogueQueueIsEmpty(), "the panel opens after the lines");
			CheckPanelOpen(closed, "once the note has been read out");
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "no message tells what the note says when it is read out");
			// In turn-based combat he asks again sooner
			Load("note");
			SELFTEST_PHASE(NOTE_LOADED);
			return false;

		case NOTE_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			EnemyInSight();
			Listen();
			PickUpNote(FirstMerc(), UB::MORRIS_GRIDNO);
			Check(SaidBy(QUOTE_RENEWING_CAUSE_BUDDY_1_ON_TEAM) == std::vector<ProfileID>{ IMP },
				ST::format("the merc asks for the note in turn-based combat, heard:{}", Heard()));
			Check(DelayedIn(UB::DQ_MORRIS_NOTE_NEW_MERC_DELAY) == 3u, "in turn-based combat he asks again in 3 s");

			// The merc who was to read out the note has left L15-3 when the
			// event comes: he doesn't, and the panel opens
			{
				UB::MainQuestState state = UB::LoadMainQuestState();
				state.note = UB::MorrisNote::NewMerc;
				UB::SaveMainQuestState(state);
				SOLDIERTYPE& reader = Merc(IMP);
				CheckPanelClosed(closed, "before the merc who was to read out the note has left");
				Listen();
				reader.bInSector = FALSE;
				UB::SayNoteQuotes(IMP);
				reader.bInSector = TRUE;
				Check(SaidBy(QUOTE_MERC_LEAVING_ALSUCO_SOON).empty() && SaidBy(QUOTE_MERC_GONE_UP_IN_PRICE).empty(),
					ST::format("a merc outside the sector doesn't read out the note, heard:{}", Heard()));
				CheckPanelOpen(closed, "when the merc who was to read out the note has left");
			}
			gOnCharacterDialogue = nullptr;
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
	state.note = UB::MorrisNote::Finished;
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
	// The first merc looks there and the enemy away from him, so that the
	// squad sees the enemy first and the battle begins with its turn
	Face(FirstMerc(), tile);
	enemy->ubInsertionDirection = static_cast<UINT8>(100 + GetDirectionFromGridNo(tile, &FirstMerc()));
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
		SELFTEST_PHASE(WAITING_FOR_SWITCH);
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
				SELFTEST_PHASE(WAITING_FOR_END);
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
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			if (!UB::IsActive())
			{
				SetOffAction29InJA2();
				frames = 0;
				SELFTEST_PHASE(JA2_ACTION);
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
			SELFTEST_PHASE(IN_J13);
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
			SELFTEST_PHASE(J13_ACTION);
			return false;

		case J13_ACTION:
			if (++frames < FRAMES_AFTER_ACTION) return false;
			Check(IsQueueDone(), "the action items in J13 have been set off");
			CheckNoEndingAndUnlocked("after action 29 in J13");
			entry.Leave();
			SELFTEST_PHASE(IN_L15_3);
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
			SELFTEST_PHASE(MINES_ONCE);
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
			SELFTEST_PHASE(MINES_TWICE);
			return false;

		case MINES_TWICE:
			if (++frames < FRAMES_AFTER_ACTION) return false;
			Check(MinesOfTheCorridor() == mines, "walking over 12068 again leaves the mines as they are");
			CheckNoEndingAndUnlocked("after the switch on 12068");
			// The mines as before, the mercs are going to run
			Load("before");
			SELFTEST_PHASE(BEFORE_SWITCH);
			return false;

		case BEFORE_SWITCH:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckNoEndingAndUnlocked("before the switch");
			UseMissileSwitch();
			frames = 0;
			SELFTEST_PHASE(SWITCH_QUESTION);
			return false;

		case SWITCH_QUESTION:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gMsgBox.usFlags == MSG_BOX_FLAG_YESNO, "the player is asked whether to use the switch");
			use.Start("out of combat", *left);
			PressKey(SDLK_RETURN);
			SELFTEST_PHASE(RUNNING);
			return false;

		case RUNNING:
			if (!use.Step()) return false;
			// Pressing it again does nothing. Once the screen has faded out
			// L15-3 is gone, so it is now, before that.
			UB::OnMissileSwitch();
			Check(!UB::EndingBeginsAt(), "the switch pressed again starts no other end");
			Check(QuestEndsInHistory() == 1, "the history notes the end of quest 23 only once");
			SELFTEST_PHASE(TO_MAIN_MENU);
			return false;

		case TO_MAIN_MENU:
			// The test ending follows the end to the credits, past the
			// goodbyes in K16
			if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
			if (guiCurrentScreen == CREDIT_SCREEN) PressKey(SDLK_ESCAPE);
			if (guiCurrentScreen != MAINMENU_SCREEN) return false;
			Load("before");
			SELFTEST_PHASE(LOADED_FOR_COMBAT);
			return false;

		case LOADED_FOR_COMBAT:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckNoEndingAndUnlocked("after loading");
			EnemyInSight();
			UseMissileSwitch();
			SELFTEST_PHASE(COMBAT_QUESTION);
			return false;

		case COMBAT_QUESTION:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle goes on");
			use.Start("in turn-based combat", *left);
			PressKey(SDLK_RETURN);
			SELFTEST_PHASE(COMBAT_RUNNING);
			return false;

		case COMBAT_RUNNING:
			if (!use.Step()) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the end begins in the battle");
			return true;
	}
	return false;
}
