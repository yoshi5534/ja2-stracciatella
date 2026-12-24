#include "SelfTest_BloodcatsBetty.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Animation_Data.h"
#include "Arms_Dealer.h"
#include "Arms_Dealer_Init.h"
#include "Auto_Resolve.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Directories.h"
#include "Faces.h"
#include "Facts.h"
#include "FileMan.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "History.h"
#include "Interface_Dialogue.h"
#include "Items.h"
#include "JAScreens.h"
#include "Map_Screen_Interface_Bottom.h"
#include "NPC.h"
#include "NPCQuoteInfo.h"
#include "Overhead.h"
#include "Quests.h"
#include "ScreenIDs.h"
#include "Soldier_Add.h"
#include "Soldier_Ani.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Profile.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "UB_Dealers.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <utility>
#include <vector>

using SelfTest::Check;
using SelfTest::SkipLine;
using SelfTest::TalkMenuWaits;

namespace
{

constexpr ProfileID BETTY = 73;
/** Betty's answer to Buy/Sell, which starts quest 25 */
constexpr UINT8 BETTY_BUY_SELL = 14;
/** Betty's first words once her bloodcats are dead: she ends quest 25 */
constexpr UINT8 BETTY_CATS_DEAD = 15;
/** The first part of the town, Betty's shop with the bloodcats, and the
 * sector the squad comes from */
SGPSector const I10(10, 9);
SGPSector const I9(9, 9);
/** Frames to wait for the mercs and for Betty to finish talking */
constexpr int TALK_FRAMES = 1000;


/** What the dealer has and has ordered, item by item */
std::vector<std::pair<UINT8, UINT8>> Goods(ArmsDealerID const slot)
{
	std::vector<std::pair<UINT8, UINT8>> goods;
	for (UINT16 i = 0; i != MAXITEMS; ++i)
	{
		DEALER_ITEM_HEADER const& h = gArmsDealersInventory[slot][i];
		goods.emplace_back(h.ubTotalItems, h.ubQtyOnOrder);
	}
	return goods;
}


UINT8 Stock(UINT16 const item)
{
	return gArmsDealersInventory[ARMS_DEALER_BETTY][item].ubTotalItems;
}


std::vector<std::pair<UINT8, UINT16>> gQuotes;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}


/** Who has said that the bloodcats are dead */
std::vector<UINT8> CatsDeadSpeakers()
{
	std::vector<UINT8> speakers;
	for (auto const& [character, quote] : gQuotes)
	{
		if (quote == QUOTE_RENEW_REFUSAL_DUE_TO_LACK_OF_FUNDS) speakers.push_back(character);
	}
	return speakers;
}


/** The bloodcat dies the way the game lets everybody die who has no life
 * left, which reaches ProcessQueenCmdImplicationsOfDeath(). Bloodcats are
 * neutral until they have seen the squad (MakeBloodcatsHostile()). */
void Kill(SOLDIERTYPE& s)
{
	if (s.bNeutral) SetSoldierNonNeutral(&s);
	s.bLife = 0;
	BOOLEAN made_corpse;
	HandleSoldierDeath(&s, &made_corpse);
	Check(s.uiStatusFlags & SOLDIER_DEAD, "the bloodcat is dead");
}


/** The living bloodcats on the map */
std::vector<SOLDIERTYPE*> Bloodcats()
{
	std::vector<SOLDIERTYPE*> cats;
	FOR_EACH_IN_TEAM(s, CREATURE_TEAM)
	{
		if (s->bInSector && s->bLife > 0 && s->ubBodyType == BLOODCAT) cats.push_back(s);
	}
	return cats;
}


/** A bloodcat in the loaded sector, which is not I10, as the strategic map
 * knows it, dies. Nothing happens to Betty, or to Devin in Jagged Alliance 2. */
