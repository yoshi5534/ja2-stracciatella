#include "SelfTest_Recruit.h"
#include "SelfTest_Complex.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_World.h"

#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Faces.h"
#include "Finances.h"
#include "Game_Clock.h"
#include "Game_Init.h"
#include "GameInstance.h"
#include "GameScreen.h"
#include "Handle_UI.h"
#include "Interface_Dialogue.h"
#include "JAScreens.h"
#include "LaptopSave.h"
#include "Logger.h"
#include "GameLoop.h"
#include "Merc_Hiring.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "NPC.h"
#include "NPCQuoteInfo.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Squads.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Text.h"
#include "UB_Companions.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <utility>
#include <vector>

using SelfTest::CharacterOnMap;
using SelfTest::Check;
using SelfTest::CheckCharacterOnMap;
using SelfTest::ClickTalkMenu;
using SelfTest::FinanceRecordsSince;
using SelfTest::HeliCrashVideo;
using SelfTest::HireMercs;
using SelfTest::IsSettledIn;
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
/** Dimitri has the slot of Manuel in Jagged Alliance 2 */
static_assert(DIMITRI == UB::MANUEL);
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
/** Slay has the slot of Tex in Jagged Alliance 2 */
static_assert(SLAY == UB::TEX);

/** The entry of the talk menu for recruiting */
constexpr unsigned TALK_MENU_RECRUIT = 5;
/** Devin has the slot of Biggens in Jagged Alliance 2 */
static_assert(DEVIN == UB::BIGGENS);
/** Rudy, whose record 5 needs Biggens on the team (fact 421) */
constexpr ProfileID RUDY = 77;
constexpr UINT8 RUDYS_BIGGENS_RECORD = 5;
/** Biggens' records: he turns hostile, he joins */
constexpr UINT8 BIGGENS_HOSTILE = 0;
constexpr UINT8 BIGGENS_JOINS = 1;
/** Fact that Biggens' record 0 sets as he turns hostile */
constexpr Fact FACT_BIGGENS_HOSTILE = Fact(427);
/** The talk desire that Biggens' records for recruiting need. Stogie has
 * it, the player's own character not. */
constexpr UINT8 BIGGENS_OPINION_REQUIRED = 25;
/** Frames to wait for the end of Biggens' answer */
constexpr int ANSWER_FRAMES = 3000;

SGPSector const H9(9, 8);
SGPSector const H10(10, 8);
SGPSector const H13(13, 8);
SGPSector const I9(9, 9);
SGPSector const I10(10, 9);
SGPSector const I13(13, 9);


std::vector<std::pair<UINT8, UINT16>> gQuotes;
/** The mercs whose faces have talked, in order */
std::vector<UINT8> gTalked;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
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


INT32 Placed()
{
	return g_gameStates.HasKey("ub.npc.placed") ? g_gameStates.Get<int32_t>("ub.npc.placed") : 0;
}


void CheckNotOnMap(UINT8 const profile, ST::string const& who)
{
	Check(CharacterOnMap(profile) == nullptr, ST::format("{} is not in {}", who, gWorldSector.AsShortString()));
}


void CheckPlaced(INT32 const expected)
{
	Check(Placed() == expected, ST::format("ub.npc.placed is {}, not {}", expected, Placed()));
}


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
			SOLDIERTYPE* const manuel = CharacterOnMap(UB::MANUEL);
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


/** The texts of the message boxes, in order */
std::vector<ST::string> gBoxes;

void RecordBox(ST::string const& text)
{
	gBoxes.push_back(text);
}


/** The payments to the character in all of the finances */
std::vector<INT32> PaymentsTo(UINT8 const profile)
{
	std::vector<INT32> payments;
	for (SelfTest::FinanceRecord const& r : FinanceRecordsSince(SelfTest::FINANCE_HEADER_SIZE))
	{
		if (r.code == PAYMENT_TO_NPC && r.second_code == profile) payments.push_back(r.amount);
	}
	return payments;
}


