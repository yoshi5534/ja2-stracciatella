#include "SelfTest_CrashScene.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "Animation_Control.h"
#include "Auto_Resolve.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Faces.h"
#include "GameInstance.h"
#include "Game_Clock.h"
#include "Game_Events.h"
#include "Game_Event_Hook.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Handle_UI.h"
#include "Interface.h"
#include "Interface_Panels.h"
#include "Isometric_Utils.h"
#include "JAScreens.h"
#include "LOS.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Bottom.h"
#include "MapScreen.h"
#include "MessageBoxScreen.h"
#include "OppList.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Profile.h"
#include "Sound_Control.h"
#include "Strategic_Movement.h"
#include "StrategicMap.h"
#include "Timer_Control.h"
#include "UB_Dialogue.h"
#include "UB_GameStart.h"
#include "UB_Laptop.h"
#include "UnfinishedBusiness.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <algorithm>
#include <map>
#include <set>
#include <vector>

using namespace SelfTest;

namespace
{

/** HireMercs() makes the last one the player's own character */
constexpr ProfileID PLAYER_CHARACTER = NUM_HIRED - 1;
constexpr UINT16 QUOTE_BRR = QUOTE_DEPARTING_COMMENT_CONTRACT_NOT_RENEWED_OR_48_OR_MORE;
/** Frames to wait for the mercs to get up after loading */
constexpr int MAX_FRAMES_AFTER_LOAD = 2000;

bool gAntennaCrunched = false;

void RecordSample(char const* const file)
{
	if (ST::string(file).to_lower() == UB::ANTENNA_SOUND) gAntennaCrunched = true;
}


/** Where the merc said the quote first among gQuotes, gQuotes.size() if not */
size_t WhenSaid(UINT8 const merc, UINT16 const quote)
{
	return static_cast<size_t>(std::find(gQuotes.begin(), gQuotes.end(), std::make_pair(merc, quote)) - gQuotes.begin());
}


/** The event of a delayed quote of the merc */
STRATEGICEVENT const* DelayedQuoteEvent(ProfileID const merc, UINT16 const quote)
{
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID == EVENT_UB_DELAYED_MERC_QUOTE && e->uiParam == merc + (static_cast<UINT32>(quote) << 16)) return e;
	}
	return nullptr;
}


/** Action 302 has come: one merc says it is a lame excuse, and in 15
 * seconds "brr, it's cold". The test has only the player's own character
 * with the quotes of Unfinished Business. */
void CheckEndOfTalk(UINT32 const talk_ended, ST::string const& when)
{
	Check(UB::GetJerryTalk() == UB::JerryTalk::Done, "Jerry's talk is over " + when);
	Check(HasSaid(PLAYER_CHARACTER, QUOTE_LAME_REFUSAL), "the player's character finds it a lame excuse " + when);
	STRATEGICEVENT const* const brr = DelayedQuoteEvent(PLAYER_CHARACTER, QUOTE_BRR);
	Check(brr != nullptr, "the player's character is going to say it is cold " + when);
	// The test sees the end of the talk within a frame of it
	Check(talk_ended + 14 <= brr->uiTimeStamp && brr->uiTimeStamp <= talk_ended + 15,
		ST::format("it is cold 15 seconds after the talk {}, not at {} (talk ended by {})", when, brr->uiTimeStamp, talk_ended));
	Check(gubQuest[QUEST_FIX_LAPTOP] == QUESTINPROGRESS, "the laptop needs fixing " + when);
}


std::map<ST::string, int32_t> Scene()
{
	if (!g_gameStates.HasKey(UB::CRASH_SCENE_KEY)) return {};
	return g_gameStates.GetMap<int32_t>(UB::CRASH_SCENE_KEY);
}


bool LiesOnTheGround(SOLDIERTYPE const& s)
{
	return s.bCollapsed && (s.usAnimState == STAND_FALLFORWARD_STOP || s.usAnimState == FALLBACKHIT_STOP);
}


bool Stands(SOLDIERTYPE const& s)
{
	return !s.bCollapsed && gAnimControl[s.usAnimState].ubEndHeight == ANIM_STAND;
}


