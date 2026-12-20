#include "UB_MainQuest.h"

#include "Animation_Control.h"
#include "ContentManager.h"
#include "Directories.h"
#include "End_Game.h"
#include "Exit_Grids.h"
#include "GameInstance.h"
#include "GameSettings.h"
#include "Handle_Items.h"
#include "Handle_UI.h"
#include "Interface.h"
#include "Items.h"
#include "Keys.h"
#include "Logger.h"
#include "Map_Information.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "Facts.h"
#include "Overhead.h"
#include "Quests.h"
#include "Random.h"
#include "RenderWorld.h"
#include "SaveLoadGameStates.h"
#include "SaveLoadMap.h"
#include "Soldier_Control.h"
#include "Soldier_Init_List.h"
#include "Soldier_Profile.h"
#include "Soldier_Tile.h"
#include "Sound_Control.h"
#include "StrategicMap.h"
#include "Structure.h"
#include "Structure_Internals.h"
#include "TileDat.h"
#include "TileDef.h"
#include "Timer_Control.h"
#include "UB_StrategicAI.h"
#include "WorldDef.h"
#include "WorldMan.h"
#include "World_Items.h"

#include <algorithm>
#include <iterator>

// The numbers of the original
static_assert(QUEST_DESTROY_MISSLES == 23);
static_assert(FACT_FAN_STOPPPED == 422);

static char const FAN_KEY[]              = "ub.quest.fan";
static char const PASSAGE_KEY[]          = "ub.quest.passage";
static char const FAN_WAS_STOPPED_KEY[]  = "ub.quest.fan_was_stopped";
static char const TURN_FAN_STOPPED_KEY[] = "ub.quest.turn_fan_stopped";
static char const TURNS_KEY[]            = "ub.quest.turns";
static char const FLAGS_KEY[]            = "ub.quest.flags";
static char const FORTIFIED_DOOR_KEY[]   = "ub.quest.fortified_door_open";
static char const NOTE_KEY[]             = "ub.quest.note";
static char const ENDING_KEY[]           = "ub.quest.ending";
static char const HELI_INTRO_KEY[]       = "ub.quest.heli_intro_played";

/** The tiles of the fan structure around FAN_GRIDNO */
static constexpr GridNo FAN_GRIDNOS[] = {
	10978, 10979, 10980,
	10818, 10819, 10820,
	10658, 10659, 10660,
};


UB::MainQuestState UB::LoadMainQuestState()
{
	auto const get = [](char const* const key) -> int32_t
	{
		return g_gameStates.HasKey(key) ? g_gameStates.Get<int32_t>(key) : 0;
	};
	MainQuestState state;
	int32_t const fan = get(FAN_KEY);
	if (0 <= fan && fan <= int32_t(FanState::BlownUp)) state.fan = FanState(fan);
	int32_t const passage = get(PASSAGE_KEY);
	if (0 <= passage && passage <= int32_t(FanPassage::Stopped)) state.passage = FanPassage(passage);
	state.fan_was_stopped  = g_gameStates.HasKey(FAN_WAS_STOPPED_KEY) && g_gameStates.Get<bool>(FAN_WAS_STOPPED_KEY);
	state.turn_fan_stopped = get(TURN_FAN_STOPPED_KEY);
	state.turns            = get(TURNS_KEY);
	state.flags            = UINT32(get(FLAGS_KEY));
	state.fortified_door_open = g_gameStates.HasKey(FORTIFIED_DOOR_KEY) && g_gameStates.Get<bool>(FORTIFIED_DOOR_KEY);
	if (get(NOTE_KEY) == int32_t(MorrisNote::PickedUp)) state.note = MorrisNote::PickedUp;
	if (get(ENDING_KEY) == int32_t(Ending::Running)) state.ending = Ending::Running;
	return state;
}


void UB::SaveMainQuestState(MainQuestState const& state)
{
	g_gameStates.Set(FAN_KEY, int32_t(state.fan));
	g_gameStates.Set(PASSAGE_KEY, int32_t(state.passage));
	g_gameStates.Set(FAN_WAS_STOPPED_KEY, state.fan_was_stopped);
	g_gameStates.Set(TURN_FAN_STOPPED_KEY, int32_t(state.turn_fan_stopped));
	g_gameStates.Set(TURNS_KEY, int32_t(state.turns));
	g_gameStates.Set(FLAGS_KEY, int32_t(state.flags));
	g_gameStates.Set(FORTIFIED_DOOR_KEY, state.fortified_door_open);
	g_gameStates.Set(NOTE_KEY, int32_t(state.note));
	g_gameStates.Set(ENDING_KEY, int32_t(state.ending));
}