/** The question about paying the character: Unfinished Business asks for a
 * one-time fee, Jagged Alliance 2 for a daily salary */
ST::string PayingQuestion(UINT8 const profile)
{
	MERCPROFILESTRUCT const& p = GetProfile(profile);
	ST::string const& text = UB::IsActive() ? *GCM->getNewString(NS_UB_HIRE_FOR_ONE_TIME_FEE) : TacticalStr[HIRE_PROMPT];
	return st_format_printf(text, p.zNickname, ST::format("${}", p.sSalary));
}


/** The quote of the record in the character's script, as long as he is not
 * on the team, whose script is another one */
UINT16 QuoteOfRecord(UINT8 const profile, UINT8 const record)
{
	return GCM->getScriptRecords(profile)[record].ubQuoteNum;
}


bool HasSaid(UINT8 const character, UINT16 const quote)
{
	return std::find(gQuotes.begin(), gQuotes.end(), std::make_pair(character, quote)) != gQuotes.end();
}


/** The quotes of the character, in order */
ST::string QuotesOf(UINT8 const character)
{
	ST::string s;
	for (auto const& [c, q] : gQuotes)
	{
		if (c == character) s += ST::format(" {}", q);
	}
	return s.empty() ? ST::string(" none") : s;
}


/** The message box is up, asks or tells (flags) the text, and gets the answer */
void Answer(MessageBoxFlags const flags, ST::string const& text, MessageBoxReturnValue const answer, ST::string const& what)
{
	Check(gMsgBox.usFlags == flags, ST::format("{} is a box with the flags {}, not {}", what, int(flags), int(gMsgBox.usFlags)));
	Check(!gBoxes.empty() && gBoxes.back() == text, ST::format("{} says \"{}\", not \"{}\"", what, text,
		gBoxes.empty() ? ST::string() : gBoxes.back()));
	gMsgBox.bHandled = answer;
}


/** The merc talks to the character with the recruiting approach until the
 * question about paying him comes. Called once per frame, returns true once
 * the box waits for the answer. */
bool AskToJoin(UINT8 const profile, UINT8 const merc)
{
	static enum { OPEN, MENU, ANSWER } phase = OPEN;
	static int frames = 0;
	switch (phase)
	{
		case OPEN:
		{
			if (!DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
			SOLDIERTYPE* const npc = CharacterOnMap(profile);
			Check(npc != nullptr, ST::format("character {} is there to talk to", profile));
			SelectSoldier(FindSoldierByProfileIDOnPlayerTeam(merc), SELSOLDIER_FORCE_RESELECT);
			gBoxes.clear();
			gOnMessageBox = RecordBox;
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			InitiateConversation(npc, GetSelectedMan(), NPC_INITIAL_QUOTE);
			frames = 0;
			phase = MENU;
			return false;
		}

		case MENU:
			if (!TalkMenuWaits())
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, ST::format("the talk menu of character {} waits for the player", profile));
				return false;
			}
			ClickTalkMenu(TALK_MENU_RECRUIT);
			frames = 0;
			phase = ANSWER;
			return false;

		case ANSWER:
			if (!IsSettledIn(MSG_BOX_SCREEN))
			{
				SkipLine();
				Check(++frames < ANSWER_FRAMES, ST::format("character {} asks to be paid (menu {}, boxes {}, said:{})",
					profile, gfInTalkPanel, gBoxes.size(), QuotesOf(profile)));
				return false;
			}
			phase = OPEN;
			return true;
	}
	return false;
}


/** The talk and what comes after it are over, the tactical view is back and
 * waits for the player */