/** The squad as it lies on the ground at the first frame after the crash */
void CheckLanding()
{
	std::map<ST::string, int32_t> const scene = Scene();
	Check(scene.size() == NUM_HIRED + 1, ST::format("{} mercs and Jerry lie on the ground, not {}", NUM_HIRED, scene.size()));

	SOLDIERTYPE const* const jerry = FindSoldierByProfileID(UB::JERRY);
	Check(jerry != nullptr, "Jerry is in H7");
	Check(jerry->sGridNo == UB::JERRY_GRIDNO, ST::format("Jerry is on tile {}, not {}", UB::JERRY_GRIDNO, jerry->sGridNo));
	Check(LiesOnTheGround(*jerry), ST::format("Jerry lies on the ground (animation {})", jerry->usAnimState));
	Check(jerry->bLife == jerry->bLifeMax, "Jerry is not hurt");
	auto const jerry_delay = scene.find(ST::string::from_uint(unsigned{UB::JERRY}));
	INT32 const first = UB::GET_UP_DELAYS[UB::NUM_SQUAD_GET_UP_DELAYS] + 800;
	Check(jerry_delay != scene.end() && first <= jerry_delay->second && jerry_delay->second < first + 400,
		ST::format("Jerry gets up {} to {} ms after the landing", first, first + 399));
	Check(gubQuest[QUEST_FIX_LAPTOP] == QUESTINPROGRESS, "the laptop needs fixing from the crash on");
	Check(UB::GetJerryTalk() == UB::JerryTalk::None, "Jerry has not talked yet");

	std::set<INT16> tiles;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		Check(LiesOnTheGround(*s), ST::format("{} lies on the ground (animation {})", s->name, s->usAnimState));
		Check(UB::IsLyingAfterCrash(*s), ST::format("{} waits to get up", s->name));
		INT8 const lost = s->bLifeMax - s->bLife;
		Check(3 <= lost && lost <= 7, ST::format("{} has lost 3 to 7 points of life, not {}", s->name, lost));
		Check(1500 <= s->sBreathRed && s->sBreathRed <= 2900, ST::format("{} is out of breath ({})", s->name, s->sBreathRed));
		Check(s->bActionPoints == 0, ST::format("{} has no action points", s->name));
		auto const it = scene.find(ST::string::from_uint(static_cast<unsigned>(s->ubProfile)));
		Check(it != scene.end() && 0 < it->second && it->second <= UB::GET_UP_DELAYS[UB::NUM_SQUAD_GET_UP_DELAYS - 1],
			ST::format("{} gets up within the delays of the original", s->name));
		tiles.insert(s->sGridNo);
	}
	for (INT16 const tile : UB::CRASH_SITE_GRIDNOS)
	{
		Check(tiles.count(tile) != 0, ST::format("a merc lies on tile {}", tile));
	}
}


/** An enemy turns up, the squad sees it and the battle begins */
SOLDIERTYPE& EnemyTurnsUp()
{
	SECTORINFO& sector = SectorInfo[UB::CRASH_SITE_SECTOR.AsByte()];
	sector.ubNumTroops = 1;
	sector.ubTroopsInBattle = 1;
	SOLDIERTYPE* const enemy = TacticalCreateEnemySoldier(SOLDIER_CLASS_ARMY);
	Check(enemy != nullptr, "an enemy can be created");
	SOLDIERTYPE* merc = nullptr;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector) { merc = s; break; }
	}
	Check(merc != nullptr, "a merc is in the sector");
	GridNo tile = NOWHERE;
	for (GridNo g = 0; g < WORLD_MAX; ++g)
	{
		INT16 const d = PythSpacesAway(merc->sGridNo, g);
		if (d < 4 || d > 7 || !GridNoOnVisibleWorldTile(g) || !IsLocationSittableExcludingPeople(g, FALSE)) continue;
		tile = g;
		break;
	}
	Check(tile != NOWHERE, "there is a tile near the squad");
	enemy->sInsertionGridNo = tile;
	enemy->bOrders = STATIONARY;
	AddSoldierToSector(enemy);
	AllTeamsLookForAll(FALSE);
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) EnterCombatMode(OUR_TEAM);
	Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle is turn-based");
	SLOGI("Self test: an enemy on tile {} during the crash", enemy->sGridNo);
	return *enemy;
}


/** The enemy of EnemyTurnsUp() goes, and the battle ends */
void EndBattle(SOLDIERTYPE& enemy)
{
	TacticalRemoveSoldier(enemy);
	SECTORINFO& sector = SectorInfo[UB::CRASH_SITE_SECTOR.AsByte()];
	sector.ubNumTroops = 0;
	sector.ubTroopsInBattle = 0;
	Check(CheckForEndOfBattle(FALSE), "the battle is over");
	Check(!(gTacticalStatus.uiFlags & INCOMBAT) && !gTacticalStatus.fEnemyInSector, "the squad is no longer in a battle");
}


/** Count of the quote of the merc among gQuotes */
size_t TimesSaid(UINT8 const merc, UINT16 const quote)
{
	return static_cast<size_t>(std::count(gQuotes.begin(), gQuotes.end(), std::make_pair(merc, quote)));
}


/** Action 302, and also 301, after the talk: nothing more is said (Final
 * review 5b, Minor 2) */
