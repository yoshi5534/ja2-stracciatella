#include "gtest/gtest.h"

#include "UB_Launcher.h"
#include "FileMan.h"
#include "RustInterface.h"
#include "SGPFile.h"
#include "UnfinishedBusiness.h"

#include <memory>

using UB::Campaign;
using UB::UBDataProblem;
using Mods = std::vector<ST::string>;

namespace
{
	ST::string PathOf(TempDir* const dir)
	{
		RustPointer<char> path{ TempDir_path(dir) };
		return path.get();
	}

	void WriteFile(ST::string const& path, ST::string const& content)
	{
		std::unique_ptr<SGPFile> const f(FileMan::openForWriting(path));
		f->write(content.c_str(), content.size());
	}

	/** Engine options whose game dir is a fresh temporary directory */
	struct UBLauncherData : testing::Test
	{
		RustPointer<TempDir> temp_dir{ TempDir_create() };
		RustPointer<EngineOptions> params{ EngineOptions_default() };
		ST::string game_dir;

		void SetUp() override
		{
			ASSERT_NE(temp_dir.get(), nullptr);
			game_dir = PathOf(temp_dir.get());
			EngineOptions_setVanillaGameDir(params.get(), game_dir.c_str());
		}
	};
}

TEST(UBLauncher, CampaignOfMods)
{
	EXPECT_EQ(UB::CampaignOfMods({}), Campaign::JaggedAlliance2);
	EXPECT_EQ(UB::CampaignOfMods({ "a" }), Campaign::JaggedAlliance2);
	EXPECT_EQ(UB::CampaignOfMods({ "a", UB::MOD_ID }), Campaign::UnfinishedBusiness);
}

TEST(UBLauncher, ModsForCampaignPutsUBFirst)
{
	EXPECT_EQ(UB::ModsForCampaign({ "a", "b" }, Campaign::UnfinishedBusiness),
		(Mods{ UB::MOD_ID, "a", "b" }));
	EXPECT_EQ(UB::ModsForCampaign({}, Campaign::UnfinishedBusiness), (Mods{ UB::MOD_ID }));
}

TEST(UBLauncher, ModsForCampaignNoDuplicate)
{
	EXPECT_EQ(UB::ModsForCampaign({ "a", UB::MOD_ID }, Campaign::UnfinishedBusiness),
		(Mods{ "a", UB::MOD_ID }));
}

TEST(UBLauncher, ModsForCampaignKeepsOtherMods)
{
	EXPECT_EQ(UB::ModsForCampaign({ UB::MOD_ID, "a", "b" }, Campaign::JaggedAlliance2),
		(Mods{ "a", "b" }));
	EXPECT_EQ(UB::ModsForCampaign({ "a", UB::MOD_ID, "b", UB::MOD_ID }, Campaign::JaggedAlliance2),
		(Mods{ "a", "b" }));
	EXPECT_EQ(UB::ModsForCampaign({ "a", "b" }, Campaign::JaggedAlliance2), (Mods{ "a", "b" }));
}

TEST(UBLauncher, ModsForCampaignRoundTrip)
{
	Mods const mods{ "a", "b" };
	Mods const ub = UB::ModsForCampaign(mods, Campaign::UnfinishedBusiness);
	EXPECT_EQ(UB::ModsForCampaign(ub, Campaign::JaggedAlliance2), mods);
	EXPECT_EQ(UB::ModsForCampaign(UB::ModsForCampaign(ub, Campaign::JaggedAlliance2),
		Campaign::UnfinishedBusiness), ub);
}

TEST(UBLauncher, MissingDataTextNamesTheDirectory)
{
	ST::string const text = ST::format(UB::LAUNCHER_MISSING_DATA, "/ub");
	EXPECT_EQ(text, "Unfinished Business data not found in:\n/ub\n\n"
		"Choose the folder with MAPS.SLF in the Data tab, or copy it as Data-UB next to Data.");
}