bool TalkIsOver()
{
	if (TalkMenuWaits()) DeleteTalkingMenu();
	if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
	return guiCurrentScreen == GAME_SCREEN && !gfInTalkPanel && DialogueQueueIsEmptyAndNobodyIsTalking() &&
		(gTacticalStatus.uiFlags & ENGAGED_IN_CONV) == 0;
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
		START_A, LAND_A, SELECT_A, A_H10, A_TALK, A_I9, A_H10_AGAIN, A_I10,
		START_B, LAND_B, SELECT_B, B_I9, B_H10, B_LOADED
	} phase = START_A;
	static SelfTest::Visit visit;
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
			if (!SelectMerc(FIRST_MERC, frames)) return false;
			phase = phase == SELECT_A ? A_H10 : B_I9;
			return false;

		case A_H10:
			if (!visit.Step(H10, H9)) return false;
			CheckCharacterOnMap(UB::MANUEL, "Manuel, H10 first");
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
			CheckCharacterOnMap(UB::TEX, "Tex");
			CheckPlaced(UB::PLACED_MANUEL | UB::PLACED_TEX);
			phase = START_B;
			return false;

		case B_I9:
			if (!visit.Step(I9, H9)) return false;
			CheckCharacterOnMap(UB::MANUEL, "Manuel, I9 first");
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
			return true;
	}
	return false;
}


/** The third part with Unfinished Business: Biggens takes his one-time fee
 * once. From a save before the talk in his sector, the player answers yes
 * without the money, no, and yes with the money. Called once per frame,
 * returns true at the end. */