void CheckTalkEndsOnce()
{
	DeleteAllStrategicEventsOfType(EVENT_UB_DELAYED_MERC_QUOTE);
	gQuotes.clear();
	gOnCharacterDialogue = RecordQuote;
	UB::DoNPCAction(UB::JERRY, UB::NPC_ACTION_TRIGGER_JERRY_CONVERSATION_WITH_PGC_2, 11);
	UB::DoNPCAction(UB::JERRY, UB::NPC_ACTION_TRIGGER_JERRY_CONVERSATION_WITH_PGC_1, 10);
	gOnCharacterDialogue = nullptr;
	Check(gQuotes.empty(), ST::format("nobody says anything when Jerry's actions come again after his talk, but {} quotes", gQuotes.size()));
	Check(!DelayedQuoteEvent(PLAYER_CHARACTER, QUOTE_BRR), "nobody is going to say again that it is cold");
	Check(UB::GetJerryTalk() == UB::JerryTalk::Done, "Jerry's talk stays over");
}


/** The squad is not with Jerry at the crash site when the message about the
 * antenna is due: what it changes is done, but nothing is shown or said
 * (Final review 5b, Important 1) */
void CheckSilentEnd(ST::string const& when)
{
	Check(guiCurrentScreen != MSG_BOX_SCREEN && guiPendingScreen != MSG_BOX_SCREEN, "no message about the antenna " + when);
	Check(UB::GetJerryTalk() == UB::JerryTalk::Done, "Jerry's talk is over " + when);
	Check(gubQuest[QUEST_FIX_LAPTOP] == QUESTINPROGRESS && UB::IsLaptopBroken(), "the laptop is broken " + when);
	for (auto const& [character, quote] : gQuotes)
	{
		Check(character != UB::JERRY, ST::format("Jerry says nothing {}, but quote {}", when, quote));
		Check(quote != QUOTE_LAME_REFUSAL && quote != QUOTE_DEATH_RATE_REFUSAL && quote != QUOTE_PC_DROPPED_OMERTA &&
			quote != QUOTE_HATED_1_ARRIVES && quote != QUOTE_HATED_2_ARRIVES,
			ST::format("nobody talks about Jerry or the others {}, but {} says quote {}", when, character, quote));
	}
	Check(!DelayedQuoteEvent(PLAYER_CHARACTER, QUOTE_BRR), "nobody is going to say that it is cold " + when);
}


/** Jerry's message about the antenna becomes due, as by its event */
void MessageBecomesDue()
{
	UB::SayDelayedMercQuote(UB::JERRY + (static_cast<UINT32>(UB::DQ_JERRY_BROKE_TRANSMITTER) << 16));
}


/** "Brr, it's cold" belongs to H7 on the surface */
void CheckBrr()
{
	SOLDIERTYPE* const pc = FindSoldierByProfileIDOnPlayerTeam(PLAYER_CHARACTER);
	Check(pc != nullptr, "the player's character is on the team");
	SGPSector const h7 = pc->sSector;
	UINT32 const param = PLAYER_CHARACTER + (static_cast<UINT32>(QUOTE_BRR) << 16);
	for (SGPSector const elsewhere : { SGPSector(7, 8, 1), SGPSector(7, 9, 0), SGPSector(8, 8, 0) })
	{
		gQuotes.clear();
		pc->sSector = elsewhere;
		UB::SayDelayedMercQuote(param);
		pc->sSector = h7;
		Check(!HasSaid(PLAYER_CHARACTER, QUOTE_BRR), ST::format("nobody says it is cold in {}", elsewhere));
	}
	gQuotes.clear();
	UB::SayDelayedMercQuote(param);
	Check(HasSaid(PLAYER_CHARACTER, QUOTE_BRR), "the player's character says it is cold in H7");
}

}


