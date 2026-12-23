#include "SelfTest_Recruit.h"
#include "SelfTest_Complex.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_World.h"

#include "Auto_Resolve.h"
#include "Campaign_Types.h"
#include "Dialogue_Control.h"
#include "Directories.h"
#include "Faces.h"
#include "Game_Clock.h"
#include "Game_Init.h"
#include "GameScreen.h"
#include "Handle_UI.h"
#include "HImage.h"
#include "History.h"
#include "Interface_Dialogue.h"
#include "JAScreens.h"
#include "Logger.h"
#include "GameLoop.h"
#include "Merc_Contract.h"
#include "Merc_Hiring.h"
#include "NPC.h"
#include "NPCQuoteInfo.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Ani.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Sound_Control.h"
#include "Squads.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "UB_Companions.h"
#include "UnfinishedBusiness.h"
#include "VObject.h"

#include <string_theory/format>

#include <algorithm>
#include <cstring>
#include <utility>
#include <vector>

using SelfTest::Check;
using SelfTest::ClickTalkMenu;
using SelfTest::HeliCrashVideo;
using SelfTest::HireMercs;
using SelfTest::IsSettledIn;
using SelfTest::Land;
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
/** Dimitri has the slot of Manuel in Jagged Alliance 2 */
static_assert(DIMITRI == UB::MANUEL);
/** Frames to wait in Jagged Alliance 2 for the helicopter to drop the squad */
constexpr int HELICOPTER_FRAMES = 2000;
/** Frames to wait in Jagged Alliance 2 for the helicopter to leave after
 * that, about 2600 */
constexpr int HELICOPTER_LEAVE_FRAMES = 5000;
/** The quotes of the recruiting in Unfinished Business */
constexpr UINT16 HIRE_QUOTES[] = { QUOTE_PRECEDENT_TO_REPEATING_ONESELF, QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS, QUOTE_DEATH_RATE_RENEWAL };


/** Frames to wait for the greetings, whose lines the test skips */
constexpr int GREETING_FRAMES = 1000;
/** Frames to wait for the talk menu */
constexpr int TALK_FRAMES = 1000;
/** The entry of the talk menu for the friendly approach */
constexpr unsigned TALK_MENU_FRIENDLY = 1;
/** The entry of the talk menu for recruiting */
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

SGPSector const H9(9, 8);
SGPSector const H10(10, 8);
SGPSector const I9(9, 9);
SGPSector const I10(10, 9);


std::vector<std::pair<UINT8, UINT16>> gQuotes;
/** The mercs whose faces have talked, in order */
std::vector<UINT8> gTalked;
bool gToiletFlushed = false;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}

