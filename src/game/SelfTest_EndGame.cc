#include "SelfTest_EndGame.h"
#include "SelfTest_Complex.h"
#include "SelfTest_Ending.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Directories.h"
#include "End_Game.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "GameSettings.h"
#include "Handle_UI.h"
#include "Interface_Panels.h"
#include "Intro.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface_Map.h"
#include "Overhead.h"
#include "Queen_Command.h"
#include "Quests.h"
#include "SGPFile.h"
#include "SaveLoadGame.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Squads.h"
#include "Strategic_Movement.h"
#include "StrategicMap.h"
#include "Timer_Control.h"
#include "UB_MainQuest.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <map>
#include <vector>

using namespace SelfTest;

namespace
{

/** Where the squad comes from into L15-3, as in the test missileswitch */
SGPSector const L15_3_FROM(15, 11, 3);
/** Another level of the complex, where a merc waits during the end */
SGPSector const K15_1(15, 11, 1);
SGPSector const K14_1(14, 11, 1);
/** Frames until the switch has set off its action item */
constexpr int MAX_FRAMES_FOR_SWITCH = 100;
/** Frames a video plays before the test skips it */
constexpr int FRAMES_PER_VIDEO = 30;
/** Rows of 80 characters in the credits of each game */
constexpr size_t UB_CREDITS_ROWS = 218;
constexpr size_t JA2_CREDITS_ROWS = 248;


/** How many rows the credits have that the game reads */
size_t CreditsRows()
{
	AutoSGPFile f(GCM->openGameResForReading(BINARYDATADIR "/credits.edt"));
	// 80 characters of two bytes
	return f->size() / 160;
}


bool IsInComplex(SGPSector const& sector)
{
	return sector.x == 15 && (sector.y == 11 || sector.y == 12);
}


/** The two mercs who are not in the squad of the first merc: one goes into
 * K15-1 on his own, the other stays where the squad arrived */
void SendOneMercToK15_1()
{
	std::vector<SOLDIERTYPE*> others;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->ubGroupID != FirstMerc().ubGroupID) others.push_back(s);
	}
	Check(others.size() >= 2, ST::format("two mercs are not in the squad, not {}", others.size()));
	SOLDIERTYPE* const s = others.back();
	AddCharacterToUniqueSquad(s);
	Check(s->ubGroupID != others.front()->ubGroupID, ST::format("{} has a squad of his own", s->name));

	UNDERGROUND_SECTORINFO* const u = FindUnderGroundSector(K15_1);
	Check(u != nullptr, "K15-1 is a sector underground");
	u->ubNumAdmins = 0;
	u->ubNumTroops = 0;
	u->ubNumElites = 0;
	PlaceGroupInSector(*GetGroup(s->ubGroupID), K14_1, K15_1, false);
	Check(s->sSector == K15_1, ST::format("{} is in K15-1", s->name));
}


/** Where each merc is */
std::map<SOLDIERTYPE const*, SGPSector> WhereTheMercsAre()
{
	std::map<SOLDIERTYPE const*, SGPSector> where;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		where[s] = s->sSector;
	}
	return where;
}


/** The mercs of the complex stand in K16, the others where they were */
void CheckMercsAfterTheEnd(std::map<SOLDIERTYPE const*, SGPSector> const& before)
{
	int moved = 0;
	int stayed = 0;
	bool from_k15_1 = false;
	for (auto const& [s, from] : before)
	{
		if (IsInComplex(from))
		{
			Check(s->sSector == UB::FINAL_SECTOR, ST::format("{} from {} is in K16, not in {}",
				s->name, from.AsLongString(), s->sSector.AsLongString()));
			Check(s->bInSector && 0 <= s->sGridNo && s->sGridNo < WORLD_MAX, ST::format("{} stands on the map of K16", s->name));
			from_k15_1 |= from == K15_1;
			++moved;
		}
		else
		{
			Check(s->sSector == from, ST::format("{} stays in {}, not in {}", s->name, from.AsLongString(), s->sSector.AsLongString()));
			Check(!s->bInSector, ST::format("{} is not on the map of K16", s->name));
			++stayed;
		}
	}
	Check(from_k15_1, "a merc came from K15-1");
	Check(stayed > 0, "a merc stayed elsewhere");
	SLOGI("Self test: {} mercs in K16, {} elsewhere", moved, stayed);
}


