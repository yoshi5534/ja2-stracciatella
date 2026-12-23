#include "SelfTest_Tex.h"
#include "SelfTest_Complex.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_World.h"

#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Directories.h"
#include "Faces.h"
#include "Game_Clock.h"
#include "Game_Init.h"
#include "GameLoop.h"
#include "GameInstance.h"
#include "Handle_UI.h"
#include "HImage.h"
#include "History.h"
#include "Interface_Dialogue.h"
#include "JAScreens.h"
#include "Logger.h"
#include "Merc_Contract.h"
#include "NPC.h"
#include "NPCQuoteInfo.h"
#include "Overhead.h"
#include "Quests.h"
#include "ScreenIDs.h"
#include "Soldier_Ani.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Sound_Control.h"
#include "UB_Companions.h"
#include "UnfinishedBusiness.h"
#include "VObject.h"

#include <string_theory/format>

#include <algorithm>
#include <cstring>
#include <utility>
#include <vector>

using SelfTest::CharacterOnMap;
using SelfTest::Check;
using SelfTest::CheckCharacterOnMap;
using SelfTest::ClickTalkMenu;
using SelfTest::HeliCrashVideo;
using SelfTest::HireMercs;
using SelfTest::Land;
using SelfTest::SelectMerc;
using SelfTest::SkipLine;
using SelfTest::StartNewGame;
using SelfTest::TalkMenuWaits;

namespace
{

/** The player's own character of HireMercs() in Unfinished Business, a merc
 * of A.I.M. in Jagged Alliance 2 */
constexpr ProfileID FIRST_MERC = SelfTest::NUM_HIRED - 1;
/** A merc of A.I.M., without the quotes of Unfinished Business */
constexpr ProfileID AIM_MERC = 0;
/** Frames to wait for the talk menu */
constexpr int TALK_FRAMES = 1000;
/** The entries of the talk menu for the friendly approach and for recruiting */
constexpr unsigned TALK_MENU_FRIENDLY = 1;
constexpr unsigned TALK_MENU_RECRUIT = 5;
/** Slay has the slot of Tex in Jagged Alliance 2 */
static_assert(SLAY == UB::TEX);
/** Betty, in the profile slot of Darrel in Jagged Alliance 2 */
constexpr ProfileID BETTY = 73;
static_assert(DARREL == BETTY);
/** Betty's record that brings Tex out of her toilet */
constexpr UINT8 BETTYS_TEX_INTRO = 11;
/** Where Tex stands next to Betty to introduce himself */
constexpr INT16 TEX_INTRO_GRIDNO = 13374;
/** Frames to wait for Tex to come out of the toilet and introduce himself */
constexpr int INTRO_FRAMES = 5000;
/** The sound of action 307 */
constexpr char TOILET_SOUND[] = "sounds/toiletflush.wav";

SGPSector const I9(9, 9);
SGPSector const I10(10, 9);


std::vector<std::pair<UINT8, UINT16>> gQuotes;
bool gToiletFlushed = false;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}

void RecordSample(char const* const file)
{
	if (ST::string(file).to_lower() == TOILET_SOUND) gToiletFlushed = true;
}


/** The quotes of Betty and Tex, in order */
std::vector<std::pair<UINT8, UINT16>> QuotesOfBettyAndTex()
{
	std::vector<std::pair<UINT8, UINT16>> quotes;
	for (auto const& q : gQuotes)
	{
		if (q.first == BETTY || q.first == UB::TEX) quotes.push_back(q);
	}
	return quotes;
}


ST::string Describe(std::vector<std::pair<UINT8, UINT16>> const& quotes)
{
	ST::string s;
	for (auto const& [character, quote] : quotes) s += ST::format(" {}:{}", character, quote);
	return s.empty() ? ST::string(" none") : s;
}


/** The mercs who have said the quote, in the order they were queued */
std::vector<UINT8> Speakers(UINT16 const quote)
{
	std::vector<UINT8> speakers;
	for (auto const& [character, q] : gQuotes)
	{
		if (q == quote) speakers.push_back(character);
	}
	return speakers;
}


ST::string Describe(std::vector<UINT8> const& profiles)
{
	ST::string s;
	for (UINT8 const p : profiles) s += ST::format(" {}", p);
	return s.empty() ? ST::string(" nobody") : s;
}


/** The character dies the way the game lets everybody die who has no life left */
void Kill(SOLDIERTYPE& s)
{
	s.bLife = 0;
	BOOLEAN made_corpse;
	HandleSoldierDeath(&s, &made_corpse);
	Check(s.uiStatusFlags & SOLDIER_DEAD, ST::format("character {} is dead", s.ubProfile));
}