void KillBloodcatElsewhere()
{
	Check(gWorldSector != I10, "the squad is not in I10");
	SECTORINFO& info = SectorInfo[gWorldSector.AsByte()];
	INT8 const cats_before = info.bBloodCats;
	info.bBloodCats = 1;
	SOLDIERTYPE* const cat = TacticalCreateCreature(BLOODCAT);
	Check(cat != nullptr, "a bloodcat can be created");
	cat->sInsertionGridNo = SelfTest::FirstMerc().sGridNo;
	AddSoldierToSector(cat);
	auto const goods = Goods(ARMS_DEALER_BETTY);
	Kill(*cat);
	Check(info.bBloodCats == 0, ST::format("the dead bloodcat has left {}", gWorldSector.AsShortString()));
	Check(!CheckFact(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS, 0), ST::format("a bloodcat in {} does not set fact 420", gWorldSector.AsShortString()));
	Check(Goods(ARMS_DEALER_BETTY) == goods, UB::IsActive() ? "Betty gets nothing for a bloodcat elsewhere" : "Devin's goods stay as they are");
	info.bBloodCats = cats_before;
}


/** The squad goes from the map into the tactical view of I10, as the
 * laptopquest test enters its sectors. Returns true once it is there. */
bool EnterI10()
{
	static enum { MAP, PLACED, ENTERING } step = MAP;
	static int frames = 0;
	switch (step)
	{
		case MAP:
			if (!SelfTest::IsSettledIn(MAP_SCREEN)) return false;
			EliminateAllEnemies(I10);
			SelfTest::Place(I10, I9);
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (s->sSector != I10) PlaceGroupInSector(*GetGroup(s->ubGroupID), I9, I10, false);
			}
			frames = 0;
			step = PLACED;
			return false;

		case PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < TALK_FRAMES, "the squad can enter I10");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			step = ENTERING;
			return false;

		case ENTERING:
			if (guiCurrentScreen != GAME_SCREEN) return false;
			SelfTest::CheckSquadIn(I10);
			step = MAP;
			return true;
	}
	return false;
}


/** The bloodcats of I10 on its map, as many as the strategic map has */
void CheckBloodcatsOfI10()
{
	INT8 const strategic = SectorInfo[I10.AsByte()].bBloodCats;
	size_t const on_map = Bloodcats().size();
	Check(strategic > 1, ST::format("I10 has bloodcats on the strategic map, {}", strategic));
	Check(on_map == static_cast<size_t>(strategic), ST::format("the map of I10 has the {} bloodcats of the strategic map, not {}", strategic, on_map));
}


/** All bloodcats of I10 die. The last one brings fact 420, Betty's goods and
 * the quote of a merc. */
void KillBloodcatsOfI10()
{
	gQuotes.clear();
	gOnCharacterDialogue = RecordQuote;
	std::vector<SOLDIERTYPE*> const cats = Bloodcats();
	for (size_t i = 0; i != cats.size(); ++i)
	{
		bool const last = i + 1 == cats.size();
		Kill(*cats[i]);
		Check(SectorInfo[I10.AsByte()].bBloodCats == static_cast<INT8>(cats.size() - i - 1), "the dead bloodcat has left I10");
		if (!last)
		{
			Check(!CheckFact(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS, 0), "fact 420 waits for the last bloodcat");
			Check(Stock(FIRSTAIDKIT) == 0 && Stock(MEDICKIT) == 0, "Betty has no first aid kits and no medikits while bloodcats live");
			Check(CatsDeadSpeakers().empty(), "nobody says that the bloodcats are dead while some live");
		}
	}
	gOnCharacterDialogue = nullptr;

	Check(CheckFact(FACT_PLAYER_KILLED_ALL_BETTYS_BLOODCATS, 0), "the last bloodcat sets fact 420");
	Check(Stock(FIRSTAIDKIT) > 0 && Stock(MEDICKIT) > 0,
		ST::format("Betty has first aid kits and medikits at once, {} and {}", Stock(FIRSTAIDKIT), Stock(MEDICKIT)));
	std::vector<UINT8> const speakers = CatsDeadSpeakers();
	Check(speakers.size() == 1, ST::format("one merc says that the bloodcats are dead, not {}", speakers.size()));
	SOLDIERTYPE const* const s = FindSoldierByProfileIDOnPlayerTeam(speakers.front());
	Check(s && UB::IsQualifiedMerc(*s) && s->ubProfile != UB::TEX,
		"the merc who says it has the quotes of Unfinished Business and is not Tex");
}