UINT8 UB::TurnsFanStaysStopped(UINT8 const difficulty)
{
	return difficulty == DIF_LEVEL_HARD ? 1 : 2;
}


bool UB::IsFanGridNo(GridNo const gridno)
{
	return std::find(std::begin(FAN_GRIDNOS), std::end(FAN_GRIDNOS), gridno) != std::end(FAN_GRIDNOS);
}


void UB::StartMainQuest()
{
	StartQuest(QUEST_DESTROY_MISSLES, SGPSector(-1, -1));
	// The profile of Jagged Alliance 2 has Deidranna in P3. The placement of
	// L15-3 adds Morris only where his profile is.
	GetProfile(MORRIS_PROFILE).sSector = MISSILE_SECTOR;
}


/** The amount for the difficulty: easy, medium or hard */
static UINT32 ByDifficulty(UINT8 const difficulty, UINT32 const easy, UINT32 const medium, UINT32 const hard)
{
	switch (difficulty)
	{
		case DIF_LEVEL_EASY:   return easy;
		case DIF_LEVEL_MEDIUM: return medium;
		default:               return hard;
	}
}


std::vector<UB::MoneyPlacement> UB::TakeMoneyOfFirstEntry(MainQuestState& state, SGPSector const& sector, UINT8 const difficulty)
{
	// The guard post
	if (sector == SGPSector(9, 8) && !(state.flags & MQF_MONEY_IN_H9_PLACED))
	{
		state.flags |= MQF_MONEY_IN_H9_PLACED;
		return { { 9026, ByDifficulty(difficulty, 15000, 10000, 7000) } };
	}
	// The first sector of the town
	if (sector == SGPSector(10, 9) && !(state.flags & MQF_MONEY_IN_I10_PLACED))
	{
		state.flags |= MQF_MONEY_IN_I10_PLACED;
		return {
			{ 11894, ByDifficulty(difficulty,  8000, 4000, 3000) },
			{  7906, ByDifficulty(difficulty, 12000, 6000, 5000) },
		};
	}
	return {};
}


void UB::PlaceMoneyOfFirstEntry()
{
	MainQuestState state = LoadMainQuestState();
	auto const money = TakeMoneyOfFirstEntry(state, gWorldSector, gGameOptions.ubDifficultyLevel);
	if (money.empty()) return;
	for (MoneyPlacement const& m : money)
	{
		OBJECTTYPE o;
		CreateMoney(m.amount, &o);
		// As in the original, which passes FALSE
		AddItemToPool(m.gridno, &o, VISIBILITY_0, 0, 0, 0);
	}
	SaveMainQuestState(state);
}


bool UB::StopFan(MainQuestState& state, bool const in_combat)
{
	if (state.fan != FanState::Running || state.fan_was_stopped || !in_combat) return false;
	state.fan = FanState::Stopped;
	state.fan_was_stopped = true;
	state.turn_fan_stopped = state.turns;
	return true;
}


bool UB::IsFanDueToRun(MainQuestState const& state, UINT8 const difficulty)
{
	return state.fan == FanState::Stopped && state.turns >= state.turn_fan_stopped + TurnsFanStaysStopped(difficulty);
}


bool UB::BlowUpFan(MainQuestState& state)
{
	if (state.fan == FanState::BlownUp) return false;
	state.fan = FanState::BlownUp;
	// The way the squad gets through from now on, as in the original
	NotePassage(state);
	return true;
}


void UB::NotePassage(MainQuestState& state)
{
	switch (state.fan)
	{
		case FanState::Running:
			break;

		case FanState::Stopped:
			state.passage = FanPassage::Stopped;
			break;

		case FanState::BlownUp:
			state.passage = FanPassage::BlewUp;
			// The enemies at the tunnel gate have heard it and are prepared
			state.flags |= MQF_NOISE_AT_TUNNEL_GATE;
			break;
	}
}


static bool IsPowerPlantLoaded()
{
	return gfWorldLoaded && gWorldSector == UB::POWER_PLANT_SECTOR;
}


