#include "SelfTest_EndGame.h"
#include "SelfTest_Complex.h"
#include "SelfTest_Ending.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Button_System.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Credits.h"
#include "Dialogue_Control.h"
#include "Directories.h"
#include "EMail.h"
#include "End_Game.h"
#include "Faces.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "GameSettings.h"
#include "Handle_UI.h"
#include "Input.h"
#include "Interface_Panels.h"
#include "Intro.h"
#include "JAScreens.h"
#include "Laptop.h"
#include "LaptopSave.h"
#include "Logger.h"
#include "Map_Information.h"
#include "Map_Screen_Interface.h"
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
#include "Text.h"
#include "Timer_Control.h"
#include "UB_EMail.h"
#include "UB_EndGame.h"
#include "UB_Laptop.h"
#include "UB_MainQuest.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"
#include "UILayout.h"
#include "VSurface.h"

#include "SDL3/SDL.h"

#include <string_theory/format>

#include <algorithm>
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
/** Rows of 80 characters in NOLAPTOP.EDT, which only Unfinished Business has */
constexpr UINT32 NOLAPTOP_ROWS = 305;
/** The first row the credits read: Jagged Alliance 2 skips row 0 as the
 * fork always did, Unfinished Business reads it as the original */
constexpr UINT32 JA2_FIRST_CREDITS_ROW = 1;
constexpr UINT32 UB_FIRST_CREDITS_ROW = 0;
/** How long the test waits in the credits, in real time */
constexpr UINT32 MAX_MS_IN_CREDITS = 30000;
/** How long the test waits for the laptop of a new game to lead to the map,
 * in real time */
constexpr UINT32 MAX_MS_IN_NEW_GAME_LAPTOP = 30000;
/** The row of NOLAPTOP.EDT after which the test presses ESC or taps */
constexpr UINT32 NOLAPTOP_ROW_FOR_ESC = 2;
/** The test clip, assets/unittests/video/testclip.mpg: 64x48, 1 s */
constexpr int TEST_CLIP_WIDTH = 64;
constexpr int TEST_CLIP_HEIGHT = 48;
/** The clip lasts 1 s, it is seen from its first to its last frame */
constexpr UINT32 TEST_CLIP_MIN_MS = 700;
/** The frame in which the test presses SPACE during the video */
constexpr int VIDEO_FRAMES_BEFORE_SPACE = 1;


/** The player's own character of HireMercs(), who has the quotes of
 * Unfinished Business */
constexpr UINT8 IMP_PROFILE = NUM_HIRED - 1;
/** How long the test waits for the goodbyes to end, in real time */
constexpr UINT32 MAX_MS_FOR_GOODBYES = 60000;
/** Frames a goodbye goes on after Ctrl+L, so that the key is handled
 * while it is said */
constexpr int FRAMES_AFTER_LOAD_KEY = 10;


/** Frames until a tap on the talking face has ended its line */
constexpr int MAX_FRAMES_FOR_TAP = 10;
/** A tap ends a line only once it has lasted this long
 * (InternalShutupaYoFace without force) */
constexpr UINT32 MIN_MS_BEFORE_TAP = 500;
/** The line said last, or being said */
UB::GoodbyeLine LastLine()
{
	return { gTacticalStatus.ubLastQuoteProfileNUm, gTacticalStatus.ubLastQuoteSaid };
}


/** The lines queued since the test began to listen */
std::vector<UB::GoodbyeLine> gLines;

void RecordLine(UINT8 const character, UINT16 const quote)
{
	gLines.push_back({ character, quote });
}


void Listen()
{
	gLines.clear();
	gOnCharacterDialogue = RecordLine;
}


ST::string LinesHeard(std::vector<UB::GoodbyeLine> const& lines)
{
	ST::string s;
	for (UB::GoodbyeLine const& l : lines) s += ST::format(" {}:{}", l.profile, l.quote);
	return s.empty() ? ST::string(" none") : s;
}


/** Who of the team can say goodbye in this test, which has no escort,
 * vehicle, robot or merc on the way: everybody conscious with a face */
std::vector<SOLDIERTYPE*> ExpectedSpeakers()
{
	std::vector<SOLDIERTYPE*> speakers;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->face && s->bLife >= OKLIFE) speakers.push_back(s);
	}
	return speakers;
}


/** The lines of the goodbyes of the speakers */
std::vector<UB::GoodbyeLine> LinesOf(std::vector<SOLDIERTYPE*> const& speakers)
{
	std::vector<UB::GoodbyeSpeaker> team;
	for (SOLDIERTYPE const* const s : speakers) team.push_back({ s->ubProfile, s->ubWhatKindOfMercAmI });
	return UB::GoodbyeLines(team);
}


/** How many rows a file of the credits has */
size_t CreditsRows(char const* const file = BINARYDATADIR "/credits.edt")
{
	AutoSGPFile f(GCM->openGameResForReading(file));
	// 80 characters of two bytes
	return f->size() / 160;
}


/** How long the test waits for ESC or a tap to end the credits, in real time */
constexpr UINT32 MAX_MS_FOR_CREDITS_TAP = 5000;


/** Frames the credits stay open after a mouse click, in which they would
 * have closed had the click counted as a tap */
constexpr int FRAMES_AFTER_CREDITS_CLICK = 10;


/** The mouse clicks the credits where TapCredits() taps */
void ClickCredits()
{
	SDL_MouseButtonEvent e{};
	e.button = SDL_BUTTON_LEFT;
	e.x = STD_SCREEN_X + CREDITS_TAP_X;
	e.y = STD_SCREEN_Y + CREDITS_TAP_Y;
	MouseButtonDown(&e);
	MouseButtonUp(&e);
}


/** How the test leaves the credits */
enum class CreditsWay
{
	/** ESC ends the usual credits */
	Esc,
	/** The rows of NOLAPTOP.EDT run out without a key, the credits go on
	 * with credits.edt, then ESC ends them */
	RunOut,
	/** ESC in NOLAPTOP.EDT goes on with credits.edt, ESC once more ends
	 * them */
	EscTwice,
	/** The same with a tap instead of ESC, as on a touch screen */
	TapTwice,
};


