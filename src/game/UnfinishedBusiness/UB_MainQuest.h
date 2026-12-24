#pragma once

#include "Isometric_Utils.h"
#include "JA2Types.h"
#include "Types.h"

#include <string_theory/string>

#include <optional>
#include <vector>

/** The main quest of Unfinished Business: destroy the missiles. The squad gets
 * from the power plant in J13 through the fan into the tunnel in J14-1. The
 * quest and the fact the fan sets are QUEST_DESTROY_MISSLES in Quests.h and
 * FACT_FAN_STOPPPED in Facts.h. */
namespace UB
{
	/** The fan in J13, the base tile of its structure */
	constexpr GridNo FAN_GRIDNO = 10980;
	/** The exit to J14-1 while the fan stands still or is blown up */
	constexpr GridNo FAN_EXIT_GRIDNO = 10979;
	/** Where the squad arrives in J14-1 through the fan */
	constexpr GridNo TUNNEL_ARRIVAL_GRIDNO = 19749;
	/** The power plant */
	constexpr SGPSector POWER_PLANT_SECTOR{13, 10, 0};
	/** The first level of the tunnel, behind the fan */
	constexpr SGPSector TUNNEL_SECTOR{14, 10, 1};
	/** Subtypes of the fan structure FIFTHOSTRUCT */
	constexpr UINT16 FAN_RUNNING_SUBINDEX = 1;
	constexpr UINT16 FAN_STOPPED_SUBINDEX = 7;
	/** The start tiles of the four enemies in J13 whose deaths stop the fan */
	constexpr GridNo FAN_GUARD_GRIDNOS[] = { 15100, 12220, 14155, 13980 };
	/** The locked gate at the end of the tunnel in K14-1 */
	constexpr GridNo TUNNEL_GATE_GRIDNO = 4742;
	/** The fortified door in K15-1, the base tile of the garage door */
	constexpr GridNo FORTIFIED_DOOR_GRIDNO = 11419;
	/** The last level of the complex, where the missiles are launched */
	constexpr SGPSector MISSILE_SECTOR{15, 12, 3};
	/** Morris, the deputy commander, waits there. Profile 75 is Deidranna in
	 * the data of Jagged Alliance 2, hers stands in for his until his own
	 * profile comes from the data of Unfinished Business. */
	constexpr UINT8 MORRIS_PROFILE = 75;
	constexpr GridNo MORRIS_GRIDNO = 14752;
	/** The note Morris carries, his instructions for the missile launch */
	constexpr UINT16 MORRIS_NOTE_ITEM = 336;
	/** The control panel in L15-3 with the switch of the missiles behind it,
	 * the tile of the switch and of the structure that hides it */
	constexpr GridNo CONTROL_PANEL_GRIDNO = 15231;
	/** Where the locators show the way once the panel is open: the panel and
	 * a door the switch opens */
	constexpr GridNo PANEL_LOCATOR_GRIDNO = 15070;
	constexpr GridNo DOOR_LOCATOR_GRIDNO = 14744;
	/** Where the mercs run once the switch has been pressed: in front of the
	 * two doors of the elevator, which the switch opens */
	constexpr GridNo ELEVATOR_GRIDNOS[] = { 14268, 15708 };
	/** How long after the switch the end begins, 2 s of game time */
	constexpr UINT32 ENDING_DELAY_MS = 2000;
	/** Where the mercs from the complex wait at the end, on the surface east
	 * of K15, before the credits */
	constexpr SGPSector FINAL_SECTOR{16, 11, 0};
	/** How long after the end the squad stands in FINAL_SECTOR before the
	 * mercs say goodbye, 2 s as in the original. The original counts them in
	 * world time (DQ_START_EVERYONE_TALKING_AT_END_OF_GAME), which stands
	 * still while the interface is locked; here they are game time. */
	constexpr UINT32 GOODBYES_DELAY_MS = 2000;
	/** The pressure switch in the door to the mine corridor of L15-3. It
	 * arms the 16 mines there, only once. */
	constexpr GridNo MINE_CORRIDOR_SWITCH_GRIDNO = 12068;