/** Replace the fan structure by another subtype. The change goes into the map
 * temp file, so that it outlasts the sector. */
static void ChangeFanGraphic(UINT16 const from, UINT16 const to)
{
	ApplyMapChangesToMapTempFile app;
	RemoveStruct(UB::FAN_GRIDNO, GetTileIndexFromTypeSubIndex(FIFTHOSTRUCT, from));
	AddStructToHead(UB::FAN_GRIDNO, GetTileIndexFromTypeSubIndex(FIFTHOSTRUCT, to));
}


static void RedrawFan()
{
	// The exit and the new structure change the way through the fan
	RecompileLocalMovementCosts(UB::FAN_GRIDNO);
	gpWorldLevelData[UB::FAN_GRIDNO].uiFlags |= MAPELEMENT_REVEALED;
	gTacticalStatus.uiFlags |= NOHIDE_REDUNDENCY;
	SetRenderFlags(RENDER_FLAG_FULL);
}


/** Is the soldier of the placement on this start tile alive? */
static bool IsAliveFrom(GridNo const start)
{
	CFOR_EACH_SOLDIERINITNODE(n)
	{
		if (n->pBasicPlacement->usStartingGridNo == start && n->pSoldier && n->pSoldier->bLife >= OKLIFE) return true;
	}
	return false;
}


void UB::OnSoldierDied(SOLDIERTYPE const& s)
{
	if (!IsPowerPlantLoaded()) return;

	int const alive = std::count_if(std::begin(FAN_GUARD_GRIDNOS), std::end(FAN_GUARD_GRIDNOS), IsAliveFrom);

	// As in the original: is a marked enemy, chosen at random among those alive, the one who died?
	bool chosen = false;
	for (int i = 0; i != 50; ++i)
	{
		GridNo const g = FAN_GUARD_GRIDNOS[Random(std::size(FAN_GUARD_GRIDNOS))];
		if (!IsAliveFrom(g)) continue;
		SOLDIERINITNODE const* const n = FindSoldierInitNodeBySoldier(s);
		chosen = n && n->pBasicPlacement->usStartingGridNo == g;
		break;
	}
	if (!chosen && alive > 2) return;

	MainQuestState state = LoadMainQuestState();
	if (!StopFan(state, gTacticalStatus.uiFlags & INCOMBAT)) return;
	SaveMainQuestState(state);
	SetFactTrue(FACT_FAN_STOPPPED);

	// The exit goes into the map temp file as well. When the fan runs again, it
	// stays there and ApplyFanToLoadedMap() removes it, as in the original.
	{
		ApplyMapChangesToMapTempFile app;
		EXITGRID const exit{ TUNNEL_ARRIVAL_GRIDNO, TUNNEL_SECTOR };
		AddExitGridToWorld(FAN_EXIT_GRIDNO, &exit);
	}
	ChangeFanGraphic(FAN_RUNNING_SUBINDEX, FAN_STOPPED_SUBINDEX);
	RedrawFan();
}


/** Mercs are on their way through the stopped fan: they walk to the exit and
 * change the sector once all have got there. The exit must not go away before.
 * J13 has no other exit. */
static bool IsSquadOnItsWayThroughFan()
{
	return gubWaitingForAllMercsToExitCode == WAIT_FOR_MERCS_TO_WALK_TO_GRIDNO;
}


/** A merc can walk onto the exit in the stopped fan and stay there, if he
 * doesn't leave. Who stands in the fan has to leave it before it runs again,
 * or he would be stuck in it. He goes to the nearest free tile. */
static void ClearFan()
{
	FOR_EACH_SOLDIER(s)
	{
		if (!s->bInSector || s->bLevel != 0 || !UB::IsFanGridNo(s->sGridNo)) continue;
		GridNo best = NOWHERE;
		for (GridNo g = 0; g != WORLD_MAX; ++g)
		{
			if (UB::IsFanGridNo(g) || PythSpacesAway(s->sGridNo, g) > 5) continue;
			if (best != NOWHERE && PythSpacesAway(s->sGridNo, g) >= PythSpacesAway(s->sGridNo, best)) continue;
			if (NewOKDestination(s, g, TRUE, 0)) best = g;
		}
		if (best != NOWHERE) TeleportSoldier(*s, best, false);
	}
}