/** Who says that the bloodcats are dead is one of two mercs with the quotes
 * of Unfinished Business at random, never Tex, also when he comes first. The
 * end of the bloodcats comes again and again for it. */
void CheckTexNeverSaysCatsAreDead()
{
	constexpr int TIMES = 20;
	gQuotes.clear();
	gOnCharacterDialogue = RecordQuote;
	for (int i = 0; i != TIMES; ++i) UB::HandleBloodCatDeaths(SectorInfo[I10.AsByte()]);
	gOnCharacterDialogue = nullptr;
	EmptyDialogueQueue();
	std::vector<UINT8> const speakers = CatsDeadSpeakers();
	Check(speakers.size() == TIMES, ST::format("a merc says that the bloodcats are dead each of the {} times, not {}", TIMES, speakers.size()));
	Check(std::find(speakers.begin(), speakers.end(), UB::TEX) == speakers.end(), "Tex never says that the bloodcats are dead");
}


/** A day of upkeep, with more kits than other customers can buy */
void CheckGoodsNextDay()
{
	GuaranteeAtLeastXItemsOfIndex(ARMS_DEALER_BETTY, FIRSTAIDKIT, 20);
	GuaranteeAtLeastXItemsOfIndex(ARMS_DEALER_BETTY, MEDICKIT, 20);
	WarpGameTime(24 * 60 * 60, WARPTIME_NO_PROCESSING_OF_EVENTS);
	DailyUpdateOfArmsDealersInventory();
	Check(Stock(FIRSTAIDKIT) > 0 && Stock(MEDICKIT) > 0,
		ST::format("Betty keeps first aid kits and medikits on the next day before quest 25 ends, {} and {}", Stock(FIRSTAIDKIT), Stock(MEDICKIT)));
}


/** The experience that the mercs have gained and not yet turned into levels */
int ExperienceGained()
{
	int sum = 0;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM) sum += GetProfile(s->ubProfile).sExpLevelGain;
	return sum;
}


/** Code and second code of every record in the history */
std::vector<std::pair<UINT8, UINT8>> HistoryRecords()
{
	AutoSGPFile f(GCM->tempFiles()->openForReading(HISTORY_DATA_FILE));
	std::vector<std::pair<UINT8, UINT8>> records;
	// Code, second code, date, sector x, y, z and a byte of padding
	BYTE record[12];
	for (auto left = f->size(); left >= sizeof(record); left -= sizeof(record))
	{
		f->read(record, sizeof(record));
		records.emplace_back(record[0], record[1]);
	}
	return records;
}


/** The history has the end of quest 25 with the text of Unfinished Business */
void CheckHistory()
{
	int ends = 0;
	for (auto const& [code, quest] : HistoryRecords())
	{
		if (code != HISTORY_QUEST_FINISHED || quest != QUEST_GET_RID_BLOODCATS_AT_BETTYS) continue;
		++ends;
		ST::string const text = GetHistoryText(code, quest);
		ST::string const ub = GCM->loadEncryptedString(UB::DataFile(BINARYDATADIR "/quests.edt", true), 80 * (quest * 2 + 1), 80);
		Check(!text.empty() && text == ub, ST::format("the history names the end of the quest of Unfinished Business, not '{}'", text));
	}
	Check(ends == 1, ST::format("the history has the end of quest 25 once, not {} times", ends));
}

}