/** K16 was entered and faded in once since then */
void CheckFinalSectorVisitedOnce(FinalSectorVisits const& before, ST::string const& when)
{
	FinalSectorVisits const now = GetFinalSectorVisits();
	Check(now.entered - before.entered == 1, ST::format("the squad is put into K16 once {}, not {} times", when, now.entered - before.entered));
	Check(now.faded_in - before.faded_in == 1, ST::format("K16 fades in once {}, not {} times", when, now.faded_in - before.faded_in));
}


/** Nobody can save and the map stays closed */
void CheckLockedDuringTheEnd(ST::string const& when)
{
	Check(!CanGameBeSaved(), ST::format("the game cannot be saved {}", when));
	Check(guiCurrentScreen != MAP_SCREEN, ST::format("the map stays closed {}", when));
	Check(guiCurrentScreen != LAPTOP_SCREEN, ST::format("the laptop stays closed {}", when));
	Check(guiCurrentScreen != INTRO_SCREEN || IntroVideoPlaying().empty(),
		ST::format("no video plays {}, not {}", when, IntroVideoPlaying()));
}


/** Jagged Alliance 2: the end as Deidranna's death leads to it, after her
 * last quotes */
bool JA2EndingStep()
{
	static enum { START, VIDEOS, MENU } phase = START;
	static std::vector<ST::string> videos;
	static int frames = 0;
	switch (phase)
	{
		case START:
			Check(GetProfile(MIGUEL).bMercStatus != MERC_IS_DEAD, "Miguel is alive");
			Check(GetProfile(SKYRIDER).bMercStatus != MERC_IS_DEAD, "Skyrider is alive");
			InternalLeaveTacticalScreen(INTRO_SCREEN);
			SetIntroType(INTRO_ENDING);
			phase = VIDEOS;
			return false;

		case VIDEOS:
			if (guiCurrentScreen == INTRO_SCREEN)
			{
				ST::string const video = IntroVideoPlaying();
				if (video.empty()) return false;
				if (videos.empty() || videos.back() != video)
				{
					SLOGI("Self test: the end plays {}", video);
					videos.push_back(video);
					frames = 0;
				}
				else if (++frames == FRAMES_PER_VIDEO)
				{
					PressKey(SDLK_SPACE);
				}
				return false;
			}
			if (guiCurrentScreen != CREDIT_SCREEN) return false;
			Check(videos == std::vector<ST::string>{ INTRODIR "/throne_mig.smk", INTRODIR "/heli_flyby.smk", INTRODIR "/heli_sky.smk" },
				ST::format("the end plays the three videos of Jagged Alliance 2, not {}", videos.size()));
			Check(CreditsRows() == JA2_CREDITS_ROWS, ST::format("the credits of Jagged Alliance 2 have {} rows, not {}",
				JA2_CREDITS_ROWS, CreditsRows()));
			PressKey(SDLK_ESCAPE);
			phase = MENU;
			return false;

		case MENU:
			return guiCurrentScreen == MAINMENU_SCREEN;
	}
	return false;
}

}