/** Follows the credits from their first frame to the main menu */
class CreditsWatch
{
public:
	/** Once the credits have opened: the first row they read is that of
	 * NOLAPTOP.EDT or of credits.edt */
	void Begin(bool const no_laptop, UINT32 const first_row, CreditsWay const way, ST::string const& when)
	{
		no_laptop_ = no_laptop;
		first_row_ = first_row;
		way_ = way;
		when_ = when;
		since_ = GetJA2Clock();
		last_row_read_ = false;
		step_ = FIRST;
	}

	/** Called once per frame, true once the main menu is back */
	bool Step()
	{
		Check(GetJA2Clock() - since_ < MAX_MS_IN_CREDITS, ST::format("the credits {} end in time", when_));
		if (step_ == LEAVING)
		{
			Check(guiCurrentScreen == CREDIT_SCREEN || guiCurrentScreen == MAINMENU_SCREEN,
				ST::format("the credits {} lead to the main menu, not to screen {}", when_, guiCurrentScreen));
			if (guiCurrentScreen != MAINMENU_SCREEN) return false;
			gfIsUsingTouch = FALSE;
			return true;
		}
		Check(guiCurrentScreen == CREDIT_SCREEN, ST::format("the credits {} go on, not screen {}", when_, guiCurrentScreen));
		CreditsReading const r = GetCreditsReading();
		switch (step_)
		{
			case FIRST:
				// A screen that hands over at the end of a frame comes
				// before the credits have read anything
				if (r.record == CREDITS_NOTHING_READ) return false;
				Check(r.no_laptop == no_laptop_ && r.record == first_row_,
					ST::format("the credits {} begin with row {} of {}, not row {} of {}", when_, first_row_,
						no_laptop_ ? "NOLAPTOP.EDT" : "credits.edt", r.record, r.no_laptop ? "NOLAPTOP.EDT" : "credits.edt"));
				if (way_ == CreditsWay::RunOut)
				{
					SetNextCreditRecord(NOLAPTOP_ROWS - 1);
					step_ = LAST_ROW;
				}
				else if (way_ == CreditsWay::EscTwice || way_ == CreditsWay::TapTwice)
				{
					step_ = BEFORE_ESC;
				}
				else
				{
					Leave();
				}
				return false;

			case LAST_ROW:
				if (r.no_laptop)
				{
					Check(r.record == UB_FIRST_CREDITS_ROW || r.record == NOLAPTOP_ROWS - 1,
						ST::format("the credits {} read the last row of NOLAPTOP.EDT next, not {}", when_, r.record));
					last_row_read_ |= r.record == NOLAPTOP_ROWS - 1;
					return false;
				}
				Check(last_row_read_, ST::format("the credits {} read the last row of NOLAPTOP.EDT", when_));
				Check(r.record == UB_FIRST_CREDITS_ROW,
					ST::format("after NOLAPTOP.EDT the credits {} go on with row 0 of credits.edt, not {}", when_, r.record));
				SLOGI("Self test: NOLAPTOP.EDT ran out, the credits {} went on with credits.edt", when_);
				Leave();
				return false;

			case BEFORE_ESC:
				Check(r.no_laptop, ST::format("the credits {} read NOLAPTOP.EDT until {}", when_, Skipping()));
				if (r.record >= NOLAPTOP_ROW_FOR_ESC)
				{
					Skip();
					step_ = AFTER_ESC;
				}
				return false;

			case AFTER_ESC:
				// The tap comes in the next frame
				if (r.no_laptop && IsTapping()) return false;
				Check(!r.no_laptop, ST::format("{} in NOLAPTOP.EDT goes on with credits.edt {}", Skipping(), when_));
				// Until credits.edt has read its first row, which is row 0
				if (r.record == CREDITS_NOTHING_READ) return false;
				Check(r.record == UB_FIRST_CREDITS_ROW,
					ST::format("after {} in NOLAPTOP.EDT the credits {} go on with row 0 of credits.edt, not {}", Skipping(), when_, r.record));
				SLOGI("Self test: {} in NOLAPTOP.EDT went on with credits.edt {}", Skipping(), when_);
				Leave();
				return false;

			case LEAVING:
				break;
		}
		return false;
	}

private:
	/** ESC, or a tap as on a touch screen, and in touch mode always a tap */
	void Skip() const
	{
		if (IsTapping())
		{
			TapCredits();
		}
		else
		{
			PressKey(SDLK_ESCAPE);
		}
	}

	bool IsTapping() const
	{
		return way_ == CreditsWay::TapTwice || IsTouchOnly();
	}

	char const* Skipping() const
	{
		return IsTapping() ? "a tap" : "ESC";
	}

	void Leave()
	{
		Skip();
		step_ = LEAVING;
	}

	enum { FIRST, LAST_ROW, BEFORE_ESC, AFTER_ESC, LEAVING } step_ = FIRST;
	bool no_laptop_ = false;
	UINT32 first_row_ = 0;
	CreditsWay way_ = CreditsWay::Esc;
	ST::string when_;
	UINT32 since_ = 0;
	bool last_row_read_ = false;
};


/** No message box is open or on its way, and no save or load screen */
void CheckNoBox(ST::string const& when)
{
	Check(!gfInMsgBox && guiCurrentScreen != MSG_BOX_SCREEN && guiPendingScreen != MSG_BOX_SCREEN,
		ST::format("no message box comes {}", when));
	Check(guiCurrentScreen != SAVE_LOAD_SCREEN && guiPendingScreen != SAVE_LOAD_SCREEN,
		ST::format("no save or load screen comes {}", when));
}


/** In touch mode: a tap on the button of the touch bar for saving, then on
 * the one for loading. Returns false if the bar is not up. */