bool SelfTest::BloodcatsBettyStep()
{
	static enum { START, LAND, ENTER, QUIET, TALK, DONE } phase = START;
	static int frames;
	static int experience;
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
			KillBloodcatElsewhere();
			if (!UB::IsActive()) return true;
			LeaveSector();
			SELFTEST_PHASE(ENTER);
			return false;

		case ENTER:
		{
			if (!EnterI10()) return false;
			CheckBloodcatsOfI10();
			// Tex, who has come to Betty's store, joins: with him and the
			// player's own character two mercs have the quotes of Unfinished
			// Business
			Check(RecruitRPC(UB::TEX), "Tex can be recruited in I10");
			// His greetings, which the test recruit checks
			EmptyDialogueQueue();
			Check(UB::QualifiedMercsInSector().size() == 2, ST::format("two mercs with the quotes of Unfinished Business are in I10, not {}",
				UB::QualifiedMercsInSector().size()));
			NPCQuoteInfo const& buy_sell = GCM->getScriptRecords(BETTY)[BETTY_BUY_SELL];
			Check(buy_sell.ubStartQuest == QUEST_GET_RID_BLOODCATS_AT_BETTYS, "Betty's record 14 starts quest 25");
			// The test dialogue talks to Betty for it
			StartQuest(QUEST_GET_RID_BLOODCATS_AT_BETTYS, I10);
			KillBloodcatsOfI10();
			CheckTexNeverSaysCatsAreDead();
			CheckGoodsNextDay();
			Check(gubQuest[QUEST_GET_RID_BLOODCATS_AT_BETTYS] == QUESTINPROGRESS, "quest 25 runs until Betty ends it");
			frames = 0;
			SELFTEST_PHASE(QUIET);
			return false;
		}

		case QUIET:
		{
			if (!DialogueQueueIsEmptyAndNobodyIsTalking() || (gTacticalStatus.uiFlags & INCOMBAT) || gTacticalStatus.fEnemyInSector)
			{
				if (guiCurrentScreen == MSG_BOX_SCREEN && IsSettledIn(MSG_BOX_SCREEN)) PressKey(SDLK_RETURN);
				Check(++frames < TALK_FRAMES, "the mercs stop talking and the battle ends in I10");
				return false;
			}
			SOLDIERTYPE* const betty = FindSoldierByProfileID(BETTY);
			Check(betty && betty->bInSector && betty->bLife >= OKLIFE, "Betty is in her shop in I10");
			experience = ExperienceGained();
			InitiateConversation(betty, GetSelectedMan(), NPC_INITIAL_QUOTE);
			frames = 0;
			SELFTEST_PHASE(TALK);
			return false;
		}

		case TALK:
			if (!TalkMenuWaits())
			{
				SkipLine();
				Check(++frames < TALK_FRAMES, ST::format("Betty finishes talking (menu {}, quest 25: {})",
					gfInTalkPanel, gubQuest[QUEST_GET_RID_BLOODCATS_AT_BETTYS]));
				return false;
			}
			Check(HasNpcSaidQuoteBefore(BETTY, BETTY_CATS_DEAD), "Betty greets the squad with record 15");
			Check(gubQuest[QUEST_GET_RID_BLOODCATS_AT_BETTYS] == QUESTDONE, "Betty's record 15 ends quest 25");
			Check(ExperienceGained() > experience, ST::format("the squad gains experience, {} before, {} after", experience, ExperienceGained()));
			CheckHistory();
			DeleteTalkingMenu();
			frames = 0;
			SELFTEST_PHASE(DONE);
			return false;

		case DONE:
			// Quest 25 has the number of the quest to kill Deidranna in
			// Jagged Alliance 2, whose end must not come
			Check(guiCurrentScreen == GAME_SCREEN || guiCurrentScreen == MSG_BOX_SCREEN,
				ST::format("the game goes on after quest 25, screen {}", static_cast<int>(guiCurrentScreen)));
			// A while, until the screen has stayed the same for a moment
			++frames;
			if (bool const settled = IsSettledIn(GAME_SCREEN); !settled || frames < 100)
			{
				Check(frames < TALK_FRAMES, "the game goes on in I10");
				return false;
			}
			Check(Stock(FIRSTAIDKIT) > 0 && Stock(MEDICKIT) > 0, "Betty keeps the goods after quest 25");
			return true;
	}
	return false;
}