	enum class FanState { Running, Stopped, BlownUp };

	/** Where Morris' note is, the values of ubMorrisNoteState in the
	 * original. Finished is 1, the value a note picked up had in stage 3c. */
	enum class MorrisNote : int32_t
	{
		NotPickedUp = 0,
		/** The note has been shown, or a game of stage 3c had it picked up */
		Finished = 1,
		/** A merc without the quotes of Unfinished Business has it, and one
		 * with them has asked for it */
		OldMercSaidQuote = 2,
		/** A merc with those quotes has taken it and reads it out */
		NewMerc = 3,
	};

	/** May the control panel in L15-3 open? Once a merc with the quotes of
	 * Unfinished Business has taken the note or it has been shown. */
	bool MayRevealControlPanel(MorrisNote note);

	/** How the squad got through the fan */
	enum class FanPassage { NotYet, BlewUp, Stopped };

	/** Has the end of the campaign begun? */
	enum class Ending { None, Running };

	/** Bits of MainQuestState::flags, with the values of uiJa25GeneralFlags in the original */
	enum MainQuestFlag : UINT32
	{
		/** Biggens has said on entering J13 how the fan works, quote 117
		 * (JA_GF__BIGGENS_SAID_QUOTE_117) */
		MQF_BIGGENS_EXPLAINED_FAN     = 0x00000002,
		/** The enemies in the complex heard the squad at the tunnel gate */
		MQF_NOISE_AT_TUNNEL_GATE      = 0x00000004,
		/** A merc has seen the fortified door in K15-1 */
		MQF_FORTIFIED_DOOR_SEEN       = 0x00000008,
		/** A merc has said that the enemies in K15 are all dead */
		MQF_COMPLEX_TOP_CLEARED       = 0x00000010,
		/** The enemies in the complex have been moved near the squad */
		MQF_MOVED_ENEMIES_IN_COMPLEX  = 0x00000020,
		MQF_MONEY_IN_H9_PLACED        = 0x00000040,
		MQF_MONEY_IN_I10_PLACED       = 0x00000080,
		/** A merc has said quote 105 on seeing the first enemy in I9 or H10 */
		MQF_SAID_QUOTE_105            = 0x00000400,
		/** Enemies were added to J14-1 while the squad was there */
		MQF_ENEMIES_ADDED_TO_TUNNEL_1 = 0x00001000,
		/** Enemies were added to K14-1 while the squad was there */
		MQF_ENEMIES_ADDED_TO_TUNNEL_2 = 0x00002000,
		/** A merc has said something on seeing the fan in J13 */
		MQF_FAN_SEEN                  = 0x00004000,
		/** A merc has said that the tunnel gate in K14-1 is locked */
		MQF_GATE_QUOTE_SAID           = 0x00008000,
	};

	/** What the main quest remembers */
	struct MainQuestState
	{
		FanState fan = FanState::Running;
		FanPassage passage = FanPassage::NotYet;
		/** The fan can be stopped only once in a game */
		bool fan_was_stopped = false;
		/** The value of turns when the fan stopped */
		INT32 turn_fan_stopped = 0;
		/** Turns of turn-based combat so far */
		INT32 turns = 0;
		/** MainQuestFlag bits */
		UINT32 flags = 0;
		/** The switch in K15 has opened the fortified door in K15-1 */
		bool fortified_door_open = false;
		MorrisNote note = MorrisNote::NotPickedUp;
		Ending ending = Ending::None;

		bool operator==(MainQuestState const&) const = default;
	};

	/** The state in the saved game states. Defaults where there is none. */
	MainQuestState LoadMainQuestState();
	void SaveMainQuestState(MainQuestState const& state);

	/** How many turns the fan stands still before it runs again */
	UINT8 TurnsFanStaysStopped(UINT8 difficulty);

	/** Stop the fan, if it may: it runs, has never been stopped and there is
	 * turn-based combat. Returns whether it has stopped. */
	bool StopFan(MainQuestState& state, bool in_combat);

	/** Has the stopped fan stood still long enough to run again? */
	bool IsFanDueToRun(MainQuestState const& state, UINT8 difficulty);

