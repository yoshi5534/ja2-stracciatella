#include "gtest/gtest.h"

#include "UB_MainQuest.h"
#include "UB_Morris.h"

using UB::MorrisNote;
using UB::NoteStep;

TEST(UBMorris, noteKeepsTheValueOfStage3c)
{
	// A game of stage 3c saved 1 for a note that has been picked up
	EXPECT_EQ(int32_t(MorrisNote::NotPickedUp), 0);
	EXPECT_EQ(int32_t(MorrisNote::Finished), 1);
	EXPECT_EQ(int32_t(MorrisNote::OldMercSaidQuote), 2);
	EXPECT_EQ(int32_t(MorrisNote::NewMerc), 3);
}

TEST(UBMorris, controlPanelOpensOnceTheNoteHasBeenReadOrShown)
{
	EXPECT_FALSE(UB::MayRevealControlPanel(MorrisNote::NotPickedUp));
	EXPECT_FALSE(UB::MayRevealControlPanel(MorrisNote::OldMercSaidQuote));
	EXPECT_TRUE(UB::MayRevealControlPanel(MorrisNote::NewMerc));
	EXPECT_TRUE(UB::MayRevealControlPanel(MorrisNote::Finished));
}

TEST(UBMorris, aMercWithTheNewQuotesReadsTheNote)
{
	for (bool const in_sector : { false, true })
	{
		EXPECT_EQ(UB::NoteStepOnTaking(MorrisNote::NotPickedUp, true, in_sector), NoteStep::NewMercReads);
	}
	// Also after another merc has asked for it
	EXPECT_EQ(UB::NoteStepOnTaking(MorrisNote::OldMercSaidQuote, true, true), NoteStep::NewMercReads);
}

TEST(UBMorris, anotherMercAsksForTheNoteOnce)
{
	EXPECT_EQ(UB::NoteStepOnTaking(MorrisNote::NotPickedUp, false, true), NoteStep::AskForNewMerc);
	EXPECT_EQ(UB::NoteStepOnTaking(MorrisNote::OldMercSaidQuote, false, true), NoteStep::Nothing);
}

TEST(UBMorris, withoutAMercWithTheNewQuotesTheNoteShows)
{
	EXPECT_EQ(UB::NoteStepOnTaking(MorrisNote::NotPickedUp, false, false), NoteStep::ShowNote);
	EXPECT_EQ(UB::NoteStepOnTaking(MorrisNote::OldMercSaidQuote, false, false), NoteStep::ShowNote);
}

TEST(UBMorris, aReadOrShownNoteDoesNothingMore)
{
	for (MorrisNote const note : { MorrisNote::NewMerc, MorrisNote::Finished })
	{
		for (bool const taker : { false, true })
		{
			for (bool const in_sector : { false, true })
			{
				EXPECT_EQ(UB::NoteStepOnTaking(note, taker, in_sector), NoteStep::Nothing);
			}
		}
	}
}
