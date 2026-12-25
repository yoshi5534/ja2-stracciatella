#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "Button_System.h"
#include "Campaign.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Faces.h"
#include "Facts.h"
#include "FileMan.h"
#include "Finances.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "Game_Init.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Handle_UI.h"
#include "Interface_Dialogue.h"
#include "Intro.h"
#include "ItemModel.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface.h"
#include "MessageBoxScreen.h"
#include "Merc_Hiring.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Timer_Control.h"
#include "UB_GameStart.h"
#include "UB_JerryMap.h"
#include "UB_MainQuest.h"
#include "UILayout.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"

#include "SDL3/SDL.h"

#include <string_theory/format>
#include <string_theory/string>

#include <set>
#include <stdexcept>

extern BOOLEAN gfTacticalDoHeliRun;
extern BOOLEAN gfFirstHeliRun;

namespace
{

/** The button of the map that compresses the time more, as
 * CreateButtonsForMapScreenInterfaceBottom places it */
constexpr INT16 MAP_TIME_COMPRESS_MORE_X = 528;
constexpr INT16 MAP_TIME_COMPRESS_MORE_Y = 456;

}


void SelfTest::StartNewGame(int const difficulty, bool const sci_fi)
{
	gGameOptions = GAME_OPTIONS{};
	gGameOptions.fSciFi = sci_fi;
	gGameOptions.ubDifficultyLevel = difficulty;
	InitNewGame();
	if (UB::IsActive())
	{
		// Which sectors have an alternate map in Arulco is random, so check them all
		for (int i = 0; i < 256; ++i)
		{
			ST::string const map = GetMapFileName(SGPSector(i), TRUE);
			Check(!map.contains("_a"), ST::format("{} is not an alternate map", map));
		}
	}
}


void SelfTest::HireMercs(int const first, int const last, int const days)
{
	for (int i = first; i < last; ++i)
	{
		// Some mercs are randomly away at the start of a game
		MERCPROFILESTRUCT& p = GetProfile(static_cast<ProfileID>(i));
		p.bMercStatus           = MERC_OK;
		p.uiDayBecomesAvailable = 0;

		MERC_HIRE_STRUCT h{};
		h.ubProfileID               = static_cast<UINT8>(i);
		h.sSector                   = g_merc_arrive_sector;
		h.iTotalContractLength      = days;
		h.fCopyProfileItemsOver     = TRUE;
		h.uiTimeTillMercArrives     = GetMercArrivalTimeOfDay();
		h.ubInsertionCode           = INSERTION_CODE_ARRIVING_GAME;
		h.fUseLandingZoneForArrival = TRUE;
		h.bWhatKindOfMerc           = MERC_TYPE__AIM_MERC;
		// Only the player's own characters have something to say about arriving in Omerta
		if (UB::IsActive() && i == NUM_HIRED - 1) h.bWhatKindOfMerc = MERC_TYPE__PLAYER_CHARACTER;
		Check(HireMerc(h) == MERC_HIRE_OK, ST::format("merc {} can be hired", i));
	}
}


void SelfTest::CheckProgress(int const expected)
{
	int const progress = CurrentPlayerProgressPercentage();
	Check(progress == expected, ST::format("the progress is {}%, not {}%", expected, progress));
}