TEST_F(UBLauncherData, FindUBDataProblemNoDirectory)
{
	EXPECT_EQ(UB::FindUBDataProblem(params.get()), UBDataProblem::NoDirectory);
}

TEST_F(UBLauncherData, FindUBDataProblemNoMapsSlf)
{
	FileMan::createDir(FileMan::joinPaths(game_dir, "Data-UB"));
	EXPECT_EQ(UB::FindUBDataProblem(params.get()), UBDataProblem::NoMapsSlf);
}

TEST_F(UBLauncherData, FindUBDataProblemNoProblem)
{
	ST::string const ub_dir = FileMan::joinPaths(game_dir, "Data-UB");
	FileMan::createDir(ub_dir);
	WriteFile(FileMan::joinPaths(ub_dir, "maps.SLF"), "");
	EXPECT_EQ(UB::FindUBDataProblem(params.get()), UBDataProblem::NoProblem);
}

TEST_F(UBLauncherData, FindUBDataProblemOptionWins)
{
	ST::string const ub_dir = FileMan::joinPaths(game_dir, "UB data");
	FileMan::createDir(ub_dir);
	WriteFile(FileMan::joinPaths(ub_dir, "MAPS.SLF"), "");
	EngineOptions_setUnfinishedBusinessDir(params.get(), ub_dir.c_str());
	EXPECT_EQ(UB::FindUBDataProblem(params.get()), UBDataProblem::NoProblem);
}

TEST(UBLauncher, LauncherSettingsRoundTrip)
{
	RustPointer<TempDir> const home_dir{ TempDir_create() };
	RustPointer<TempDir> const game_dir{ TempDir_create() };
	ASSERT_NE(home_dir.get(), nullptr);
	ASSERT_NE(game_dir.get(), nullptr);
	ST::string const home = PathOf(home_dir.get());
	ST::string const game = PathOf(game_dir.get());
	ST::string const ub_dir = FileMan::joinPaths(game, "UB data");
	WriteFile(FileMan::joinPaths(home, "ja2.json"), "{ \"game_dir\": \"" +
		game.replace("\\", "\\\\") + "\", \"mods\": [\"a\"], \"fullscreen\": true }");
	char const* const args[] = { "ja2" };

	{ // what the launcher does
		RustPointer<EngineOptions> const params{ EngineOptions_create(home.c_str(), args, 1) };
		ASSERT_NE(params.get(), nullptr);
		Mods mods;
		for (uint32_t i = 0; i < EngineOptions_getModsLength(params.get()); ++i)
		{
			RustPointer<char> const mod{ EngineOptions_getMod(params.get(), i) };
			mods.emplace_back(mod.get());
		}
		EngineOptions_clearMods(params.get());
		for (ST::string const& mod : UB::ModsForCampaign(mods, Campaign::UnfinishedBusiness))
		{
			EngineOptions_pushMod(params.get(), mod.c_str());
		}
		EngineOptions_setUnfinishedBusinessDir(params.get(), ub_dir.c_str());
		ASSERT_TRUE(EngineOptions_write(params.get()));
	}

	RustPointer<EngineOptions> const params{ EngineOptions_create(home.c_str(), args, 1) };
	ASSERT_NE(params.get(), nullptr);
	ASSERT_EQ(EngineOptions_getModsLength(params.get()), 2u);
	RustPointer<char> const first{ EngineOptions_getMod(params.get(), 0) };
	RustPointer<char> const second{ EngineOptions_getMod(params.get(), 1) };
	EXPECT_STREQ(first.get(), UB::MOD_ID);
	EXPECT_STREQ(second.get(), "a");
	RustPointer<char> const got_ub_dir{ EngineOptions_getUnfinishedBusinessDir(params.get()) };
	EXPECT_EQ(ST::string(got_ub_dir.get()), ub_dir);
	EXPECT_TRUE(EngineOptions_shouldStartInFullscreen(params.get()));
}
