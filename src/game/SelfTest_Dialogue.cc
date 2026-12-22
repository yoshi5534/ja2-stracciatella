#include "SelfTest_Dialogue.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Faces.h"
#include "Facts.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "Interface_Dialogue.h"
#include "JAScreens.h"
#include "NPC.h"
#include "NPCQuoteInfo.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "ScreenIDs.h"
#include "Soldier_Add.h"
#include "Soldier_Create.h"
#include "Soldier_Profile.h"
#include "StrategicMap.h"
#include "UB_Dealers.h"
#include "UB_Dialogue.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>

using SelfTest::Check;

namespace
{

constexpr ProfileID MANUEL = 60;
constexpr ProfileID BETTY  = 73;
constexpr ProfileID RUDY   = 77;
/** Betty's answer to Buy/Sell, and the entry of the talk menu for it */
constexpr UINT8 BETTY_BUY_SELL = 14;
constexpr unsigned TALK_MENU_BUY_SELL = 4;
/** Frames to wait for the talk menu and the trade screen */
constexpr int TALK_FRAMES = 1000;
/** The player's own character of HireMercs(), who has the quotes of
 * Unfinished Business */
constexpr ProfileID PLAYER_CHARACTER = SelfTest::NUM_HIRED - 1;
/** What the player's character says about Betty when the player leaves her */
constexpr UINT16 QUOTE_ABOUT_BETTY = QUOTE_JOINING_CAUSE_BUDDY_1_ON_TEAM;
/** Any quote but the one about Betty, which the merc wouldn't say twice in a row */
constexpr UINT16 DELAYED_QUOTE = QUOTE_JOINING_CAUSE_BUDDY_2_ON_TEAM;
constexpr UINT32 QUOTE_DELAY = 30;

static_assert(QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL == 26 && QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL < MAX_QUESTS);


NPCQuoteInfo const& Record(ProfileID const npc, unsigned const record)
{
	NPCQuoteInfo const* const records = GCM->getScriptRecords(npc);
	Check(records != nullptr, ST::format("profile {} has a script", npc));
	return records[record];
}


/** The scripts as the game has read them from the data */
void CheckScripts()
{
	if (UB::IsActive())
	{
		NPCQuoteInfo const& rudy = Record(RUDY, 7);
		Check(rudy.usFactMustBeFalse == FACT_FAN_STOPPPED, ST::format("Rudy's record 7 requires fact 422 to be false, not {}", rudy.usFactMustBeFalse));
		Check(rudy.usSetFactTrue == FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING, "Rudy's record 7 sets fact 424");
		Check(Record(BETTY, 11).usFactMustBeTrue == FACT_TEX_IS_IN_GAME_AND_ALIVE_IN_STORE, "Betty's record 11 requires fact 402");
		Check(Record(MANUEL, 8).usFactMustBeTrue == FACT_PLAYER_IMPORTED_SAVE_FATIMA_OR_PACOS_DEAD, "Manuel's record 8 requires fact 415");
		NPCQuoteInfo const& buy_sell = Record(BETTY, BETTY_BUY_SELL);
		Check(buy_sell.ubApproachRequired == APPROACH_BUYSELL && buy_sell.ubStartQuest == QUEST_GET_RID_BLOODCATS_AT_BETTYS &&
			buy_sell.sActionData == UB::NPC_ACTION_HAVE_DEALER_OPEN_BUY_SELL_SCREEN,
			ST::format("Betty's record 14 answers Buy/Sell, starts quest 25 and opens the trade screen, not approach {}, quest {}, action {}",
				buy_sell.ubApproachRequired, buy_sell.ubStartQuest, buy_sell.sActionData));
		return;
	}
	for (int npc = 0; npc < NUM_PROFILES; ++npc)
	{
		NPCQuoteInfo const* const records = GCM->getScriptRecords(npc);
		if (!records) continue;
		for (int r = 0; r < NUM_NPC_QUOTE_RECORDS; ++r)
		{
			for (UINT16 const fact : { records[r].usFactMustBeTrue, records[r].usFactMustBeFalse })
			{
				Check(fact == FACT_NONE || fact <= FACT_PLAYER_KILLED_BOXERS, ST::format("record {} of profile {} requires no fact above 368, not {}", r, npc, fact));
			}
		}
	}
}


/** The facts and quests of a new game */
void CheckNewGame()
{
	bool const ub = UB::IsActive();
	Check(CheckFact(FACT_TEX_IS_IN_GAME_AND_ALIVE_IN_STORE, 0) == ub, ub ?
		"Tex is in Betty's store at the start (fact 402)" : "Jagged Alliance 2 has not set fact 402");
	for (Fact const f : { FACT_PLAYER_IMPORTED_SAVE_MIGUEL_DEAD, FACT_PLAYER_IMPORTED_SAVE_FATIMA_OR_PACOS_DEAD,
		FACT_PLAYER_IMPORTED_SAVE_CARLOS_DEAD, FACT_PLAYER_IMPORTED_SAVE_IRA_DEAD,
		FACT_PLAYER_IMPORTED_SAVE_DIMITRI_DEAD, FACT_PLAYER_IMPORTED_SAVE })
	{
		Check(!CheckFact(f, 0), ST::format("fact {} of the import is not set", static_cast<int>(f)));
	}
	Check(gubQuest[QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL] == QUESTNOTSTARTED, "quest 26 has not started");
}


/** Action 304 sets fact 413 in Unfinished Business, the others of 303-310
 * that come in later parts of stage 5 change nothing yet, nor does 306 while
 * Raul is not in the loaded sector (the test raul-suicide). Jerry's actions
 * 301 and 302 are in the test crashscene. Jagged Alliance 2 has no action
 * 304. */
void CheckActions()
{
	bool const ub = UB::IsActive();
	SetFactFalse(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES);
	HandleNPCDoAction(BETTY, UB::NPC_ACTION_LEAVING_NPC_TALK_MENU, 22);
	Check(CheckFact(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES, 0) == ub, ub ?
		"action 304 sets fact 413" : "Jagged Alliance 2 has no action 304");
	SetFactFalse(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES);
	if (!ub) return;

	std::vector<UINT8> const facts(std::begin(gubFact), std::end(gubFact));
	std::vector<UINT8> const quests(std::begin(gubQuest), std::end(gubQuest));
	for (UINT16 const action : { 303, 305, 306, 307, 308, 309 })
	{
		Check(UB::DoNPCAction(BETTY, action, 0), ST::format("Unfinished Business handles action {}", action));
		Check(std::equal(facts.begin(), facts.end(), gubFact) && std::equal(quests.begin(), quests.end(), gubQuest),
			ST::format("action {} changes no fact and no quest yet", action));
	}
	Check(!UB::WasRaulBlownUp(), "action 306 without Raul in the sector does nothing");
	// The actions of Jagged Alliance 2 that the scripts of Unfinished
	// Business use
	for (UINT16 const action : { 1, 4, 21, 22, 23, 24, 39, 51, 52, 212 })
	{
		Check(!UB::DoNPCAction(BETTY, action, 0), ST::format("action {} of Jagged Alliance 2 stays with it", action));
	}
}


/** The quotes the mercs have said since the test began to listen */
std::vector<std::pair<ProfileID, UINT16>> gQuotes;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}