static void StartFanAgain(UB::MainQuestState& state)
{
	state.fan = UB::FanState::Running;
	ClearFan();
	ChangeFanGraphic(UB::FAN_STOPPED_SUBINDEX, UB::FAN_RUNNING_SUBINDEX);
	RemoveExitGridFromWorld(UB::FAN_EXIT_GRIDNO);
	RedrawFan();
}


void UB::OnTurnEnded()
{
	MainQuestState state = LoadMainQuestState();
	++state.turns;
	// The fan runs again only where it is, otherwise ApplyFanToLoadedMap() starts
	// it. It waits for mercs on their way through it until the next turn.
	if (IsPowerPlantLoaded() && !IsSquadOnItsWayThroughFan() && IsFanDueToRun(state, gGameOptions.ubDifficultyLevel))
	{
		StartFanAgain(state);
	}
	SaveMainQuestState(state);
}


/** Out of combat the stopped fan runs again where it is */
static void StartStoppedFanAgain()
{
	if (!IsPowerPlantLoaded()) return;
	UB::MainQuestState state = UB::LoadMainQuestState();
	if (state.fan != UB::FanState::Stopped) return;
	StartFanAgain(state);
	UB::SaveMainQuestState(state);
}


void UB::OnCombatEnded()
{
	// Mercs on their way through the fan get through. The fan runs again once
	// they have left, or when J13 is loaded again if nobody stays.
	if (IsSquadOnItsWayThroughFan()) return;
	StartStoppedFanAgain();
}


void UB::OnMercsLeftThroughExitGrid()
{
	if (gTacticalStatus.uiFlags & INCOMBAT) return;
	StartStoppedFanAgain();
}


void UB::ApplyFanToLoadedMap()
{
	if (!IsPowerPlantLoaded()) return;
	MainQuestState state = LoadMainQuestState();
	switch (state.fan)
	{
		case FanState::Running:
			// The map temp file still has the exit of the time the fan stood still
			RemoveExitGridFromWorld(FAN_EXIT_GRIDNO);
			RecompileLocalMovementCosts(FAN_GRIDNO);
			break;

		case FanState::Stopped:
			// Only a game saved in the battle goes on with the fan standing still.
			// Otherwise the battle has ended while the squad was elsewhere.
			if (gTacticalStatus.uiFlags & INCOMBAT) break;
			StartFanAgain(state);
			SaveMainQuestState(state);
			break;

		case FanState::BlownUp:
			break;
	}
}


void UB::OnExplosionDamage(GridNo const gridno, INT8 const level)
{
	if (level != 0 || !IsPowerPlantLoaded() || !IsFanGridNo(gridno)) return;
	MainQuestState state = LoadMainQuestState();
	if (!BlowUpFan(state)) return;
	SaveMainQuestState(state);
	AddTunnelEnemies();

	// The way through stays open for good. A stopped fan has the exit already.
	{
		ApplyMapChangesToMapTempFile app;
		EXITGRID const exit{ TUNNEL_ARRIVAL_GRIDNO, TUNNEL_SECTOR };
		AddExitGridToWorld(FAN_EXIT_GRIDNO, &exit);
	}
	RecompileLocalMovementCosts(FAN_GRIDNO);
}


/** The enemies in the complex have heard the squad in the tunnel */
static void MakeNoiseAtTunnelGate()
{
	UB::MainQuestState state = UB::LoadMainQuestState();
	if (state.flags & UB::MQF_NOISE_AT_TUNNEL_GATE) return;
	state.flags |= UB::MQF_NOISE_AT_TUNNEL_GATE;
	UB::SaveMainQuestState(state);
}


void UB::OnStructureExplosion(GridNo const gridno)
{
	// Both levels of the tunnel, any tile, as in the original
	if (gWorldSector != TUNNEL_SECTOR && gWorldSector != SECOND_TUNNEL_SECTOR) return;
	MakeNoiseAtTunnelGate();
}


void UB::OnDoorForced(GridNo const gridno)
{
	if (gWorldSector != SECOND_TUNNEL_SECTOR || gridno != TUNNEL_GATE_GRIDNO) return;
	MakeNoiseAtTunnelGate();
}


void UB::OnFortifiedDoorSwitch()
{
	MainQuestState state = LoadMainQuestState();
	if (state.fortified_door_open) return;
	state.fortified_door_open = true;
	SaveMainQuestState(state);
}


