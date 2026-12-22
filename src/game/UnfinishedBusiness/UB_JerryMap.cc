#include "UB_JerryMap.h"

#include "Dialogue_Control.h"
#include "Game_Clock.h"
#include "Game_Init.h"
#include "Map_Screen_Interface.h"
#include "MapScreen.h"
#include "Overhead.h"
#include "SaveLoadGameStates.h"
#include "Timer_Control.h"
#include "UB_GameStart.h"
#include "UB_MainQuest.h"

namespace
{

constexpr char SAID_KEY[] = "ub.jerry.map_quotes";
/** Jerry speaks this many milliseconds after the map has opened, as in the
 * original */
constexpr UINT32 GREETING_DELAY  = 1100;
constexpr UINT32 FULL_LOAD_DELAY = 500;

/** The quote that Jerry is about to say, and since when and for how long */
UB::MiloQuote g_waiting = UB::MILO_NO_QUOTE;
UINT32 g_waiting_since = 0;
UINT32 g_waiting_delay = 0;

/** Jerry has said HEADED_TO_TRACONA: the map leaves for the crash once
 * nobody talks any more. The original requests the exit right after the
 * quote, from the dialogue queue, which no longer lets the map go then. */
bool g_heading_off = false;


bool Has(UINT32 const said, UB::MiloQuote const quote)
{
	return (said & (1u << quote)) != 0;
}


UINT32 SaidQuotes()
{
	if (!g_gameStates.HasKey(SAID_KEY)) return 0;
	return static_cast<UINT32>(g_gameStates.Get<int32_t>(SAID_KEY));
}


void HeadOff()
{
	g_heading_off = true;
}


/** JerryMiloTalk of the original: Jerry speaks from his face on the map */
void Talk(UB::MiloQuote const quote)
{
	CharacterDialogue(UB::JERRY, quote, GetExternalNPCFace(UB::JERRY), DIALOGUE_EXTERNAL_NPC_UI, FALSE);
	if (quote == UB::MILO_QUOTE__HEADED_TO_TRACONA_QUOTE)
	{
		DialogueEvent::Add(new DialogueEventCallback<HeadOff>());
	}
	UB::JerrySaidMapQuote(quote);
	fTeamPanelDirty = TRUE;
}


void TalkLater(UB::MiloQuote const quote, UINT32 const delay)
{
	g_waiting       = quote;
	g_waiting_since = GetJA2Clock();
	g_waiting_delay = delay;
}

}


namespace UB
{

MiloQuote GreetingPart2(UINT const mercs, UINT32 const said)
{
	// DoesPlayerHaveExactly6MercsAndNotSaidQuoteBefore of the original
	if (mercs == 6 && !Has(said, MILO_QUOTE__ALREADY_HAS_6_MERCS) && !Has(said, MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS))
	{
		return MILO_QUOTE__ALREADY_HAS_6_MERCS;
	}
	return MILO_QUOTE__OPENING_GREETING_PART_2;
}


MiloQuote JerrysAnswerToLeaving(UINT const mercs, UINT32 const said)
{
	if (mercs > 6)
	{
		return Has(said, MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS) ?
			MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS_2ND_TIME : MILO_QUOTE__PLAYER_HAS_MORE_THEN_6_MERCS;
	}
	if (mercs < 6 && !Has(said, MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS))
	{
		return MILO_QUOTE__PLAYER_HAS_LESS_THEN_6_MERCS;
	}
	return MILO_QUOTE__HEADED_TO_TRACONA_QUOTE;
}


bool DoesJerryLetTheSquadGo(UINT const mercs, UINT32 const said)
{
	return Has(said, MILO_QUOTE__HEADED_TO_TRACONA_QUOTE) && mercs <= 6;
}


bool HasJerrySaidMapQuote(MiloQuote const quote)
{
	return Has(SaidQuotes(), quote);
}


void JerrySaidMapQuote(MiloQuote const quote)
{
	g_gameStates.Set(SAID_KEY, static_cast<int32_t>(SaidQuotes() | 1u << quote));
}


bool IsJerryMapTalkDue()
{
	return DidGameJustStart() && !WasHeliCrashVideoPlayed();
}


void JerryOnEnteringMap()
{
	if (!IsJerryMapTalkDue()) return;

	if (!HasJerrySaidMapQuote(MILO_QUOTE__OPENING_GREETING_PART_1))
	{
		TalkLater(MILO_QUOTE__OPENING_GREETING_PART_1, GREETING_DELAY);
	}
	// DidPlayerInitiallyHaveLessThen6MercsAndNowHaveExactly6AndHasntSaidFullLoadQuote
	else if (NumberOfMercsOnPlayerTeam() == 6 &&
		HasJerrySaidMapQuote(MILO_QUOTE__OPENING_GREETING_PART_2) &&
		!HasJerrySaidMapQuote(MILO_QUOTE__ALREADY_HAS_6_MERCS))
	{
		TalkLater(MILO_QUOTE__ALREADY_HAS_6_MERCS, FULL_LOAD_DELAY);
	}
}


void HandleJerryMapQuotes()
{
	if (!IsJerryMapTalkDue())
	{
		ForgetJerrysWaitingQuote();
		return;
	}

	if (g_heading_off && DialogueQueueIsEmptyAndNobodyIsTalking() && AnyMercsHired() && RequestHeliCrashVideo())
	{
		g_heading_off = false;
	}

	if (g_waiting == MILO_NO_QUOTE || GetJA2Clock() - g_waiting_since <= g_waiting_delay) return;
	MiloQuote const quote = g_waiting;
	g_waiting = MILO_NO_QUOTE;
	// A game loaded in the meantime may have heard it already
	if (HasJerrySaidMapQuote(quote)) return;

	Talk(quote);
	if (quote == MILO_QUOTE__OPENING_GREETING_PART_1)
	{
		Talk(GreetingPart2(NumberOfMercsOnPlayerTeam(), SaidQuotes()));
	}
}


void ForgetJerrysWaitingQuote()
{
	g_waiting     = MILO_NO_QUOTE;
	g_heading_off = false;
}


bool WillJerryLetTheSquadGo()
{
	// Once he has headed off, the time passes, also when the map was left
	// before the crash: then the video plays at the next try to go.
	return !IsJerryMapTalkDue() || DoesJerryLetTheSquadGo(NumberOfMercsOnPlayerTeam(), SaidQuotes());
}


void JerrySaysWhyTheSquadCannotGo()
{
	Talk(JerrysAnswerToLeaving(NumberOfMercsOnPlayerTeam(), SaidQuotes()));
}


bool JerryAsksForMercs()
{
	if (!IsJerryMapTalkDue() || NumberOfMercsOnPlayerTeam() != 0) return false;
	Talk(MILO_QUOTE__PLAYER_HAS_NO_MERCS);
	return true;
}

}