bool HasSaid(ProfileID const merc, UINT16 const quote)
{
	return std::find(gQuotes.begin(), gQuotes.end(), std::make_pair(merc, quote)) != gQuotes.end();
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


/** The character of the profile, as a civilian next to the selected merc */
SOLDIERTYPE& AddCharacter(ProfileID const id)
{
	SOLDIERTYPE const* const merc = GetSelectedMan();
	Check(merc != nullptr, "a merc is selected");
	SOLDIERCREATE_STRUCT c{};
	c.bTeam            = CIV_TEAM;
	c.ubProfile        = id;
	c.sSector          = gWorldSector;
	c.sInsertionGridNo = merc->sGridNo;
	SOLDIERTYPE* const s = TacticalCreateSoldier(c);
	Check(s != nullptr, ST::format("character {} can be created", id));
	AddSoldierToSector(s);
	Check(s->bInSector, ST::format("character {} is in the sector", id));
	return *s;
}


/** The talk menu is open and waits for the player */
bool TalkMenuWaits()
{
	return gfInTalkPanel && !gTalkPanel.face->fTalking && DialogueQueueIsEmptyAndNobodyIsTalking();
}


/** Clicks the subtitle of the line Betty is saying, as a player does to skip
 * it. Without sound a line lasts as long as its subtitle is long. */
void SkipLine()
{
	if (!gfInTalkPanel || !gTalkPanel.fTextRegionOn || !gTalkPanel.face->fTalking) return;
	MOUSE_REGION& r = gTalkPanel.TextRegion;
	r.ButtonCallback(&r, MSYS_CALLBACK_REASON_POINTER_DWN);
	r.ButtonCallback(&r, MSYS_CALLBACK_REASON_POINTER_UP);
}


/** Moves the pointer onto the entry of the talk menu and clicks it, as the
 * mouse system does */
void ClickTalkMenu(unsigned const entry)
{
	MOUSE_REGION& r = gTalkPanel.Regions[entry];
	r.MovementCallback(&r, MSYS_CALLBACK_REASON_MOVE);
	r.ButtonCallback(&r, MSYS_CALLBACK_REASON_POINTER_UP);
}


/** Rudy has nothing left to say but record 7. It can come while fact 422 is
 * false, and not once it is true. */
void CheckRudy(ST::string const& when)
{
	SetFactFalse(FACT_FAN_STOPPPED);
	Check(NPCHasUnusedRecordWithGivenApproach(RUDY, TRIGGER_NPC), "Rudy's record 7 can come while the fan runs " + when);
	SetFactTrue(FACT_FAN_STOPPPED);
	Check(!NPCHasUnusedRecordWithGivenApproach(RUDY, TRIGGER_NPC), "Rudy's record 7 cannot come once the fan has stopped " + when);
	SetFactFalse(FACT_FAN_STOPPPED);
}

}


