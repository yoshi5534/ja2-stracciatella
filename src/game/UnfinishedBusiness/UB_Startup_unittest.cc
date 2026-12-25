#include "gtest/gtest.h"

#include "UB_Startup.h"
#include "FileMan.h"
#include "RustInterface.h"
#include "UnfinishedBusiness.h"

#include <optional>

using UB::Campaign;
using UB::StartChoice;
using UB::StoredChoice;

namespace
{
	int questions_asked;
	std::optional<Campaign> answer;

	std::optional<Campaign> Answer()
	{
		++questions_asked;
		return answer;
	}

	int choices_stored;
	Campaign stored_campaign;

	void Store(Campaign const campaign)
	{
		++choices_stored;
		stored_campaign = campaign;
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
			choices_stored = 0;
		}

		Campaign Apply(StoredChoice const stored = StoredChoice::Ask)
		{
			return UB::ApplyStartChoice(params.get(), Answer, stored, Store);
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
	EXPECT_EQ(Apply(), Campaign::JaggedAlliance2);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 0u);
}

TEST_F(UBStartup, answerUBEnablesTheMod)
{
	AddUBDataDir();
	answer = Campaign::UnfinishedBusiness;
	EXPECT_EQ(Apply(), Campaign::UnfinishedBusiness);
	EXPECT_EQ(questions_asked, 1);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 1u);
	EXPECT_TRUE(EngineOptions_isModEnabled(params.get(), UB::MOD_ID));
}

TEST_F(UBStartup, AnswerJA2KeepsModsEmpty)
{
	AddUBDataDir();
	answer = Campaign::JaggedAlliance2;
	EXPECT_EQ(Apply(), Campaign::JaggedAlliance2);
	EXPECT_EQ(questions_asked, 1);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 0u);
}

TEST_F(UBStartup, modInSettingsStartsUBWithoutAsking)
{
	AddUBDataDir();
	EngineOptions_pushMod(params.get(), UB::MOD_ID);
	answer = Campaign::JaggedAlliance2;
	EXPECT_EQ(Apply(), Campaign::UnfinishedBusiness);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 1u);
}

TEST_F(UBStartup, settingsNameAMissingUBDataDirJA2StartsWithoutAsking)
{
	AddUBDataDir();
	EngineOptions_setUnfinishedBusinessDir(params.get(), FileMan::joinPaths(game_dir, "missing").c_str());
	answer = Campaign::UnfinishedBusiness;
	EXPECT_EQ(Apply(), Campaign::JaggedAlliance2);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 0u);
}

TEST_F(UBStartup, settingsNameAnExistingUBDataDirTheQuestionComes)
{
	ST::string const ub_dir = FileMan::joinPaths(game_dir, "elsewhere");
	FileMan::createDir(ub_dir);
	EngineOptions_setUnfinishedBusinessDir(params.get(), ub_dir.c_str());
	answer = Campaign::UnfinishedBusiness;
	EXPECT_EQ(Apply(), Campaign::UnfinishedBusiness);
	EXPECT_EQ(questions_asked, 1);
	EXPECT_TRUE(EngineOptions_isModEnabled(params.get(), UB::MOD_ID));
}

TEST_F(UBStartup, answersAreStored)
{
	AddUBDataDir();
	answer = Campaign::UnfinishedBusiness;
	Apply();
	EXPECT_EQ(choices_stored, 1);
	EXPECT_EQ(stored_campaign, Campaign::UnfinishedBusiness);

	RustPointer<EngineOptions> other{ EngineOptions_default() };
	EngineOptions_setVanillaGameDir(other.get(), game_dir.c_str());
	answer = Campaign::JaggedAlliance2;
	EXPECT_EQ(UB::ApplyStartChoice(other.get(), Answer, StoredChoice::Ask, Store), Campaign::JaggedAlliance2);
	EXPECT_EQ(choices_stored, 2);
	EXPECT_EQ(stored_campaign, Campaign::JaggedAlliance2);
}

TEST_F(UBStartup, unansweredQuestionStartsJA2AndStoresNothing)
{
	AddUBDataDir();
	answer = std::nullopt;
	EXPECT_EQ(Apply(), Campaign::JaggedAlliance2);
	EXPECT_EQ(questions_asked, 1);
	EXPECT_EQ(choices_stored, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 0u);
}

TEST_F(UBStartup, storedUBStartsUBWithoutAsking)
{
	AddUBDataDir();
	answer = Campaign::JaggedAlliance2;
	EXPECT_EQ(Apply(StoredChoice::UnfinishedBusiness), Campaign::UnfinishedBusiness);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(choices_stored, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 1u);
	EXPECT_TRUE(EngineOptions_isModEnabled(params.get(), UB::MOD_ID));
}