bool UBFeeStep()
{
	static enum {
		START, LAND, SELECT, ENTER,
		POOR_ASK, POOR_BOX, POOR_HOSTILE,
		NO_LOADED, NO_ASK, NO_HOSTILE,
		PAY_LOADED, PAY_ASK, PAY_JOINED, AGAIN, PAY_RELOADED
	} phase = START;
	static SelfTest::Visit visit;
	static int frames = 0;
	static INT32 balance = 0;
	static bool clicked = false;
	static UINT16 joins_quote = 0;
	MERCPROFILESTRUCT const& biggens = GetProfile(UB::BIGGENS);
	auto const check_nothing_paid = [](ST::string const& when)
	{
		Check(PaymentsTo(UB::BIGGENS).empty(), "nothing is paid to Biggens " + when);
		Check(LaptopSaveInfo.iCurrentBalance == balance, ST::format("the balance stays {} {}, not {}", balance, when, LaptopSaveInfo.iCurrentBalance));
	};
	switch (phase)
	{
		case START:
			// Stogie, who can talk Biggens into joining, comes along
			ReStartingGame();
			StartNewGame();
			HireMercs(FIRST_MERC, FIRST_MERC + 1);
			HireMercs(AIM_MERC, AIM_MERC + 1);
			HireForTheStart(UB::STOGIE);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LAND;
			return false;

		case LAND:
			if (!Land(HeliCrashVideo::Broken, 3)) return false;
			frames = 0;
			phase = SELECT;
			return false;

		case SELECT:
			if (!SelectMerc(FIRST_MERC, frames)) return false;
			phase = ENTER;
			return false;

		case ENTER:
			if (!visit.Step(I13, H13)) return false;
			CheckCharacterOnMap(UB::BIGGENS, "Biggens");
			Check(biggens.sSalary > 0, "Biggens asks for a fee");
			SLOGI("Self test: Biggens asks for a fee of {}", biggens.sSalary);
			if (LaptopSaveInfo.iCurrentBalance < biggens.sSalary)
			{
				AddTransactionToPlayersBook(ANONYMOUS_DEPOSIT, 0, GetWorldTotalMin(), biggens.sSalary);
			}
			Check(PaymentsTo(UB::BIGGENS).empty(), "nobody has paid Biggens yet");
			Check(CalcDesireToTalk(UB::BIGGENS, UB::STOGIE, APPROACH_RECRUIT) >= BIGGENS_OPINION_REQUIRED,
				"Stogie can talk Biggens into joining");
			Check(SaveGame("biggens", "biggens"), "the game can be saved in I13");
			// Too little money: the player hands all but 1 dollar less than the
			// fee to a merc
			AddTransactionToPlayersBook(TRANSFER_FUNDS_TO_MERC, FIRST_MERC, GetWorldTotalMin(),
				biggens.sSalary - 1 - LaptopSaveInfo.iCurrentBalance);
			balance = LaptopSaveInfo.iCurrentBalance;
			Check(balance == biggens.sSalary - 1, ST::format("the player has {}, 1 dollar less than the fee", balance));
			phase = POOR_ASK;
			return false;

		case POOR_ASK:
		case NO_ASK:
		case PAY_ASK:
			if (!AskToJoin(UB::BIGGENS, UB::STOGIE)) return false;
			joins_quote = QuoteOfRecord(UB::BIGGENS, BIGGENS_JOINS);
			Answer(MSG_BOX_FLAG_YESNO, PayingQuestion(UB::BIGGENS), phase == NO_ASK ? MSG_BOX_RETURN_NO : MSG_BOX_RETURN_YES,
				"the question about Biggens' fee");
			frames = 0;
			phase = phase == POOR_ASK ? POOR_BOX : phase == NO_ASK ? NO_HOSTILE : PAY_JOINED;
			return false;

		case POOR_BOX:
			// The box comes in the next frame of the tactical view
			if (gBoxes.size() < 2 || !IsSettledIn(MSG_BOX_SCREEN))
			{
				Check(++frames < ANSWER_FRAMES, "the player is told that the money is missing");
				return false;
			}
			Answer(MSG_BOX_FLAG_OK, st_format_printf(*GCM->getNewString(NS_UB_CANNOT_AFFORD_NPC), biggens.zNickname),
				MSG_BOX_RETURN_OK, "the box about the missing money");
			check_nothing_paid("without the money");
			Check(!HasSaid(UB::BIGGENS, QuoteOfRecord(UB::BIGGENS, BIGGENS_HOSTILE)), "Biggens waits for the box to close");
			frames = 0;
			phase = POOR_HOSTILE;
			return false;

		case POOR_HOSTILE:
		case NO_HOSTILE:
		{
			ST::string const when = phase == POOR_HOSTILE ? "without the money" : "after no";
			// His record 0, which is not marked as said
			if (!HasSaid(UB::BIGGENS, QuoteOfRecord(UB::BIGGENS, BIGGENS_HOSTILE)) || !CheckFact(FACT_BIGGENS_HOSTILE, UB::BIGGENS))
			{
				SkipLine();
				Check(++frames < ANSWER_FRAMES, ST::format("Biggens answers with his record 0, which sets fact 427, {} (said:{})",
					when, QuotesOf(UB::BIGGENS)));
				return false;
			}
			gOnCharacterDialogue = nullptr;
			Check(!FindSoldierByProfileIDOnPlayerTeam(UB::BIGGENS), "Biggens does not join " + when);
			Check(!CheckFact(FACT_BIGGENS_IS_ON_TEAM, UB::BIGGENS), "fact 421 stays false " + when);
			check_nothing_paid(when);
			Check(gBoxes.size() == (phase == POOR_HOSTILE ? 2u : 1u), ST::format("{} boxes come {}, not {}",
				phase == POOR_HOSTILE ? 2 : 1, when, gBoxes.size()));
			gOnMessageBox = nullptr;
			Load("biggens");
			phase = phase == POOR_HOSTILE ? NO_LOADED : PAY_LOADED;
			return false;
		}

		case NO_LOADED:
		case PAY_LOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			balance = LaptopSaveInfo.iCurrentBalance;
			Check(balance >= biggens.sSalary, ST::format("the player has the {} for Biggens", biggens.sSalary));
			phase = phase == NO_LOADED ? NO_ASK : PAY_ASK;
			return false;

		case PAY_JOINED:
		{
			if (!FindSoldierByProfileIDOnPlayerTeam(UB::BIGGENS) || !TalkIsOver())
			{
				SkipLine();
				Check(++frames < ANSWER_FRAMES, "Biggens joins the team after he is paid");
				return false;
			}
			gOnCharacterDialogue = nullptr;
			Check(LaptopSaveInfo.iCurrentBalance == balance - biggens.sSalary, ST::format("the balance is {} less, {}, not {}",
				biggens.sSalary, balance - biggens.sSalary, LaptopSaveInfo.iCurrentBalance));
			std::vector<INT32> const payments = PaymentsTo(UB::BIGGENS);
			Check(payments == std::vector<INT32>{ -biggens.sSalary }, ST::format("Biggens is paid {} once, not {} times", biggens.sSalary, payments.size()));
			Check(HasSaid(UB::BIGGENS, joins_quote), ST::format("Biggens joins with his record 1, quote {}, said:{}", joins_quote, QuotesOf(UB::BIGGENS)));
			Check(CheckFact(FACT_BIGGENS_IS_ON_TEAM, UB::BIGGENS), "paying Biggens sets fact 421");
			NPCQuoteInfo const& rudy = GCM->getScriptRecords(RUDY)[RUDYS_BIGGENS_RECORD];
			Check(rudy.usFactMustBeTrue == FACT_BIGGENS_IS_ON_TEAM && CheckFact(Fact(rudy.usFactMustBeTrue), RUDY),
				"Rudy's record 5 needs fact 421, which is set now");
			CheckSpeakers(QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS, { FIRST_MERC, UB::STOGIE, UB::BIGGENS }, "Biggens for his fee");
			Check(gBoxes.size() == 1, ST::format("only the question comes when the player can pay, not {} boxes", gBoxes.size()));
			// The player talks to him again
			InitiateConversation(FindSoldierByProfileIDOnPlayerTeam(UB::BIGGENS), FindSoldierByProfileIDOnPlayerTeam(UB::STOGIE), NPC_INITIAL_QUOTE);
			clicked = false;
			frames = 0;
			phase = AGAIN;
			return false;
		}

		case AGAIN:
			++frames;
			if (!clicked && TalkMenuWaits())
			{
				ClickTalkMenu(TALK_MENU_RECRUIT);
				clicked = true;
				return false;
			}
			if (guiCurrentScreen == MSG_BOX_SCREEN) gMsgBox.bHandled = MSG_BOX_RETURN_YES;
			if (frames < TALK_FRAMES || !TalkIsOver())
			{
				SkipLine();
				Check(frames < ANSWER_FRAMES, "the second talk with Biggens ends");
				return false;
			}
			Check(clicked, "the talk menu of Biggens opens again with him on the team");
			gOnMessageBox = nullptr;
			Check(gBoxes.size() == 1, ST::format("Biggens asks for nothing when talked to again, {} boxes", gBoxes.size()));
			Check(PaymentsTo(UB::BIGGENS).size() == 1, "Biggens is paid once after the second talk");
			Check(SaveGame("biggens-paid", "biggens-paid"), "the game can be saved with Biggens on the team");
			Load("biggens-paid");
			phase = PAY_RELOADED;
			return false;

		case PAY_RELOADED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(PaymentsTo(UB::BIGGENS).size() == 1, "Biggens is paid once after loading");
			Check(LaptopSaveInfo.iCurrentBalance == balance - biggens.sSalary, "the balance stays after loading");
			Check(FindSoldierByProfileIDOnPlayerTeam(UB::BIGGENS) && CheckFact(FACT_BIGGENS_IS_ON_TEAM, UB::BIGGENS),
				"Biggens stays on the team, with fact 421, after loading");
			return true;
	}
	return false;
}