void RecordSample(char const* const file)
{
	if (ST::string(file).to_lower() == "sounds/toiletflush.wav") gToiletFlushed = true;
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


bool HasSaidAnything(UINT8 const merc)
{
	return std::any_of(gQuotes.begin(), gQuotes.end(), [merc](auto const& q) { return q.first == merc; });
}


/** Hire a merc of M.E.R.C. who comes with the squad of a new game */
void HireForTheStart(ProfileID const id)
{
	MERCPROFILESTRUCT& p = GetProfile(id);
	p.bMercStatus           = MERC_OK;
	p.uiDayBecomesAvailable = 0;

	MERC_HIRE_STRUCT h{};
	h.ubProfileID               = id;
	h.sSector                   = g_merc_arrive_sector;
	h.iTotalContractLength      = 7;
	h.fCopyProfileItemsOver     = TRUE;
	h.uiTimeTillMercArrives     = GetMercArrivalTimeOfDay();
	h.ubInsertionCode           = INSERTION_CODE_ARRIVING_GAME;
	h.fUseLandingZoneForArrival = TRUE;
	h.bWhatKindOfMerc           = MERC_TYPE__MERC;
	Check(HireMerc(h) == MERC_HIRE_OK, ST::format("merc {} can be hired", id));
}


/** Recruit the character, who stands next to the selected merc, and record
 * the quotes that come with it */
void Recruit(ProfileID const id)
{
	SelfTest::AddDealer(id);
	gQuotes.clear();
	gOnCharacterDialogue = RecordQuote;
	Check(RecruitRPC(id) && FindSoldierByProfileIDOnPlayerTeam(id), ST::format("character {} is recruited", id));
	gOnCharacterDialogue = nullptr;
}


void CheckSpeakers(UINT16 const quote, std::vector<UINT8> const& expected, ST::string const& who)
{
	std::vector<UINT8> const speakers = Speakers(quote);
	Check(speakers == expected, ST::format("on recruiting {}, quote {} comes from{}, not from{}",
		who, quote, Describe(expected), Describe(speakers)));
}


/** Wait for the helicopter of Jagged Alliance 2 to drop the squad, then
 * select the first merc. Returns true once he is selected. */
bool SelectFirstMerc(int& frames)
{
	SOLDIERTYPE* const first = FindSoldierByProfileIDOnPlayerTeam(FIRST_MERC);
	Check(first != nullptr, "the first merc is on the team");
	SelectSoldier(first, SELSOLDIER_FORCE_RESELECT);
	if (GetSelectedMan() == first) return true;
	Check(++frames < HELICOPTER_FRAMES, ST::format("the first merc can be selected (in sector {})", first->bInSector));
	return false;
}


INT32 Placed()
{
	return g_gameStates.HasKey("ub.npc.placed") ? g_gameStates.Get<int32_t>("ub.npc.placed") : 0;
}


/** The character, alive in the loaded sector and not on the team */
SOLDIERTYPE* OnMap(UINT8 const profile)
{
	SOLDIERTYPE* const s = FindSoldierByProfileID(profile);
	return s && s->bInSector && s->bLife > 0 && s->bTeam != OUR_TEAM ? s : nullptr;
}


void CheckOnMap(UINT8 const profile, ST::string const& who)
{
	SGPSector const& sector = GetProfile(profile).sSector;
	Check(sector == gWorldSector, ST::format("{} has {} as his sector, not {}", who, gWorldSector.AsShortString(),
		sector.IsValid() ? sector.AsShortString() : ST::string("none")));
	Check(OnMap(profile) != nullptr, ST::format("{} stands in {}, alive and not on the team", who, gWorldSector.AsShortString()));
}


void CheckNotOnMap(UINT8 const profile, ST::string const& who)
{
	Check(OnMap(profile) == nullptr, ST::format("{} is not in {}", who, gWorldSector.AsShortString()));
}


void CheckPlaced(INT32 const expected)
{
	Check(Placed() == expected, ST::format("ub.npc.placed is {}, not {}", expected, Placed()));
}


/** The squad goes into the sector from the map, which has no enemies and no
 * bloodcats, which have nothing to do with the test */
class Visit
{
public:
	bool Step(SGPSector const& sector, SGPSector const& from)
	{
		if (!started)
		{
			EliminateAllEnemies(sector);
			SectorInfo[sector.AsByte()].bBloodCats = 0;
			started = true;
		}
		if (!entry.Step(sector, from)) return false;
		started = false;
		return true;
	}
private:
	SelfTest::Entry entry;
	bool started = false;
};


/** Talk to Manuel in a friendly way and leave him, without recruiting him.
 * Called once per frame, returns true at the end. */
bool TalkToManuel()
{
	static enum { OPEN, MENU, ANSWER } phase = OPEN;
	static int frames = 0;
	switch (phase)
	{
		case OPEN:
		{
			if (!DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
			SOLDIERTYPE* const manuel = OnMap(UB::MANUEL);
			Check(manuel != nullptr, "Manuel is there to talk to");
			Check(GetProfile(UB::MANUEL).ubLastDateSpokenTo == 0, "nobody has talked to Manuel yet");
			SelectSoldier(FindSoldierByProfileIDOnPlayerTeam(FIRST_MERC), SELSOLDIER_FORCE_RESELECT);
			InitiateConversation(manuel, GetSelectedMan(), NPC_INITIAL_QUOTE);
			frames = 0;
			phase = MENU;
			return false;
		}

		case MENU:
			if (!TalkMenuWaits())
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, "the talk menu of Manuel waits for the player");
				return false;
			}
			ClickTalkMenu(TALK_MENU_FRIENDLY);
			frames = 0;
			phase = ANSWER;
			return false;

		case ANSWER:
			if (!TalkMenuWaits())
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, "Manuel answers the friendly approach");
				return false;
			}
			DeleteTalkingMenu();
			Check(GetProfile(UB::MANUEL).ubLastDateSpokenTo != 0, "the player has talked to Manuel");
			Check(!FindSoldierByProfileIDOnPlayerTeam(UB::MANUEL), "Manuel is not recruited");
			phase = OPEN;
			return true;
	}
	return false;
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
			SOLDIERTYPE* const betty = OnMap(BETTY);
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
			if (!TalkMenuWaits())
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
			DeleteTalkingMenu();
			Check((gTacticalStatus.uiFlags & ENGAGED_IN_CONV) == 0 && gCurrentUIMode != LOCKUI_MODE,
				"the user interface is usable after the talk with Betty " + why);
			phase = OPEN;
			return true;
	}
	return false;
}