void SelfTest::CheckArrival(int const expected_mercs)
{
	bool const ub = UB::IsActive();
	SGPSector const start = ub ? UB::CRASH_SITE_SECTOR : SGPSector(9, 1, 0);
	Check(gfWorldLoaded, "world is loaded");
	Check(gWorldSector == start, ST::format("current sector is {}, not {}", start, gWorldSector));
	Check(!DidGameJustStart(), "the game start is over");

	int mercs = 0;
	std::set<INT16> tiles;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		++mercs;
		SLOGI("Self test: {} is on tile {}, insertion code {}", s->name, s->sGridNo, s->ubStrategicInsertionCode);
		Check(s->sSector == start, ST::format("{} is in the start sector", s->name));
		Check((s->ubStrategicInsertionCode == INSERTION_CODE_CHOPPER) != ub,
			ST::format("{} arrives by {}", s->name, ub ? "crash, not helicopter" : "helicopter"));
		if (!ub) continue;

		Check(s->bInSector, ST::format("{} is on the map", s->name));
		Check(s->bLife >= OKLIFE, ST::format("{} is fit", s->name));
		Check(!s->bCollapsed && !UB::IsLyingAfterCrash(*s), ST::format("{} has got up after the crash", s->name));
		Check(0 <= s->sGridNo && s->sGridNo < WORLD_MAX, ST::format("{} is on a valid tile", s->name));
		Check(tiles.insert(s->sGridNo).second, ST::format("{} has a tile of their own", s->name));
	}
	Check(mercs == expected_mercs, ST::format("{} mercs on the team, not {}", expected_mercs, mercs));

	if (!ub)
	{
		Check(!g_gameStates.HasKey("ub.version"), "no Unfinished Business state in the game");
		Check(!g_gameStates.HasKey("ub.sai.last_battle"), "no state of the strategic AI of Unfinished Business");
		return;
	}
	Check(!gfTacticalDoHeliRun && !gfFirstHeliRun, "no helicopter is coming");
	Check(gCurrentUIMode != LOCKUI_MODE, "the user interface is not locked");
	Check(!StrategicMap[start.AsStrategicIndex()].fEnemyControlled, "the start sector belongs to the player");
	// Why the time stands still, for the rare run in which it does
	Check(giTimeCompressMode == TIME_COMPRESS_X1 && !GamePaused(),
		ST::format("time passes at normal speed (paused {}, pause lock {} for reason {}, "
			"paused by the player {}, time compression {}, current screen {}, "
			"pending screen {}, message box open {})",
			GamePaused() != FALSE, gfLockPauseState != FALSE, guiLockPauseStateLastReasonId,
			gfPauseDueToPlayerGamePause != FALSE, giTimeCompressMode, int(guiCurrentScreen),
			int(guiPendingScreen), gfInMsgBox));
	Check(g_gameStates.HasKey("ub.version") && g_gameStates.Get<int32_t>("ub.version") == UB::STATE_VERSION,
		ST::format("ub.version is {}", UB::STATE_VERSION));
	Check(UB::WasHeliCrashVideoPlayed(), "the crash has had its turn on the intro screen");
	CheckProgress(44);
}


void SelfTest::CheckMainQuest()
{
	if (UB::IsActive())
	{
		Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTINPROGRESS, "the quest to destroy the missiles is in progress");
		Check(GCM->getItem(UB::MORRIS_NOTE_ITEM, ItemSystem::nothrow), "item 336 is Morris' note");
		return;
	}
	Check(!GCM->getItem(UB::MORRIS_NOTE_ITEM, ItemSystem::nothrow), "Jagged Alliance 2 has no item 336");
	Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTNOTSTARTED, "Jagged Alliance 2 has not started quest 23");
	Check(gubFact[FACT_FAN_STOPPPED] == 0, "Jagged Alliance 2 has not set fact 422");
	Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
}


void SelfTest::SkipJerrysMapTalk()
{
	if (!UB::IsActive()) return;
	for (UB::MiloQuote const q : { UB::MILO_QUOTE__OPENING_GREETING_PART_1, UB::MILO_QUOTE__OPENING_GREETING_PART_2,
		UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE })
	{
		UB::JerrySaidMapQuote(q);
	}
}


/** Would Jerry head off at the next try to go? */
static bool IsJerryReadyToGo()
{
	UINT32 said = 0;
	for (UINT16 q = 0; q <= UB::MILO_QUOTE__PLAYER_HAS_NO_MERCS; ++q)
	{
		if (UB::HasJerrySaidMapQuote(static_cast<UB::MiloQuote>(q))) said |= 1u << q;
	}
	return UB::HasJerrySaidMapQuote(UB::MILO_QUOTE__OPENING_GREETING_PART_1) &&
		UB::JerrysAnswerToLeaving(NumberOfMercsOnPlayerTeam(), said) == UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE;
}


