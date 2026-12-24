#include "SelfTest_RaulSuicide.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Arms_Dealer.h"
#include "Arms_Dealer_Init.h"
#include "Auto_Resolve.h"
#include "Dialogue_Control.h"
#include "Facts.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Items.h"
#include "JAScreens.h"
#include "Map_Screen_Interface_Bottom.h"
#include "NPC.h"
#include "Overhead.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "ScreenIDs.h"
#include "Soldier_Ani.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "UB_Dealers.h"
#include "UB_Dialogue.h"
#include "UB_Items.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"
#include "World_Items.h"

#include <string_theory/format>

#include <algorithm>
#include <utility>
#include <vector>

using SelfTest::Check;

namespace
{

/** Raul in Unfinished Business, Perko in Jagged Alliance 2 */
constexpr ProfileID DEALER = 74;
static_assert(DEALER == UB::RAUL);
/** Raul's record that runs action 306, after he has been threatened */
constexpr UINT8 RAUL_BLOWS_UP_RECORD = 21;
/** Raul's sector and the one the squad comes from */
SGPSector const I11(11, 9);
SGPSector const I10(10, 9);
/** Frames to wait for the squad, the explosion and the dead */
constexpr int WAIT_FRAMES = 1000;
/** Frames to wait in Jagged Alliance 2 for the helicopter to drop the squad */
constexpr int HELICOPTER_FRAMES = 2000;
/** The traps on the goods of dead Raul */
constexpr INT8 LOWEST_TRAP = 4;
constexpr INT8 HIGHEST_TRAP = 9;
constexpr INT8 MONEY_TRAP = 10;


std::vector<std::pair<UINT8, UINT16>> gQuotes;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}


/** The mercs who have said the quote */
std::vector<UINT8> Speakers(UINT16 const quote)
{
	std::vector<UINT8> speakers;
	for (auto const& [character, q] : gQuotes)
	{
		if (q == quote) speakers.push_back(character);
	}
	return speakers;
}


/** Which items lie in the world, to find those that come later */
std::vector<bool> WorldItemsNow()
{
	std::vector<bool> exists;
	for (WORLDITEM const& w : gWorldItems) exists.push_back(w.fExists);
	return exists;
}


/** The items that have come into the world since then */
std::vector<OBJECTTYPE> NewWorldItems(std::vector<bool> const& before)
{
	std::vector<OBJECTTYPE> items;
	for (size_t i = 0; i != gWorldItems.size(); ++i)
	{
		bool const existed = i < before.size() && before[i];
		if (gWorldItems[i].fExists && !existed) items.push_back(gWorldItems[i].o);
	}
	return items;
}


/** The dealer, who has to be there */
SOLDIERTYPE& Dealer()
{
	SOLDIERTYPE* const s = FindSoldierByProfileID(DEALER);

	Check(s != nullptr, "the dealer is in the sector");
	return *s;
}


/** The dealer carries nothing, so whatever comes into the world when he dies
 * is from his goods */
void EmptyPockets(SOLDIERTYPE& s)
{
	for (OBJECTTYPE& o : s.inv) o = OBJECTTYPE{};
}


/** Something of every kind in the dealer's goods, and cash */
struct Goods
{
	bool barrett;
	UINT32 cash;
};

Goods GoodsOf(ArmsDealerID const slot)
{
	return { gArmsDealersInventory[slot][UB::BARRETT].ubTotalItems > 0, gArmsDealerStatus[slot].uiArmsDealersCash };
}


/** The dealer dies the way the game lets everybody die who has no life left */
void Kill(SOLDIERTYPE& s)
{
	s.bLife = 0;
	BOOLEAN made_corpse;
	HandleSoldierDeath(&s, &made_corpse);
	Check(s.uiStatusFlags & SOLDIER_DEAD, "the dealer is dead");
}


/** The dealer has dropped his goods and cash, with traps or without. With
 * traps every item has one of 4 to 9 and the money 10. */
void CheckDrop(std::vector<OBJECTTYPE> const& items, UINT32 const cash, UINT16 const item, bool const traps)
{
	Check(!items.empty(), "the dealer drops his goods");
	bool money = false;
	bool found = false;
	for (OBJECTTYPE const& o : items)
	{
		if (o.usItem == MONEY)
		{
			money = true;
			Check(o.uiMoneyAmount == cash, ST::format("the dealer drops his cash of {}, not {}", cash, o.uiMoneyAmount));
			Check(o.bTrap == (traps ? MONEY_TRAP : 0), ST::format("the cash has a trap of {}", o.bTrap));
			continue;
		}
		if (o.usItem == item) found = true;
		if (traps)
		{
			Check(LOWEST_TRAP <= o.bTrap && o.bTrap <= HIGHEST_TRAP, ST::format("item {} has a trap of 4 to 9, not {}", o.usItem, o.bTrap));
		}
		else
		{
			Check(o.bTrap == 0, ST::format("item {} has no trap, not {}", o.usItem, o.bTrap));
		}
	}
	Check(money == (cash > 0), "the cash lies there");
	Check(found, ST::format("item {} of the dealer's goods lies there", item));
}