/** A new game after the one of the test before, with the first merc and the
 * merc of A.I.M., on its way to the map */
void StartAnotherGame()
{
	// As the main menu starts a new game from a game in progress
	ReStartingGame();
	StartNewGame();
	HireMercs(FIRST_MERC, FIRST_MERC + 1);
	HireMercs(AIM_MERC, AIM_MERC + 1);
	SetPendingNewScreen(MAP_SCREEN);
}


/** Load a saved game and go on in tactical, as the load screen does */
void Load(ST::string const& name)
{
	LoadSavedGame(name);
	UnPauseGame();
	EnterTacticalScreen();
}


/** The second part with Unfinished Business: where Manuel and Tex come.
 * Called once per frame, returns true at the end. */
bool UBPlacesStep()
{
	static enum {
		START_A, LAND_A, SELECT_A, A_H10, A_TALK, A_I9, A_H10_AGAIN, A_I10, A_BETTY,
		START_B, LAND_B, SELECT_B, B_I9, B_H10, B_LOADED, B_I10, B_BETTY
	} phase = START_A;
	static Visit visit;
	static int frames = 0;
	switch (phase)
	{
		case START_A:
		case START_B:
			StartAnotherGame();
			phase = phase == START_A ? LAND_A : LAND_B;
			return false;

		case LAND_A:
		case LAND_B:
			if (!Land(HeliCrashVideo::Broken, 2)) return false;
			CheckPlaced(0);
			Check(CheckFact(FACT_TEX_IS_IN_GAME_AND_ALIVE_IN_STORE, 0), "Tex is in Betty's store (fact 402)");
			frames = 0;
			phase = phase == LAND_A ? SELECT_A : SELECT_B;
			return false;

		case SELECT_A:
		case SELECT_B:
			if (!SelectFirstMerc(frames)) return false;
			phase = phase == SELECT_A ? A_H10 : B_I9;
			return false;

		case A_H10:
			if (!visit.Step(H10, H9)) return false;
			CheckOnMap(UB::MANUEL, "Manuel, H10 first");
			CheckPlaced(UB::PLACED_MANUEL);
			phase = A_TALK;
			return false;

		case A_TALK:
			if (!TalkToManuel()) return false;
			phase = A_I9;
			return false;

		case A_I9:
			if (!visit.Step(I9, H9)) return false;
			Check(!GetProfile(UB::MANUEL).sSector.IsValid(), "Manuel has left the map after the talk");
			CheckNotOnMap(UB::MANUEL, "Manuel, who came to H10");
			CheckPlaced(UB::PLACED_MANUEL);
			phase = A_H10_AGAIN;
			return false;

		case A_H10_AGAIN:
			if (!visit.Step(H10, H9)) return false;
			CheckNotOnMap(UB::MANUEL, "Manuel, who has left the map");
			phase = A_I10;
			return false;

		case A_I10:
			if (!visit.Step(I10, I9)) return false;
		{
			CheckOnMap(UB::TEX, "Tex");
			CheckPlaced(UB::PLACED_MANUEL | UB::PLACED_TEX);
			// Tex dies before he has introduced himself
			SOLDIERTYPE* const tex = OnMap(UB::TEX);
			Kill(*tex);
			phase = A_BETTY;
			return false;
		}

		case A_BETTY:
			if (!TalkToBettyWithoutTex("after Tex has died")) return false;
			phase = START_B;
			return false;

		case B_I9:
			if (!visit.Step(I9, H9)) return false;
			CheckOnMap(UB::MANUEL, "Manuel, I9 first");
			CheckPlaced(UB::PLACED_MANUEL);
			phase = B_H10;
			return false;

		case B_H10:
			if (!visit.Step(H10, H9)) return false;
			CheckNotOnMap(UB::MANUEL, "Manuel, who came to I9");
			Check(GetProfile(UB::MANUEL).sSector == I9, "Manuel stays in I9");
			// As a save of a game in H10 that has never put Manuel there:
			// loading it puts nobody on the map. The world of a saved game
			// is loaded before its profiles and states, which would undo a
			// wrong placement anyway, so this guards the outcome only.
			g_gameStates.Set("ub.npc.placed", static_cast<int32_t>(0));
			GetProfile(UB::MANUEL).sSector = SGPSector();
			Check(SaveGame("recruit", "recruit"), "the game can be saved in H10");
			Load("recruit");
			phase = B_LOADED;
			return false;

		case B_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gWorldSector == H10, "the game is loaded in H10");
			CheckPlaced(0);
			Check(!GetProfile(UB::MANUEL).sSector.IsValid(), "loading a game puts Manuel nowhere");
			CheckNotOnMap(UB::MANUEL, "Manuel, after loading");
			phase = B_I10;
			return false;

		case B_I10:
			if (!visit.Step(I10, H10)) return false;
			CheckOnMap(UB::TEX, "Tex, in game B");
			// The player recruits Tex before Betty has introduced him
			Check(RecruitRPC(UB::TEX) && TimesOnTeam(UB::TEX) == 1, "Tex is recruited");
			Check(GetProfile(UB::TEX).bSkillTrait2 == CAMOUFLAGED && UB::HasCamouflagedFace(UB::TEX),
				"Tex wears his camouflage when he joins without action 309");
			// The greetings, which recruit checks above
			EmptyDialogueQueue();
			phase = B_BETTY;
			return false;

		case B_BETTY:
			if (!TalkToBettyWithoutTex("after Tex has joined the team")) return false;
			return true;
	}
	return false;
}


