#include "UB_Dialogue.h"

#include "Dialogue_Control.h"
#include "Facts.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Interface_Dialogue.h"
#include "Isometric_Utils.h"
#include "Logger.h"
#include "LOS.h"
#include "Merc_Hiring.h"
#include "NPC.h"
#include "OppList.h"
#include "Overhead.h"
#include "Quests.h"
#include "Random.h"
#include "ShopKeeper_Interface.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Soldier_Profile.h"
#include "StrategicMap.h"
#include "UB_Companions.h"
#include "UB_Dealers.h"
#include "UB_GameStart.h"
#include "UB_Mercs.h"

#include <vector>

namespace
{

constexpr UINT8 BETTY = 73;
constexpr UINT8 RUDY  = 77;

/** How close a merc must be to the character to say something about them */
constexpr INT16 LEAVING_QUOTE_DISTANCE = 10;

/** Action 310 is closing the talk menu on the way into the trade screen. The
 * original only knows this from the entry of the menu under the pointer,
 * which is no longer set while the character speaks. */
bool g_opening_trade_screen = false;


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

	std::vector<SOLDIERTYPE*> const qualified = UB::QualifiedMercsInSector();
	// Without such a merc in the sector the fact waits for one
	if (qualified.empty()) return;

	std::vector<SOLDIERTYPE*> candidates;
	for (SOLDIERTYPE* const s : qualified)
	{
		if (!OkControllableMerc(s)) continue;
		if (PythSpacesAway(character->sGridNo, s->sGridNo) >= LEAVING_QUOTE_DISTANCE) continue;
		if (AM_AN_EPC(s) || AM_A_ROBOT(s)) continue;
		if (s->uiStatusFlags & SOLDIER_GASSED) continue;
		if (s->fMercAsleep) continue;
		if (!SoldierTo3DLocationLineOfSightTest(s, character->sGridNo, 0, 0, MaxDistanceVisible(), TRUE)) continue;
		candidates.push_back(s);
	}

	if (!candidates.empty()) TacticalCharacterDialogue(candidates[Random(static_cast<UINT32>(candidates.size()))], quote);
	SetFactFalse(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES);
}


/** Action 310: Betty or Raul has answered Buy/Sell and opens the trade
 * screen. The original opens the one of gTalkPanel.ubCharNum, the character
 * of the talk menu, which is stale when the record runs without the menu,
 * as when the player gives the dealer something. The record is the dealer's
 * own, so it is the dealer's screen in either case. */
void OpenTradeScreen(UINT8 const dealer)
{
	g_opening_trade_screen = true;
	DeleteTalkingMenu();
	g_opening_trade_screen = false;
	EnterShopKeeperInterfaceScreen(dealer);
}


/** Action 301: Jerry has told the squad how the crash went. Everybody with
 * the quotes of Unfinished Business says something about it, then Jerry
 * answers with record 11 (action 302). PerformJerryMiloAction301 of the
 * original. */
void TalkAboutTheCrash()
{
	for (SOLDIERTYPE* const s : UB::QualifiedMercsInSector())
	{
		TacticalCharacterDialogue(s, QUOTE_DEATH_RATE_REFUSAL);
	}
	TriggerNPCRecord(UB::JERRY, 11);
	DeleteTalkingMenu();
}


/** An action that comes in a later part of stage 5 */
void Later(UINT16 const action, char const* const part)
{
	SLOGI("NPC action {} of Unfinished Business comes in stage {}", action, part);
}


/** A delayed event that comes in a later part of stage 5 */
void LaterEvent(UINT16 const quote, char const* const part)
{
	SLOGI("Delayed quote {#x} of Unfinished Business comes in stage {}", quote, part);
}

}