	/** Blow up the fan, also when it stands still: the way to the tunnel stays
	 * open for good. Only once. Returns whether it has been blown up now. */
	bool BlowUpFan(MainQuestState& state);

	/** The squad goes through the fan: note how. A blown up fan made noise the
	 * enemies at the tunnel gate have heard. */
	void NotePassage(MainQuestState& state);

	/** An explosion has damaged a structure on the tile. On the fan it blows it
	 * up, enemies come into the tunnels and a merc says something about it. */
	void OnExplosionDamage(GridNo gridno, INT8 level);

	/** An explosion reaches a structure on the tile. In the tunnel J14-1 and
	 * K14-1 the enemies in the complex hear it. */
	void OnStructureExplosion(GridNo gridno);

	/** A merc tries to force a door open with his boots, whether he succeeds
	 * or not. At the tunnel gate the enemies in the complex hear it. */
	void OnDoorForced(GridNo gridno);

	/** The switch in K15 is used: the fortified door in K15-1 opens, the next
	 * time the squad enters K15-1, and a merc says something about it. */
	void OnFortifiedDoorSwitch();

	/** K15-1 has been entered: open the fortified door if the switch was used.
	 * The door stays open in the door status of the map temp file. */
	void ApplyFortifiedDoor();

	/** K15-1 has been entered. If the enemies there heard the squad at the
	 * tunnel gate, some wait near the way in from K14-1. Once in a game. */
	void MoveComplexEnemiesNearArrival();

	/** Do enemies and civilians keep out of this door while it is closed?
	 * Some doors in I10, K15 and K15-1, as in the original. */
	bool IsDoorClosedToNonPlayers(SGPSector const& sector, GridNo door);

	/** Mercs leave the loaded sector for another one. Through the fan they note
	 * how they got through. */
	void OnLeavingSector(SGPSector const& to);

	/** A soldier of another team than the player's has died. In the power plant
	 * the fan may stop, in K15 a merc may say that the enemies are all dead. */
	void OnSoldierDied(SOLDIERTYPE const& s);

	/** A turn of turn-based combat has ended. The stopped fan may run again,
	 * but not while mercs are on their way through it. */
	void OnTurnEnded();

	/** Combat has ended. The stopped fan runs again, unless mercs are on their
	 * way through it. */
	void OnCombatEnded();

	/** Mercs have walked to an exit grid and left the sector, others stay. If
	 * the battle ended while they were on their way through the fan, it runs
	 * again now. */
	void OnMercsLeftThroughExitGrid();

	/** The power plant has been loaded, with the changes of the map temp file:
	 * make the fan and its exit match the state. */
	void ApplyFanToLoadedMap();

	/** The sound of the running fan (PATCH006) */
	inline constexpr char FAN_SOUND[] = "sounds/powergenfan.wav";

	/** Let the sound of the fan play in the loaded sector where
	 * FanSoundGridNo() says, or take it away, also when no sector is loaded:
	 * never more than one. Not in the saved game, as in the original. */
	void UpdateFanSound();

	/** Does the sound of the fan play? */
	bool IsFanSoundOn();

	/** Cutting the fence of the power plant gives an electric shock. */
	bool IsFenceElectrified(SGPSector const& sector);

	/** The merc touches the electrified fence with wire cutters. */
	void ShockFenceCutter(SOLDIERTYPE& s, GridNo gridno);

	/** Is the tile one of the nine of the fan, where an explosion blows it up? */
	bool IsFanGridNo(GridNo gridno);

	/** The quest to destroy the missiles begins with the game. */
	void StartMainQuest();

	/** Does the soldier of this profile, created in the sector, get Morris'
	 * note? Morris does in L15-3 as long as no merc has picked it up and he
	 * doesn't carry it already. */
	bool ShouldGetMorrisNote(MainQuestState const& state, UINT8 profile, SGPSector const& sector, bool carries_note);