/** The third part with Unfinished Business: in a new game Betty introduces
 * Tex, who comes out of her toilet, joins in his camouflage and takes it
 * off when he leaves the team. Called once per frame, returns true at the
 * end. */
bool UBTexStep()
{
	static enum { START, LAND, SELECT, ENTER, BETTY_MENU, INTRO, TALK, MENU, RECRUITING } phase = START;
	static Visit visit;
	static int frames = 0;
	static INT8 trait2 = NO_SKILLTRAIT;
	switch (phase)
	{
		case START:
			StartAnotherGame();
			phase = LAND;
			return false;

		case LAND:
			if (!Land(HeliCrashVideo::Broken, 2)) return false;
			frames = 0;
			phase = SELECT;
			return false;

		case SELECT:
			if (!SelectFirstMerc(frames)) return false;
			phase = ENTER;
			return false;

		case ENTER:
		{
			if (!visit.Step(I10, I9)) return false;
			CheckOnMap(UB::TEX, "Tex before his introduction");
			Check(GetProfile(UB::TEX).ubLastDateSpokenTo == 0, "nobody has talked to Tex yet");
			SOLDIERTYPE* const betty = OnMap(BETTY);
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
			SOLDIERTYPE const* const tex = OnMap(UB::TEX);
			Check(tex && tex->sGridNo == TEX_INTRO_GRIDNO, ST::format("Tex has come to {} next to Betty", TEX_INTRO_GRIDNO));
			Check(GetProfile(UB::TEX).ubLastDateSpokenTo == GetWorldDay(), "introducing himself counts as talking to Tex today (action 308)");
			Check(gCurrentUIMode != LOCKUI_MODE, "the user interface is usable after the introduction");
			phase = TALK;
			return false;
		}

		case TALK:
		{
			// As buying a video of Tex in Betty's trade screen does, which
			// the test dealers checks
			SetFactTrue(FACT_PLAYER_BOUGHT_A_TEX_VIDEO_FROM_BETTY);
			trait2 = GetProfile(UB::TEX).bSkillTrait2;
			SLOGI("Self test: the data give Tex {} as his second trait", trait2);
			Check(trait2 != CAMOUFLAGED && !UB::HasCamouflagedFace(UB::TEX), "Tex has no camouflage before he joins");
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			InitiateConversation(OnMap(UB::TEX), GetSelectedMan(), NPC_INITIAL_QUOTE);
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
			CheckSpeakers(QUOTE_DEATH_RATE_RENEWAL, { FIRST_MERC, UB::TEX }, "Tex after his introduction");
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


/** Before the recruiting in Jagged Alliance 2: H10, I9 and I10 leave
 * Dimitri and Slay where they are. Called once per frame, returns true at
 * the end. */
bool JA2PlacesStep()
{
	static enum { START, H10_VISIT, I9_VISIT, I10_VISIT } phase = START;
	static Visit visit;
	static int frames = 0;
	static SGPSector dimitri, slay;
	auto const check_unchanged = [](ST::string const& where)
	{
		Check(GetProfile(DIMITRI).sSector == dimitri, "Dimitri keeps his sector in " + where);
		Check(GetProfile(SLAY).sSector == slay, "Slay keeps his sector in " + where);
		Check(!g_gameStates.HasKey("ub.npc.placed"), "Jagged Alliance 2 has no ub.npc.placed");
	};
	switch (phase)
	{
		case START:
			// The helicopter leaves, which ends the pause of its drop
			if (PauseStateLocked() || GamePaused())
			{
				Check(++frames < HELICOPTER_LEAVE_FRAMES, "the helicopter has dropped the squad and left");
				return false;
			}
			dimitri = GetProfile(DIMITRI).sSector;
			slay    = GetProfile(SLAY).sSector;
			phase = H10_VISIT;
			return false;

		case H10_VISIT:
			if (!visit.Step(H10, H9)) return false;
			check_unchanged("H10");
			phase = I9_VISIT;
			return false;

		case I9_VISIT:
			if (!visit.Step(I9, H9)) return false;
			check_unchanged("I9");
			phase = I10_VISIT;
			return false;

		case I10_VISIT:
			if (!visit.Step(I10, I9)) return false;
			check_unchanged("I10");
			return true;
	}
	return false;
}

}


bool SelfTest::RecruitStep()
{
	static enum { START, LAND, SELECT, GREETINGS, PLACES, TEX_PART, JA2_RECRUIT } phase = START;
	static int frames = 0;
	bool const ub = UB::IsActive();
	switch (phase)
	{
		case START:
			StartNewGame();
			// The order of the team: the player's own character, the merc of
			// A.I.M., Gaston, Stogie
			HireMercs(FIRST_MERC, FIRST_MERC + 1);
			HireMercs(AIM_MERC, AIM_MERC + 1);
			if (ub)
			{
				HireForTheStart(UB::GASTON);
				HireForTheStart(UB::STOGIE);
			}
			SetPendingNewScreen(MAP_SCREEN);
			phase = LAND;
			return false;

		case LAND:
			if (!Land(HeliCrashVideo::Broken, ub ? 4 : 2)) return false;
			phase = SELECT;
			return false;

		case SELECT:
		{
			// Without Unfinished Business the merc can be selected once he
			// stands after the helicopter has dropped him
			if (!SelectFirstMerc(frames)) return false;
			if (!ub)
			{
				phase = PLACES;
				return false;
			}

			Recruit(UB::MANUEL);
			CheckSpeakers(QUOTE_PRECEDENT_TO_REPEATING_ONESELF, { FIRST_MERC, UB::STOGIE, UB::GASTON, UB::MANUEL }, "Manuel");
			Check(!HasSaidAnything(AIM_MERC), "the merc of A.I.M. says nothing on recruiting Manuel");

			// Gaston is somewhere else now, in a squad of his own: Tex joins
			// the current squad, which brings its members to his sector
			SOLDIERTYPE* const gaston = FindSoldierByProfileIDOnPlayerTeam(UB::GASTON);
			Check(gaston != nullptr, "Gaston is on the team");
			Check(AddCharacterToUniqueSquad(gaston) != -1, "Gaston gets a squad of his own");
			Check(gaston->bAssignment != CurrentSquad(), "Gaston is not in the current squad");
			// Only Gaston's own sector, which QualifiedMercsInSector() looks
			// at; his squad and its group stay in the loaded sector, so that
			// nothing else moves before the sector is put back
			SGPSector const sector = gaston->sSector;
			gaston->sSector = SGPSector(1, 1, 0);
			Recruit(UB::TEX);
			Check(gaston->sSector != gWorldSector, "Gaston has stayed out of the loaded sector");
			gaston->sSector = sector;
			CheckSpeakers(QUOTE_DEATH_RATE_RENEWAL, { FIRST_MERC, UB::STOGIE, UB::MANUEL, UB::TEX }, "Tex without Gaston in the sector");
			Check(!HasSaidAnything(AIM_MERC), "the merc of A.I.M. says nothing on recruiting Tex");
			Check(!HasSaidAnything(UB::GASTON), "Gaston, elsewhere, says nothing on recruiting Tex");

			// Gaston is back, the recruited greet the next one
			Recruit(UB::BIGGENS);
			CheckSpeakers(QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS, { FIRST_MERC, UB::STOGIE, UB::MANUEL, UB::TEX, UB::GASTON, UB::BIGGENS }, "Biggens");
			gTalked.clear();
			frames = 0;
			phase = GREETINGS;
			return false;
		}

		case GREETINGS:
		{
			// The greetings play one after the other and leave the game
			// usable, the test skips each line as a player can
			Check((gTacticalStatus.uiFlags & ENGAGED_IN_CONV) == 0 && gCurrentUIMode != LOCKUI_MODE,
				"the greetings do not lock the user interface");
			if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking)
			{
				UINT8 const talking = gpCurrentTalkingFace->ubCharacterNum;
				if (gTalked.empty() || gTalked.back() != talking) gTalked.push_back(talking);
				InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
			}
			if (!DialogueQueueIsEmptyAndNobodyIsTalking())
			{
				Check(++frames < GREETING_FRAMES, ST::format("the greetings are over within {} frames, talked so far:{}", GREETING_FRAMES, Describe(gTalked)));
				return false;
			}
			// The greetings to Manuel, Tex and Biggens, as they were queued
			std::vector<UINT8> const expected = {
				FIRST_MERC, UB::STOGIE, UB::GASTON, UB::MANUEL,
				FIRST_MERC, UB::STOGIE, UB::MANUEL, UB::TEX,
				FIRST_MERC, UB::STOGIE, UB::MANUEL, UB::TEX, UB::GASTON, UB::BIGGENS };
			Check(gTalked == expected, ST::format("the greetings are spoken by{}, not by{}", Describe(expected), Describe(gTalked)));
			Check(guiCurrentScreen == GAME_SCREEN, "the tactical screen stays after the greetings");
			phase = PLACES;
			return false;
		}

		case PLACES:
			if (ub)
			{
				if (!UBPlacesStep()) return false;
				phase = TEX_PART;
				return false;
			}
			if (!JA2PlacesStep()) return false;
			frames = 0;
			phase = JA2_RECRUIT;
			return false;

		case TEX_PART:
			return UBTexStep();

		case JA2_RECRUIT:
		{
			if (!SelectFirstMerc(frames)) return false;
			Recruit(DIMITRI);
			for (UINT16 const q : HIRE_QUOTES)
			{
				Check(Speakers(q).empty(), ST::format("recruiting Dimitri brings no quote {} in Jagged Alliance 2", q));
			}

			// Darrel's record 11, which has Betty's number, can come without
			// Slay around: Unfinished Business does not judge the records of
			// Jagged Alliance 2
			Check(FindSoldierByProfileID(SLAY) == nullptr, "Slay is not in the loaded sector");
			for (UINT8 r = 0; r != NUM_NPC_QUOTE_RECORDS; ++r)
			{
				if (r != BETTYS_TEX_INTRO) SetQuoteRecordAsUsed(DARREL, r);
			}
			Check(NPCHasUnusedRecordWithGivenApproach(DARREL, TRIGGER_NPC), "Darrel's record 11 can come in Jagged Alliance 2");

			INT8 const slay_trait2 = GetProfile(SLAY).bSkillTrait2;
			Recruit(SLAY);
			Check(GetProfile(SLAY).bSkillTrait2 == slay_trait2, ST::format("Slay keeps his second trait {}, not {}", slay_trait2, GetProfile(SLAY).bSkillTrait2));
			MERCPROFILESTRUCT const& slay = GetProfile(SLAY);
			CheckBigFace(SLAY, ST::format(FACESDIR "/b{02d}.sti", slay.ubFaceIndex), ST::string(),
				{ slay.usEyesX, slay.usEyesY }, { slay.usMouthX, slay.usMouthY }, "Slay");
			return true;
		}
	}
	return false;
}