bool TapSaveAndLoad(ST::string const& when)
{
	GUI_BUTTON* const save = TouchBarButton(TouchBarItem::Save);
	GUI_BUTTON* const load = TouchBarButton(TouchBarItem::Load);
	if (!save || !load) return false;
	SLOGI("Self test: taps on the buttons of the touch bar for saving and loading {}", when);
	TapButton(*save);
	TapButton(*load);
	return true;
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


/** The video that plays now, empty if none */
ST::string VideoPlaying()
{
	return guiCurrentScreen == INTRO_SCREEN ? IntroVideoPlaying() : ST::string();
}


/** Nobody can save and the map stays closed. No video plays but the one of
 * the end, if it is there. */
void CheckLockedDuringTheEnd(ST::string const& when, bool const video)
{
	Check(!CanGameBeSaved(), ST::format("the game cannot be saved {}", when));
	Check(guiCurrentScreen != MAP_SCREEN, ST::format("the map stays closed {}", when));
	Check(guiCurrentScreen != LAPTOP_SCREEN, ST::format("the laptop stays closed {}", when));
	Check(guiCurrentScreen != SAVE_LOAD_SCREEN && guiPendingScreen != SAVE_LOAD_SCREEN,
		ST::format("the load screen stays closed {}", when));
	ST::string const playing = VideoPlaying();
	Check(playing.empty() || (video && playing == UB::EndingVideo()),
		ST::format("no video plays {} but that of the end, not {}", when, playing));
}


/** The test clip stands in the middle of the 640x480 area, black around it */
void CheckTestClipCentred()
{
	int const left = STD_SCREEN_X + (640 - TEST_CLIP_WIDTH) / 2;
	int const top = STD_SCREEN_Y + (480 - TEST_CLIP_HEIGHT) / 2;
	SGPVSurface::Lock lock(FRAME_BUFFER);
	UINT16 const* const pixels = lock.Buffer<UINT16>();
	UINT32 const pitch = lock.Pitch() / 2;
	auto const at = [&](int const x, int const y) { return pixels[y * pitch + x]; };
	int lit = 0;
	for (int y = top; y < top + TEST_CLIP_HEIGHT; ++y)
	{
		for (int x = left; x < left + TEST_CLIP_WIDTH; ++x)
		{
			if (at(x, y) != 0) ++lit;
		}
		Check(at(left - 1, y) == 0 && at(left + TEST_CLIP_WIDTH, y) == 0, ST::format("black left and right of the video in row {}", y));
	}
	for (int x = left; x < left + TEST_CLIP_WIDTH; ++x)
	{
		Check(at(x, top - 1) == 0 && at(x, top + TEST_CLIP_HEIGHT) == 0, ST::format("black above and below the video in column {}", x));
	}
	Check(lit > TEST_CLIP_WIDTH * TEST_CLIP_HEIGHT / 2, ST::format("the video is drawn in the middle, {} pixels lit", lit));
}


/** What the test has seen of the video of the end */
struct VideoSeen
{
	/** Frames in which the video played */
	int frames = 0;
	UINT32 first_ms = 0;
	UINT32 last_ms = 0;
	/** SPACE was pressed during the video */
	bool space = false;
};


/** Called once per frame of the end. The second time the test presses SPACE
 * in the frame VIDEO_FRAMES_BEFORE_SPACE of the video, after that it is gone. */
void WatchTheVideo(VideoSeen& seen, bool const second)
{
	if (VideoPlaying().empty()) return;
	Check(!seen.space, "the video stops at SPACE");
	CheckTestClipCentred();
	UINT32 const now = static_cast<UINT32>(SDL_GetTicks());
	if (seen.frames++ == 0) seen.first_ms = now;
	seen.last_ms = now;
	if (second && seen.frames == VIDEO_FRAMES_BEFORE_SPACE)
	{
		PressKey(SDLK_SPACE);
		seen.space = true;
	}
}


/** The video played, to its end the first time, until SPACE the second time */
void CheckVideoSeen(VideoSeen const& seen, bool const video, bool const second)
{
	if (!video)
	{
		Check(seen.frames == 0, ST::format("no video plays without its file, not in {} frames", seen.frames));
		return;
	}
	SLOGI("Self test: the video of the end played in {} frames over {} ms", seen.frames, seen.last_ms - seen.first_ms);
	if (second)
	{
		Check(seen.space && seen.frames == VIDEO_FRAMES_BEFORE_SPACE,
			ST::format("SPACE stops the video after {} frames, not {}", VIDEO_FRAMES_BEFORE_SPACE, seen.frames));
		return;
	}
	Check(seen.frames >= 2, ST::format("the video of the end plays, not in {} frames", seen.frames));
	Check(seen.last_ms - seen.first_ms >= TEST_CLIP_MIN_MS,
		ST::format("the test clip plays for 1 s, not {} ms", seen.last_ms - seen.first_ms));
}


/** Frames until ESC has led out of the laptop at the end */
constexpr int MAX_FRAMES_IN_END_LAPTOP = 600;
/** Enrico's six congratulations at the end */
UB::MailText const END_GAME_MAILS[] = {
	UB::MAIL_CONGRATS, UB::MAIL_CONGRATS_MIGUEL_SICK, UB::MAIL_CONGRATS_MIGUEL_MANUEL_DEAD,
	UB::MAIL_CONGRATS_MIGUEL_MANUEL_ALIVE, UB::MAIL_CONGRATS_MANUEL_DEAD, UB::MAIL_CONGRATS_MANUEL_ALIVE,
};


/** The subject of the mail at the offset in the mail file of Unfinished
 * Business, read here and not taken from the game */
ST::string MailSubject(INT32 const offset)
{
	return GCM->loadEncryptedString(BINARYDATADIR "/email25.edt", MAIL_STRING_SIZE * offset, MAIL_STRING_SIZE);
}


/** The mail that came last, nullptr if there is none */
Email const* NewestMail()
{
	Email const* newest = pEmailList;
	while (newest && newest->Next) newest = newest->Next;
	return newest;
}


/** How many of Enrico's congratulations are in the inbox */
int CountEndGameMails()
{
	int n = 0;
	for (Email const* m = pEmailList; m; m = m->Next)
	{
		for (UB::MailText const& t : END_GAME_MAILS)
		{
			if (m->usOffset == t.offset && m->ubSender == MAIL_ENRICO) ++n;
		}
	}
	return n;
}


/** The newest mail is the unread congratulation of Enrico, with its subject
 * from email25.edt */
void CheckNewestMail(UB::MailText const& text, ST::string const& when)
{
	Email const* const m = NewestMail();
	Check(m != nullptr, ST::format("a mail has come {}", when));
	Check(m->usOffset == text.offset && m->usLength == text.length,
		ST::format("Enrico's congratulation {} is {}, not {}", when, text.offset, m->usOffset));
	Check(m->ubSender == MAIL_ENRICO, ST::format("Enrico sends the congratulation {}, not {}", when, m->ubSender));
	Check(!m->fRead, ST::format("the congratulation {} is unread", when));
	ST::string const subject = MailSubject(text.offset);
	// AddEmailMessage puts a space before every subject
	Check(!subject.empty() && m->pSubject == " " + subject,
		ST::format("the congratulation has the subject \"{}\" of email25.edt, not \"{}\"", subject, m->pSubject));
}


/** Jagged Alliance 2: the end as Deidranna's death leads to it, after her
 * last quotes. Then the credits once more from the main menu, which a mouse
 * click leaves open and a tap ends as on a touch screen. */
bool JA2EndingStep()
{
	static enum { START, VIDEOS, MENU, MENU_CREDITS, CLICKED, TAPPED } phase = START;
	static UINT32 escaped_at = 0;
	static UINT32 tapped_at = 0;
	static std::vector<ST::string> videos;
	static int frames = 0;
	switch (phase)
	{
		case START:
			Check(GetProfile(MIGUEL).bMercStatus != MERC_IS_DEAD, "Miguel is alive");
			Check(GetProfile(SKYRIDER).bMercStatus != MERC_IS_DEAD, "Skyrider is alive");
			Listen();
			InternalLeaveTacticalScreen(INTRO_SCREEN);
			SetIntroType(INTRO_ENDING);
			SELFTEST_PHASE(VIDEOS);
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
			// The intro screen hands over at the end of a frame, the credits
			// read their first row in the next one
			if (guiCurrentScreen != CREDIT_SCREEN || GetCreditsReading().record == CREDITS_NOTHING_READ) return false;
			Check(videos == std::vector<ST::string>{ INTRODIR "/throne_mig.smk", INTRODIR "/heli_flyby.smk", INTRODIR "/heli_sky.smk" },
				ST::format("the end plays the three videos of Jagged Alliance 2, not {}", videos.size()));
			Check(gLines.empty(), ST::format("nobody says goodbye in Jagged Alliance 2, heard{}", LinesHeard(gLines)));
			gOnCharacterDialogue = nullptr;
			Check(CreditsRows() == JA2_CREDITS_ROWS, ST::format("the credits of Jagged Alliance 2 have {} rows, not {}",
				JA2_CREDITS_ROWS, CreditsRows()));
			{
				CreditsReading const r = GetCreditsReading();
				Check(!r.no_laptop && r.record == JA2_FIRST_CREDITS_ROW,
					ST::format("the credits of Jagged Alliance 2 begin with row {} of credits.edt, not {}", JA2_FIRST_CREDITS_ROW, r.record));
			}
			PressKey(SDLK_ESCAPE);
			escaped_at = GetJA2Clock();
			SELFTEST_PHASE(MENU);
			return false;

		case MENU:
			// ESC ends the credits at once
			Check(GetJA2Clock() - escaped_at < MAX_MS_FOR_CREDITS_TAP, "ESC ends the credits of Jagged Alliance 2 at once");
			Check(guiCurrentScreen == CREDIT_SCREEN || guiCurrentScreen == MAINMENU_SCREEN,
				ST::format("ESC leads from the credits to the main menu, not to screen {}", guiCurrentScreen));
			if (!IsSettledIn(MAINMENU_SCREEN)) return false;
			PressKey(SDLK_S);
			SELFTEST_PHASE(MENU_CREDITS);
			return false;

		case MENU_CREDITS:
			if (!IsSettledIn(CREDIT_SCREEN)) return false;
			ClickCredits();
			frames = 0;
			SELFTEST_PHASE(CLICKED);
			return false;

		case CLICKED:
			Check(guiCurrentScreen == CREDIT_SCREEN && guiPendingScreen != MAINMENU_SCREEN,
				ST::format("a mouse click leaves the credits of Jagged Alliance 2 open, not screen {}", guiCurrentScreen));
			if (++frames < FRAMES_AFTER_CREDITS_CLICK) return false;
			TapCredits();
			tapped_at = GetJA2Clock();
			SELFTEST_PHASE(TAPPED);
			return false;

		case TAPPED:
			Check(GetJA2Clock() - tapped_at < MAX_MS_FOR_CREDITS_TAP, "a tap ends the credits");
			if (guiCurrentScreen != MAINMENU_SCREEN) return false;
			gfIsUsingTouch = FALSE;
			return true;
	}
	return false;
}

}


