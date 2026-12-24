#include "SelfTest_IMP.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "Button_System.h"
#include "CharProfile.h"
#include "ContentManager.h"
#include "EDT.h"
#include "Directories.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GamePolicy.h"
#include "IMP_Attribute_Selection.h"
#include "IMP_Compile_Character.h"
#include "IMP_MainPage.h"
#include "IMP_Text_System.h"
#include "IMPPolicy.h"
#include "ItemModel.h"
#include "JAScreens.h"
#include "Laptop.h"
#include "LaptopSave.h"
#include "Logger.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "SaveLoadGame.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Soldier_Find.h"
#include "Text.h"
#include "Text_Input.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>
#include <string_theory/string>

#include <algorithm>
#include <functional>
#include <vector>

extern GUIButtonRef giIMPMainPageButton[6];
extern GUIButtonRef giIMPFinishButton[6];
extern INT8 bGenderFlag;
// IMP_SkillTraits.cc, by the order of the form
extern GUIButtonRef giIMPSkillTraitAnswerButton[];
constexpr int SKILL_HAND_TO_HAND = 1;
constexpr int SKILL_THROWING     = 4;

using namespace SelfTest;

namespace
{

/** The buttons of the main page and of the finish page, by their index */
enum { PERSONALITY = 2, ATTRIBUTES = 3, PORTRAIT = 4, VOICE = 5 };

/** Not a page: the site asks the player something */
constexpr INT32 ASKED = -1;

/** One thing done on a page of the site once it is shown. Returns false
 * while it can't be done yet. */
struct Step
{
	INT32 page;
	std::function<bool()> act;
};

std::vector<Step> gSteps;
size_t gStep = 0;

/** The profile the character is made in */
ProfileID gSlot = NO_PROFILE;
INT32 gBalance = 0;


ST::string ButtonText(GUI_BUTTON const& b)
{
	return ST::string::from_utf32(b.codepoints.data(), b.codepoints.size());
}


GUI_BUTTON* FindButton(ST::string const& text)
{
	for (GUI_BUTTON* const b : ButtonList)
	{
		if (b && ButtonText(*b) == text) return b;
	}
	return nullptr;
}


/** Presses and releases the button that shows the given text, if it is there
 * and enabled. Returns whether it did. */
bool Click(ST::string const& text)
{
	GUI_BUTTON* const b = FindButton(text);
	if (!b || !b->Enabled()) return false;
	b->ClickCallback(b, MSYS_CALLBACK_REASON_POINTER_DWN);
	b->ClickCallback(b, MSYS_CALLBACK_REASON_POINTER_UP);
	return true;
}


bool Click(GUIButtonRef const& b)
{
	if (!b->Enabled()) return false;
	b->ClickCallback(b, MSYS_CALLBACK_REASON_POINTER_DWN);
	b->ClickCallback(b, MSYS_CALLBACK_REASON_POINTER_UP);
	return true;
}


/** Has the site shown the given page for some frames? */
bool IsOnImpPage(INT32 const page)
{
	if (page == ASKED) return IsSettledIn(MSG_BOX_SCREEN);
	if (guiCurrentScreen == MSG_BOX_SCREEN)
	{
		throw std::runtime_error(ST::format("the site shows a message on page {}", iCurrentImpPage).c_str());
	}
	static int frames = 0;
	if (guiCurrentScreen != LAPTOP_SCREEN || fLoadPendingFlag ||
			guiCurrentLaptopMode != LAPTOP_MODE_CHAR_PROFILE || iCurrentImpPage != page)
	{
		frames = 0;
		return false;
	}
	if (++frames < 10) return false;
	frames = 0;
	return true;
}


/** Where a button of the main page or the finish page stands, counted from
 * the left. Unfinished Business puts the portrait and the voice first, in the
 * order it asks for them, and moves the row two pixels to the right. */
INT16 ButtonX(int const button)
{
	if (UB::IsActive())
	{
		int column = 0;
		switch (button)
		{
			case PORTRAIT:    column = 0; break;
			case VOICE:       column = 1; break;
			case PERSONALITY: column = 2; break;
			case ATTRIBUTES:  column = 3; break;
		}
		return LAPTOP_SCREEN_UL_X + 15 + 120 * column;
	}
	return LAPTOP_SCREEN_UL_X + 13 + 120 * (button - PERSONALITY);
}


void CheckButtonRow(GUIButtonRef const (&buttons)[6], char const* const page)
{
	for (int i = PERSONALITY; i <= VOICE; ++i)
	{
		Check(buttons[i]->X() == ButtonX(i),
			ST::format("button {} of the {} stands at {}, not {}", i, page, ButtonX(i), buttons[i]->X()));
	}
}


/** The step the profile is at and the buttons of the main page that can be clicked */
bool MainPage(INT32 const mode, std::vector<int> const& enabled)
{
	Check(iCurrentProfileMode == mode, ST::format("the profile is at step {}, not {}", mode, iCurrentProfileMode));
	CheckButtonRow(giIMPMainPageButton, "main page");
	for (int i = PERSONALITY; i <= VOICE; ++i)
	{
		bool const expected = std::find(enabled.begin(), enabled.end(), i) != enabled.end();
		Check(giIMPMainPageButton[i]->Enabled() == expected,
			ST::format("at step {} button {} of the main page is {}", mode, i, expected ? "enabled" : "disabled"));
	}
	if (mode == 0) return true;
	// What to do next
	ST::string expected = pExtraIMPStrings[mode - 1];
	if (UB::IsActive())
	{
		NewStrings const hint = mode == 3 ? NS_IMP_NEXT_PORTRAIT : mode == 4 ? NS_IMP_NEXT_VOICE :
			mode == 1 ? NS_IMP_NEXT_SPECIALTIES : NS_IMP_NEXT_ATTRIBUTES;
		expected = *GCM->getNewString(hint);
	}
	Check(GetIMPMainPageHint() == expected, ST::format("at step {} the main page says \"{}\", not \"{}\"", mode, expected, GetIMPMainPageHint()));
	return true;
}


/** The points the attribute page offers: the bonus points of the game and the extra ones */
void CheckBonusPoints(INT32 const extra, char const* const why)
{
	INT32 const expected = gamepolicy(imp_attribute_bonus) + extra;
	Check(GetIMPBonusPointsRemaining() == expected,
		ST::format("{} the attribute page offers {} bonus points, not {}", why, expected, GetIMPBonusPointsRemaining()));
}


/** The voices for men: Unfinished Business adds a fourth, the voice of profile 57 */
bool PickVoice()
{
	INT32 const voices = GetNumberOfIMPVoices(true);
	INT32 const expected = UB::IsActive() ? 4 : 3;
	Check(voices == expected, ST::format("the site offers {} voices for men, not {}", expected, voices));
	Check(GetNumberOfIMPVoices(false) == 3, "the site offers 3 voices for women");
	// The last one, the fourth in Unfinished Business, back to the first in Jagged Alliance 2
	for (int i = 0; i != 3; ++i)
	{
		Check(Click(pImpButtonText[13]), "the next voice can be chosen");
	}
	return Click(pImpButtonText[11]);
}


void AddSteps(INT32 const page, std::initializer_list<std::function<bool()>> const acts)
{
	for (auto const& act : acts) gSteps.push_back({ page, act });
}


/** "Begin" once the profile is too far along to change the sex: the site asks
 * whether to start over, the player says no. */
void BeginAgainAsksSteps(INT32 const mode, std::vector<int> const& enabled)
{
	AddSteps(IMP_MAIN_PAGE, { [] {
		Check(ButtonText(*giIMPMainPageButton[1]) == pImpButtonText[1], "the button says the profile begins anew");
		Check(Click(giIMPMainPageButton[1]), "the profile can be begun again");
		Check(iCurrentImpPage == IMP_MAIN_PAGE, "the site asks before it starts the profile over");
		return true;
	} });
	AddSteps(ASKED, { [] {
		Check(gMsgBox.usFlags == MSG_BOX_FLAG_YESNO, "the player is asked whether to start over");
		gMsgBox.bHandled = MSG_BOX_RETURN_NO;
		return true;
	} });
	AddSteps(IMP_MAIN_PAGE, { [mode, enabled] { return MainPage(mode, enabled); } });
}


/** "Begin" before the portrait in Jagged Alliance 2: the name and the sex
 * can still be changed without starting over. */
void BeginAgainSteps(INT32 const mode, std::vector<int> const& enabled)
{
	AddSteps(IMP_MAIN_PAGE, { [] {
		Check(ButtonText(*giIMPMainPageButton[1]) == pImpButtonText[22], "the button offers to change the name");
		return Click(giIMPMainPageButton[1]);
	} });
	AddSteps(IMP_BEGIN, { [] { return Click(pImpButtonText[6]); } });
	AddSteps(IMP_MAIN_PAGE, { [mode, enabled] { return MainPage(mode, enabled); } });
}


/** Name and sex on the first page of the profile */
void BeginSteps()
{
	AddSteps(IMP_HOME_PAGE, { [] {
		// As the home page does with the code the player typed
		// The code that the invitation of I.M.P. names
		ST::string const code = UB::IsActive() ? "GP97SL" : "XEP624";
		Check(GCM->getIMPPolicy()->isCodeAccepted(code) && CanCreateAnotherIMPCharacter(), ST::format("the site takes the code {}", code));
		iCurrentImpPage = IMP_MAIN_PAGE;
		return true;
	} });
	AddSteps(IMP_MAIN_PAGE, {
		[] { return MainPage(0, {}); },
		[] { return Click(pImpButtonText[1]); }
	});
	AddSteps(IMP_BEGIN, { [] {
		SetInputFieldString(0, "Self Test");
		SetInputFieldString(1, "Tester");
		bGenderFlag = 1;
		return Click(pImpButtonText[6]);
	} });
}


/** Unfinished Business: portrait, voice, specialties, attributes */
void StepsOfUnfinishedBusiness()
{
	AddSteps(IMP_MAIN_PAGE, {
		[] { return MainPage(3, { PORTRAIT }); },
		[] { return Click(giIMPMainPageButton[PORTRAIT]); }
	});
	AddSteps(IMP_PORTRAIT, { [] { return Click(pImpButtonText[11]); } });
	AddSteps(IMP_MAIN_PAGE, {
		[] { return MainPage(4, { PORTRAIT, VOICE }); },
		[] { return Click(giIMPMainPageButton[VOICE]); }
	});
	AddSteps(IMP_VOICE, { PickVoice });
	AddSteps(IMP_MAIN_PAGE, { [] { return MainPage(1, { PERSONALITY, PORTRAIT, VOICE }); } });
	// The sex can't change any more, it would not fit the portrait and the voice
	BeginAgainAsksSteps(1, { PERSONALITY, PORTRAIT, VOICE });
	AddSteps(IMP_MAIN_PAGE, { [] { return Click(giIMPMainPageButton[PERSONALITY]); } });
	AddSteps(IMP_PERSONALITY, { [] {
		Check(!EDTFile(EDTFile::IMP_TEXTS).at(IMP_PERS_1).empty(), "the specialties are explained");
		return Click(pImpButtonText[1]);
	} });
	// The form of the specialties instead of the quiz
	AddSteps(IMP_SKILLTRAITS, { [] { return Click(pImpButtonText[11]); } });
	// Without a specialty there are 10 bonus points more. The player looks
	// and goes back to the specialties, which stay open at this step.
	AddSteps(IMP_MAIN_PAGE, {
		[] { return MainPage(2, { PERSONALITY, ATTRIBUTES, PORTRAIT, VOICE }); },
		[] { return Click(giIMPMainPageButton[ATTRIBUTES]); }
	});
	AddSteps(IMP_ATTRIBUTE_ENTRANCE, { [] { return Click(pImpButtonText[13]); } });
	AddSteps(IMP_ATTRIBUTE_PAGE, { [] {
		CheckBonusPoints(10, "without a specialty");
		return Click(pImpButtonText[19]);
	} });
	AddSteps(IMP_MAIN_PAGE, {
		[] { return MainPage(2, { PERSONALITY, ATTRIBUTES, PORTRAIT, VOICE }); },
		[] { return Click(giIMPMainPageButton[PERSONALITY]); }
	});
	AddSteps(IMP_PERSONALITY, { [] { return Click(pImpButtonText[1]); } });
	AddSteps(IMP_SKILLTRAITS, {
		[] { return Click(giIMPSkillTraitAnswerButton[SKILL_HAND_TO_HAND]); },
		[] { return Click(giIMPSkillTraitAnswerButton[SKILL_THROWING]); },
		[] { return Click(pImpButtonText[11]); }
	});
	// Two specialties, no bonus points more
	AddSteps(IMP_MAIN_PAGE, {
		[] { return MainPage(2, { PERSONALITY, ATTRIBUTES, PORTRAIT, VOICE }); },
		[] { return Click(giIMPMainPageButton[ATTRIBUTES]); }
	});
	AddSteps(IMP_ATTRIBUTE_ENTRANCE, { [] { return Click(pImpButtonText[13]); } });
	AddSteps(IMP_ATTRIBUTE_PAGE, { [] {
		CheckBonusPoints(0, "with two specialties");
		return Click(pImpButtonText[11]);
	} });
	AddSteps(IMP_ATTRIBUTE_FINISH,   { [] { return Click(pImpButtonText[20]); } });
}


/** Jagged Alliance 2: personality, attributes, portrait, voice */
void StepsOfJaggedAlliance2()
{
	AddSteps(IMP_MAIN_PAGE, { [] { return MainPage(1, { PERSONALITY }); } });
	BeginAgainSteps(1, { PERSONALITY });
	AddSteps(IMP_MAIN_PAGE, { [] { return Click(giIMPMainPageButton[PERSONALITY]); } });
	AddSteps(IMP_PERSONALITY, { [] { return Click(pImpButtonText[1]); } });
	for (int question = 0; question != 16; ++question)
	{
		AddSteps(IMP_PERSONALITY_QUIZ, {
			[] { return Click("1"); },
			[] { return Click(pImpButtonText[8]); }
		});
	}
	AddSteps(IMP_PERSONALITY_FINISH, {
		[] { return Click(pImpButtonText[9]); },
		[] { return Click(pImpButtonText[24]); }
	});
	AddSteps(IMP_MAIN_PAGE, {
		[] { return MainPage(2, { ATTRIBUTES }); },
		[] { return Click(giIMPMainPageButton[ATTRIBUTES]); }
	});
	AddSteps(IMP_ATTRIBUTE_ENTRANCE, { [] { return Click(pImpButtonText[13]); } });
	AddSteps(IMP_ATTRIBUTE_PAGE,     { [] { return Click(pImpButtonText[11]); } });
	AddSteps(IMP_ATTRIBUTE_FINISH,   { [] { return Click(pImpButtonText[20]); } });
	AddSteps(IMP_MAIN_PAGE, { [] { return MainPage(3, { ATTRIBUTES, PORTRAIT }); } });
	BeginAgainAsksSteps(3, { ATTRIBUTES, PORTRAIT });
	AddSteps(IMP_MAIN_PAGE, { [] { return Click(giIMPMainPageButton[PORTRAIT]); } });
	AddSteps(IMP_PORTRAIT, { [] { return Click(pImpButtonText[11]); } });
	AddSteps(IMP_MAIN_PAGE, {
		[] { return MainPage(4, { ATTRIBUTES, PORTRAIT, VOICE }); },
		[] { return Click(giIMPMainPageButton[VOICE]); }
	});
	AddSteps(IMP_VOICE, { PickVoice });
}


/** The finish page, the confirmation and the hiring */
void FinishSteps()
{
	AddSteps(IMP_FINISH, { [] {
		CheckButtonRow(giIMPFinishButton, "finish page");
		gSlot = GetIMPSlotInProgress();
		Check(gSlot != NO_PROFILE, "there is a slot for the character");
		return Click(pImpButtonText[6]);
	} });
	AddSteps(IMP_CONFIRM, { [] {
		gBalance = LaptopSaveInfo.iCurrentBalance;
		return Click(pImpButtonText[16]);
	} });
}


UINT16 ItemIndex(char const* const name)
{
	return GCM->getItemByName(name)->getItemIndex();
}


bool Carries(SOLDIERTYPE const& s, char const* const name)
{
	UINT16 const item = ItemIndex(name);
	for (OBJECTTYPE const& o : s.inv)
	{
		if (o.usItem == item) return true;
	}
	return false;
}


/** The character on the team, as the rules of the campaign make it */
void CheckCharacter()
{
	bool const ub = UB::IsActive();
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(gSlot);
	Check(s != nullptr, "the character is on the team");
	MERCPROFILESTRUCT const& p = GetProfile(gSlot);
	INT8 const level = ub ? 4 : 1;
	Check(p.bExpLevel == level && s->bExpLevel == level, ST::format("the character starts at level {}, not {}", level, s->bExpLevel));

	// Voice 4 of the men in Unfinished Business, voice 1 in Jagged Alliance 2
	UINT8 const voice = ub ? 57 : 51;
	Check(p.ubVoiceId == voice, ST::format("the character speaks with voice {}, not {}", voice, p.ubVoiceId));

	UINT16 const hand = s->inv[HANDPOS].usItem;
	if (ub)
	{
		Check(hand == ItemIndex("CALICO_950"), ST::format("the character holds a Calico 950, not item {}", hand));
		for (OBJECTTYPE const& o : s->inv)
		{
			Check(o.usItem == NOTHING || !GCM->getItem(o.usItem)->isAmmo(), ST::format("the character carries no magazine, not item {}", o.usItem));
		}
		Check(UB::FeeOf(*s) == COST_OF_PROFILE, ST::format("the fee of the character is the profile, {}", COST_OF_PROFILE));
		// The new voice has battle sounds of its own only, the voices of Jagged Alliance 2 old ones too
		Check(GCM->doesGameResExists(BATTLESNDSDIR "/057_ok1.wav") && !GCM->doesGameResExists(BATTLESNDSDIR "/057_ok1_1.wav"),
			"the new voice has its battle sounds, no old ones");
		Check(GCM->doesGameResExists(BATTLESNDSDIR "/051_ok1_1.wav"), "the voices of Jagged Alliance 2 have old battle sounds");
	}
	else
	{
		// Somewhere in the inventory, the hand may hold a kit
		Check(Carries(*s, "MP5K") || Carries(*s, "BERETTA_93R"), "the character carries a gun of Jagged Alliance 2");
		Check(Carries(*s, "CLIP9_30") || Carries(*s, "CLIP9_15"), "the character carries magazines for it");
	}
	Check(gBalance - LaptopSaveInfo.iCurrentBalance == COST_OF_PROFILE, ST::format("the profile costs {}", COST_OF_PROFILE));
	// Without sound the game still looks for the files
	for (BattleSound const sound : { BATTLE_SOUND_OK1, BATTLE_SOUND_ATTN1, BATTLE_SOUND_HIT1, BATTLE_SOUND_LAUGH1 })
	{
		DoMercBattleSound(s, sound);
	}
}


/** The texts of the site come from imptxt25.edt in Unfinished Business */
void CheckTexts()
{
	EDTFile const texts(EDTFile::IMP_TEXTS);
	for (INT16 const record : { IMP_HOME_1, IMP_MAIN_1, IMP_MAIN_2, IMP_BEGIN_1, IMP_PERS_1, IMP_ATTRIB_1 })
	{
		Check(!texts.at(record).empty(), ST::format("the site has text {}", record));
	}
}

}