bool SelfTest::EndingStep()
{
	static enum { START, LANDING, JA2, IN_L15_3, LOADED, QUESTION, WAITING, ENDING, IN_K16, MENU } phase = START;
	static Entry entry;
	static int frames = 0;
	static std::map<SOLDIERTYPE const*, SGPSector> before;
	static FinalSectorVisits visits;
	static UINT32 in_k16_since = 0;
	static bool tried_map = false;
	// The second time the player presses ESC in the first frame of the intro screen
	static bool escape = false;
	static bool escaped = false;
	ST::string const when = escape ? "with ESC on the intro" : "without a key";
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
				phase = JA2;
				return false;
			}
			SendOneMercToK15_1();
			RemoveEnemiesInL15_3();
			entry.Leave();
			phase = IN_L15_3;
			return false;

		case JA2:
			return JA2EndingStep();

		case IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, L15_3_FROM)) return false;
			Check(!UB::IsEndingUnderway(), "nothing of the end is underway before the switch");
			OpenControlPanel();
			Check(SaveGame("ending", "ending"), "the game can be saved before the switch");
			EnemyInSight();
			UseMissileSwitch();
			phase = QUESTION;
			return false;

		case LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			EnemyInSight();
			UseMissileSwitch();
			phase = QUESTION;
			return false;

		case QUESTION:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			before = WhereTheMercsAre();
			visits = GetFinalSectorVisits();
			escaped = false;
			PressKey(SDLK_RETURN);
			frames = 0;
			phase = WAITING;
			return false;

		case WAITING:
			if (!UB::EndingBeginsAt())
			{
				Check(++frames < MAX_FRAMES_FOR_SWITCH, "the switch sets off action 29");
				return false;
			}
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle goes on while the end waits");
			Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTDONE, "the quest to destroy the missiles is done");
			CheckLockedDuringTheEnd("while the end waits");
			GoToMapScreenFromTactical();
			phase = ENDING;
			return false;

		case ENDING:
			CheckLockedDuringTheEnd("during the end");
			// The key comes before the intro screen handles its first frame
			if (escape && !escaped && guiPendingScreen == INTRO_SCREEN && guiCurrentScreen != INTRO_SCREEN)
			{
				PressKey(SDLK_ESCAPE);
				escaped = true;
			}
			if (guiCurrentScreen != GAME_SCREEN || gWorldSector != UB::FINAL_SECTOR) return false;
			Check(escaped == escape, "ESC is pressed on the first frame of the intro");
			Check(UB::LoadMainQuestState().ending == UB::Ending::Running, "the end runs");
			Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTDONE, "the quest to destroy the missiles stays done");
			Check(gfWorldLoaded, "K16 is loaded");
			Check(sSelMap == UB::FINAL_SECTOR, ST::format("K16 is selected on the map, not {}", sSelMap.AsLongString()));
			CheckMercsAfterTheEnd(before);
			in_k16_since = GetJA2Clock();
			tried_map = false;
			phase = IN_K16;
			return false;

		case IN_K16:
			if (guiCurrentScreen != CREDIT_SCREEN)
			{
				CheckLockedDuringTheEnd("in K16");
				// Once K16 has faded in, the interface is locked
				if (!tried_map && gfDisableRegionActive)
				{
					GoToMapScreenFromTactical();
					tried_map = true;
				}
				return false;
			}
			Check(tried_map, "the interface is locked in K16");
			CheckFinalSectorVisitedOnce(visits, when);
			Check(GetJA2Clock() - in_k16_since >= UB::CREDITS_DELAY_MS,
				ST::format("the credits follow 2 s after K16, not {} ms", GetJA2Clock() - in_k16_since));
			Check(CreditsRows() == UB_CREDITS_ROWS, ST::format("the credits of Unfinished Business have {} rows, not {}",
				UB_CREDITS_ROWS, CreditsRows()));
			SLOGI("Self test: the credits began {} ms after K16 {}", GetJA2Clock() - in_k16_since, when);
			PressKey(SDLK_ESCAPE);
			phase = MENU;
			return false;

		case MENU:
			if (guiCurrentScreen != MAINMENU_SCREEN) return false;
			if (escape) return true;
			// Once more from the save, and the player skips the intro
			escape = true;
			LoadSavedGame("ending");
			UnPauseGame();
			EnterTacticalScreen();
			phase = LOADED;
			return false;
	}
	return false;
}