void UB::ApplyFortifiedDoor()
{
	if (!gfWorldLoaded || gWorldSector != COMPLEX_SECTOR || !LoadMainQuestState().fortified_door_open) return;
	// The door has no lock and nobody can open it by hand. As in the original
	// only its status changes; the status of the doors decides whether their
	// structures are open, now and whenever the map temp file is loaded.
	ModifyDoorStatus(FORTIFIED_DOOR_GRIDNO, TRUE, DONTSETDOORSTATUS);
	UpdateDoorGraphicsFromStatus();
	InvalidateWorldRedundency();
	SetRenderFlags(RENDER_FLAG_FULL);
}


/** Enemies on these tiles of K15-1 go to those near the way in from K14-1 */
struct ComplexEnemyMove
{
	GridNo from;
	GridNo to;
};
static constexpr ComplexEnemyMove COMPLEX_ENEMY_MOVES[] = {
	{ 13959, 15705 },
	{ 13983, 15712 },
	{ 12543, 15233 },
};
/** Where other enemies go, until three have been moved, by the number moved */
static constexpr GridNo COMPLEX_ENEMY_EXTRA_GRIDNOS[] = { 15706, 15713, 15234 };


void UB::MoveComplexEnemiesNearArrival()
{
	// strategicmap.c HandleMovingTheEnemiesToBeNearPlayerWhenEnteringComplexMap()
	if (!gfWorldLoaded || gWorldSector != COMPLEX_SECTOR) return;
	MainQuestState state = LoadMainQuestState();
	if (state.flags & MQF_MOVED_ENEMIES_IN_COMPLEX || !(state.flags & MQF_NOISE_AT_TUNNEL_GATE)) return;

	std::vector<SOLDIERTYPE const*> moved;
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		for (ComplexEnemyMove const& m : COMPLEX_ENEMY_MOVES)
		{
			if (s->sGridNo != m.from) continue;
			EVENT_SetSoldierPosition(s, m.to, SSP_NONE);
			moved.push_back(s);
			break;
		}
	}
	// The original moves its first soldier onto all the remaining tiles, and
	// with fewer than three enemies it never ends. Here each one goes at most
	// once, and only as long as there are enemies left (plan decision 4).
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (moved.size() >= std::size(COMPLEX_ENEMY_EXTRA_GRIDNOS)) break;
		if (s->bLife == 0 || std::find(moved.begin(), moved.end(), s) != moved.end()) continue;
		EVENT_SetSoldierPosition(s, COMPLEX_ENEMY_EXTRA_GRIDNOS[moved.size()], SSP_NONE);
		moved.push_back(s);
	}

	state.flags |= MQF_MOVED_ENEMIES_IN_COMPLEX;
	SaveMainQuestState(state);
}


bool UB::IsDoorClosedToNonPlayers(SGPSector const& sector, GridNo const door)
{
	struct ClosedDoor { SGPSector sector; GridNo gridno; };
	static constexpr ClosedDoor DOORS[] = {
		// The first sector of the town
		{ { 10,  9, 0 },  6820 },
		{ { 10,  9, 0 },  6020 },
		{ { 10,  9, 0 },  6660 },
		{ { 10,  9, 0 },  5860 },
		// The complex above ground
		{ { 15, 11, 0 }, 13378 },
		{ { 15, 11, 0 }, 13379 },
		// The fortified door
		{ COMPLEX_SECTOR, 11418 },
		{ COMPLEX_SECTOR, 11419 },
	};
	return std::any_of(std::begin(DOORS), std::end(DOORS),
		[&](ClosedDoor const& d) { return d.sector == sector && d.gridno == door; });
}


void UB::OnLeavingSector(SGPSector const& to)
{
	if (!IsPowerPlantLoaded() || to != TUNNEL_SECTOR) return;
	MainQuestState state = LoadMainQuestState();
	NotePassage(state);
	SaveMainQuestState(state);
}


bool UB::IsFenceElectrified(SGPSector const& sector)
{
	return sector == POWER_PLANT_SECTOR;
}