int TimesOnTeam(UINT8 const profile)
{
	int n = 0;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->ubProfile == profile) ++n;
	}
	return n;
}


/** Do the two pictures have the same images, pixel by pixel? */
bool SamePicture(SGPVObject const& a, SGPVObject const& b)
{
	if (a.SubregionCount() != b.SubregionCount()) return false;
	for (UINT16 i = 0; i != a.SubregionCount(); ++i)
	{
		ETRLEObject const& ea = a.SubregionProperties(i);
		ETRLEObject const& eb = b.SubregionProperties(i);
		if (ea.uiDataLength != eb.uiDataLength || ea.usWidth != eb.usWidth || ea.usHeight != eb.usHeight) return false;
		if (std::memcmp(a.PixData(ea), b.PixData(eb), ea.uiDataLength) != 0) return false;
	}
	return true;
}


/** The big face of the character, as the talk menu shows it, has the
 * picture of the file and its eyes and mouth at the given places, but not
 * the picture of the other file, if one is given */
void CheckBigFace(UINT8 const profile, ST::string const& file, ST::string const& other_file,
	UB::FacePoint const eyes, UB::FacePoint const mouth, ST::string const& who)
{
	FACETYPE& f = InitFace(profile, nullptr, FACE_BIGFACE);
	SetAutoFaceActive(FACE_AUTO_DISPLAY_BUFFER, FACE_AUTO_RESTORE_BUFFER, f, 0, 0);
	SGPVObject* const picture = AddVideoObjectFromFile(file);
	SGPVObject* const other   = other_file.empty() ? nullptr : AddVideoObjectFromFile(other_file);
	bool const same_picture  = SamePicture(*f.uiVideoObject, *picture);
	bool const other_picture = other && SamePicture(*f.uiVideoObject, *other);
	UB::FacePoint const face_eyes{ f.usEyesOffsetX, f.usEyesOffsetY };
	UB::FacePoint const face_mouth{ f.usMouthOffsetX, f.usMouthOffsetY };
	if (other) DeleteVideoObject(other);
	DeleteVideoObject(picture);
	DeleteFace(&f);
	Check(same_picture && !other_picture, ST::format("the big face of {} is {}, not {}", who, file, other_file));
	Check(face_eyes.x == eyes.x && face_eyes.y == eyes.y && face_mouth.x == mouth.x && face_mouth.y == mouth.y,
		ST::format("the big face of {} has the eyes at {}/{} and the mouth at {}/{}, not {}/{} and {}/{}", who,
			eyes.x, eyes.y, mouth.x, mouth.y, face_eyes.x, face_eyes.y, face_mouth.x, face_mouth.y));
}


/** Talk to Betty in a friendly way, which can bring her record 11, while Tex
 * is not there to introduce himself (`why`): she leaves out the record and
 * the user interface stays usable. Called once per frame, returns true at
 * the end. */
bool TalkToBettyWithoutTex(ST::string const& why)
{
	static enum { OPEN, MENU, ANSWER } phase = OPEN;
	static int frames = 0;
	switch (phase)
	{
		case OPEN:
		{
			if (!DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
			SOLDIERTYPE* const betty = CharacterOnMap(BETTY);
			Check(betty != nullptr, "Betty is in her shop to talk to " + why);
			Check(CheckFact(FACT_TEX_IS_IN_GAME_AND_ALIVE_IN_STORE, 0), "fact 402 stays " + why);
			SelectSoldier(FindSoldierByProfileIDOnPlayerTeam(FIRST_MERC), SELSOLDIER_FORCE_RESELECT);
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			InitiateConversation(betty, GetSelectedMan(), NPC_INITIAL_QUOTE);
			frames = 0;
			phase = MENU;
			return false;
		}

		case MENU:
			if (!TalkMenuWaits())
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, "the talk menu of Betty waits for the player " + why);
				return false;
			}
			ClickTalkMenu(TALK_MENU_FRIENDLY);
			frames = 0;
			phase = ANSWER;
			return false;

		case ANSWER:
			// Talked to twice on a day, Betty answers and closes her menu
			if (!TalkMenuWaits() && (gfInTalkPanel || !DialogueQueueIsEmptyAndNobodyIsTalking()))
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, ST::format("Betty answers the friendly approach {} (conversation {}, said:{})",
					why, (gTacticalStatus.uiFlags & ENGAGED_IN_CONV) != 0, Describe(QuotesOfBettyAndTex())));
				return false;
			}
			gOnCharacterDialogue = nullptr;
			Check(!HasNpcSaidQuoteBefore(BETTY, BETTYS_TEX_INTRO), "Betty leaves out her record 11 " + why);
			Check(std::find(gQuotes.begin(), gQuotes.end(), std::make_pair(BETTY, static_cast<UINT16>(35))) == gQuotes.end(),
				"Betty does not say quote 35 " + why);
			if (gfInTalkPanel) DeleteTalkingMenu();
			Check((gTacticalStatus.uiFlags & ENGAGED_IN_CONV) == 0 && gCurrentUIMode != LOCKUI_MODE,
				"the user interface is usable after the talk with Betty " + why);
			phase = OPEN;
			return true;
	}
	return false;
}