TEST_F(UBStartup, storedJA2StartsJA2WithoutAsking)
{
	AddUBDataDir();
	answer = Campaign::UnfinishedBusiness;
	EXPECT_EQ(Apply(StoredChoice::JaggedAlliance2), Campaign::JaggedAlliance2);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(choices_stored, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 0u);
}

TEST_F(UBStartup, storedUBWithoutUBDataDirStartsJA2AndKeepsTheChoice)
{
	answer = Campaign::UnfinishedBusiness;
	EXPECT_EQ(Apply(StoredChoice::UnfinishedBusiness), Campaign::JaggedAlliance2);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(choices_stored, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 0u);
}

TEST_F(UBStartup, modInSettingsWinsOverStoredJA2)
{
	AddUBDataDir();
	EngineOptions_pushMod(params.get(), UB::MOD_ID);
	EXPECT_EQ(Apply(StoredChoice::JaggedAlliance2), Campaign::UnfinishedBusiness);
	EXPECT_EQ(questions_asked, 0);
	EXPECT_EQ(choices_stored, 0);
	EXPECT_EQ(EngineOptions_getModsLength(params.get()), 1u);
}

TEST_F(UBStartup, chooseStart)
{
	for (StoredChoice const stored : { StoredChoice::Ask, StoredChoice::JaggedAlliance2, StoredChoice::UnfinishedBusiness })
	{
		EXPECT_EQ(UB::ChooseStart(false, false, stored), StartChoice::JaggedAlliance2);
		EXPECT_EQ(UB::ChooseStart(false, true, stored), StartChoice::UnfinishedBusiness);
		EXPECT_EQ(UB::ChooseStart(true, true, stored), StartChoice::UnfinishedBusiness);
	}
	EXPECT_EQ(UB::ChooseStart(true, false, StoredChoice::Ask), StartChoice::Ask);
	EXPECT_EQ(UB::ChooseStart(true, false, StoredChoice::JaggedAlliance2), StartChoice::JaggedAlliance2);
	EXPECT_EQ(UB::ChooseStart(true, false, StoredChoice::UnfinishedBusiness), StartChoice::UnfinishedBusiness);
}

TEST_F(UBStartup, campaignForButton)
{
	EXPECT_EQ(UB::CampaignForButton(UB::ASK_BUTTON_UB), Campaign::UnfinishedBusiness);
	EXPECT_EQ(UB::CampaignForButton(UB::ASK_BUTTON_JA2), Campaign::JaggedAlliance2);
	EXPECT_EQ(UB::CampaignForButton(-1), std::nullopt);
}

TEST_F(UBStartup, storedChoiceFromSettingsValue)
{
	EXPECT_EQ(UB::StoredChoiceFromValue("ub"), StoredChoice::UnfinishedBusiness);
	EXPECT_EQ(UB::StoredChoiceFromValue("ja2"), StoredChoice::JaggedAlliance2);
	EXPECT_EQ(UB::StoredChoiceFromValue("ask"), StoredChoice::Ask);
	EXPECT_EQ(UB::StoredChoiceFromValue(""), StoredChoice::Ask);
	EXPECT_EQ(UB::StoredChoiceFromValue("UB"), StoredChoice::Ask);
	EXPECT_EQ(UB::StoredChoiceFromValue(nullptr), StoredChoice::Ask);
}

TEST_F(UBStartup, settingsValueOfACampaignReadsBack)
{
	EXPECT_STREQ(UB::SettingsValueOf(Campaign::UnfinishedBusiness), "ub");
	EXPECT_STREQ(UB::SettingsValueOf(Campaign::JaggedAlliance2), "ja2");
	for (Campaign const campaign : { Campaign::JaggedAlliance2, Campaign::UnfinishedBusiness })
	{
		StoredChoice const expected = campaign == Campaign::UnfinishedBusiness ? StoredChoice::UnfinishedBusiness : StoredChoice::JaggedAlliance2;
		EXPECT_EQ(UB::StoredChoiceFromValue(UB::SettingsValueOf(campaign)), expected);
	}
	EXPECT_STREQ(UB::SETTINGS_KEY, "ub_campaign");
}

TEST_F(UBStartup, questionInBothLanguages)
{
	EXPECT_STREQ(UB::START_QUESTION, "Which game do you want to play?\n\nWelches Spiel möchtest du spielen?");
}