void UB::ShockFenceCutter(SOLDIERTYPE& s, GridNo const gridno)
{
	// As an electric trap on a door
	PlayLocationJA2Sample(gridno, DOOR_ELECTRICITY, MIDVOLUME, 1);
	s.attacker = &s;
	s.bBeingAttackedCount++;
	gTacticalStatus.ubAttackBusyCount++;
	SoldierTakeDamage(&s, 20 + PreRandom(20), 6 + PreRandom(6) * 1000, TAKE_DAMAGE_ELECTRICITY, NULL);
}


bool UB::ShouldGetMorrisNote(MainQuestState const& state, UINT8 const profile, SGPSector const& sector, bool const carries_note)
{
	return profile == MORRIS_PROFILE && sector == MISSILE_SECTOR && state.note == MorrisNote::NotPickedUp && !carries_note;
}


void UB::GiveMorrisHisNote(SOLDIERTYPE& s, SGPSector const& sector)
{
	bool const carries_note = FindObj(&s, MORRIS_NOTE_ITEM) != NO_SLOT;
	if (!ShouldGetMorrisNote(LoadMainQuestState(), s.ubProfile, sector, carries_note)) return;
	// His profile in the original has it there
	INT8 slot = BIGPOCK2POS;
	if (s.inv[slot].usItem != NOTHING) slot = FindEmptySlotWithin(&s, BIGPOCK1POS, SMALLPOCK8POS);
	if (slot == NO_SLOT)
	{
		SLOGW("Morris has no free pocket for his note");
		return;
	}
	CreateItem(MORRIS_NOTE_ITEM, 100, &s.inv[slot]);
}


bool UB::TakeUpMorrisNote(MainQuestState& state, UINT16 const item, bool const by_player_merc)
{
	if (item != MORRIS_NOTE_ITEM || !by_player_merc || state.note != MorrisNote::NotPickedUp) return false;
	state.note = MorrisNote::PickedUp;
	return true;
}


static bool IsMissileSectorLoaded()
{
	return gfWorldLoaded && gWorldSector == UB::MISSILE_SECTOR;
}


static void ShowDoorLocator()
{
	if (!IsMissileSectorLoaded()) return;
	BeginMultiPurposeLocator(UB::DOOR_LOCATOR_GRIDNO, 0);
}


/** The player has read Morris' note: the control panel opens, and locators
 * show where it is and, out of combat and a little later, the door the
 * switch opens. HandleShowingRadioLocatorsInMorrisArea() in the original. */
static void MorrisNoteRead(MessageBoxReturnValue)
{
	UB::RevealControlPanel();
	if (!IsMissileSectorLoaded()) return;
	BeginMultiPurposeLocator(UB::PANEL_LOCATOR_GRIDNO, 0);
	if (!(gTacticalStatus.uiFlags & INCOMBAT))
	{
		SetCustomizableTimerCallbackAndDelay(3s, ShowDoorLocator, false);
	}
}


void UB::OnItemPlacedInInventory(SOLDIERTYPE const& s, OBJECTTYPE const& o)
{
	if (o.usItem != MORRIS_NOTE_ITEM) return;
	MainQuestState state = LoadMainQuestState();
	if (!TakeUpMorrisNote(state, o.usItem, s.bTeam == OUR_TEAM)) return;
	SaveMainQuestState(state);

	// One message of our own instead of the two of the original (plan decision 3)
	DoScreenIndependantMessageBox(*GCM->getNewString(NS_MORRIS_NOTE), MSG_BOX_FLAG_OK, MorrisNoteRead);
	// Without a message, as when another one is open, the panel opens at once
	if (gMsgBox.ExitCallback != MorrisNoteRead) MorrisNoteRead(MSG_BOX_RETURN_OK);
}


void UB::RevealControlPanel()
{
	// HandleOpenControlPanelToRevealSwitchInMorrisArea() in the original, which
	// doesn't look at the sector
	if (!IsMissileSectorLoaded() || LoadMainQuestState().note != MorrisNote::PickedUp) return;

	// Open on this map already. The open panel has no partner, it would only
	// fail to swap again.
	STRUCTURE* const panel = FindStructure(CONTROL_PANEL_GRIDNO, STRUCTURE_GENERIC);
	if (panel && FindBaseStructure(panel)->fFlags & STRUCTURE_OPEN) return;

	INT32 index;
	if (ItemTypeExistsAtLocation(CONTROL_PANEL_GRIDNO, SWITCH, 0, &index))
	{
		GetWorldItem(index).o.bTrap = 0;
		SetItemsVisibilityOn(CONTROL_PANEL_GRIDNO, 0, ANY_VISIBILITY_VALUE, FALSE);
	}

	if (!panel || !SwapStructureForPartnerForcingGraphicalChange(panel))
	{
		SLOGW("The control panel in L15-3 cannot be opened");
		return;
	}
	SetRenderFlags(RENDER_FLAG_FULL);
}


