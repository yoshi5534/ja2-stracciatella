#include "SelfTest_Dialogue.h"
#include "SelfTest_Game.h"
#include "SelfTest_World.h"

#include "ContentManager.h"
#include "Facts.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "NPC.h"
#include "NPCQuoteInfo.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "ScreenIDs.h"
#include "Soldier_Profile.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

using SelfTest::Check;

namespace
{

constexpr ProfileID MANUEL = 60;
constexpr ProfileID BETTY  = 73;
constexpr ProfileID RUDY   = 77;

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
	static enum { START, SAVE } phase = START;
	switch (phase)
	{
		case START:
			CheckScripts();
			StartNewGame();
			CheckNewGame();
			if (!UB::IsActive()) return true;
			for (UINT8 r = 0; r < NUM_NPC_QUOTE_RECORDS; ++r)
			{
				if (r != 7) SetQuoteRecordAsUsed(RUDY, r);
			}
			CheckRudy("in a new game");
			SetPendingNewScreen(MAP_SCREEN);
			phase = SAVE;
			return false;

		case SAVE:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Check(SaveGame("dialogue", "dialogue"), "the game can be saved");
			LoadSavedGame("dialogue");
			CheckRudy("after loading");
			return true;
	}
	return false;
}
