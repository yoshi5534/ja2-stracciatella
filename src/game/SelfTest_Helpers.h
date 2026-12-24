#pragma once

#include "JA2Types.h"
#include "MessageBoxScreen.h"

#include <string_theory/string>

#include <utility>
#include <vector>

struct GUI_BUTTON;
struct MOUSE_REGION;

/** Helpers that several self tests share. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** The test begins the given phase. Logs it, and the report of a test that
	 * fails names the phase it was in. */
	void Phase(ST::string const& name);

	/** The test runner counts the frames of the test with it */
	void CountFrame(int frame);

	/** What the game is doing: the screen, the phase of the test and for how
	 * long, the pause and its lock, the dialogue queue, the talking face, the
	 * message box, the time compression, combat, the prebattle interface and
	 * the enemy groups. For the log of a failed test. */
	ST::string DescribeState();

	/** Skips the line being said, as a player can. Without sound a line
	 * lasts as long as it takes to read its subtitle. */
	void QuietFaces();

	/** The quotes that RecordQuote() has seen, with who said them */
	extern std::vector<std::pair<ProfileID, UINT16>> gQuotes;
	/** For gOnCharacterDialogue: notes the quote in gQuotes */
	void RecordQuote(UINT8 character, UINT16 quote);
	bool HasSaid(ProfileID character, UINT16 quote);

	/** All enemies in the sector die at once */
	void KillEnemies();
	/** After KillEnemies(): returns true once the battle is over. Skips the
	 * lines being said and fails after 10 s on GetJA2Clock(), counted from
	 * the first call with since 0. */
	bool IsBattleOver(UINT32& since);

	/** Nobody is attacking, nothing waits on the explosion queue */
	bool IsExplosionOver();

	/** All mails in the laptop */
	int CountMails();

	/** The test runs in touch mode: JA2_SELFTEST_TOUCH is 1, as
	 * SELFTEST_TOUCH=1 tools/selftest.sh sets it. Then every input is a tap,
	 * and PressKey() fails the test. */
	bool IsTouchOnly();

	/** A finger taps the point, as on a touch screen: FingerDown and
	 * FingerUp with touch 1 and finger 1 */
	void Tap(INT16 x, INT16 y);
	/** A finger taps the middle of the button or the region */
	void TapButton(GUI_BUTTON const&);
	void TapRegion(MOUSE_REGION const&);
	/** A finger taps the button of the open message box that answers with
	 * MSG_BOX_RETURN_OK, _YES or _NO. Fails if the box has no such button. */
	void TapBoxButton(MessageBoxReturnValue answer);
	/** Closes the open message box as RETURN does: with the key, in touch
	 * mode with a tap on its OK button, or on Yes if it has no OK button */
	void AcceptBox();

	/** Where the face of the merc who talks pops up in tactical, as
	 * HandleTacticalSpeechUI places it with gFacePopupMouseRegion */
	constexpr int FACE_POPUP_X = 10;
	constexpr int FACE_POPUP_Y = 20;
	constexpr int FACE_POPUP_W = 99;
	constexpr int FACE_POPUP_H = 98;
	/** A finger taps the middle of the face that pops up */
	void TapTalkingFace();

	/** Where TapCredits() taps: left of the faces, where the rows scroll */
	constexpr int CREDITS_TAP_X = 100;
	constexpr int CREDITS_TAP_Y = 240;
	/** A finger taps the credits left of the faces, where their rows scroll */
	void TapCredits();

	/** The button that shows the text, nullptr if there is none */
	GUI_BUTTON* ButtonWithText(ST::string const& text);
	/** The button with its top left corner at the point, nullptr if there
	 * is none */
	GUI_BUTTON* ButtonAt(INT16 x, INT16 y);

	/** The button of the notice of new mail in the laptop, the only one
	 * above the mask of the notice, nullptr if there is none */
	GUI_BUTTON* NewMailNoticeButton();
	/** Leaves the laptop as ESC does: with the key, in touch mode with a tap
	 * on the button of the notice of new mail if it is open, else on the
	 * power button. Either may take more than one call. */
	void CloseLaptop();

	/** The buttons of the touch bar in tactical for the quick save and the
	 * quick load, at the top left of the view, saving above loading, as
	 * TacticalTouchActionBar places them. nullptr if the bar is not up. */
	enum class TouchBarItem { Save, Load };
	GUI_BUTTON* TouchBarButton(TouchBarItem);

	/** A tap into the middle of the view, which brings up the touch bar,
	 * then taps on its buttons for saving and loading, one per frame. Fails
	 * if the buttons do not come within 30 frames. */
	class TouchBarTaps
	{
	public:
		/** Called once per frame, returns true once the three taps are
		 * done. The text says when, for the log and a failure. */
		bool Step(ST::string const& when);
		/** The first tap is done */
		bool Started() const { return taps_ > 0; }

	private:
		int taps_ = 0;
		int frames_ = 0;
	};

	/** The entries of the main menu, from the top */
	enum class MainMenuItem { NewGame, LoadGame, Preferences, Credits, Quit };
	/** The button of the entry in the main menu, nullptr if there is none */
	GUI_BUTTON* MainMenuButton(MainMenuItem);

	void Save(ST::string const& name);
	/** Load a saved game and go on in tactical, as the load screen does */
	void Load(ST::string const& name);
}

/** Sets the variable phase of the test to the given value and reports it with
 * SelfTest::Phase() */
#define SELFTEST_PHASE(value) (phase = (value), SelfTest::Phase(#value))