/** The squad goes from the map into the tactical view of I11, as the test
 * bloodcats-betty enters I10. Returns true once it is there. */
bool EnterI11()
{
	static enum { MAP, PLACED, ENTERING } step = MAP;
	static int frames = 0;
	switch (step)
	{
		case MAP:
			if (!SelfTest::IsSettledIn(MAP_SCREEN)) return false;
			EliminateAllEnemies(I11);
			SelfTest::Place(I11, I10);
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (s->sSector != I11) PlaceGroupInSector(*GetGroup(s->ubGroupID), I10, I11, false);
			}
			frames = 0;
			step = PLACED;
			return false;

		case PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < WAIT_FRAMES, "the squad can enter I11");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			step = ENTERING;
			return false;

		case ENTERING:
			if (guiCurrentScreen != GAME_SCREEN) return false;
			SelfTest::CheckSquadIn(I11);
			step = MAP;
			return true;
	}
	return false;
}


/** Nobody talks, no battle, no message box waits */
bool Quiet()
{
	if (guiCurrentScreen == MSG_BOX_SCREEN)
	{
		if (SelfTest::IsSettledIn(MSG_BOX_SCREEN)) SelfTest::PressKey(SDLK_RETURN);
		return false;
	}
	return DialogueQueueIsEmptyAndNobodyIsTalking() && !(gTacticalStatus.uiFlags & INCOMBAT) && !gTacticalStatus.fEnemyInSector;
}


/** A loaded game, back in the tactical view */
void Load(ST::string const& name)
{
	LoadSavedGame(name);
	// The load screen does the same at the end
	UnPauseGame();
	EnterTacticalScreen();
}


/** Jagged Alliance 2: Perko, in the slot of Raul, drops his goods and cash
 * without traps, and nobody says anything about it */
void CheckPerkosDeath()
{
	SelfTest::AddDealer(DEALER);
	SOLDIERTYPE& perko = Dealer();
	EmptyPockets(perko);
	// Perko repairs, so the goods go in as from the player
	OBJECTTYPE glock;
	CreateItem(GLOCK_17, 100, &glock);
	AddObjectToArmsDealerInventory(ARMS_DEALER_PERKO, &glock);
	if (gArmsDealerStatus[ARMS_DEALER_PERKO].uiArmsDealersCash == 0) gArmsDealerStatus[ARMS_DEALER_PERKO].uiArmsDealersCash = 500;
	UINT32 const cash = gArmsDealerStatus[ARMS_DEALER_PERKO].uiArmsDealersCash;
	std::vector<bool> const before = WorldItemsNow();
	gQuotes.clear();
	gOnCharacterDialogue = RecordQuote;
	Kill(perko);
	gOnCharacterDialogue = nullptr;
	CheckDrop(NewWorldItems(before), cash, GLOCK_17, false);
	Check(Speakers(QUOTE_GREETING).empty() && Speakers(QUOTE_SMALL_TALK).empty(), "nobody talks about Perko's death");
}

}