namespace UB
{

bool DoNPCAction(UINT8 const npc, UINT16 const action, UINT8 const quote)
{
	switch (action)
	{
		case NPC_ACTION_TRIGGER_JERRY_CONVERSATION_WITH_PGC_1:
			// Only in the talk after the crash, not again after its end
			if (GetJerryTalk() == JerryTalk::Talking) TalkAboutTheCrash();
			return true;

		case NPC_ACTION_TRIGGER_JERRY_CONVERSATION_WITH_PGC_2:
			EndJerrysTalk();
			DeleteTalkingMenu();
			return true;

		case 303:
			// Not used, the original has no code for it either
			SLOGD("NPC action 303 of {}, record {}, does nothing in Unfinished Business", npc, quote);
			return true;

		case NPC_ACTION_LEAVING_NPC_TALK_MENU:
			SetFactTrue(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES);
			return true;

		case NPC_ACTION_BIGGENS_DETONATES_BOMBS:
			Later(action, "5d");
			return true;

		case NPC_ACTION_TEX_FLUSHES_TOILET:
			FlushTexsToilet();
			return true;

		case NPC_ACTION_MARK_TEX_AS_ALREADY_INTRODUCED_HIMSELF:
			MarkTexIntroduced();
			return true;

		case NPC_ACTION_MAKE_TEX_CAMOED:
			CamouflageTex();
			return true;

		case NPC_ACTION_RAUL_BLOWS_HIMSELF_UP:
			BlowUpRaul();
			return true;

		case NPC_ACTION_HAVE_DEALER_OPEN_BUY_SELL_SCREEN:
			OpenTradeScreen(npc);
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
			// Not while Raul is about to blow himself up
			if (!WasRaulBlownUp()) SayQuoteAboutCharacter(npc, QUOTE_JOINING_CAUSE_BUDDY_2_ON_TEAM);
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


void DelayedMercQuote(UINT16 const profile, UINT16 const quote, UINT32 const when)
{
	AddStrategicEventUsingSeconds(EVENT_UB_DELAYED_MERC_QUOTE, when, profile + (static_cast<UINT32>(quote) << 16));
}


void SayDelayedMercQuote(UINT32 const event_param)
{
	UINT16 const profile = event_param & 0xFFFF;
	UINT16 const quote   = event_param >> 16;

	if (quote < DQ_NORMAL_DELAYED_QUOTE)
	{
		SOLDIERTYPE const* const s = FindSoldierByProfileID(static_cast<ProfileID>(profile));
		if (!s) return;

		// "Brr, it's cold" belongs to the crash site. Fixed: the original
		// tests "x != 7 || y != 8 && z != 0", so a merc who had gone north
		// or south on the surface still said it.
		if (quote == QUOTE_DEPARTING_COMMENT_CONTRACT_NOT_RENEWED_OR_48_OR_MORE &&
			s->sSector != CRASH_SITE_SECTOR)
		{
			return;
		}

		TacticalCharacterDialogue(s, quote);
		return;
	}

	switch (quote)
	{
		case DQ_JERRY_BROKE_TRANSMITTER:
			JerryBrokeTransmitter();
			break;

		case DQ_MORRIS_NOTE_NEW_MERC_DELAY:
		case DQ_MORRIS_NOTE_DISPLAY_NOTE_1:
		case DQ_MORRIS_NOTE_DISPLAY_NOTE_2:
		case DQ_NEW_MERC_SAY_NOTE_QUOTES:
			LaterEvent(quote, "5e");
			break;

		case DQ_START_EVERYONE_TALKING_AT_END_OF_GAME:
			LaterEvent(quote, "5f");
			break;

		case DQ_SHOW_RADIO_LOCATOR:
		case DQ_FADE_OUT_TO_END_GAME_CINEMATIC:
			// Stage 3c shows the locator of the door and fades out to the
			// ending without this event
			SLOGD("Delayed quote {#x} of Unfinished Business is not used", quote);
			break;

		default:
			SLOGW("Unknown delayed quote {#x} of Unfinished Business for profile {}", quote, profile);
			break;
	}
}


void EndJerrysTalk()
{
	// Once only: his record 11 may still come after the talk has ended, such
	// as after loading or once the talk was cut off
	if (GetJerryTalk() != JerryTalk::Talking) return;

	// PerformJerryMiloAction302 of the original. Fixed: it collects the
	// mercs into room for three, so a fourth one overran it.
	std::vector<SOLDIERTYPE*> const mercs = QualifiedMercsInSector();
	if (!mercs.empty())
	{
		UINT32 const n = static_cast<UINT32>(mercs.size());
		UINT32 const lame = Random(n);
		TacticalCharacterDialogue(mercs[lame], QUOTE_LAME_REFUSAL);
		UINT32 cold = lame;
		if (n > 1)
		{
			do cold = Random(n); while (cold == lame);
		}
		DelayedMercQuote(mercs[cold]->ubProfile, QUOTE_DEPARTING_COMMENT_CONTRACT_NOT_RENEWED_OR_48_OR_MORE, GetWorldTotalSeconds() + 15);
	}

	// HandleMercArrivesQuotesFromHeliCrashSequence of the original
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE) HandleMercArrivesQuotes(*s);
	}
	SetJerryTalk(JerryTalk::Done);
}

}