bool SelfTest::CrashSceneStep()
{
	static enum
	{
		START, LANDING, TOUCH_LOAD, AFTER_SCENE, LOADED, LOADED_WITHOUT_SCENE, LOADED_AGAIN, AFTER_LOAD, CUT_OFF_START, CUT_OFF,
		MESSAGE_IN_BATTLE, MESSAGE_AFTER_BATTLE, LEAVING_MAP, LEAVING_EXIT, LEFT, BACK_TACTICAL, BACK_MAP, BACK_EXIT, BACK
	} phase = START;
	static SOLDIERTYPE* enemy = nullptr;
	static UINT32 cut_off_at = 0;
	static bool keys_pressed = false;
	// In touch mode the taps while mercs lie on the ground, and after the
	// scene the steps of the tap on the touch bar's Load
	static TouchBarTaps locked_taps;
	static int load_step = 0;
	static UINT32 touch_load_since = 0;
	static bool landed = false;
	static UINT32 landed_at = 0;
	static bool saved = false;
	static std::set<UINT8> lying;
	static std::set<UINT8> waiting_in_save;
	static std::set<UINT8> getting_up_in_save;
	static std::map<UINT8, UINT32> got_up_after;
	static bool message_due = false;
	static bool message_seen = false;
	static bool talk_saved = false;
	static UINT32 talk_ended = 0;
	static int frames = 0;
	bool const ub = UB::IsActive();

	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			gOnSampleFromFile = RecordSample;
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (ub && locked_taps.Started() && UB::IsCrashSceneRunning())
			{
				Check(!gfInMsgBox && guiCurrentScreen != MSG_BOX_SCREEN && guiPendingScreen != MSG_BOX_SCREEN,
					"the taps open no message box while mercs lie on the ground");
			}
			if (ub && guiCurrentScreen == MSG_BOX_SCREEN && UB::GetJerryTalk() == UB::JerryTalk::Message && !message_seen)
			{
				message_seen = true;
				Check(gMsgBox.usFlags == MSG_BOX_FLAG_OK, "the player is told that the antenna is broken, not asked");
				Check(lying.empty() && !UB::IsCrashSceneRunning(), "the message comes once everybody stands");
				Check(gubQuest[QUEST_FIX_LAPTOP] == QUESTINPROGRESS, "the laptop needs fixing when the antenna is broken");
				Check(!HasSaid(PLAYER_CHARACTER, QUOTE_DEATH_RATE_REFUSAL), "nobody talks about Jerry before the message");
			}
			if (guiCurrentScreen == GAME_SCREEN && gfWorldLoaded && !DidGameJustStart())
			{
				if (!landed)
				{
					landed = true;
					landed_at = GetJA2Clock();
					if (!ub)
					{
						CFOR_EACH_IN_TEAM(s, OUR_TEAM)
						{
							Check(!s->bCollapsed, ST::format("{} does not lie on the ground in Jagged Alliance 2", s->name));
						}
						Check(!g_gameStates.HasKey(UB::CRASH_SCENE_KEY), "Jagged Alliance 2 has no crash");
					}
					else
					{
						CheckLanding();
						CFOR_EACH_IN_TEAM(s, OUR_TEAM) lying.insert(s->ubProfile);
						lying.insert(UB::JERRY);
					}
				}
				else if (ub && UB::IsCrashSceneRunning())
				{
					Check(gCurrentUIMode == LOCKUI_MODE || guiPendingOverrideEvent == LU_BEGINUILOCK,
						"the interface is locked while mercs lie on the ground");
					if (keys_pressed)
					{
						Check(guiPendingScreen == NO_PENDING_SCREEN || guiPendingScreen == GAME_SCREEN,
							ST::format("the {} lead to no other screen while mercs lie on the ground, not to {}",
								IsTouchOnly() ? "taps" : "keys", int(guiPendingScreen)));
					}
					else if (gfDisableRegionActive && IsTouchOnly())
					{
						keys_pressed = locked_taps.Step("while mercs lie on the ground");
					}
					else if (gfDisableRegionActive)
					{
						// The map, saving, loading and the options
						PressKey(SDLK_M);
						PressKey(SDLK_S, SDL_KMOD_ALT);
						PressKey(SDLK_L, SDL_KMOD_ALT);
						PressKey(SDLK_O);
						keys_pressed = true;
					}
				}

				if (ub)
				{
					std::map<ST::string, int32_t> const scene = Scene();
					SOLDIERTYPE const* const jerry = FindSoldierByProfileID(UB::JERRY);
					if (lying.count(UB::JERRY) && jerry && !LiesOnTheGround(*jerry))
					{
						Check(!scene.count(ST::string::from_uint(unsigned{UB::JERRY})), "Jerry is done with the crash");
						Check(lying.size() == 1, "Jerry gets up after the squad");
						Check(gAntennaCrunched, "the antenna crunches under Jerry");
						Check(!HasSaid(UB::JERRY, QUOTE_REPUTATION_REFUSAL), "Jerry, who has no such quote, is not asked why he gets up");
						lying.erase(UB::JERRY);
					}
					if (UB::GetJerryTalk() == UB::JerryTalk::Talking)
					{
						Check(message_seen, "the talk comes after the message");
						// Action 301 has come: everybody with the quotes of
						// Unfinished Business says something, Jerry answers
						// with record 11 (action 302)
						if (!talk_saved && HasSaid(PLAYER_CHARACTER, QUOTE_DEATH_RATE_REFUSAL) && !HasSaid(PLAYER_CHARACTER, QUOTE_LAME_REFUSAL))
						{
							Check(SaveGame("jerrytalk", "jerrytalk"), "the game can be saved while Jerry and the mercs talk");
							talk_saved = true;
						}
					}
					if (UB::GetJerryTalk() == UB::JerryTalk::Waiting && !message_due)
					{
						// DelayedMercQuote(JERRY, 0xffff, 4) of the original
						message_due = true;
						STRATEGICEVENT const* const e = DelayedQuoteEvent(UB::JERRY, UB::DQ_JERRY_BROKE_TRANSMITTER);
						Check(e && e->uiTimeStamp + 1 >= GetWorldTotalSeconds() + UB::TRANSMITTER_MESSAGE_DELAY && e->uiTimeStamp <= GetWorldTotalSeconds() + UB::TRANSMITTER_MESSAGE_DELAY,
							"the message about the antenna comes 4 seconds after the last one got up");
						Check(DialogueQueueIsEmptyAndNobodyIsTalking(), "nobody says what they think of the others before Jerry's talk");
					}
					if (UB::GetJerryTalk() == UB::JerryTalk::Done && talk_ended == 0)
					{
						// Before Land() lets the time pass to the cold
						talk_ended = GetWorldTotalSeconds();
						CheckEndOfTalk(talk_ended, "after the crash");
					}
					CFOR_EACH_IN_TEAM(s, OUR_TEAM)
					{
						if (!lying.count(s->ubProfile) || LiesOnTheGround(*s)) continue;
						// Up now
						Check(!scene.count(ST::string::from_uint(static_cast<unsigned>(s->ubProfile))), ST::format("{} is done with the crash", s->name));
						lying.erase(s->ubProfile);
						got_up_after[s->ubProfile] = GetJA2Clock() - landed_at;
						if (s->ubProfile == PLAYER_CHARACTER)
						{
							Check(HasSaid(PLAYER_CHARACTER, QUOTE_REPUTATION_REFUSAL), "the player's character says why on the way up");
						}
					}

					// Save while one merc is on the way up and others still lie
					// there, one of them long enough to be seen in the
					// tactical view after loading
					size_t getting_up = 0;
					size_t waiting = 0;
					size_t waiting_long = 0;
					for (auto const& [profile, ms] : scene)
					{
						++(ms == UB::GETTING_UP ? getting_up : waiting);
						if (ms >= 1000) ++waiting_long;
					}
					if (!saved && getting_up > 0 && waiting >= 2 && waiting_long > 0)
					{
						for (auto const& [profile, ms] : scene)
						{
							(ms == UB::GETTING_UP ? getting_up_in_save : waiting_in_save).insert(static_cast<UINT8>(profile.to_uint()));
						}
						Check(SaveGame("crashscene", "crashscene"), "the game can be saved while mercs lie on the ground");
						saved = true;
					}
				}
			}
			if (!Land()) return false;

			// Land() waits until everybody is up and Jerry's talk is over
			gOnCharacterDialogue = nullptr;
			gOnSampleFromFile = nullptr;
			if (!ub)
			{
				Check(!g_gameStates.HasKey(UB::JERRY_TALK_KEY) && gubQuest[QUEST_FIX_LAPTOP] == QUESTNOTSTARTED,
					"Jagged Alliance 2 has no Jerry and no broken laptop");
				return true;
			}
			Check(lying.empty(), "Jerry got up");
			{
				SOLDIERTYPE const* const jerry = FindSoldierByProfileID(UB::JERRY);
				Check(jerry && Stands(*jerry), "Jerry stands");
			}
			Check(message_due && message_seen, "the player was told that the antenna is broken");
			Check(talk_saved, "the game was saved while Jerry and the mercs talked");
			Check(talk_ended != 0, "Jerry's talk is over");
			Check(HasSaid(PLAYER_CHARACTER, QUOTE_BRR), "the player's character says it is cold in H7 after the talk");
			Check(WhenSaid(PLAYER_CHARACTER, QUOTE_DEATH_RATE_REFUSAL) < WhenSaid(PLAYER_CHARACTER, QUOTE_LAME_REFUSAL),
				"the mercs talk about Jerry (action 301) before the lame excuse (action 302)");
			{
				// Jerry's record 11 comes between the two
				size_t const first = WhenSaid(PLAYER_CHARACTER, QUOTE_DEATH_RATE_REFUSAL);
				size_t const last = WhenSaid(PLAYER_CHARACTER, QUOTE_LAME_REFUSAL);
				bool jerry_between = false;
				for (size_t i = first; i < last; ++i) jerry_between |= gQuotes[i].first == UB::JERRY;
				Check(jerry_between, "Jerry answers the mercs between action 301 and action 302");
			}
			Check(!UB::IsCrashSceneRunning(), "nobody lies on the ground any more");
			Check(gCurrentUIMode != LOCKUI_MODE && !gfDisableRegionActive, "the interface is free once everybody stands");
			Check(keys_pressed, IsTouchOnly() ? "the view and the touch bar were tapped while the interface was locked" : "keys were pressed while the interface was locked");
			Check(!GCM->saveGameFiles()->exists(GetSaveGamePath(GetQuickSaveName())),
				ST::format("the quick save {} did nothing while mercs lay on the ground", IsTouchOnly() ? "button" : "key"));
			Check(got_up_after.size() == NUM_HIRED, ST::format("all {} mercs have got up, not {}", NUM_HIRED, got_up_after.size()));
			for (auto const& [profile, ms] : got_up_after)
			{
				SLOGI("Self test: merc {} got up after {} ms", profile, ms);
				Check(ms >= 1000, ST::format("merc {} lies on the ground for a while, not {} ms", profile, ms));
			}
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				Check(Stands(*s), ST::format("{} stands", s->name));
			}
			gOnCharacterDialogue = RecordQuote;
			CheckBrr();
			gOnCharacterDialogue = nullptr;
			if (IsTouchOnly())
			{
				load_step = 0;
				touch_load_since = 0;
				SELFTEST_PHASE(TOUCH_LOAD);
				return false;
			}
			SELFTEST_PHASE(AFTER_SCENE);
			[[fallthrough]];

		case AFTER_SCENE:
			Check(saved, "the game was saved in the middle of the crash");
			Check(SaveGame("afterscene", "afterscene"), "the game can be saved after the crash");
			LoadSavedGame("crashscene");
			// Right after loading, before the clock of the scene runs on
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (waiting_in_save.count(s->ubProfile))
				{
					Check(LiesOnTheGround(*s), ST::format("{} still lies on the ground after loading", s->name));
				}
				else if (getting_up_in_save.count(s->ubProfile))
				{
					Check(!UB::IsLyingAfterCrash(*s), ST::format("{}, who was on the way up, is up after loading", s->name));
				}
			}
			if (waiting_in_save.count(UB::JERRY))
			{
				SOLDIERTYPE const* const jerry = FindSoldierByProfileID(UB::JERRY);
				Check(jerry && LiesOnTheGround(*jerry) && jerry->sGridNo == UB::JERRY_GRIDNO, "Jerry still lies on his tile after loading");
			}
			Check(UB::GetJerryTalk() == UB::JerryTalk::None, "Jerry has not talked yet in the game saved during the crash");
			Check(UB::IsCrashSceneRunning(), "the crash goes on after loading");
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(LOADED);
			return false;

		case TOUCH_LOAD:
		{
			// Once everybody stands the same tap on the touch bar's Load
			// asks whether to load the quick save, and No keeps the game.
			// The face of a merc who talks pops up over the button, so the
			// tap waits until nobody talks.
			constexpr UINT32 MAX_MS_FOR_TOUCH_LOAD = 20000;
			if (load_step == 0 && touch_load_since == 0) touch_load_since = std::max(GetJA2Clock(), 1u);
			Check(GetJA2Clock() - touch_load_since < MAX_MS_FOR_TOUCH_LOAD,
				ST::format("the touch bar's Load asks and No keeps the game, step {}", load_step));
			if (load_step == 0)
			{
				QuietFaces();
				if (!DialogueQueueIsEmptyAndNobodyIsTalking() || !IsSettledIn(GAME_SCREEN)) return false;
				GUI_BUTTON* const load = TouchBarButton(TouchBarItem::Load);
				Check(load != nullptr, "the touch bar shows its button to load once everybody stands");
				TapButton(*load);
				load_step = 1;
				return false;
			}
			if (load_step == 1)
			{
				if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
				Check(gMsgBox.usFlags == MSG_BOX_FLAG_YESNO, "the touch bar's Load asks whether to load");
				TapBoxButton(MSG_BOX_RETURN_NO);
				load_step = 2;
				return false;
			}
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(guiPendingScreen == NO_PENDING_SCREEN || guiPendingScreen == GAME_SCREEN, "No to the quick load keeps the tactical view");
			SELFTEST_PHASE(AFTER_SCENE);
			return false;
		}

		case LOADED:
			// Until the scene has locked the interface again
			if (!IsSettledIn(GAME_SCREEN) || !gfDisableRegionActive) return false;
			Check(UB::IsCrashSceneRunning(), "the crash goes on in the tactical view");
			// A game without the scene, loaded in the middle of it
			LoadSavedGame("afterscene");
			UnPauseGame();
			EnterTacticalScreen();
			frames = 0;
			SELFTEST_PHASE(LOADED_WITHOUT_SCENE);
			return false;

		case LOADED_WITHOUT_SCENE:
			if (!IsSettledIn(GAME_SCREEN) || ++frames < 30) return false;
			Check(!UB::IsCrashSceneRunning(), "nobody lies on the ground in the game saved after the crash");
			Check(gCurrentUIMode != LOCKUI_MODE && !gfDisableRegionActive,
				"the interface is free in a game without the crash, loaded in the middle of it");
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				Check(Stands(*s), ST::format("{} stands in the game saved after the crash", s->name));
			}
			LoadSavedGame("crashscene");
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(LOADED_AGAIN);
			return false;

		case LOADED_AGAIN:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(UB::IsCrashSceneRunning(), "the crash goes on in the tactical view");
			EnemyTurnsUp();
			frames = 0;
			SELFTEST_PHASE(AFTER_LOAD);
			return false;

		case AFTER_LOAD:
			Check(++frames < MAX_FRAMES_AFTER_LOAD, ST::format("everybody gets up after loading, {} still lie on the ground", Scene().size()));
			if (UB::IsCrashSceneRunning() || !DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
			// The lock ends with the next frames
			if (!IsSettledIn(GAME_SCREEN) || gCurrentUIMode == LOCKUI_MODE) return false;
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (s->bLife < OKLIFE) continue;
				// In the battle a merc may stop on the way up, as in the
				// original, but no longer lies there helpless
				SLOGI("Self test: {} is up in the battle, animation {}", s->name, s->usAnimState);
				Check(!s->bCollapsed && !UB::IsLyingAfterCrash(*s), ST::format("{} is up after loading", s->name));
			}
			Check(gTacticalStatus.ubCurrentTeam == OUR_TEAM, "it is the turn of the squad");

			// The game saved while Jerry and the mercs talked: the rest of the
			// talk is not in the save, so action 302 comes at once
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			LoadSavedGame("jerrytalk");
			gOnCharacterDialogue = nullptr;
			CheckEndOfTalk(GetWorldTotalSeconds(), "after loading the game saved during the talk");
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(CUT_OFF_START);
			return false;

		case CUT_OFF_START:
			if (!IsSettledIn(GAME_SCREEN) || !DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
			// Jerry's record 10 has been said already, so his talk is cut off
			// right after the message
			DeleteAllStrategicEventsOfType(EVENT_UB_DELAYED_MERC_QUOTE);
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			UB::SetJerryTalk(UB::JerryTalk::Talking);
			cut_off_at = GetJA2Clock();
			SELFTEST_PHASE(CUT_OFF);
			return false;

		case CUT_OFF:
			if (UB::GetJerryTalk() == UB::JerryTalk::Talking)
			{
				Check(GetJA2Clock() - cut_off_at < 3 * UB::JERRY_TALK_TIMEOUT, "Jerry's talk ends although his records were cut off");
				return false;
			}
			gOnCharacterDialogue = nullptr;
			Check(GetJA2Clock() - cut_off_at >= UB::JERRY_TALK_TIMEOUT, "the talk had its time before it ends");
			CheckEndOfTalk(GetWorldTotalSeconds(), "after his records were cut off");
			CheckTalkEndsOnce();

			// The message becomes due in a battle in H7 (Final review 5b,
			// Minor 5)
			enemy = &EnemyTurnsUp();
			UB::SetJerryTalk(UB::JerryTalk::Message);
			frames = 0;
			SELFTEST_PHASE(MESSAGE_IN_BATTLE);
			return false;

		case MESSAGE_IN_BATTLE:
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "the message about the antenna waits until the battle is over");
			if (!IsSettledIn(GAME_SCREEN) || ++frames < 60) return false;
			Check(UB::GetJerryTalk() == UB::JerryTalk::Message, "the message is still due in the battle");
			EndBattle(*enemy);
			enemy = nullptr;
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			frames = 0;
			SELFTEST_PHASE(MESSAGE_AFTER_BATTLE);
			return false;

		case MESSAGE_AFTER_BATTLE:
			Check(++frames < MAX_FRAMES_AFTER_LOAD, ST::format("Jerry's talk comes after the battle and ends (talk {}, screen {}, dialogue {}, flags {#x})",
				int(UB::GetJerryTalk()), int(guiCurrentScreen), DialogueQueueIsEmptyAndNobodyIsTalking(), gTacticalStatus.uiFlags));
			if (IsSettledIn(MSG_BOX_SCREEN))
			{
				SLOGI("Self test: a message box after the battle, talk {}, flags {}", int(UB::GetJerryTalk()), int(gMsgBox.usFlags));
				AcceptBox();
				return false;
			}
			QuietFaces();
			if (UB::GetJerryTalk() != UB::JerryTalk::Done || !DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
			gOnCharacterDialogue = nullptr;
			Check(TimesSaid(PLAYER_CHARACTER, QUOTE_LAME_REFUSAL) == 1, ST::format("after the battle the player's character finds it a lame excuse once, not {} times",
				TimesSaid(PLAYER_CHARACTER, QUOTE_LAME_REFUSAL)));

			// The player leaves H7 for H8 before the message comes (Final
			// review 5b, Important 1). The silent end also starts quest 24
			// should it not run.
			// The cold of the talk after the battle does not count
			DeleteAllStrategicEventsOfType(EVENT_UB_DELAYED_MERC_QUOTE);
			UB::SetJerryTalk(UB::JerryTalk::Waiting);
			gubQuest[QUEST_FIX_LAPTOP] = QUESTNOTSTARTED;
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(LEAVING_MAP);
			return false;

		case LEAVING_MAP:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			SGPSector const h7 = UB::CRASH_SITE_SECTOR;
			SGPSector const h8(8, 8);
			EliminateAllEnemies(h8);
			std::vector<GROUP*> squads;
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (s->sSector != h7 || s->fBetweenSectors) continue;
				GROUP* const g = GetGroup(s->ubGroupID);
				if (g && std::find(squads.begin(), squads.end(), g) == squads.end()) squads.push_back(g);
			}
			for (GROUP* const g : squads) PlaceGroupInSector(*g, h7, h8, false);
			Check(PlayerMercsInSector(h7) == 0, "the squad has left H7");
			// Due on the map, while H7 with Jerry is still loaded
			MessageBecomesDue();
			Check(UB::GetJerryTalk() == UB::JerryTalk::Message, "the message waits for the tactical view while H7 is loaded");
			ChangeSelectedMapSector(h8);
			frames = 0;
			SELFTEST_PHASE(LEAVING_EXIT);
			return false;
		}

		case LEAVING_EXIT:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_AFTER_LOAD, "the squad can enter H8");
				return false;
			}
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(LEFT);
			return false;

		case LEFT:
			Check(guiCurrentScreen != MSG_BOX_SCREEN, "no message about the antenna in H8");
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gWorldSector == SGPSector(8, 8), ST::format("H8 is loaded, not {}", gWorldSector));
			CheckSilentEnd("in H8, after leaving H7 before the message");
			// He has left the crash site with the squad, as in the original
			Check(GetProfile(UB::JERRY).sSector == SGPSector(), ST::format("Jerry has left H7 with the squad, his profile has {}", GetProfile(UB::JERRY).sSector));

			// Due while H8 is loaded
			UB::SetJerryTalk(UB::JerryTalk::Waiting);
			MessageBecomesDue();
			CheckSilentEnd("when it becomes due in H8");

			// A game saved in H8 with the message due
			UB::SetJerryTalk(UB::JerryTalk::Message);
			Check(SaveGame("leftcrash", "leftcrash"), "the game can be saved in H8 with the message due");
			LoadSavedGame("leftcrash");
			CheckSilentEnd("after loading a game saved in H8 with the message due");
			gOnCharacterDialogue = nullptr;
			// As the screen of loading games does, which sets up the panels
			UnPauseGame();
			EnterTacticalScreen();
			SELFTEST_PHASE(BACK_TACTICAL);
			return false;

		// The squad comes back to the crash site: Jerry is no longer there
		case BACK_TACTICAL:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(BACK_MAP);
			return false;

		case BACK_MAP:
		{
			if (!IsSettledIn(MAP_SCREEN)) return false;
			SGPSector const h7 = UB::CRASH_SITE_SECTOR;
			SGPSector const h8(8, 8);
			std::vector<GROUP*> squads;
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (s->sSector != h8 || s->fBetweenSectors) continue;
				GROUP* const g = GetGroup(s->ubGroupID);
				if (g && std::find(squads.begin(), squads.end(), g) == squads.end()) squads.push_back(g);
			}
			for (GROUP* const g : squads) PlaceGroupInSector(*g, h8, h7, false);
			Check(PlayerMercsInSector(h7) != 0, "the squad is back at the crash site");
			ChangeSelectedMapSector(h7);
			frames = 0;
			SELFTEST_PHASE(BACK_EXIT);
			return false;
		}

		case BACK_EXIT:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_AFTER_LOAD, "the squad can enter H7 again");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(BACK);
			return false;

		case BACK:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gWorldSector == UB::CRASH_SITE_SECTOR, ST::format("H7 is loaded again, not {}", gWorldSector));
			Check(FindSoldierByProfileID(UB::JERRY) == nullptr, "Jerry is no longer at the crash site");
			return true;
	}
	return false;
}