bool SelfTest::IMPStep()
{
	static enum { START, SITE, PROFILING, LEAVING, LOADED } phase = START;
	switch (phase)
	{
		case START:
			StartNewGame();
			CheckTexts();
			BeginSteps();
			if (UB::IsActive()) StepsOfUnfinishedBusiness(); else StepsOfJaggedAlliance2();
			FinishSteps();
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(SITE);
			return false;

		case SITE:
			if (!IsSettledIn(LAPTOP_SCREEN)) return false;
			GoToWebPage(IMP_BOOKMARK);
			SELFTEST_PHASE(PROFILING);
			return false;

		case PROFILING:
			// One step each time the site has settled after the one before
			if (!IsOnImpPage(gSteps[gStep].page)) return false;
			if (!gSteps[gStep].act()) return false;
			SLOGI("Self test: I.M.P. step {} done on page {}", gStep, gSteps[gStep].page);
			if (++gStep != gSteps.size()) return false;
			CheckCharacter();
			SELFTEST_PHASE(LEAVING);
			return false;

		case LEAVING:
			if (guiCurrentScreen == LAPTOP_SCREEN)
			{
				// The first key may only close the bookmarks
				if (IsSettledIn(LAPTOP_SCREEN)) PressKey(SDLK_ESCAPE);
				return false;
			}
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Check(SaveGame("imp", "imp"), "the game can be saved");
			LoadSavedGame("imp");
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LOADED);
			return false;

		case LOADED:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			CheckCharacter();
			return true;
	}
	return false;
}