bool SelfTest::Land(HeliCrashVideo const video, int const mercs)
{
	static bool travelling = false;
	static int frames = 0;
	// In the start sector, the first frame there is checked
	static bool arrived = false;
	// The intro screen on the way, and the frames in which it played the video
	static bool on_intro = false;
	static int intro_entries = 0;
	static int video_frames = 0;
	static UINT32 video_first_ms = 0;
	static UINT32 video_last_ms = 0;
	// With the test clip, SPACE starts the time compression on the map and is
	// released on the intro screen. A second SPACE there stops the video.
	static bool space_held = false;
	static bool space_pressed = false;
	// Frames in which the intro screen was on its way but not shown yet
	static int requested_frames = 0;
	if (!travelling)
	{
		if (UB::IsActive() && UB::IsJerryMapTalkDue() && !IsJerryReadyToGo()) SkipJerrysMapTalk();
		// The screen needs a few frames to set itself up. The game clock of
		// the tactical view also needs the clock of the program to have passed
		// one second, else it advances by a second per frame (an unsigned
		// underflow in UpdateClock()). Without a video the squad would get
		// there within that second, a player never does.
		if (guiCurrentScreen != MAP_SCREEN || ++frames < 10 || GetJA2Clock() < 1000) return false;
		frames = 0;
		if (UB::IsActive() && UB::IsJerryMapTalkDue() && NumberOfMercsOnPlayerTeam() > 6)
		{
			// Jerry takes no more than 6 mercs. The tests take more, to fill
			// every tile of the crash site, and go as Jerry would with 6.
			Check(RequestHeliCrashVideo(), "the map leaves for the crash");
		}
		else if (video == HeliCrashVideo::TestClip && IsTouchOnly())
		{
			// As a player starts the game on a touch screen: a tap on the
			// button that compresses the time more
			GUI_BUTTON* const more = ButtonAt(STD_SCREEN_X + MAP_TIME_COMPRESS_MORE_X, STD_SCREEN_Y + MAP_TIME_COMPRESS_MORE_Y);
			Check(more != nullptr, "the map has the button that compresses the time more");
			TapButton(*more);
		}
		else if (video == HeliCrashVideo::TestClip)
		{
			// As a player starts the game, the release comes later
			SDL_KeyboardEvent e{};
			e.key = SDLK_SPACE;
			KeyDown(&e);
			space_held = true;
		}
		else
		{
			SetGameTimeCompressionLevel(TIME_COMPRESS_5MINS);
		}
		travelling = true;
		return false;
	}

	// Without a video the intro screen comes and goes within a frame, while
	// it is the pending screen
	bool const intro = guiCurrentScreen == INTRO_SCREEN || guiPendingScreen == INTRO_SCREEN;
	if (intro && !on_intro)
	{
		++intro_entries;
		SLOGI("Self test: on the way to the intro screen, {}", DescribeState());
	}
	on_intro = intro;
	if (intro && guiCurrentScreen != INTRO_SCREEN)
	{
		// Should the map still cancel the exit, the video is still due
		++requested_frames;
		Check(!UB::WasHeliCrashVideoPlayed(), "the crash counts as played only once the intro screen shows it");
	}
	if (guiCurrentScreen == INTRO_SCREEN)
	{
		if (space_held)
		{
			SDL_KeyboardEvent e{};
			e.key = SDLK_SPACE;
			KeyUp(&e);
			space_held = false;
		}
		ST::string const playing = IntroVideoPlaying();
		Check(playing.empty() || playing == UB::HeliCrashVideo(),
			ST::format("the intro screen plays nothing but the crash, not {}", playing));
		if (!playing.empty())
		{
			Check(!space_pressed, "SPACE on the intro screen stops the video");
			UINT32 const now = static_cast<UINT32>(SDL_GetTicks());
			if (video_frames++ == 0) video_first_ms = now;
			video_last_ms = now;
			// The test clip is 1 s long
			if (video == HeliCrashVideo::TestClip && now - video_first_ms >= 700)
			{
				// A tap on the intro screen stops the video as SPACE does
				if (IsTouchOnly()) Tap(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
				else PressKey(SDLK_SPACE);
				space_pressed = true;
			}
		}
	}

	// Once everybody is up in Unfinished Business, the player is told that
	// Jerry has broken the antenna of the laptop
	if (UB::IsActive() && UB::GetJerryTalk() == UB::JerryTalk::Message && IsSettledIn(MSG_BOX_SCREEN))
	{
		if (IsTouchOnly()) TapBoxButton(MSG_BOX_RETURN_OK);
		else PressKey(SDLK_RETURN);
		return false;
	}
	if (guiCurrentScreen != GAME_SCREEN) return false;
	if (!arrived)
	{
		SLOGI("Self test: in the start sector, {}", DescribeState());
		bool const ub = UB::IsActive();
		Check(intro_entries == (ub ? 1 : 0), ST::format("the intro screen comes {} times on the way to the start sector, not {}",
			ub ? 1 : 0, intro_entries));
		Check(!ub || requested_frames > 0, "the test has seen the intro screen on its way");
		if (video == HeliCrashVideo::Broken)
		{
			Check(video_frames == 0, ST::format("no video plays without its file, not in {} frames", video_frames));
		}
		else
		{
			SLOGI("Self test: the crash played in {} frames over {} ms", video_frames, video_last_ms - video_first_ms);
			Check(video_frames >= 2, ST::format("the video of the crash plays, not in {} frames", video_frames));
			// The SPACE released on the intro screen did not stop it
			Check(video_last_ms - video_first_ms >= 700,
				ST::format("the test clip plays for 700 ms until SPACE, not {} ms", video_last_ms - video_first_ms));
			Check(space_pressed, "SPACE is pressed during the video");
		}
	}
	if (!arrived && UB::IsActive())
	{
		// Later on the view scrolls away, because the mouse is at the edge of the screen
		Check(GridNoOnScreen(UB::CRASH_SITE_VIEW_GRIDNO), "the view shows the crash site");
		Check(DialogueQueueIsEmptyAndNobodyIsTalking(), "nobody comments on the arrival");
	}
	arrived = true;
	// The delayed "brr, it's cold" after Jerry's talk, if it is still to come
	STRATEGICEVENT const* brr = nullptr;
	if (UB::IsActive())
	{
		for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
		{
			if (e->ubCallbackID == EVENT_UB_DELAYED_MERC_QUOTE && e->uiParam >> 16 == QUOTE_DEPARTING_COMMENT_CONTRACT_NOT_RENEWED_OR_48_OR_MORE) brr = e;
		}
		// The test doesn't wait for the message about the antenna and the
		// cold, and skips the lines of Jerry's talk and after it as a player
		// can
		UB::JerryTalk const talk = UB::GetJerryTalk();
		if (talk == UB::JerryTalk::Waiting) WarpGameTime(UB::TRANSMITTER_MESSAGE_DELAY, WARPTIME_PROCESS_EVENTS_NORMALLY);
		if (talk == UB::JerryTalk::Done && brr && DialogueQueueIsEmptyAndNobodyIsTalking())
		{
			UINT32 const now = GetWorldTotalSeconds();
			WarpGameTime(brr->uiTimeStamp > now ? brr->uiTimeStamp - now : 0, WARPTIME_PROCESS_EVENTS_NORMALLY);
		}
		if ((talk == UB::JerryTalk::Talking || talk == UB::JerryTalk::Done) && gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking)
		{
			// At once, not after the half second a player has to listen
			InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
		}
	}
	// In Unfinished Business the mercs lie on the ground after the crash and
	// get up one after the other, and say something on the way. Then Jerry
	// talks with them, and one of them finds it cold.
	if (UB::IsCrashSceneRunning() || UB::IsJerryTalkPending() || brr || !DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
	if (++frames < 100) return false;
	CheckArrival(mercs);
	// Ready for the next new game of the test
	travelling = false;
	frames = 0;
	arrived = false;
	on_intro = false;
	intro_entries = 0;
	video_frames = 0;
	space_pressed = false;
	requested_frames = 0;
	return true;
}


void SelfTest::PressKey(SDL_Keycode const key, SDL_Keymod const mod)
{
	if (IsTouchOnly())
	{
		throw std::runtime_error(ST::format("touch only: the test pressed key {} (modifiers {})",
			SDL_GetKeyName(key), int(mod)).c_str());
	}
	SDL_KeyboardEvent e{};
	e.key = key;
	e.mod = mod;
	KeyDown(&e);
	KeyUp(&e);
}


bool SelfTest::IsSettledIn(ScreenID const screen)
{
	static int frames = 0;
	if (guiCurrentScreen != screen)
	{
		frames = 0;
		return false;
	}
	if (++frames < 30) return false;
	frames = 0;
	return true;
}


bool SelfTest::TalkMenuWaits()
{
	if (!gfInTalkPanel || gTalkPanel.face->fTalking || !DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
	// In touch mode also as the player sees it: the entries are no longer
	// shaded. RenderTalkingMenu enables them only after the input of the
	// frame, a tap before that goes elsewhere.
	return !IsTouchOnly() || (gTalkPanel.Regions[0].uiFlags & MSYS_REGION_ENABLED);
}


bool SelfTest::TalkIsOver()
{
	if (TalkMenuWaits()) DeleteTalkingMenu();
	QuietFaces();
	return guiCurrentScreen == GAME_SCREEN && !gfInTalkPanel && DialogueQueueIsEmptyAndNobodyIsTalking() &&
		(gTacticalStatus.uiFlags & ENGAGED_IN_CONV) == 0;
}


void SelfTest::SkipLine()
{
	if (!gfInTalkPanel || !gTalkPanel.fTextRegionOn || !gTalkPanel.face->fTalking) return;
	MOUSE_REGION& r = gTalkPanel.TextRegion;
	if (IsTouchOnly())
	{
		TapRegion(r);
		return;
	}
	r.ButtonCallback(&r, MSYS_CALLBACK_REASON_POINTER_DWN);
	r.ButtonCallback(&r, MSYS_CALLBACK_REASON_POINTER_UP);
}


void SelfTest::ClickTalkMenu(unsigned const entry)
{
	MOUSE_REGION& r = gTalkPanel.Regions[entry];
	if (IsTouchOnly())
	{
		Check(r.uiFlags & MSYS_REGION_ENABLED, ST::format("entry {} of the talk menu can be tapped", entry));
		TapRegion(r);
		return;
	}
	r.MovementCallback(&r, MSYS_CALLBACK_REASON_MOVE);
	r.ButtonCallback(&r, MSYS_CALLBACK_REASON_POINTER_UP);
}


bool SelfTest::SelectMerc(ProfileID const id, int& frames)
{
	// Frames to wait in Jagged Alliance 2 for the helicopter to drop the squad
	constexpr int HELICOPTER_FRAMES = 2000;
	SOLDIERTYPE* const merc = FindSoldierByProfileIDOnPlayerTeam(id);
	Check(merc != nullptr, ST::format("merc {} is on the team", id));
	SelectSoldier(merc, SELSOLDIER_FORCE_RESELECT);
	if (GetSelectedMan() == merc) return true;
	Check(++frames < HELICOPTER_FRAMES, ST::format("merc {} can be selected (in sector {})", id, merc->bInSector));
	return false;
}


SOLDIERTYPE* SelfTest::CharacterOnMap(UINT8 const profile)
{
	SOLDIERTYPE* const s = FindSoldierByProfileID(profile);
	return s && s->bInSector && s->bLife > 0 && s->bTeam != OUR_TEAM ? s : nullptr;
}


void SelfTest::CheckCharacterOnMap(UINT8 const profile, ST::string const& who)
{
	SGPSector const& sector = GetProfile(profile).sSector;
	Check(sector == gWorldSector, ST::format("{} has {} as his sector, not {}", who, gWorldSector.AsShortString(),
		sector.IsValid() ? sector.AsShortString() : ST::string("none")));
	Check(CharacterOnMap(profile) != nullptr, ST::format("{} stands in {}, alive and not on the team", who, gWorldSector.AsShortString()));
}


UINT32 SelfTest::FinanceFileSize()
{
	AutoSGPFile f(GCM->tempFiles()->openForReading(FINANCES_DATA_FILE));
	return f->size();
}


std::vector<SelfTest::FinanceRecord> SelfTest::FinanceRecordsSince(UINT32 const size)
{
	AutoSGPFile f(GCM->tempFiles()->openForReading(FINANCES_DATA_FILE));
	std::vector<FinanceRecord> records;
	BYTE data[FINANCE_RECORD_SIZE];
	for (UINT32 pos = size; pos + sizeof(data) <= f->size(); pos += sizeof(data))
	{
		f->seek(pos, FILE_SEEK_FROM_START);
		f->read(data, sizeof(data));
		FinanceRecord r;
		r.code        = data[0];
		r.second_code = data[1];
		r.amount      = INT32(UINT32(data[6]) | UINT32(data[7]) << 8 | UINT32(data[8]) << 16 | UINT32(data[9]) << 24);
		records.push_back(r);
	}
	return records;
}