/** A new game with the player's own character and the merc of A.I.M. that
 * SelfTest::Entry moves, on its way to the map */
void StartGame(bool const another)
{
	// As the main menu starts a new game from a game in progress
	if (another) ReStartingGame();
	StartNewGame();
	HireMercs(FIRST_MERC, FIRST_MERC + 1);
	HireMercs(AIM_MERC, AIM_MERC + 1);
	SetPendingNewScreen(MAP_SCREEN);
}


/** With Unfinished Business, in three new games. Called once per frame,
 * returns true at the end. */
bool UBTexStep()
{
	static enum {
		START, LAND, SELECT,
		DYING_ENTER, DYING_BETTY, DEAD_BETTY,
		RECRUITED_ENTER, RECRUITED_BETTY,
		INTRO_ENTER, BETTY_MENU, INTRO, TALK, MENU, RECRUITING
	} phase = START;
	static enum { DYING, RECRUITED_FIRST, INTRODUCED } game = DYING;
	static SelfTest::Visit visit;
	static int frames = 0;
	static INT8 trait2 = NO_SKILLTRAIT;
	switch (phase)
	{
		case START:
			StartGame(game != DYING);
			phase = LAND;
			return false;

		case LAND:
			if (!Land(HeliCrashVideo::Broken, 2)) return false;
			frames = 0;
			phase = SELECT;
			return false;

		case SELECT:
			if (!SelectMerc(FIRST_MERC, frames)) return false;
			phase = game == DYING ? DYING_ENTER : game == RECRUITED_FIRST ? RECRUITED_ENTER : INTRO_ENTER;
			return false;

		case DYING_ENTER:
		{
			if (!visit.Step(I10, I9)) return false;
			CheckCharacterOnMap(UB::TEX, "Tex");
			// Tex lies dying, too hurt to come out of the toilet
			CharacterOnMap(UB::TEX)->bLife = OKLIFE - 1;
			phase = DYING_BETTY;
			return false;
		}

		case DYING_BETTY:
			if (!TalkToBettyWithoutTex("while Tex lies dying")) return false;
			Kill(*CharacterOnMap(UB::TEX));
			phase = DEAD_BETTY;
			return false;

		case DEAD_BETTY:
			if (!TalkToBettyWithoutTex("after Tex has died")) return false;
			game = RECRUITED_FIRST;
			phase = START;
			return false;

		case RECRUITED_ENTER:
			if (!visit.Step(I10, I9)) return false;
			CheckCharacterOnMap(UB::TEX, "Tex, in the second game");
			// The player recruits Tex before Betty has introduced him
			Check(RecruitRPC(UB::TEX) && TimesOnTeam(UB::TEX) == 1, "Tex is recruited");
			Check(GetProfile(UB::TEX).bSkillTrait2 == CAMOUFLAGED && UB::HasCamouflagedFace(UB::TEX),
				"Tex wears his camouflage when he joins without action 309");
			// The greetings, which the test recruit checks
			EmptyDialogueQueue();
			phase = RECRUITED_BETTY;
			return false;

		case RECRUITED_BETTY:
			if (!TalkToBettyWithoutTex("after Tex has joined the team")) return false;
			game = INTRODUCED;
			phase = START;
			return false;

		case INTRO_ENTER:
		{
			if (!visit.Step(I10, I9)) return false;
			CheckCharacterOnMap(UB::TEX, "Tex before his introduction");
			Check(GetProfile(UB::TEX).ubLastDateSpokenTo == 0, "nobody has talked to Tex yet");
			SOLDIERTYPE* const betty = CharacterOnMap(BETTY);
			Check(betty != nullptr, "Betty is in her shop");
			SelectSoldier(FindSoldierByProfileIDOnPlayerTeam(FIRST_MERC), SELSOLDIER_FORCE_RESELECT);
			gQuotes.clear();
			gToiletFlushed = false;
			gOnCharacterDialogue = RecordQuote;
			gOnSampleFromFile = RecordSample;
			InitiateConversation(betty, GetSelectedMan(), NPC_INITIAL_QUOTE);
			frames = 0;
			phase = BETTY_MENU;
			return false;
		}

		case BETTY_MENU:
			if (!TalkMenuWaits())
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, "the talk menu of Betty waits for the player");
				return false;
			}
			// After her first words
			gQuotes.clear();
			ClickTalkMenu(TALK_MENU_FRIENDLY);
			frames = 0;
			phase = INTRO;
			return false;

		case INTRO:
		{
			// Betty's records 11-13 and Tex's 7-9
			std::vector<std::pair<UINT8, UINT16>> const expected = {
				{ BETTY, 35 }, { UB::TEX, 13 }, { BETTY, 36 }, { UB::TEX, 14 }, { BETTY, 37 } };
			std::vector<std::pair<UINT8, UINT16>> const quotes = QuotesOfBettyAndTex();
			bool const conversation = (gTacticalStatus.uiFlags & ENGAGED_IN_CONV) != 0;
			if (quotes.size() < expected.size() || gfInTalkPanel || conversation || !DialogueQueueIsEmptyAndNobodyIsTalking())
			{
				SkipLine();
				Check(++frames < INTRO_FRAMES, ST::format("Betty and Tex finish the introduction, said so far:{} (menu {}, conversation {})",
					Describe(quotes), gfInTalkPanel, conversation));
				return false;
			}
			gOnCharacterDialogue = nullptr;
			gOnSampleFromFile = nullptr;
			Check(quotes == expected, ST::format("Betty and Tex say{}, not{}", Describe(expected), Describe(quotes)));
			Check(gToiletFlushed, "Tex flushes the toilet before he comes out (action 307)");
			Check(GCM->doesGameResExists(TOILET_SOUND), ST::format("the data have the sound {}", TOILET_SOUND));
			SOLDIERTYPE const* const tex = CharacterOnMap(UB::TEX);
			Check(tex && tex->sGridNo == TEX_INTRO_GRIDNO, ST::format("Tex has come to {} next to Betty", TEX_INTRO_GRIDNO));
			Check(GetProfile(UB::TEX).ubLastDateSpokenTo == GetWorldDay(), "introducing himself counts as talking to Tex today (action 308)");
			Check(gCurrentUIMode != LOCKUI_MODE, "the user interface is usable after the introduction");
			phase = TALK;
			return false;
		}

		case TALK:
		{
			// As buying a video of Tex in Betty's trade screen does, which
			// the test dealers checks; this test does not buy one
			SetFactTrue(FACT_PLAYER_BOUGHT_A_TEX_VIDEO_FROM_BETTY);
			trait2 = GetProfile(UB::TEX).bSkillTrait2;
			SLOGI("Self test: the data give Tex {} as his second trait", trait2);
			Check(trait2 != CAMOUFLAGED && !UB::HasCamouflagedFace(UB::TEX), "Tex has no camouflage before he joins");
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			InitiateConversation(CharacterOnMap(UB::TEX), GetSelectedMan(), NPC_INITIAL_QUOTE);
			frames = 0;
			phase = MENU;
			return false;
		}

		case MENU:
			if (!TalkMenuWaits())
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, "the talk menu of Tex waits for the player");
				return false;
			}
			ClickTalkMenu(TALK_MENU_RECRUIT);
			frames = 0;
			phase = RECRUITING;
			return false;

		case RECRUITING:
		{
			// The player skips Tex's lines and the greetings, and closes his
			// talk menu once he has joined
			bool const joined = FindSoldierByProfileIDOnPlayerTeam(UB::TEX) != nullptr;
			if (joined && TalkMenuWaits()) DeleteTalkingMenu();
			if (!joined || gfInTalkPanel || !DialogueQueueIsEmptyAndNobodyIsTalking())
			{
				SkipLine();
				if (!gfInTalkPanel && gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
				Check(++frames < INTRO_FRAMES, ST::format("Tex joins the team and the greetings end (joined {}, menu {})", joined, gfInTalkPanel));
				return false;
			}
			gOnCharacterDialogue = nullptr;
			Check(TimesOnTeam(UB::TEX) == 1, ST::format("Tex is on the team once, not {} times", TimesOnTeam(UB::TEX)));
			Check(std::find(gQuotes.begin(), gQuotes.end(), std::make_pair(UB::TEX, static_cast<UINT16>(20))) != gQuotes.end(),
				"Tex agrees with quote 20 (record 15)");
			SOLDIERTYPE* const tex = FindSoldierByProfileIDOnPlayerTeam(UB::TEX);
			Check(tex->bCamo == 100, ST::format("Tex wears his camouflage, 100, not {}", tex->bCamo));
			Check(GetProfile(UB::TEX).bSkillTrait2 == CAMOUFLAGED, ST::format("Tex has the camouflage as his second trait, not {}", GetProfile(UB::TEX).bSkillTrait2));
			Check(UB::HasCamouflagedFace(UB::TEX), "Tex has the face with camouflage");
			CheckBigFace(UB::TEX, UB::TEX_CAMO_FACE, ST::format(FACESDIR "/b{02d}.sti", GetProfile(UB::TEX).ubFaceIndex),
				UB::TEX_CAMO_EYES, UB::TEX_CAMO_MOUTH, "Tex in camouflage");
			std::vector<UINT8> const greeting = { FIRST_MERC, UB::TEX };
			Check(Speakers(QUOTE_DEATH_RATE_RENEWAL) == greeting, ST::format("on recruiting Tex, quote {} comes from{}, not from{}",
				QUOTE_DEATH_RATE_RENEWAL, Describe(greeting), Describe(Speakers(QUOTE_DEATH_RATE_RENEWAL))));
			Check((gTacticalStatus.uiFlags & ENGAGED_IN_CONV) == 0 && gCurrentUIMode != LOCKUI_MODE,
				"the user interface is usable after Tex has joined");

			// The player lets Tex go
			tex->ubLeaveHistoryCode = HISTORY_MERC_FIRED;
			StrategicRemoveMerc(*tex);
			Check(TimesOnTeam(UB::TEX) == 0, "Tex has left the team");
			Check(GetProfile(UB::TEX).bSkillTrait2 == trait2, ST::format("Tex has his second trait {} back, not {}", trait2, GetProfile(UB::TEX).bSkillTrait2));
			Check(!UB::HasCamouflagedFace(UB::TEX), "Tex has his face without camouflage back");
			return true;
		}
	}
	return false;
}