bool SelfTest::RaulSuicideStep()
{
	static enum { START, LAND, PERKO, ENTER, QUIET, BLOWING_UP, LOADED_BEFORE, LOADED_AFTER } phase = START;
	static int frames;
	static std::vector<bool> before;
	// Leaving the talk with Raul has been tried
	static bool left;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LAND);
			return false;

		case LAND:
			if (!Land()) return false;
			if (!UB::IsActive())
			{
				frames = 0;
				SELFTEST_PHASE(PERKO);
				return false;
			}
			// Raul is not in the landing sector
			Check(FindSoldierByProfileID(UB::RAUL) == nullptr, "Raul is not in the landing sector");
			Check(UB::DoNPCAction(UB::RAUL, UB::NPC_ACTION_RAUL_BLOWS_HIMSELF_UP, RAUL_BLOWS_UP_RECORD), "Unfinished Business handles action 306");
			Check(!UB::WasRaulBlownUp(), "action 306 outside Raul's sector does nothing");
			LeaveSector();
			SELFTEST_PHASE(ENTER);
			return false;

		case PERKO:
		{
			// The squad has landed by helicopter, the merc can be selected once he stands
			SOLDIERTYPE& merc = FirstMerc();
			SelectSoldier(&merc, SELSOLDIER_FORCE_RESELECT);
			if (GetSelectedMan() != &merc)
			{
				Check(++frames < HELICOPTER_FRAMES, "the merc can be selected");
				return false;
			}
			CheckPerkosDeath();
			return true;
		}

		case ENTER:
			if (!EnterI11()) return false;
			frames = 0;
			SELFTEST_PHASE(QUIET);
			return false;

		case QUIET:
		{
			if (!Quiet())
			{
				Check(++frames < WAIT_FRAMES, "the mercs stop talking in I11");
				return false;
			}
			SOLDIERTYPE& raul = Dealer();
			Check(raul.bInSector && raul.bLife >= OKLIFE, "Raul is in his shop in I11");
			EmptyPockets(raul);
			Check(SaveGame("raul-before", "raul-before"), "the game can be saved before Raul blows himself up");

			Goods const goods = GoodsOf(ARMS_DEALER_RAUL);
			Check(goods.barrett && goods.cash > 0, "Raul has the Barrett and cash");
			before = WorldItemsNow();
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			// As at the end of his threats (record 16)
			SetFactTrue(FACT_PLAYER_THREATENED_RAUL_COUPLE_TIMES);
			TriggerNPCRecord(UB::RAUL, RAUL_BLOWS_UP_RECORD);
			left = false;
			frames = 0;
			SELFTEST_PHASE(BLOWING_UP);
			return false;
		}

		case BLOWING_UP:
		{
			if (UB::WasRaulBlownUp() && !left)
			{
				// Right after action 306 the talk with Raul closes, while the
				// grenade is still on its way. After action 304 (fact 413) a
				// merc would say something about him and clear the fact.
				SOLDIERTYPE const* const raul = FindSoldierByProfileID(UB::RAUL);
				Check(raul && raul->bLife > 0, "Raul is still there right after action 306");
				SetFactTrue(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES);
				UB::CheckQuotesWhenLeavingDealer(UB::RAUL, false);
				Check(Speakers(QUOTE_JOINING_CAUSE_BUDDY_2_ON_TEAM).empty() && CheckFact(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES, 0),
					"leaving Raul brings no quote about him once he blows himself up");
				SetFactFalse(FACT_MERC_SAY_QUOTE_WHEN_TALK_MENU_CLOSES);
				left = true;
			}
			// The dead leave the list of soldiers after a while. The mercs
			// may still be talking about it.
			if (GetProfile(UB::RAUL).bMercStatus != MERC_IS_DEAD)
			{
				Check(++frames < WAIT_FRAMES, ST::format("Raul dies of his grenade (blown up: {}, life {})", UB::WasRaulBlownUp(), GetProfile(UB::RAUL).bLife));
				return false;
			}
			Check(left, "the test has seen Raul after action 306");
			Check(UB::WasRaulBlownUp(), "Raul has blown himself up");
			std::vector<OBJECTTYPE> const items = NewWorldItems(before);
			Check(items.empty(), ST::format("Raul leaves no goods and no cash, not {} items", items.size()));

			std::vector<UINT8> const greeting = Speakers(QUOTE_GREETING);
			std::vector<UINT8> const small_talk = Speakers(QUOTE_SMALL_TALK);
			Check(greeting.size() == 1 && small_talk.size() == 1,
				ST::format("one merc says that Raul blew himself up and one that the goods are gone, not {} and {}", greeting.size(), small_talk.size()));
			for (UINT8 const p : { greeting.front(), small_talk.front() })
			{
				SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(p);
				Check(s && UB::IsQualifiedMerc(*s), "the merc who talks about Raul has the quotes of Unfinished Business");
			}
			if (UB::QualifiedMercsInSector().size() >= 2)
			{
				Check(greeting.front() != small_talk.front(), "two mercs talk about Raul");
			}

			gOnCharacterDialogue = nullptr;

			Check(SaveGame("raul-after", "raul-after"), "the game can be saved after Raul blew himself up");
			Load("raul-before");
			SELFTEST_PHASE(LOADED_BEFORE);
			return false;
		}

		case LOADED_BEFORE:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(!UB::WasRaulBlownUp(), "the save from before does not know that Raul blew himself up");
			SOLDIERTYPE& raul = Dealer();
			Check(raul.bLife >= OKLIFE, "Raul lives in the save from before");
			Goods const goods = GoodsOf(ARMS_DEALER_RAUL);
			Check(goods.barrett && goods.cash > 0, "Raul has the Barrett and cash again");
			EmptyPockets(raul);
			before = WorldItemsNow();
			gQuotes.clear();
			gOnCharacterDialogue = RecordQuote;
			Kill(raul);
			gOnCharacterDialogue = nullptr;
			CheckDrop(NewWorldItems(before), goods.cash, UB::BARRETT, true);
			Check(Speakers(QUOTE_GREETING).empty() && Speakers(QUOTE_SMALL_TALK).empty(), "nobody talks about Raul killed otherwise");
			Load("raul-after");
			SELFTEST_PHASE(LOADED_AFTER);
			return false;
		}

		case LOADED_AFTER:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(UB::WasRaulBlownUp(), "the save keeps that Raul blew himself up");
			return true;
	}
	return false;
}
