#include "UB_Laptop.h"

#include "Arms_Dealer.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "GameInstance.h"
#include "Items.h"
#include "JAScreens.h"
#include "Laptop.h"
#include "Map_Screen_Interface.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGameStates.h"
#include "ScreenIDs.h"
#include "ShopKeeper_Interface.h"
#include "Soldier_Control.h"
#include "Strategic_Merc_Handler.h"
#include "UB_Items.h"
#include "UB_Mercs.h"
#include "UB_QuestMails.h"
#include "UnfinishedBusiness.h"

namespace
{

/** The I.M.P. reminder was due while the laptop was broken */
constexpr char IMP_REMINDER_KEY[] = "ub.laptop.imp_reminder_held";
/** A merc has said that the laptop works, JA_GF__PLAYER_SAID_LAPTOP_FIXED_QUOTE
 * of the original */
constexpr char FIXED_QUOTE_KEY[] = "ub.laptop.fixed_quote";
/** Frames counted towards the message that the player has lost,
 * ubDisplayPlayerLostMsgBox of the original */
constexpr char PLAYER_LOST_KEY[] = "ub.laptop.player_lost";

/** The message about the transmitter, only while the trade screen is open */
UB::TransmitterMessage g_transmitter_message = UB::TransmitterMessage::None;
bool g_waited_a_frame = false;


bool Flag(char const* const key)
{
	return g_gameStates.HasKey(key) && g_gameStates.Get<bool>(key);
}


void FitTransmitter()
{
	g_transmitter_message = UB::TransmitterMessage::None;
	EndQuest(QUEST_FIX_LAPTOP, SGPSector(-1, -1));
}


void TransmitterMessageClosed(MessageBoxReturnValue)
{
	FitTransmitter();
}

}


namespace UB
{

bool IsLaptopBroken()
{
	return IsActive() && gubQuest[QUEST_FIX_LAPTOP] == QUESTINPROGRESS;
}


bool HoldBackImpReminder()
{
	if (!IsLaptopBroken()) return false;
	g_gameStates.Set(IMP_REMINDER_KEY, true);
	return true;
}


void OnLaptopFixed()
{
	SendQuestMailsOfFixedLaptop();
	HandleAddingAnyAimAwayEmailsWhenLaptopGoesOnline();
	// The original sends the reminder here if the minutes of the game are
	// past the hour it is due on the second day, but it compares them with
	// the hour alone (8:00-12:00 of day 0), which is always so. Fixed: it
	// comes if it was due and held back.
	if (Flag(IMP_REMINDER_KEY))
	{
		g_gameStates.Set(IMP_REMINDER_KEY, false);
		HaventMadeImpMercEmailCallBack();
	}
	// The mails on the sectors entered while it was broken
	SendSectorMails(nullptr, true);
}


bool KeepTransmitterFromPlayer(INT8 const dealer, UINT16 const item)
{
	if (dealer != ARMS_DEALER_BETTY || item != LAPTOP_TRANSMITTER || !IsLaptopBroken()) return false;
	g_transmitter_message = TransmitterMessage::Due;
	g_waited_a_frame = false;
	return true;
}


void HandleTransmitterMessage()
{
	if (g_transmitter_message != TransmitterMessage::Due) return;
	if (!g_waited_a_frame)
	{
		g_waited_a_frame = true;
		return;
	}
	g_transmitter_message = TransmitterMessage::Shown;
	DoSkiMessageBox(*GCM->getNewString(NS_TRANSMITTER_FITTED_TO_LAPTOP), SHOPKEEPER_SCREEN, MSG_BOX_FLAG_OK, TransmitterMessageClosed);
}


TransmitterMessage GetTransmitterMessage()
{
	return g_transmitter_message;
}


void OnLeavingTradeScreen()
{
	// Left before the message came: the transmitter is in the laptop all the same
	if (g_transmitter_message != TransmitterMessage::None) FitTransmitter();

	if (gubQuest[QUEST_FIX_LAPTOP] != QUESTDONE || Flag(FIXED_QUOTE_KEY)) return;
	if (SOLDIERTYPE const* const s = RandomQualifiedMerc())
	{
		TacticalCharacterDialogue(s, QUOTE_SPARE2);
	}
	// Also if nobody was there to say it, as in the original
	g_gameStates.Set(FIXED_QUOTE_KEY, true);
}


bool HasLaptopFixedQuoteCome()
{
	return Flag(FIXED_QUOTE_KEY);
}


void BreakLaptopOfOldSave()
{
	if (gubQuest[QUEST_FIX_LAPTOP] != QUESTNOTSTARTED) return;
	bool carried = false;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (FindObj(s, LAPTOP_TRANSMITTER) != NO_SLOT) carried = true;
	}
	if (carried)
	{
		// The merc keeps it, as an ordinary item once the quest is done
		gubQuest[QUEST_FIX_LAPTOP] = QUESTDONE;
		g_gameStates.Set(FIXED_QUOTE_KEY, true);
		return;
	}
	StartQuest(QUEST_FIX_LAPTOP, SGPSector(-1, -1));
}


void CheckWhetherPlayerHasLost()
{
	// The original asks whether the quest is done, which it is not before
	// the crash either, when no merc can die.
	if (!IsLaptopBroken()) return;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bLife > 0) return;
	}
	// Starts the count again, also after the message has come: each loss
	// brings it once more, as in the original
	g_gameStates.Set(PLAYER_LOST_KEY, static_cast<int32_t>(1));
}


int GetPlayerLostFrames()
{
	if (!g_gameStates.HasKey(PLAYER_LOST_KEY)) return 0;
	return g_gameStates.Get<int32_t>(PLAYER_LOST_KEY);
}


void HandlePlayerLostMessage()
{
	int const frames = GetPlayerLostFrames();
	if (frames == 0 || frames >= PLAYER_LOST_FRAMES || guiCurrentScreen == MSG_BOX_SCREEN) return;
	g_gameStates.Set(PLAYER_LOST_KEY, static_cast<int32_t>(frames + 1));
	if (frames + 1 == PLAYER_LOST_FRAMES)
	{
		DoMapMessageBox(MSG_BOX_BASIC_STYLE, *GCM->getNewString(NS_NO_MERCS_AND_NO_LAPTOP), MAP_SCREEN, MSG_BOX_FLAG_OK, nullptr);
	}
}

}
