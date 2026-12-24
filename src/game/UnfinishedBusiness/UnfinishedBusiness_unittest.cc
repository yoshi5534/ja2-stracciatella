#include "gtest/gtest.h"

#include "SaveLoadGameStates.h"
#include "UB_GameStart.h"
#include "UnfinishedBusiness.h"

TEST(UnfinishedBusiness, enabledOnlyWithItsMod)
{
	EXPECT_FALSE(UB::IsEnabledIn({}));
	EXPECT_FALSE(UB::IsEnabledIn({{"generous-rebels", "1.0.0"}}));
	EXPECT_TRUE(UB::IsEnabledIn({{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.1.0"}}));
}

TEST(UnfinishedBusiness, mapsComeFromTheCampaignFolder)
{
	EXPECT_EQ(UB::MapResourcePath("H7.dat"), "campaigns/unfinished business/H7.dat");
	EXPECT_EQ(UB::MapResourcePath("J13_b1.dat"), "campaigns/unfinished business/J13_b1.dat");
}

TEST(UnfinishedBusiness, dataFilesOfTheCampaign)
{
	EXPECT_EQ(UB::DataFile("binarydata/prof.dat", true), "binarydata/ja25prof.dat");
	EXPECT_EQ(UB::DataFile("BINARYDATA/Prof.dat", true), "binarydata/ja25prof.dat");
	EXPECT_EQ(UB::DataFile("binarydata/quests.edt", true), "binarydata/quests25.edt");
	EXPECT_EQ(UB::DataFile("binarydata/prof.dat", false), "binarydata/prof.dat");
	EXPECT_EQ(UB::DataFile("binarydata/quests.edt", false), "binarydata/quests.edt");
	EXPECT_EQ(UB::DataFile("binarydata/itemdesc.edt", true), "binarydata/itmdsc25.edt");
	EXPECT_EQ(UB::DataFile("binarydata/itemdesc.edt", false), "binarydata/itemdesc.edt");
	EXPECT_EQ(UB::DataFile("binarydata/aimpol.edt", true), "binarydata/aimpol25.edt");
	EXPECT_EQ(UB::DataFile("binarydata/aimpol.edt", false), "binarydata/aimpol.edt");
	EXPECT_EQ(UB::DataFile("binarydata/imptext.edt", true), "binarydata/imptxt25.edt");
	EXPECT_EQ(UB::DataFile("binarydata/imptext.edt", false), "binarydata/imptext.edt");
	EXPECT_EQ(UB::DataFile("binarydata/email.edt", true), "binarydata/email25.edt");
	EXPECT_EQ(UB::DataFile("binarydata/email.edt", false), "binarydata/email.edt");
	EXPECT_EQ(UB::DataFile("binarydata/ris.edt", true), "binarydata/ris25.edt");
	EXPECT_EQ(UB::DataFile("binarydata/ris.edt", false), "binarydata/ris.edt");
	// Files without a counterpart stay
	EXPECT_EQ(UB::DataFile("binarydata/braydesc.edt", true), "binarydata/braydesc.edt");
	EXPECT_EQ(UB::DataFile("prof.dat", true), "prof.dat");
}

TEST(UnfinishedBusiness, enricosFileInTheLaptop)
{
	UB::EnricoFile const ub = UB::EnricoBackgroundFile(true);
	EXPECT_EQ(ST::string(ub.text), "binarydata/ris25.edt");
	EXPECT_EQ(ub.clauses, 39u);
	EXPECT_EQ(ST::string(ub.map), "laptop/traconamap.sti");
	EXPECT_FALSE(ub.family_pictures);

	UB::EnricoFile const ja2 = UB::EnricoBackgroundFile(false);
	EXPECT_EQ(ST::string(ja2.text), "binarydata/ris.edt");
	EXPECT_EQ(ja2.clauses, 68u);
	EXPECT_EQ(ST::string(ja2.map), "laptop/arucofilesmap.sti");
	EXPECT_TRUE(ja2.family_pictures);
}

TEST(UnfinishedBusiness, savesStayInTheirCampaign)
{
	UB::ModList const ja2{{"generous-rebels", "1.0.0"}};
	UB::ModList const ub{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.1.0"}};

	EXPECT_TRUE(UB::CanLoadSave(ub, true));
	EXPECT_TRUE(UB::CanLoadSave(ja2, false));
	// Old saves have no mod list
	EXPECT_TRUE(UB::CanLoadSave({}, false));

	EXPECT_FALSE(UB::CanLoadSave({}, true));
	EXPECT_FALSE(UB::CanLoadSave(ja2, true));
	EXPECT_FALSE(UB::CanLoadSave(ub, false));
}

TEST(UnfinishedBusiness, savesOfOtherVersionsAreRecognized)
{
	using UB::SaveAge;
	UB::ModList const stage1{{"unfinished-business", "0.1.0"}};
	UB::ModList const stage2{{"unfinished-business", "0.2.0"}};
	UB::ModList const stage2b{{"unfinished-business", "0.3.0"}};
	UB::ModList const stage3a{{"unfinished-business", "0.4.0"}};
	UB::ModList const stage3b{{"unfinished-business", "0.5.0"}};
	UB::ModList const stage3c{{"unfinished-business", "0.6.0"}};
	UB::ModList const stage3{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.7.0"}};
	UB::ModList const stage4a{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.8.0"}};
	UB::ModList const stage4c{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.9.0"}};
	UB::ModList const stage4f{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.10.0"}};
	UB::ModList const stage5a{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.11.0"}};

	// From stage 5a on, the saves stay readable
	EXPECT_EQ(UB::OLDEST_READABLE_STATE_VERSION, 11);
	EXPECT_GE(UB::STATE_VERSION, UB::OLDEST_READABLE_STATE_VERSION);

	SavedGameStates states;
	states.Set(UB::STATE_VERSION_KEY, UB::STATE_VERSION);
	EXPECT_EQ(UB::AgeOfSave(states, stage5a, stage5a), SaveAge::READABLE);
	// The version in the game states decides
	EXPECT_EQ(UB::AgeOfSave(states, stage1, stage5a), SaveAge::READABLE);
	for (int32_t version = UB::OLDEST_READABLE_STATE_VERSION; version <= UB::STATE_VERSION; ++version)
	{
		states.Set(UB::STATE_VERSION_KEY, version);
		EXPECT_EQ(UB::AgeOfSave(states, stage5a, stage5a), SaveAge::READABLE) << version;
	}
	states.Set(UB::STATE_VERSION_KEY, UB::STATE_VERSION + 1);
	EXPECT_EQ(UB::AgeOfSave(states, stage5a, stage5a), SaveAge::NEWER);
	// Saves of stage 5a load in stage 5b
	UB::ModList const stage5b{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.12.0"}};
	states.Set(UB::STATE_VERSION_KEY, 11);
	EXPECT_EQ(UB::AgeOfSave(states, stage5a, stage5b), SaveAge::READABLE);
	EXPECT_EQ(UB::AgeOfSave(SavedGameStates{}, stage5a, stage5b), SaveAge::READABLE);
	// Saves of stages 5a and 5b load in stage 5c
	UB::ModList const stage5c{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.13.0"}};
	for (int32_t const version : { 11, 12, 13 })
	{
		states.Set(UB::STATE_VERSION_KEY, version);
		EXPECT_EQ(UB::AgeOfSave(states, version < 12 ? stage5a : stage5b, stage5c), SaveAge::READABLE) << version;
	}
	EXPECT_EQ(UB::AgeOfSave(SavedGameStates{}, stage5b, stage5c), SaveAge::READABLE);
	// Saves of stages 5a to 5c load in stage 5d
	UB::ModList const stage5d{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.14.0"}};
	for (int32_t const version : { 11, 12, 13, 14 })
	{
		UB::ModList const& saved = version < 12 ? stage5a : version < 13 ? stage5b : version < 14 ? stage5c : stage5d;
		states.Set(UB::STATE_VERSION_KEY, version);
		EXPECT_EQ(UB::AgeOfSave(states, saved, stage5d), SaveAge::READABLE) << version;
	}
	EXPECT_EQ(UB::AgeOfSave(SavedGameStates{}, stage5c, stage5d), SaveAge::READABLE);
	// Saves of stages 5a to 5d load in stage 5e
	EXPECT_EQ(UB::STATE_VERSION, 15);
	UB::ModList const stage5e{{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.15.0"}};
	for (int32_t const version : { 11, 12, 13, 14, 15 })
	{
		UB::ModList const& saved = version < 12 ? stage5a : version < 13 ? stage5b : version < 14 ? stage5c : version < 15 ? stage5d : stage5e;
		states.Set(UB::STATE_VERSION_KEY, version);
		EXPECT_EQ(UB::AgeOfSave(states, saved, stage5e), SaveAge::READABLE) << version;
	}
	EXPECT_EQ(UB::AgeOfSave(SavedGameStates{}, stage5d, stage5e), SaveAge::READABLE);
	// Saves of stage 3 have the profiles and items of Jagged Alliance 2
	states.Set(UB::STATE_VERSION_KEY, 7);
	EXPECT_EQ(UB::AgeOfSave(states, stage3, stage5a), SaveAge::OLDER);
	// Saves of stages 4a and 4b have no account at M.E.R.C.
	states.Set(UB::STATE_VERSION_KEY, 8);
	EXPECT_EQ(UB::AgeOfSave(states, stage4a, stage5a), SaveAge::OLDER);
	// Saves of stages 4c to 4e have the mail offsets of Jagged Alliance 2
	states.Set(UB::STATE_VERSION_KEY, 9);
	EXPECT_EQ(UB::AgeOfSave(states, stage4c, stage5a), SaveAge::OLDER);
	// Saves of stage 4f have the scripts without the facts of Unfinished Business
	states.Set(UB::STATE_VERSION_KEY, 10);
	EXPECT_EQ(UB::AgeOfSave(states, stage4f, stage5a), SaveAge::OLDER);

	// Without a version that can be read, the version of the mod decides
	for (SavedGameStates const& unreadable : { SavedGameStates{}, [] {
		SavedGameStates s;
		s.Set(UB::STATE_VERSION_KEY, "2");
		return s;
	}() })
	{
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage1, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage2, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage2b, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage3a, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage3b, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage3c, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage3, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, {{"unfinished-business", "0.0.9"}}, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage4a, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage4c, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage4f, stage5a), SaveAge::OLDER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage5a, stage5a), SaveAge::READABLE);
		// Nor can it be newer than the running mod
		UB::ModList const later{{"unfinished-business", "0.12.0"}};
		EXPECT_EQ(UB::AgeOfSave(unreadable, later, stage5a), SaveAge::NEWER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, {{"unfinished-business", "1.0"}}, stage5a), SaveAge::NEWER);
		EXPECT_EQ(UB::AgeOfSave(unreadable, stage5a, later), SaveAge::READABLE);
		EXPECT_EQ(UB::AgeOfSave(unreadable, later, later), SaveAge::READABLE);
		EXPECT_EQ(UB::AgeOfSave(unreadable, {{"unfinished-business", "0.12.1"}}, later), SaveAge::NEWER);
	}
}

TEST(UnfinishedBusiness, versionOfASaveForTheMigration)
{
	SavedGameStates states;
	states.Set(UB::STATE_VERSION_KEY, UB::STATE_VERSION);
	EXPECT_EQ(UB::StateVersionOf(states), UB::STATE_VERSION);
	states.Set(UB::STATE_VERSION_KEY, 12);
	EXPECT_EQ(UB::StateVersionOf(states), 12);
	// A save that the version of its mod let through needs every step
	EXPECT_EQ(UB::StateVersionOf(SavedGameStates{}), UB::OLDEST_READABLE_STATE_VERSION);
	states.Set(UB::STATE_VERSION_KEY, "2");
	EXPECT_EQ(UB::StateVersionOf(states), UB::OLDEST_READABLE_STATE_VERSION);
}

TEST(UnfinishedBusiness, oldBattleSoundsOfTheIMPVoices)
{
	// The six I.M.P. voices of Jagged Alliance 2, half of the time
	for (UINT8 voice = 51; voice <= 56; ++voice)
	{
		EXPECT_TRUE(UB::PlaysOldBattleSound(voice, 0));
		EXPECT_TRUE(UB::PlaysOldBattleSound(voice, 49));
		EXPECT_FALSE(UB::PlaysOldBattleSound(voice, 50));
		EXPECT_FALSE(UB::PlaysOldBattleSound(voice, 99));
	}
	// The new voice has no old recordings, and nobody else either
	EXPECT_FALSE(UB::PlaysOldBattleSound(UB::IMP_VOICE_4, 0));
	EXPECT_FALSE(UB::PlaysOldBattleSound(50, 0));
	EXPECT_FALSE(UB::PlaysOldBattleSound(0, 0));
}

TEST(UnfinishedBusiness, newIMPVoiceSaysNothingUnderHeavyFire)
{
	EXPECT_FALSE(UB::SaysUnderHeavyFire(UB::IMP_VOICE_4, true));
	EXPECT_TRUE(UB::SaysUnderHeavyFire(UB::IMP_VOICE_4, false));
	EXPECT_TRUE(UB::SaysUnderHeavyFire(51, true));
	EXPECT_TRUE(UB::SaysUnderHeavyFire(53, true));
}