bool SelfTest::DialogueStep()
{
	static enum { START, LAND, MENU, SHOP, LEAVE } phase = START;
	static int frames;
	switch (phase)
	{
		case START:
			CheckScripts();
			StartNewGame();
			CheckNewGame();
			CheckActions();
			if (!UB::IsActive()) return true;
			for (UINT8 r = 0; r < NUM_NPC_QUOTE_RECORDS; ++r)
			{
				if (r != 7) SetQuoteRecordAsUsed(RUDY, r);
			}
			CheckRudy("in a new game");
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LAND;
			return false;

		case LAND:
		{
			if (!Land()) return false;
			SOLDIERTYPE* const player_character = FindSoldierByProfileIDOnPlayerTeam(PLAYER_CHARACTER);
			Check(player_character && UB::IsQualifiedMerc(*player_character), "the player's own character has the quotes of Unfinished Business");
			SelectSoldier(player_character, SELSOLDIER_FORCE_RESELECT);
			SOLDIERTYPE& betty = AddCharacter(BETTY);
			Check(!HasNpcSaidQuoteBefore(BETTY, BETTY_BUY_SELL), "Betty has not answered Buy/Sell yet");
			Check(gubQuest[QUEST_GET_RID_BLOODCATS_AT_BETTYS] == QUESTNOTSTARTED, "quest 25 has not started");
			InitiateConversation(&betty, GetSelectedMan(), NPC_INITIAL_QUOTE);
			frames = 0;
			phase = MENU;
			return false;
		}

		case MENU:
			if (!TalkMenuWaits())
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, ST::format("the talk menu of Betty waits for the player (menu {}, talking {}, queue empty {}, conversation {}, screen {})",
					gfInTalkPanel, gfInTalkPanel && gTalkPanel.face->fTalking, DialogueQueueIsEmptyAndNobodyIsTalking(),
					(gTacticalStatus.uiFlags & ENGAGED_IN_CONV) != 0, static_cast<int>(guiCurrentScreen)));
				return false;
			}
			ClickTalkMenu(TALK_MENU_BUY_SELL);
			frames = 0;
			phase = SHOP;
			return false;

		case SHOP:
			if (!IsSettledIn(SHOPKEEPER_SCREEN))
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, ST::format("Betty's answer to Buy/Sell opens her trade screen (quest 25: {}, record 14 said: {})",
					gubQuest[QUEST_GET_RID_BLOODCATS_AT_BETTYS], HasNpcSaidQuoteBefore(BETTY, BETTY_BUY_SELL)));
				return false;
			}
			Check(HasNpcSaidQuoteBefore(BETTY, BETTY_BUY_SELL), "Betty has answered Buy/Sell with record 14");
			Check(gubQuest[QUEST_GET_RID_BLOODCATS_AT_BETTYS] == QUESTINPROGRESS, "Betty's answer starts quest 25");
			Check(!gfInTalkPanel, "the talk menu has closed");
			// As after Betty's record 22 (action 304). Leaving the trade
			// screen is leaving Betty.
			SetFactTrue(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES);
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			PressKey(SDLK_ESCAPE);
			phase = LEAVE;
			return false;

		case LEAVE:
			if (guiCurrentScreen == SHOPKEEPER_SCREEN)
			{
				if (IsSettledIn(SHOPKEEPER_SCREEN)) PressKey(SDLK_ESCAPE);
				return false;
			}
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(HasSaid(PLAYER_CHARACTER, QUOTE_ABOUT_BETTY), ST::format("the player's character next to Betty says something about her ({} quotes)", gQuotes.size()));
			Check(!CheckFact(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES, 0), "the quote about Betty clears fact 413");

			UB::DelayedMercQuote(PLAYER_CHARACTER, DELAYED_QUOTE, GetWorldTotalSeconds() + QUOTE_DELAY);
			// One that comes in a later part, which must do no harm
			UB::DelayedMercQuote(NO_PROFILE, UB::DQ_START_EVERYONE_TALKING_AT_END_OF_GAME, GetWorldTotalSeconds() + QUOTE_DELAY);
			Check(SaveGame("dialogue", "dialogue"), "the game can be saved");
			LoadSavedGame("dialogue");
			CheckRudy("after loading");

			gQuotes.clear();
			Check(DelayedQuoteEvent(PLAYER_CHARACTER, DELAYED_QUOTE) != nullptr, "the delayed quote is still to come after loading");
			WarpGameTime(QUOTE_DELAY - 1, WARPTIME_PROCESS_EVENTS_NORMALLY);
			Check(!HasSaid(PLAYER_CHARACTER, DELAYED_QUOTE), "the delayed quote waits for its time");
			WarpGameTime(1, WARPTIME_PROCESS_EVENTS_NORMALLY);
			Check(HasSaid(PLAYER_CHARACTER, DELAYED_QUOTE), ST::format("the player's character says the delayed quote in time ({} quotes)", gQuotes.size()));
			Check(DelayedQuoteEvent(PLAYER_CHARACTER, DELAYED_QUOTE) == nullptr, "the delayed quote is said once");
			gOnCharacterDialogue = nullptr;
			return true;
	}
	return false;
}
