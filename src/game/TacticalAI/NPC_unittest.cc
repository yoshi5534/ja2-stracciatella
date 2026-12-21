#include "gtest/gtest.h"

#include "FileMan.h"
#include "NPC.h"
#include "NPCQuoteInfo.h"
#include "Quests.h"
#include "SGPFile.h"
#include "TestUtils.h"

#include <array>
#include <initializer_list>
#include <memory>

namespace
{
	/** A script whose first records require the given facts to be true and
	 * false, the rest are empty. Records have 32 bytes, the facts are at 4 and 6. */
	std::unique_ptr<NPCQuoteInfo []> ReadScript(std::initializer_list<std::array<UINT16, 2>> const facts, bool const ub_facts)
	{
		RustPointer<TempDir> const dir(TempDir_create());
		RustPointer<char> const dir_path(TempDir_path(dir.get()));
		ST::string const path = FileMan::joinPaths(dir_path.get(), "script.npc");
		{
			std::unique_ptr<SGPFile> const f(FileMan::openForWriting(path));
			UINT8 record[32]{};
			size_t written = 0;
			for (auto const& [must_be_true, must_be_false] : facts)
			{
				record[4] = must_be_true & 0xFF;
				record[5] = must_be_true >> 8;
				record[6] = must_be_false & 0xFF;
				record[7] = must_be_false >> 8;
				f->write(record, sizeof(record));
				++written;
			}
			UINT8 const empty[32]{};
			for (; written != NUM_NPC_QUOTE_RECORDS; ++written) f->write(empty, sizeof(empty));
		}
		std::unique_ptr<SGPFile> const f(FileMan::openForReading(path));
		return ExtractNPCQuoteInfoArrayFromFile(f.get(), ub_facts);
	}
}

TEST(NPC, scriptsKeepTheFactsOfUnfinishedBusiness)
{
	auto const records = ReadScript({ { 422, 424 }, { 368, FACT_NONE }, { NUM_FACTS, NUM_FACTS - 1 } }, true);
	EXPECT_EQ(records[0].usFactMustBeTrue, FACT_FAN_STOPPPED);
	EXPECT_EQ(records[0].usFactMustBeFalse, FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING);
	EXPECT_EQ(records[1].usFactMustBeTrue, FACT_PLAYER_KILLED_BOXERS);
	EXPECT_EQ(records[1].usFactMustBeFalse, FACT_NONE);
	// No fact outside the table of facts
	EXPECT_EQ(records[2].usFactMustBeTrue, FACT_NONE);
	EXPECT_EQ(records[2].usFactMustBeFalse, NUM_FACTS - 1);
}

TEST(NPC, scriptsOfJA2DropFactsAbove368)
{
	auto const records = ReadScript({ { 422, 369 }, { 368, FACT_NONE } }, false);
	EXPECT_EQ(records[0].usFactMustBeTrue, FACT_NONE);
	EXPECT_EQ(records[0].usFactMustBeFalse, FACT_NONE);
	EXPECT_EQ(records[1].usFactMustBeTrue, FACT_PLAYER_KILLED_BOXERS);
	EXPECT_EQ(records[1].usFactMustBeFalse, FACT_NONE);
}

TEST(NPC, refreshedScriptsKeepWhatWasSaid)
{
	NPCQuoteInfo loaded[NUM_NPC_QUOTE_RECORDS]{};
	NPCQuoteInfo fresh[NUM_NPC_QUOTE_RECORDS]{};
	for (UINT8 i = 0; i != NUM_NPC_QUOTE_RECORDS; ++i)
	{
		// The save has an old version of every record
		loaded[i].usFactMustBeTrue = FACT_NONE;
		loaded[i].ubQuoteNum       = 1;
		loaded[i].sActionData      = 7;
		loaded[i].fFlags           = i % 2 ? QUOTE_FLAG_SAID : 0;
		fresh[i].usFactMustBeTrue = FACT_FAN_STOPPPED;
		fresh[i].ubQuoteNum       = i;
		fresh[i].sActionData      = 301;
		fresh[i].fFlags           = i % 3 ? QUOTE_FLAG_ERASE_ONCE_SAID : QUOTE_FLAG_SAY_ONCE_PER_CONVO;
	}
	// The data never has a record that was said
	fresh[4].fFlags |= QUOTE_FLAG_SAID;

	RefreshScriptKeepingSaid(loaded, fresh);

	for (UINT8 i = 0; i != NUM_NPC_QUOTE_RECORDS; ++i)
	{
		EXPECT_EQ(loaded[i].usFactMustBeTrue, FACT_FAN_STOPPPED) << int(i);
		EXPECT_EQ(loaded[i].ubQuoteNum, i) << int(i);
		EXPECT_EQ(loaded[i].sActionData, 301) << int(i);
		UINT16 const kept = i % 2 ? QUOTE_FLAG_SAID : 0;
		EXPECT_EQ(loaded[i].fFlags, (fresh[i].fFlags & ~QUOTE_FLAG_SAID) | kept) << int(i);
	}
}