/** In Jagged Alliance 2, Devin's question about paying him: the daily
 * salary, and yes brings his record 1 and books nothing. Called once per
 * frame, returns true at the end. */
bool JA2FeeStep()
{
	static enum { OPEN, MENU, QUESTION, JOINED } phase = OPEN;
	static int frames = 0;
	static INT32 balance = 0;
	static UINT16 joins_quote = 0;
	switch (phase)
	{
		case OPEN:
			if (!DialogueQueueIsEmptyAndNobodyIsTalking()) return false;
			SelectSoldier(FindSoldierByProfileIDOnPlayerTeam(FIRST_MERC), SELSOLDIER_FORCE_RESELECT);
			SelfTest::AddDealer(DEVIN);
			balance = LaptopSaveInfo.iCurrentBalance;
			joins_quote = QuoteOfRecord(DEVIN, 1);
			gBoxes.clear();
			gOnMessageBox = RecordBox;
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			InitiateConversation(CharacterOnMap(DEVIN), GetSelectedMan(), NPC_INITIAL_QUOTE);
			frames = 0;
			phase = MENU;
			return false;

		case MENU:
			if (!TalkMenuWaits())
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, "the talk menu of Devin waits for the player");
				return false;
			}
			HandleNPCDoAction(DEVIN, NPC_ACTION_ASK_ABOUT_PAYING_RPC, 0);
			frames = 0;
			phase = QUESTION;
			return false;

		case QUESTION:
			if (!IsSettledIn(MSG_BOX_SCREEN))
			{
				Check(++frames < ANSWER_FRAMES, "Devin asks to be paid");
				return false;
			}
			Answer(MSG_BOX_FLAG_YESNO, PayingQuestion(DEVIN), MSG_BOX_RETURN_YES, "Devin's question about paying him");
			frames = 0;
			phase = JOINED;
			return false;

		case JOINED:
			if (!FindSoldierByProfileIDOnPlayerTeam(DEVIN) || !TalkIsOver())
			{
				SkipLine();
				Check(++frames < ANSWER_FRAMES, ST::format("Devin joins after yes (said:{})", QuotesOf(DEVIN)));
				return false;
			}
			gOnMessageBox = nullptr;
			gOnCharacterDialogue = nullptr;
			Check(HasSaid(DEVIN, joins_quote), ST::format("Devin answers yes with his record 1, quote {}, said:{}", joins_quote, QuotesOf(DEVIN)));
			Check(PaymentsTo(DEVIN).empty() && LaptopSaveInfo.iCurrentBalance == balance, "yes to Devin books nothing");
			Check(!CheckFact(FACT_BIGGENS_IS_ON_TEAM, DEVIN), "Jagged Alliance 2 does not set fact 421");
			Check(gBoxes.size() == 1, ST::format("only the question comes, not {} boxes", gBoxes.size()));
			return true;
	}
	return false;
}


/** Before the recruiting in Jagged Alliance 2: H10, I9 and I10 leave
 * Dimitri and Slay where they are. Called once per frame, returns true at
 * the end. */
bool JA2PlacesStep()
{
	static enum { START, H10_VISIT, I9_VISIT, I10_VISIT } phase = START;
	static SelfTest::Visit visit;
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
	static enum { START, LAND, SELECT, GREETINGS, PLACES, FEE, JA2_RECRUIT, JA2_FEE } phase = START;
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
			if (!SelectMerc(FIRST_MERC, frames)) return false;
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
				phase = FEE;
				return false;
			}
			if (!JA2PlacesStep()) return false;
			frames = 0;
			phase = JA2_RECRUIT;
			return false;

		case FEE:
			return UBFeeStep();

		case JA2_RECRUIT:
			if (!SelectMerc(FIRST_MERC, frames)) return false;
			Recruit(DIMITRI);
			for (UINT16 const q : HIRE_QUOTES)
			{
				Check(Speakers(q).empty(), ST::format("recruiting Dimitri brings no quote {} in Jagged Alliance 2", q));
			}
			phase = JA2_FEE;
			return false;

		case JA2_FEE:
			return JA2FeeStep();
	}
	return false;
}