GridNo UB::NearestElevator(GridNo const from)
{
	// As in the original, the second one unless the first is nearer
	GridNo const first = ELEVATOR_GRIDNOS[0];
	GridNo const second = ELEVATOR_GRIDNOS[1];
	return PythSpacesAway(from, first) < PythSpacesAway(from, second) ? first : second;
}


/** When the end begins after the switch, on the game clock, while it waits.
 * It is not saved: the interface stays locked until then. */
static std::optional<UINT32> g_ending_begins_at;


void UB::OnMissileSwitch()
{
	// HandlePlayerHittingSwitchToLaunchMissles() in the original, which also
	// notes in the settings that the player has finished the game, for the
	// credits of Jagged Alliance 2 only (plan decision 10)
	if (!IsMissileSectorLoaded() || g_ending_begins_at || LoadMainQuestState().ending != Ending::None) return;

	InternalEndQuest(QUEST_DESTROY_MISSLES, SGPSector(-1, -1), TRUE);

	guiPendingOverrideEvent = LU_BEGINUILOCK;
	HandleTacticalUI();

	// The mercs run to the elevator, whose doors the switch opens. Who finds
	// no way stays where he is.
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!s->bInSector || s->bLife < OKLIFE || s->sSector != MISSILE_SECTOR) continue;
		EVENT_InternalGetNewSoldierPath(s, NearestElevator(s->sGridNo), RUNNING, TRUE, TRUE);
	}

	// The world clock stands still in turn-based combat and while the
	// interface is locked, the game clock doesn't (plan decision 5)
	g_ending_begins_at = GetJA2Clock() + ENDING_DELAY_MS;
}


std::optional<UINT32> UB::EndingBeginsAt()
{
	return g_ending_begins_at;
}


void UB::HandleEnding()
{
	if (!g_ending_begins_at) return;
	// Not in a game loaded or begun since then
	if (!IsMissileSectorLoaded() || gubQuest[QUEST_DESTROY_MISSLES] != QUESTDONE || LoadMainQuestState().ending != Ending::None)
	{
		g_ending_begins_at.reset();
		return;
	}

	if (GetJA2Clock() < *g_ending_begins_at)
	{
		// The explosion queue and the turns of the teams end the lock, it stays
		if (!gfDisableRegionActive || guiPendingOverrideEvent == LU_ENDUILOCK) guiPendingOverrideEvent = LU_BEGINUILOCK;
		return;
	}

	g_ending_begins_at.reset();
	// The original unlocks the interface as the screen fades out, also in
	// the middle of an enemy's interrupt. Here it stays locked until the
	// tactical view is left behind the fade.
	BeginEnding();
}


void UB::BeginEnding()
{
	MainQuestState state = LoadMainQuestState();
	state.ending = Ending::Running;
	SaveMainQuestState(state);
	SLOGI("The end of Unfinished Business begins");
	FadeOutToUBEnding();
}


bool UB::IsEndingUnderway()
{
	return g_ending_begins_at || LoadMainQuestState().ending == Ending::Running;
}


ST::string UB::EndingVideo()
{
	return INTRODIR "/missileending.mpg";
}


ST::string UB::HeliCrashVideo()
{
	return INTRODIR "/intro.mpg";
}


bool UB::TakeHeliCrashVideo()
{
	if (WasHeliCrashVideoPlayed()) return false;
	g_gameStates.Set(HELI_INTRO_KEY, true);
	return true;
}


bool UB::WasHeliCrashVideoPlayed()
{
	return g_gameStates.HasKey(HELI_INTRO_KEY) && g_gameStates.Get<bool>(HELI_INTRO_KEY);
}


bool UB::IsOneShotPressureSwitch(SGPSector const& sector, GridNo const gridno)
{
	return sector == MISSILE_SECTOR && gridno == MINE_CORRIDOR_SWITCH_GRIDNO;
}