/** Without Unfinished Business: Darrel and Slay. Called once per frame,
 * returns true at the end. */
bool JA2TexStep()
{
	static enum { START, LAND, SELECT } phase = START;
	static int frames = 0;
	switch (phase)
	{
		case START:
			StartGame(false);
			phase = LAND;
			return false;

		case LAND:
			if (!Land(HeliCrashVideo::Broken, 2)) return false;
			frames = 0;
			phase = SELECT;
			return false;

		case SELECT:
		{
			if (!SelectMerc(FIRST_MERC, frames)) return false;

			// Darrel's record 11, which has Betty's number, can come without
			// Slay around: Unfinished Business does not judge the records of
			// Jagged Alliance 2
			Check(FindSoldierByProfileID(SLAY) == nullptr, "Slay is not in the loaded sector");
			for (UINT8 r = 0; r != NUM_NPC_QUOTE_RECORDS; ++r)
			{
				if (r != BETTYS_TEX_INTRO) SetQuoteRecordAsUsed(DARREL, r);
			}
			Check(NPCHasUnusedRecordWithGivenApproach(DARREL, TRIGGER_NPC), "Darrel's record 11 can come in Jagged Alliance 2");

			MERCPROFILESTRUCT const& slay = GetProfile(SLAY);
			INT8 const slay_trait2 = slay.bSkillTrait2;
			SelfTest::AddDealer(SLAY);
			Check(RecruitRPC(SLAY) && TimesOnTeam(SLAY) == 1, "Slay is recruited");
			Check(slay.bSkillTrait2 == slay_trait2, ST::format("Slay keeps his second trait {}, not {}", slay_trait2, slay.bSkillTrait2));
			CheckBigFace(SLAY, ST::format(FACESDIR "/b{02d}.sti", slay.ubFaceIndex), ST::string(),
				{ slay.usEyesX, slay.usEyesY }, { slay.usMouthX, slay.usMouthY }, "Slay");
			return true;
		}
	}
	return false;
}

}


bool SelfTest::TexStep()
{
	return UB::IsActive() ? UBTexStep() : JA2TexStep();
}
