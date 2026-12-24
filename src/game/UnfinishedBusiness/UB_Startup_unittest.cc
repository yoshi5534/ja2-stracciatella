#include "gtest/gtest.h"

#include "UB_Startup.h"
#include "FileMan.h"
#include "RustInterface.h"
#include "UnfinishedBusiness.h"

using UB::Campaign;
using UB::StartChoice;

namespace
{
	int questions_asked;
	Campaign answer;

	Campaign Answer()
	{
		++questions_asked;
		return answer;
	}

	/** Engine options whose game dir is a fresh temporary directory */
	struct UBStartup : testing::Test
	{
		RustPointer<TempDir> temp_dir{ TempDir_create() };
		RustPointer<EngineOptions> params{ EngineOptions_default() };
		ST::string game_dir;

		void SetUp() override
		{
			ASSERT_NE(temp_dir.get(), nullptr);
			RustPointer<char> path{ TempDir_path(temp_dir.get()) };
			game_dir = path.get();
			EngineOptions_setVanillaGameDir(params.get(), game_dir.c_str());
			questions_asked = 0;
		}

		void AddUBDataDir()
		{
			FileMan::createDir(FileMan::joinPaths(game_dir, "Data-UB"));
		}
	};
}

TEST_F(UBStartup, withoutUBDataDirJA2StartsWithoutAsking)
{
	answer = Campaign::UnfinishedBusiness;
	EXPECT_EQ(UB::ApplyStartChoice(params.get(), Answer), Campaign::JaggedAlliance2);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 0u);
}

TEST_F(UBStartup, answerUBEnablesTheMod)
{
	AddUBDataDir();
	answer = Campaign::UnfinishedBusiness;
	EXPECT_EQ(UB::ApplyStartChoice(params.get(), Answer), Campaign::UnfinishedBusiness);
	EXPECT_EQ(questions_asked, 1);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 1u);
	EXPECT_TRUE(EngineOptions_isModEnabled(params.get(), UB::MOD_ID));
}

TEST_F(UBStartup, AnswerJA2KeepsModsEmpty)
{
	AddUBDataDir();
	answer = Campaign::JaggedAlliance2;
	EXPECT_EQ(UB::ApplyStartChoice(params.get(), Answer), Campaign::JaggedAlliance2);
	EXPECT_EQ(questions_asked, 1);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 0u);
}

TEST_F(UBStartup, modInSettingsStartsUBWithoutAsking)
{
	AddUBDataDir();
	EngineOptions_pushMod(params.get(), UB::MOD_ID);
	answer = Campaign::JaggedAlliance2;
	EXPECT_EQ(UB::ApplyStartChoice(params.get(), Answer), Campaign::UnfinishedBusiness);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 1u);
}

TEST_F(UBStartup, settingsNameAMissingUBDataDirJA2StartsWithoutAsking)
{
	AddUBDataDir();
	EngineOptions_setUnfinishedBusinessDir(params.get(), FileMan::joinPaths(game_dir, "missing").c_str());
	answer = Campaign::UnfinishedBusiness;
	EXPECT_EQ(UB::ApplyStartChoice(params.get(), Answer), Campaign::JaggedAlliance2);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 0u);
}

TEST_F(UBStartup, settingsNameAnExistingUBDataDirTheQuestionComes)
{
	ST::string const ub_dir = FileMan::joinPaths(game_dir, "elsewhere");
	FileMan::createDir(ub_dir);
	EngineOptions_setUnfinishedBusinessDir(params.get(), ub_dir.c_str());
	answer = Campaign::UnfinishedBusiness;
	EXPECT_EQ(UB::ApplyStartChoice(params.get(), Answer), Campaign::UnfinishedBusiness);
	EXPECT_EQ(questions_asked, 1);
	EXPECT_TRUE(EngineOptions_isModEnabled(params.get(), UB::MOD_ID));
}

TEST_F(UBStartup, chooseStart)
{
	EXPECT_EQ(UB::ChooseStart(false, false), StartChoice::JaggedAlliance2);
	EXPECT_EQ(UB::ChooseStart(false, true), StartChoice::UnfinishedBusiness);
	EXPECT_EQ(UB::ChooseStart(true, true), StartChoice::UnfinishedBusiness);
	EXPECT_EQ(UB::ChooseStart(true, false), StartChoice::Ask);
}

TEST_F(UBStartup, campaignForButton)
{
	EXPECT_EQ(UB::CampaignForButton(UB::ASK_BUTTON_UB), Campaign::UnfinishedBusiness);
	EXPECT_EQ(UB::CampaignForButton(UB::ASK_BUTTON_JA2), Campaign::JaggedAlliance2);
	EXPECT_EQ(UB::CampaignForButton(-1), Campaign::JaggedAlliance2);
}

TEST_F(UBStartup, questionInBothLanguages)
{
	EXPECT_STREQ(UB::START_QUESTION, "Which game do you want to play?\n\nWelches Spiel möchtest du spielen?");
}
