#include "UB_Dialogue.h"

#include "Dialogue_Control.h"
#include "Facts.h"
#include "Interface_Dialogue.h"
#include "Isometric_Utils.h"
#include "Logger.h"
#include "LOS.h"
#include "OppList.h"
#include "Overhead.h"
#include "Quests.h"
#include "Random.h"
#include "ShopKeeper_Interface.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Soldier_Profile.h"
#include "StrategicMap.h"

#include <vector>

namespace
{

constexpr UINT8 BETTY = 73;
constexpr UINT8 RAUL  = 74;
constexpr UINT8 RUDY  = 77;

/** How close a merc must be to the character to say something about them */
constexpr INT16 LEAVING_QUOTE_DISTANCE = 10;

/** Action 310 is closing the talk menu on the way into the trade screen. The
 * original only knows this from the entry of the menu under the pointer,
 * which is no longer set while the character speaks. */
bool g_opening_trade_screen = false;


/** Can the merc say the quotes that Unfinished Business has added? The
 * helpers for these mercs (Gaston, Stogie, Tex, Biggens, Manuel and the
 * I.M.P. mercs, Ja25_Tactical.c of the original) come with task 3 of stage
 * 5a. Until then no merc has the quotes, as in the original when none of
 * them is on the team. */
bool HasQuotesOfUnfinishedBusiness(SOLDIERTYPE const&)
{
	return false;
}


/** A merc with the quotes of Unfinished Business near the character, who can
 * see them, says the quote. HaveQualifiedMercSayQuoteAboutNpcWhenLeavingTalkScreen
 * of the original.
 *
 * Fixed: the original means to keep fact 413 while none of these mercs is in
 * the sector, but its check for that compares the number of such mercs with
 * -1, which it never is. So the fact went away at the first try and nobody
 * ever said the quote if such a merc only came later. */
void SayQuoteAboutCharacter(UINT8 const npc, UINT16 const quote)
{
	SOLDIERTYPE const* const character = FindSoldierByProfileID(npc);
	if (!character) return;

	std::vector<SOLDIERTYPE*> candidates;
	bool qualified_in_sector = false;
	FOR_EACH_IN_TEAM(i, OUR_TEAM)
	{
		SOLDIERTYPE& s = *i;
		if (!HasQuotesOfUnfinishedBusiness(s)) continue;
		if (s.sSector != gWorldSector || s.bLife < OKLIFE || s.fBetweenSectors) continue;
		qualified_in_sector = true;
		if (!OkControllableMerc(&s)) continue;
		if (PythSpacesAway(character->sGridNo, s.sGridNo) >= LEAVING_QUOTE_DISTANCE) continue;
		if (AM_AN_EPC(&s) || AM_A_ROBOT(&s)) continue;
		if (s.uiStatusFlags & SOLDIER_GASSED) continue;
		if (s.fMercAsleep) continue;
		if (!SoldierTo3DLocationLineOfSightTest(&s, character->sGridNo, 0, 0, MaxDistanceVisible(), TRUE)) continue;
		candidates.push_back(&s);
	}
	// Without such a merc in the sector the fact waits for one
	if (!qualified_in_sector) return;

	if (!candidates.empty()) TacticalCharacterDialogue(candidates[Random(static_cast<UINT32>(candidates.size()))], quote);
	SetFactFalse(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES);
}


/** Action 310: Betty or Raul has answered Buy/Sell and opens the trade screen */
void OpenTradeScreen()
{
	g_opening_trade_screen = true;
	DeleteTalkingMenu();
	g_opening_trade_screen = false;
	EnterShopKeeperInterfaceScreen(gTalkPanel.ubCharNum);
}


/** An action that comes in a later part of stage 5 */
void Later(UINT16 const action, char const* const part)
{
	SLOGI("NPC action {} of Unfinished Business comes in stage {}", action, part);
}

}


namespace UB
{

bool DoNPCAction(UINT8 const npc, UINT16 const action, UINT8 const quote)
{
	switch (action)
	{
		case NPC_ACTION_TRIGGER_JERRY_CONVERSATION_WITH_PGC_1:
		case NPC_ACTION_TRIGGER_JERRY_CONVERSATION_WITH_PGC_2:
			Later(action, "5b");
			return true;

		case 303:
			// Not used, the original has no code for it either
			SLOGD("NPC action 303 of {}, record {}, does nothing in Unfinished Business", npc, quote);
			return true;

		case NPC_ACTION_LEAVING_NPC_TALK_MENU:
			SetFactTrue(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES);
			return true;

		case NPC_ACTION_BIGGENS_DETONATES_BOMBS:
		case NPC_ACTION_TEX_FLUSHES_TOILET:
		case NPC_ACTION_MARK_TEX_AS_ALREADY_INTRODUCED_HIMSELF:
		case NPC_ACTION_MAKE_TEX_CAMOED:
			Later(action, "5d");
			return true;

		case NPC_ACTION_RAUL_BLOWS_HIMSELF_UP:
			Later(action, "5c");
			return true;

		case NPC_ACTION_HAVE_DEALER_OPEN_BUY_SELL_SCREEN:
			OpenTradeScreen();
			return true;

		default:
			return false;
	}
}


void CheckQuotesWhenLeavingDealer(UINT8 const npc, bool const going_to_trade_screen)
{
	if (going_to_trade_screen || g_opening_trade_screen) return;
	// A script of a character is still running
	if (gTacticalStatus.uiFlags & ENGAGED_IN_CONV) return;
	if (!CheckFact(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES, 0)) return;

	switch (npc)
	{
		case BETTY:
			SayQuoteAboutCharacter(npc, QUOTE_JOINING_CAUSE_BUDDY_1_ON_TEAM);
			break;

		case RAUL:
			// Not while Raul is about to blow himself up: that flag comes
			// with action 306 in stage 5c.
			SayQuoteAboutCharacter(npc, QUOTE_JOINING_CAUSE_BUDDY_2_ON_TEAM);
			break;

		case RUDY:
			SayQuoteAboutCharacter(npc, QUOTE_REFUSAL_RENEW_DUE_TO_MORALE);
			break;

		default:
			// The original stops here with an assertion. Fact 413 waits for
			// a merc who can say something about Betty, Raul or Rudy, so
			// leaving any other character gets here.
			break;
	}
}

}