	/** A soldier of a profile has been created in the sector. Morris gets his
	 * note if he doesn't carry it: his profile in ja25prof.dat has it, this
	 * only makes sure. In his second big pocket as in the original, or any
	 * free one. */
	void GiveMorrisHisNote(SOLDIERTYPE& s, SGPSector const& sector);

	/** An object has been placed into the inventory of a soldier. When it is
	 * Morris' note and the soldier a merc of the player, see
	 * OnMorrisNoteTaken(). */
	void OnItemPlacedInInventory(SOLDIERTYPE const& s, OBJECTTYPE const& o);

	/** The player knows what Morris' note says: the control panel opens, and
	 * locators show where it is and, out of combat and 3 s later, the door
	 * the switch opens. HandleShowingRadioLocatorsInMorrisArea() of the
	 * original. */
	void OnMorrisNoteRead();

	/** Once MayRevealControlPanel(), the switch behind the control
	 * panel in L15-3 shows, without its trap, and the panel is open. The open
	 * panel is not kept in the map temp file, so this is done again whenever
	 * L15-3 is entered or loaded, as in the original. Once the panel is open
	 * on the loaded map, further calls do nothing. */
	void RevealControlPanel();

	/** The elevator tile the merc on this tile runs to, the nearer one as in
	 * the original */
	GridNo NearestElevator(GridNo from);

	/** The switch that launches the missiles in L15-3 destroys them: the quest
	 * ends, the mercs there run to the elevator, whose doors the switch has
	 * opened, the interface is locked and after ENDING_DELAY_MS the end
	 * begins. Elsewhere, as in J13, and once the end waits or runs, nothing
	 * happens. */
	void OnMissileSwitch();

	/** The time of the game clock, GetJA2Clock(), when the end begins after
	 * the switch, while it waits for it. The world clock stops in turn-based
	 * combat and while the interface is locked, this one doesn't. */
	std::optional<UINT32> EndingBeginsAt();

	/** Once per frame in the tactical view, after the overhead: while the end
	 * waits the interface stays locked, then the end begins. */
	void HandleEnding();

	/** The end no longer waits after the switch, in a game started anew or
	 * loaded */
	void ForgetEndingWait();

	/** The end of the campaign begins, from the switch in L15-3: the screen
	 * fades out, the mercs in the complex go to FINAL_SECTOR, the video of the
	 * end plays and after a pause there the credits of Unfinished Business
	 * follow, then the main menu. */
	void BeginEnding();

	/** From the switch to the credits nobody can save and the map stays
	 * closed: the time until the end begins is not saved. */
	bool IsEndingUnderway();

	/** The video of the end, played by the intro screen: MISSILEENDING.BIK of
	 * the original, converted once to MPEG-1. If the file is missing or
	 * broken, the end goes on without it. */
	ST::string EndingVideo();

	/** The video of the helicopter crash, played by the intro screen: INTRO.BIK
	 * of the original, converted once to MPEG-1. If the file is missing or
	 * broken, the squad enters the crash site without it. */
	ST::string HeliCrashVideo();

	/** Is the video of the crash due, when the intro screen is about to show
	 * it? If so, it is noted as played: it plays once in a game and never
	 * after loading a game in which it has played. */
	bool TakeHeliCrashVideo();

	/** Has the video of the crash been played in this game? */
	bool WasHeliCrashVideoPlayed();

	/** Does the pressure switch on the tile in the sector work only once?
	 * MINE_CORRIDOR_SWITCH_GRIDNO in L15-3, as in the original. */
	bool IsOneShotPressureSwitch(SGPSector const& sector, GridNo gridno);

	struct MoneyPlacement
	{
		GridNo gridno;
		UINT32 amount;

		bool operator==(MoneyPlacement const&) const = default;
	};

	/** The money that lies in the sector when the squad enters it for the first
	 * time, in H9 and I10. Marks it in the state as placed, so it is there only
	 * once. */
	std::vector<MoneyPlacement> TakeMoneyOfFirstEntry(MainQuestState& state, SGPSector const& sector, UINT8 difficulty);

	/** Put the money of the first entry into the loaded sector. Not when a
	 * saved game is loaded. */
	void PlaceMoneyOfFirstEntry();
}