bool SelfTest::EndingStep(EndingVideoData const data)
{
	static enum { START, LANDING, JA2, IN_L15_3, LOADED, QUESTION, WAITING, ENDING, IN_K16, END_LAPTOP, CREDITS, MENU,
		MENU_CREDITS, NEW_GAME, NEW_GAME_LAPTOP } phase = START;
	static Entry entry;
	static int frames = 0;
	static std::map<SOLDIERTYPE const*, SGPSector> before;
	static FinalSectorVisits visits;
	static UINT32 in_k16_since = 0;
	static bool tried_map = false;
	// The second time this merc is hurt below OKLIFE before the switch
	static SOLDIERTYPE const* hurt = nullptr;
	// When the goodbyes began, 0 until then
	static UINT32 first_line_at = 0;
	static std::vector<UB::GoodbyeLine> expected;
	static int goodbyes_done = 0;
	// In touch mode the test taps instead of the keys, and the checks of the
	// keys alone do not run
	bool const touch = IsTouchOnly();
	// The second time SPACE, ESC and BACKSPACE are pressed in the first line
	static bool keys = false;
	// Ctrl+L, the load shortcut, is pressed in the wait in K16 and, the
	// first time, in the first goodbye. In touch mode the view and the
	// buttons of the touch bar for saving and loading are tapped instead.
	static bool load_in_wait = false;
	static bool load_in_line = false;
	static int load_frames = 0;
	static TouchBarTaps wait_taps;
	static TouchBarTaps line_taps;
	// In touch mode the buttons of the touch bar for saving and loading are
	// also tapped in the first frame after the question about the switch, the
	// first time, and in the first frame after the goodbyes: before the
	// interface is locked and before the screen fades out
	static bool tried_after_question = false;
	static bool tapped_after_question = false;
	static bool tapped_after_goodbyes = false;
	// How many goodbyes the test has skipped
	static size_t skipped = 0;
	// The second time the second goodbye is ended by a tap on the face
	static enum { NOT_TAPPED, TAPPED, TAP_DONE } tap = NOT_TAPPED;
	static UB::GoodbyeLine tapped{};
	static int tap_frames = 0;
	// The second time the laptop works at the end, the congratulations in
	// it have been checked
	static bool mails_checked = false;
	// The test 'ending' leaves the laptop at the end by its power button, as
	// on a touch screen, the others by ESC, but not in touch mode
	bool const power_button = data == EndingVideoData::Broken || touch;
	static CreditsWatch credits;
	// The credits came once from the main menu
	static bool menu_credits = false;
	static UINT32 new_game_since = 0;
	static bool new_game_laptop = false;
	// The video of the end plays
	bool const video = data == EndingVideoData::TestClip;
	static VideoSeen seen;
	// The second time the player presses SPACE during the video, without the
	// video SPACE and ESC in the first frame of the intro screen
	static bool second = false;
	static bool escaped = false;
	ST::string const when = !second ? "without a key" : video ? "with SPACE during the video" : "with SPACE and ESC on the intro";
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
				SELFTEST_PHASE(JA2);
				return false;
			}
			Check(GCM->doesGameResExists(UB::EndingVideo()) == (data != EndingVideoData::Missing),
				ST::format("the test data {} {}", data == EndingVideoData::Missing ? "lacks" : "has", UB::EndingVideo()));
			SendOneMercToK15_1();
			RemoveEnemiesInL15_3();
			entry.Leave();
			SELFTEST_PHASE(IN_L15_3);
			return false;

		case JA2:
			Check(!video, "the test clip is a video of Unfinished Business");
			return JA2EndingStep();

		case IN_L15_3:
			if (!entry.Step(UB::MISSILE_SECTOR, L15_3_FROM)) return false;
			Check(!UB::IsEndingUnderway(), "nothing of the end is underway before the switch");
			Check(UB::IsLaptopBroken(), "the laptop is still broken the first time");
			OpenControlPanel();
			Check(SaveGame("ending", "ending"), "the game can be saved before the switch");
			EnemyInSight();
			UseMissileSwitch();
			SELFTEST_PHASE(QUESTION);
			return false;

		case LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			// A merc who is conscious but cannot talk says no goodbye
			hurt = nullptr;
			FOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				// Not the first merc, who has to see the enemy
				if (s->sSector == UB::MISSILE_SECTOR && !UB::IsQualifiedMerc(*s) && s != &FirstMerc())
				{
					s->bLife = OKLIFE - 1;
					hurt = s;
					break;
				}
			}
			Check(hurt != nullptr, "a merc without the quotes of Unfinished Business is in L15-3");
			Check(hurt->bLife >= CONSCIOUSNESS, ST::format("{} is conscious", hurt->name));
			// The laptop works at the end, Manuel was recruited and lives
			gubQuest[QUEST_FIX_LAPTOP] = QUESTDONE;
			GetProfile(UB::MANUEL).ubMiscFlags |= PROFILE_MISC_FLAG_RECRUITED;
			Check(GetProfile(UB::MANUEL).bMercStatus != MERC_IS_DEAD, "Manuel is alive");
			Check(!UB::IsLaptopBroken(), "the laptop works the second time");
			EnemyInSight();
			UseMissileSwitch();
			SELFTEST_PHASE(QUESTION);
			return false;

		case QUESTION:
			if (!IsSettledIn(MSG_BOX_SCREEN)) return false;
			before = WhereTheMercsAre();
			visits = GetFinalSectorVisits();
			escaped = false;
			seen = {};
			if (touch) TapBoxButton(MSG_BOX_RETURN_YES);
			else PressKey(SDLK_RETURN);
			frames = 0;
			tried_after_question = false;
			tapped_after_question = false;
			SELFTEST_PHASE(WAITING);
			return false;

		case WAITING:
			CheckNoBox("while the end waits");
			if (touch && !tried_after_question && guiCurrentScreen == GAME_SCREEN)
			{
				tried_after_question = true;
				tapped_after_question = TapSaveAndLoad("in the first frame after the question");
				// After loading the panel and its touch bar are new, the bar
				// comes only with the first frame of the tactical view
				Check(tapped_after_question || second, "the touch bar is up in the first frame after the question");
			}
			if (!UB::EndingBeginsAt())
			{
				Check(++frames < MAX_FRAMES_FOR_SWITCH, "the switch sets off action 29");
				return false;
			}
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle goes on while the end waits");
			Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTDONE, "the quest to destroy the missiles is done");
			CheckLockedDuringTheEnd("while the end waits", false);
			GoToMapScreenFromTactical();
			SELFTEST_PHASE(ENDING);
			return false;

		case ENDING:
			CheckNoBox("during the end");
			CheckLockedDuringTheEnd("during the end", video);
			// The keys come before the intro screen handles its first frame,
			// when no video has opened yet
			if (second && !video && !touch && !escaped && guiPendingScreen == INTRO_SCREEN && guiCurrentScreen != INTRO_SCREEN)
			{
				PressKey(SDLK_SPACE);
				PressKey(SDLK_ESCAPE);
				escaped = true;
			}
			WatchTheVideo(seen, second);
			if (guiCurrentScreen != GAME_SCREEN || gWorldSector != UB::FINAL_SECTOR) return false;
			Check(escaped == (second && !video && !touch), "SPACE and ESC are pressed on the first frame of the intro");
			CheckVideoSeen(seen, video, second);
			Check(UB::LoadMainQuestState().ending == UB::Ending::Running, "the end runs");
			Check(gubQuest[QUEST_DESTROY_MISSLES] == QUESTDONE, "the quest to destroy the missiles stays done");
			Check(gfWorldLoaded, "K16 is loaded");
			Check(sSelMap == UB::FINAL_SECTOR, ST::format("K16 is selected on the map, not {}", sSelMap.AsLongString()));
			CheckMercsAfterTheEnd(before);
			in_k16_since = GetJA2Clock();
			tried_map = false;
			first_line_at = 0;
			expected.clear();
			goodbyes_done = UB::GoodbyesDone();
			keys = false;
			load_in_wait = false;
			load_in_line = false;
			wait_taps = {};
			line_taps = {};
			tapped_after_goodbyes = false;
			load_frames = 0;
			skipped = 0;
			tap = NOT_TAPPED;
			Listen();
			SELFTEST_PHASE(IN_K16);
			return false;

		case IN_K16:
			Check(guiPendingScreen != MAP_SCREEN, ST::format("the map does not open {}", when));
			CheckNoBox(ST::format("in K16 {}", when));
			if (touch && !tapped_after_goodbyes && UB::GoodbyesDone() == goodbyes_done + 1 &&
				guiCurrentScreen == GAME_SCREEN && !gfDisableRegionActive)
			{
				tapped_after_goodbyes = TapSaveAndLoad(ST::format("in the first frame after the goodbyes {}", when));
			}
			if (!gLines.empty() && first_line_at == 0)
			{
				// The goodbyes have begun in this frame: who says them
				first_line_at = std::max(GetJA2Clock(), 1u);
				Check(first_line_at - in_k16_since >= UB::GOODBYES_DELAY_MS,
					ST::format("the goodbyes begin 2 s after K16, not {} ms", first_line_at - in_k16_since));
				std::vector<SOLDIERTYPE*> const speakers = ExpectedSpeakers();
				Check(UB::GoodbyeSpeakers() == speakers, ST::format("everybody conscious with a face says goodbye, {} mercs", speakers.size()));
				expected = LinesOf(speakers);
				CFOR_EACH_IN_TEAM(s, OUR_TEAM)
				{
					if (s->sSector != UB::FINAL_SECTOR)
					{
						SLOGI("Self test: {} in {} {} a face", s->name, s->sSector.AsShortString(), s->face ? "has" : "has no");
					}
				}
				Check(gLines.front() == UB::GoodbyeLine{ IMP_PROFILE, QUOTE_RENEWING_CAUSE_BUDDY_2_ON_TEAM },
					ST::format("the player's own character says goodbye first, heard{}", LinesHeard(gLines)));
				if (hurt)
				{
					Check(std::none_of(gLines.begin(), gLines.end(), [](UB::GoodbyeLine const& l) { return l.profile == hurt->ubProfile; }),
						ST::format("{}, hurt below OKLIFE, says nothing", hurt->name));
				}
				SLOGI("Self test: {} goodbyes from {} mercs {}", gLines.size(), speakers.size(), when);
			}
			if (first_line_at == 0)
			{
				Check(!UB::AreGoodbyesUnderway(), ST::format("the goodbyes wait for 2 s in K16 {}", when));
				// Once K16 has faded in, the load shortcut and the touch bar do
				// nothing
				if (!load_in_wait && gfDisableRegionActive)
				{
					if (touch)
					{
						load_in_wait = wait_taps.Step(ST::format("in the wait in K16 {}", when));
					}
					else
					{
						PressKey(SDLK_L, SDL_KMOD_CTRL);
						load_in_wait = true;
					}
				}
			}
			else if (UB::GoodbyesDone() == goodbyes_done)
			{
				Check(UB::AreGoodbyesUnderway(), ST::format("the goodbyes are underway {}", when));
			}
			if (tap == TAPPED)
			{
				// Nothing else skips the line the finger has tapped
				if (LastLine() == tapped)
				{
					Check(++tap_frames < MAX_FRAMES_FOR_TAP || !(gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking),
						ST::format("a tap on the face ends the goodbye {}:{}", tapped.profile, tapped.quote));
				}
				else
				{
					auto const at = std::find(gLines.begin(), gLines.end(), tapped);
					Check(at != gLines.end() && at + 1 != gLines.end() && at[1] == LastLine(),
						ST::format("the next goodbye follows the tap, not {}:{}", LastLine().profile, LastLine().quote));
					SLOGI("Self test: a tap on the face ended goodbye {}:{} after {} frames", tapped.profile, tapped.quote, tap_frames);
					gfIsUsingTouch = FALSE;
					tap = TAP_DONE;
				}
			}
			else if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking && first_line_at != 0)
			{
				if (second && !keys && !touch)
				{
					// BACKSPACE stops a line in tactical, SPACE and ESC do
					// nothing while the interface is locked
					PressKey(SDLK_SPACE);
					PressKey(SDLK_ESCAPE);
					PressKey(SDLK_BACKSPACE);
					keys = true;
				}
				else if (second && tap == NOT_TAPPED)
				{
					// Once the keys have ended the first goodbye, and the
					// next one has lasted long enough to be tapped away. It
					// is not skipped otherwise.
					if (LastLine() != gLines.front() &&
						GetJA2Clock() - gpCurrentTalkingFace->uiTalkingFromVeryBeginningTimer >= MIN_MS_BEFORE_TAP)
					{
						tapped = LastLine();
						TapTalkingFace();
						tap_frames = 0;
						tap = TAPPED;
					}
					else if (touch && LastLine() == gLines.front())
					{
						// Without the keys the first goodbye is skipped
						InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
					}
				}
				else if (!second && !load_in_line)
				{
					// The load shortcut and the touch bar do nothing during a
					// goodbye
					if (touch)
					{
						load_in_line = line_taps.Step("in the first goodbye");
					}
					else
					{
						PressKey(SDLK_L, SDL_KMOD_CTRL);
						load_in_line = true;
					}
					load_frames = 0;
				}
				else if (!second && load_in_line && ++load_frames < FRAMES_AFTER_LOAD_KEY)
				{
					// The first goodbye goes on while the key is handled
				}
				else
				{
					InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
					++skipped;
				}
			}
			if (first_line_at != 0)
			{
				Check(GetJA2Clock() - first_line_at < MAX_MS_FOR_GOODBYES, ST::format("the goodbyes end in time {}", when));
			}
			// With the laptop working it opens after the goodbyes, the credits
			// come only after it
			if (second)
			{
				Check(guiCurrentScreen != CREDIT_SCREEN && guiPendingScreen != CREDIT_SCREEN,
					ST::format("no credits come before the laptop {}", when));
			}
			if (guiCurrentScreen != (second ? LAPTOP_SCREEN : CREDIT_SCREEN))
			{
				CheckLockedDuringTheEnd("in K16", false);
				// Once K16 has faded in, the interface is locked
				if (!tried_map && gfDisableRegionActive)
				{
					GoToMapScreenFromTactical();
					tried_map = true;
				}
				// Until the goodbyes are over
				if (UB::GoodbyesDone() == goodbyes_done)
				{
					Check(first_line_at == 0 || gfDisableRegionActive, ST::format("the interface stays locked during the goodbyes {}", when));
				}
				return false;
			}
			gOnCharacterDialogue = nullptr;
			Check(tried_map, "the interface is locked in K16");
			CheckFinalSectorVisitedOnce(visits, when);
			Check(first_line_at != 0, ST::format("the mercs say goodbye {}", when));
			Check(gLines == expected, ST::format("the goodbyes are{}, not{}", LinesHeard(expected), LinesHeard(gLines)));
			Check(UB::GoodbyesDone() == goodbyes_done + 1, ST::format("the goodbyes end once {}, not {} times", when, UB::GoodbyesDone() - goodbyes_done));
			Check(keys == (second && !touch), "SPACE, ESC and BACKSPACE are pressed in the first goodbye");
			Check(load_in_wait, ST::format("{} in the wait in K16 {}", touch ? "the touch bar is tapped" : "Ctrl+L is pressed", when));
			Check(load_in_line == !second, ST::format("{} in the first goodbye", touch ? "the touch bar is tapped" : "Ctrl+L is pressed"));
			Check(!touch || tapped_after_goodbyes, ST::format("the touch bar is tapped in the first frame after the goodbyes {}", when));
			Check(!GCM->saveGameFiles()->exists(GetSaveGamePath(GetQuickSaveName())), ST::format("nobody saved quickly during the end {}", when));
			Check((tap == TAP_DONE) == second, "a finger taps the face in the second goodbye");
			Check(!UB::AreGoodbyesUnderway(), ST::format("the goodbyes are over at the {}", second ? "laptop" : "credits"));
			// Each goodbye plays until the test skips it, the keys may skip
			// more than one
			Check(second || skipped == expected.size(), ST::format("each goodbye is said, {} of {}", skipped, expected.size()));
			SLOGI("Self test: the test skipped {} of {} goodbyes {}", skipped, expected.size(), when);
			if (second)
			{
				SLOGI("Self test: the laptop opened {} ms after K16 and {} ms after the first goodbye {}",
					GetJA2Clock() - in_k16_since, GetJA2Clock() - first_line_at, when);
				mails_checked = false;
				frames = 0;
				SELFTEST_PHASE(END_LAPTOP);
				return false;
			}
			Check(CreditsRows() == UB_CREDITS_ROWS, ST::format("the credits of Unfinished Business have {} rows, not {}",
				UB_CREDITS_ROWS, CreditsRows()));
			Check(CreditsRows(BINARYDATADIR "/nolaptop.edt") == NOLAPTOP_ROWS, ST::format("NOLAPTOP.EDT has {} rows, not {}",
				NOLAPTOP_ROWS, CreditsRows(BINARYDATADIR "/nolaptop.edt")));
			SLOGI("Self test: the credits began {} ms after K16 and {} ms after the first goodbye {}",
				GetJA2Clock() - in_k16_since, GetJA2Clock() - first_line_at, when);
			// With the laptop broken they begin with NOLAPTOP.EDT
			credits.Begin(true, UB_FIRST_CREDITS_ROW,
				data == EndingVideoData::Broken ? CreditsWay::RunOut : video ? CreditsWay::EscTwice : CreditsWay::TapTwice,
				"after the goodbyes with the laptop broken");
			credits.Step();
			SELFTEST_PHASE(CREDITS);
			return false;

		case END_LAPTOP:
			Check(guiCurrentScreen != MAP_SCREEN && guiPendingScreen != MAP_SCREEN, "the map never opens from the laptop at the end");
			if (guiCurrentScreen == LAPTOP_SCREEN)
			{
				if (!mails_checked)
				{
					// Miguel lives without an import, Manuel was recruited and lives
					CheckNewestMail(UB::MAIL_CONGRATS_MIGUEL_MANUEL_ALIVE, "with Manuel recruited and alive");
					Check(CountEndGameMails() == 1, ST::format("Enrico congratulates once, not {} times", CountEndGameMails()));
					Check(!CanGameBeSaved(), "the game cannot be saved in the laptop at the end");
					Check(UB::IsEndingUnderway(), "the end is underway in the laptop");
					// The other mails Enrico can send without an import
					MERCPROFILESTRUCT& manuel = GetProfile(UB::MANUEL);
					manuel.ubMiscFlags &= ~PROFILE_MISC_FLAG_RECRUITED;
					UB::AddEndGameMail();
					CheckNewestMail(UB::MAIL_CONGRATS_MIGUEL_SICK, "with Manuel never recruited");
					manuel.ubMiscFlags |= PROFILE_MISC_FLAG_RECRUITED;
					manuel.bMercStatus = MERC_IS_DEAD;
					UB::AddEndGameMail();
					CheckNewestMail(UB::MAIL_CONGRATS_MIGUEL_MANUEL_DEAD, "with Manuel recruited and dead");
					// As before the first visit of a new game, which swallows
					// the first exit
					Check(gfAtLeastOneMercWasHired, "mercs were hired");
					LaptopSaveInfo.gfNewGameLaptop = TRUE;
					mails_checked = true;
				}
				Check(++frames < MAX_FRAMES_IN_END_LAPTOP, ST::format("{} leads out of the laptop at the end", power_button ? "the power button" : "ESC"));
				if (!IsSettledIn(LAPTOP_SCREEN)) return false;
				if (!power_button)
				{
					// The first ESC may close the notice of the new mail
					PressKey(SDLK_ESCAPE);
				}
				else if (fNewMailFlag)
				{
					// The notice of the new mail covers the laptop, a tap on
					// its button closes it
					GUI_BUTTON* const ok = NewMailNoticeButton();
					Check(ok != nullptr, "the notice of the new mail has a button");
					TapButton(*ok);
				}
				else
				{
					GUI_BUTTON* const power = ButtonWithText(pLaptopIcons[6]);
					Check(power != nullptr, "the laptop has its power button");
					TapButton(*power);
				}
				return false;
			}
			gfIsUsingTouch = FALSE;
			if (guiCurrentScreen != CREDIT_SCREEN) return false;
			Check(mails_checked, "the laptop opened at the end");
			Check(!fCurrentlyInLaptop, "the laptop is closed at the credits");
			Check(pEmailList == nullptr, "the game starts anew after the laptop at the end, without its mails");
			Check(CreditsRows() == UB_CREDITS_ROWS, ST::format("the credits of Unfinished Business have {} rows, not {}",
				UB_CREDITS_ROWS, CreditsRows()));
			SLOGI("Self test: the credits came {} frames after the laptop at the end, left by {}", frames,
				power_button ? "a tap on its power button" : "ESC");
			// The usual credits, the laptop worked
			credits.Begin(false, UB_FIRST_CREDITS_ROW, CreditsWay::Esc, "after the laptop at the end");
			credits.Step();
			SELFTEST_PHASE(CREDITS);
			return false;

		case CREDITS:
			if (credits.Step()) SELFTEST_PHASE(MENU);
			return false;

		case MENU:
			if (guiCurrentScreen != MAINMENU_SCREEN) return false;
			if (!second)
			{
				// Once more from the save, and the player skips the video or the intro
				second = true;
				// The note of the credits without the laptop does not
				// outlast a load
				UB::NoteLaptopBrokenAtEnd();
				LoadSavedGame("ending");
				Check(!UB::TakeNoLaptopCredits(), "loading a game forgets the credits without the laptop");
				UnPauseGame();
				EnterTacticalScreen();
				SELFTEST_PHASE(LOADED);
				return false;
			}
			if (!menu_credits)
			{
				// The credits from the main menu are the usual ones
				if (!IsSettledIn(MAINMENU_SCREEN)) return false;
				menu_credits = true;
				if (touch)
				{
					GUI_BUTTON* const b = MainMenuButton(MainMenuItem::Credits);
					Check(b != nullptr, "the main menu has its button for the credits");
					TapButton(*b);
				}
				else
				{
					PressKey(SDLK_S);
				}
				SELFTEST_PHASE(MENU_CREDITS);
				return false;
			}
			SELFTEST_PHASE(NEW_GAME);
			return false;

		case MENU_CREDITS:
			if (guiCurrentScreen != CREDIT_SCREEN) return false;
			credits.Begin(false, UB_FIRST_CREDITS_ROW, CreditsWay::Esc, "from the main menu");
			credits.Step();
			SELFTEST_PHASE(CREDITS);
			return false;

		case NEW_GAME:
			// Nothing of the end is left in a new game, not even the note of
			// the credits without the laptop
			UB::NoteLaptopBrokenAtEnd();
			StartNewGame();
			Check(!UB::TakeNoLaptopCredits(), "a new game forgets the credits without the laptop");
			Check(!UB::IsEndingUnderway(), "nothing of the end is underway in a new game");
			Check(!UB::AreGoodbyesUnderway(), "no goodbyes are underway in a new game");
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(LAPTOP_SCREEN);
			new_game_since = GetJA2Clock();
			new_game_laptop = false;
			SELFTEST_PHASE(NEW_GAME_LAPTOP);
			return false;

		case NEW_GAME_LAPTOP:
			Check(guiCurrentScreen != CREDIT_SCREEN && guiPendingScreen != CREDIT_SCREEN,
				"no credits come from the laptop of a new game");
			Check(GetJA2Clock() - new_game_since < MAX_MS_IN_NEW_GAME_LAPTOP, "ESC leads out of the laptop of a new game");
			if (guiCurrentScreen == LAPTOP_SCREEN)
			{
				new_game_laptop = true;
				// The first ESC may close the notice of the new mail
				if (IsSettledIn(LAPTOP_SCREEN)) CloseLaptop();
				return false;
			}
			if (guiCurrentScreen != MAP_SCREEN) return false;
			Check(new_game_laptop, "the laptop of the new game opened");
			Check(!UB::IsEndingUnderway(), "nothing of the end is underway after the laptop of a new game");
			SLOGI("Self test: the laptop of a new game led to the map");
			return true;
	}
	return false;
}
