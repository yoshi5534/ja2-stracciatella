#include "gtest/gtest.h"

#include "GameSettings.h"
#include "ItemModel.h"
#include "Item_Types.h"
#include "Json.h"
#include "RustInterface.h"
#include "SaveLoadGameStates.h"
#include "TestUtils.h"
#include "TileDat.h"
#include "TranslatableString.h"
#include "UB_MainQuest.h"
#include "UB_StrategicAI.h"

#include <memory>
#include <optional>
#include <set>
#include <vector>

using UB::FanPassage;
using UB::FanState;
using UB::MainQuestState;
using UB::Ending;
using UB::MorrisNote;

TEST(UBMainQuest, fanStaysStoppedShorterOnHard)
{
	EXPECT_EQ(UB::TurnsFanStaysStopped(DIF_LEVEL_EASY), 2);
	EXPECT_EQ(UB::TurnsFanStaysStopped(DIF_LEVEL_MEDIUM), 2);
	EXPECT_EQ(UB::TurnsFanStaysStopped(DIF_LEVEL_HARD), 1);
}

TEST(UBMainQuest, fanCoversNineTiles)
{
	for (GridNo const g : {10978, 10979, 10980, 10818, 10819, 10820, 10658, 10659, 10660})
	{
		EXPECT_TRUE(UB::IsFanGridNo(g)) << g;
	}
	// The neighbours in each direction
	for (GridNo const g : {10977, 10981, 10817, 10821, 10657, 10661, 10498, 10499, 10500, 11138, 11139, 11140})
	{
		EXPECT_FALSE(UB::IsFanGridNo(g)) << g;
	}
}

TEST(UBMainQuest, newGameHasARunningFan)
{
	g_gameStates.Clear();
	MainQuestState const state = UB::LoadMainQuestState();
	EXPECT_EQ(state, MainQuestState{});
	EXPECT_EQ(state.fan, FanState::Running);
	EXPECT_EQ(state.passage, FanPassage::NotYet);
	EXPECT_FALSE(state.fan_was_stopped);
	EXPECT_EQ(state.flags, 0u);
	EXPECT_FALSE(state.fortified_door_open);
	EXPECT_EQ(state.note, MorrisNote::NotPickedUp);
	EXPECT_EQ(state.ending, Ending::None);
}

TEST(UBMainQuest, stateSurvivesSaveAndLoad)
{
	MainQuestState state;
	state.fan = FanState::BlownUp;
	state.passage = FanPassage::BlewUp;
	state.fan_was_stopped = true;
	state.turn_fan_stopped = 7;
	state.turns = 12;
	state.flags = UB::MQF_NOISE_AT_TUNNEL_GATE | UB::MQF_ENEMIES_ADDED_TO_TUNNEL_2;
	state.fortified_door_open = true;
	state.note = MorrisNote::PickedUp;
	state.ending = Ending::Running;

	g_gameStates.Clear();
	UB::SaveMainQuestState(state);
	ST::string const saved = g_gameStates.Serialize();
	g_gameStates.Clear();
	g_gameStates.Deserialize(saved);
	EXPECT_EQ(UB::LoadMainQuestState(), state);

	state.fan = FanState::Stopped;
	state.passage = FanPassage::Stopped;
	UB::SaveMainQuestState(state);
	EXPECT_EQ(UB::LoadMainQuestState(), state);
	g_gameStates.Clear();
}

TEST(UBMainQuest, stateIsKeptUnderTheQuestPrefix)
{
	g_gameStates.Clear();
	UB::SaveMainQuestState(MainQuestState{});
	ST::string const saved = g_gameStates.Serialize();
	EXPECT_NE(saved.find("ub.quest."), -1) << saved.c_str();
	g_gameStates.Clear();
}

TEST(UBMainQuest, enemiesKeepOutOfSomeClosedDoors)
{
	// The doors of the original, PATCH171
	SGPSector const I10(10, 9);
	SGPSector const K15(15, 11);
	for (GridNo const g : {6820, 6020, 6660, 5860}) EXPECT_TRUE(UB::IsDoorClosedToNonPlayers(I10, g)) << g;
	for (GridNo const g : {13378, 13379}) EXPECT_TRUE(UB::IsDoorClosedToNonPlayers(K15, g)) << g;
	for (GridNo const g : {11418, 11419}) EXPECT_TRUE(UB::IsDoorClosedToNonPlayers(UB::COMPLEX_SECTOR, g)) << g;

	// Only there
	EXPECT_FALSE(UB::IsDoorClosedToNonPlayers(I10, 11419));
	EXPECT_FALSE(UB::IsDoorClosedToNonPlayers(K15, 11419));
	EXPECT_FALSE(UB::IsDoorClosedToNonPlayers(UB::COMPLEX_SECTOR, 13379));
	EXPECT_FALSE(UB::IsDoorClosedToNonPlayers(SGPSector(10, 9, 1), 6820));
	EXPECT_FALSE(UB::IsDoorClosedToNonPlayers(SGPSector(15, 11, 2), 11419));
	EXPECT_FALSE(UB::IsDoorClosedToNonPlayers(SGPSector(14, 11, 1), UB::TUNNEL_GATE_GRIDNO));
}

TEST(UBMainQuest, moneyLiesInH9AndI10Once)
{
	SGPSector const H9(9, 8);
	SGPSector const I10(10, 9);
	struct { UINT8 difficulty; UINT32 h9; UINT32 i10_first; UINT32 i10_second; } const expected[] = {
		{ DIF_LEVEL_EASY,   15000, 8000, 12000 },
		{ DIF_LEVEL_MEDIUM, 10000, 4000,  6000 },
		{ DIF_LEVEL_HARD,    7000, 3000,  5000 },
	};
	for (auto const& e : expected)
	{
		MainQuestState state;
		EXPECT_EQ(UB::TakeMoneyOfFirstEntry(state, H9, e.difficulty),
			(std::vector<UB::MoneyPlacement>{ { 9026, e.h9 } })) << int(e.difficulty);
		EXPECT_EQ(state.flags, UINT32(UB::MQF_MONEY_IN_H9_PLACED));
		EXPECT_TRUE(UB::TakeMoneyOfFirstEntry(state, H9, e.difficulty).empty());

		EXPECT_EQ(UB::TakeMoneyOfFirstEntry(state, I10, e.difficulty),
			(std::vector<UB::MoneyPlacement>{ { 11894, e.i10_first }, { 7906, e.i10_second } })) << int(e.difficulty);
		EXPECT_EQ(state.flags, UINT32(UB::MQF_MONEY_IN_H9_PLACED | UB::MQF_MONEY_IN_I10_PLACED));
		EXPECT_TRUE(UB::TakeMoneyOfFirstEntry(state, I10, e.difficulty).empty());
	}
}

TEST(UBMainQuest, noMoneyElsewhere)
{
	MainQuestState state;
	for (SGPSector const& sector : { SGPSector(7, 8), SGPSector(9, 8, 1), SGPSector(10, 9, 1), SGPSector(13, 10) })
	{
		EXPECT_TRUE(UB::TakeMoneyOfFirstEntry(state, sector, DIF_LEVEL_EASY).empty()) << sector.AsShortString().c_str();
	}
	EXPECT_EQ(state.flags, 0u);
}

TEST(UBMainQuest, fanStopsOnlyOnceAndOnlyInCombat)
{
	MainQuestState state;
	state.turns = 5;
	EXPECT_FALSE(UB::StopFan(state, false));
	EXPECT_EQ(state, MainQuestState{ .turns = 5 });

	EXPECT_TRUE(UB::StopFan(state, true));
	EXPECT_EQ(state.fan, FanState::Stopped);
	EXPECT_TRUE(state.fan_was_stopped);
	EXPECT_EQ(state.turn_fan_stopped, 5);
	// Not again while it stands still
	EXPECT_FALSE(UB::StopFan(state, true));

	state.fan = FanState::Running;
	EXPECT_FALSE(UB::StopFan(state, true));
	EXPECT_EQ(state.fan, FanState::Running);

	MainQuestState blown_up;
	blown_up.fan = FanState::BlownUp;
	EXPECT_FALSE(UB::StopFan(blown_up, true));
	EXPECT_EQ(blown_up.fan, FanState::BlownUp);
}

TEST(UBMainQuest, stoppedFanRunsAgainAfterTwoTurnsOrOneOnHard)
{
	MainQuestState state;
	state.turns = 3;
	ASSERT_TRUE(UB::StopFan(state, true));
	for (UINT8 const difficulty : {DIF_LEVEL_EASY, DIF_LEVEL_MEDIUM, DIF_LEVEL_HARD})
	{
		int const turns = difficulty == DIF_LEVEL_HARD ? 1 : 2;
		for (int i = 0; i != 4; ++i)
		{
			MainQuestState later = state;
			later.turns = state.turns + i;
			EXPECT_EQ(UB::IsFanDueToRun(later, difficulty), i >= turns) << int(difficulty) << " " << i;
		}
	}

	// Only a stopped fan
	MainQuestState running;
	running.turns = 10;
	EXPECT_FALSE(UB::IsFanDueToRun(running, DIF_LEVEL_EASY));
}

TEST(UBMainQuest, onlyTheFenceOfThePowerPlantIsElectrified)
{
	EXPECT_TRUE(UB::IsFenceElectrified(UB::POWER_PLANT_SECTOR));
	EXPECT_FALSE(UB::IsFenceElectrified(SGPSector(13, 10, 1)));
	EXPECT_FALSE(UB::IsFenceElectrified(SGPSector(12, 10, 0)));
	EXPECT_FALSE(UB::IsFenceElectrified(SGPSector(13, 9, 0)));
}

TEST(UBMainQuest, blownUpFanStaysOpenAndMakesNoise)
{
	MainQuestState state;
	EXPECT_TRUE(UB::BlowUpFan(state));
	EXPECT_EQ(state.fan, FanState::BlownUp);
	EXPECT_EQ(state.passage, FanPassage::BlewUp);
	EXPECT_TRUE(state.flags & UB::MQF_NOISE_AT_TUNNEL_GATE);
	// Only once
	MainQuestState const blown_up = state;
	EXPECT_FALSE(UB::BlowUpFan(state));
	EXPECT_EQ(state, blown_up);
	// The fan does not stop anymore
	EXPECT_FALSE(UB::StopFan(state, true));
	EXPECT_FALSE(UB::IsFanDueToRun(state, DIF_LEVEL_EASY));
}

TEST(UBMainQuest, stoppedFanCanBeBlownUp)
{
	MainQuestState state;
	ASSERT_TRUE(UB::StopFan(state, true));
	EXPECT_TRUE(UB::BlowUpFan(state));
	EXPECT_EQ(state.fan, FanState::BlownUp);
	EXPECT_EQ(state.passage, FanPassage::BlewUp);
	state.turns += 5;
	EXPECT_FALSE(UB::IsFanDueToRun(state, DIF_LEVEL_HARD));
}

TEST(UBMainQuest, passageIsNotedAsTheFanIs)
{
	MainQuestState running;
	UB::NotePassage(running);
	EXPECT_EQ(running, MainQuestState{});

	MainQuestState stopped;
	ASSERT_TRUE(UB::StopFan(stopped, true));
	UB::NotePassage(stopped);
	EXPECT_EQ(stopped.passage, FanPassage::Stopped);
	EXPECT_FALSE(stopped.flags & UB::MQF_NOISE_AT_TUNNEL_GATE);

	MainQuestState blown_up;
	blown_up.fan = FanState::BlownUp;
	UB::NotePassage(blown_up);
	EXPECT_EQ(blown_up.passage, FanPassage::BlewUp);
	EXPECT_TRUE(blown_up.flags & UB::MQF_NOISE_AT_TUNNEL_GATE);
}

TEST(UBMainQuest, morrisGetsHisNoteInL15_3Only)
{
	MainQuestState const state;
	EXPECT_TRUE(UB::ShouldGetMorrisNote(state, UB::MORRIS_PROFILE, UB::MISSILE_SECTOR, false));

	// Not twice
	EXPECT_FALSE(UB::ShouldGetMorrisNote(state, UB::MORRIS_PROFILE, UB::MISSILE_SECTOR, true));
	// Nobody else
	EXPECT_FALSE(UB::ShouldGetMorrisNote(state, UB::MORRIS_PROFILE + 1, UB::MISSILE_SECTOR, false));
	// Nowhere else, also not on the other levels of L15
	for (SGPSector const& sector : {SGPSector(15, 12, 0), SGPSector(15, 12, 2), SGPSector(16, 16, 0)})
	{
		EXPECT_FALSE(UB::ShouldGetMorrisNote(state, UB::MORRIS_PROFILE, sector, false)) << sector.AsShortString().c_str();
	}
	// Once a merc has picked it up, Morris doesn't get another one
	MainQuestState picked_up;
	picked_up.note = MorrisNote::PickedUp;
	EXPECT_FALSE(UB::ShouldGetMorrisNote(picked_up, UB::MORRIS_PROFILE, UB::MISSILE_SECTOR, false));
}

TEST(UBMainQuest, aMercTakesUpMorrisNoteOnce)
{
	MainQuestState state;
	// Other items and soldiers of other teams change nothing
	EXPECT_FALSE(UB::TakeUpMorrisNote(state, UB::MORRIS_NOTE_ITEM + 1, true));
	EXPECT_FALSE(UB::TakeUpMorrisNote(state, UB::MORRIS_NOTE_ITEM, false));
	EXPECT_EQ(state.note, MorrisNote::NotPickedUp);

	EXPECT_TRUE(UB::TakeUpMorrisNote(state, UB::MORRIS_NOTE_ITEM, true));
	EXPECT_EQ(state.note, MorrisNote::PickedUp);

	// Given on or picked up again: only once
	EXPECT_FALSE(UB::TakeUpMorrisNote(state, UB::MORRIS_NOTE_ITEM, true));
	EXPECT_EQ(state.note, MorrisNote::PickedUp);
}

namespace
{
	/** Remembers the files the texts come from, without reading them */
	class RecordingLoader : public TranslatableString::Loader
	{
	public:
		std::set<ST::string> files;

		std::vector<ST::string> const& getJsonTranslations(ST::string const& file) override
		{
			static std::vector<ST::string> const none;
			return none;
		}

		SGPFile* getBinaryFile(ST::string const& file) override
		{
			files.insert(file);
			return nullptr;
		}
	};

	/** The definition of the item in items.json, with the patches of Unfinished Business or without */
	std::optional<JsonValue> FindItem(bool const ub, uint16_t const index)
	{
		ST::string const data = GetExtraDataDir();
		RustPointer<Vfs> const vfs(Vfs_create());
		// The first one has the highest priority
		if (ub)
		{
			EXPECT_TRUE(Vfs_addDir(vfs.get(), (data + "/mods/unfinished-business/data").c_str()));
		}
		EXPECT_TRUE(Vfs_addDir(vfs.get(), (data + "/externalized").c_str()));
		RustPointer<SchemaManager> const schemas(SchemaManager_create());
		for (JsonValue& item : JsonValue::readFromFileWithSchema(vfs.get(), schemas.get(), "items.json").toVec())
		{
			if (item.toObject().GetUInt("itemIndex") == index) return std::move(item);
		}
		return std::nullopt;
	}

	/** The text is the one of the original in itmdsc25.edt: 400 characters per item */
	void ExpectTextOfUB(JsonObject const& item, char const* const property, unsigned const offset, unsigned const length)
	{
		ASSERT_TRUE(item.has(property)) << property;
		JsonObject const text = item[property].toObject();
		EXPECT_EQ(text.GetString("type"), "binary") << property;
		EXPECT_EQ(text.GetString("file"), "binarydata/itmdsc25.edt") << property;
		EXPECT_EQ(text.GetUInt("offset"), UB::MORRIS_NOTE_ITEM * 400 + offset) << property;
		EXPECT_EQ(text.GetUInt("length"), length) << property;
	}
}

TEST(UBMainQuest, mercsRunToTheNearerElevatorDoor)
{
	EXPECT_EQ(UB::NearestElevator(14268), 14268);
	EXPECT_EQ(UB::NearestElevator(15708), 15708);
	EXPECT_EQ(UB::NearestElevator(14267), 14268);
	EXPECT_EQ(UB::NearestElevator(15707), 15708);
	// Morris' tile is nearer to the first one
	EXPECT_EQ(UB::NearestElevator(UB::MORRIS_GRIDNO), 14268);
	// The switch is nearer to the second one
	EXPECT_EQ(UB::NearestElevator(UB::CONTROL_PANEL_GRIDNO), 15708);
}

TEST(UBMainQuest, onlyTheSwitchOfTheMineCorridorWorksOnce)
{
	EXPECT_TRUE(UB::IsOneShotPressureSwitch(UB::MISSILE_SECTOR, 12068));
	EXPECT_FALSE(UB::IsOneShotPressureSwitch(UB::MISSILE_SECTOR, 12069));
	// The other switches of the mines
	EXPECT_FALSE(UB::IsOneShotPressureSwitch(UB::MISSILE_SECTOR, 11724));
	EXPECT_FALSE(UB::IsOneShotPressureSwitch(UB::MISSILE_SECTOR, 13960));
	EXPECT_FALSE(UB::IsOneShotPressureSwitch(UB::COMPLEX_SECTOR, 12068));
	EXPECT_FALSE(UB::IsOneShotPressureSwitch(SGPSector(15, 12, 2), 12068));
}

TEST(UBMainQuest, morrisNoteIsAnItemOfUnfinishedBusinessOnly)
{
	EXPECT_FALSE(FindItem(false, UB::MORRIS_NOTE_ITEM));

	std::optional<JsonValue> const json = FindItem(true, UB::MORRIS_NOTE_ITEM);
	ASSERT_TRUE(json);
	JsonObject const obj = json->toObject();
	ExpectTextOfUB(obj, "shortName", 0, 80);
	ExpectTextOfUB(obj, "name", 80, 80);
	ExpectTextOfUB(obj, "description", 160, 240);

	RecordingLoader loader;
	std::unique_ptr<ItemModel> const item = ItemModel::deserialize(*json, loader);
	EXPECT_EQ(loader.files, std::set<ST::string>{ "binarydata/itmdsc25.edt" });
	EXPECT_EQ(item->getItemIndex(), UB::MORRIS_NOTE_ITEM);
	EXPECT_EQ(item->getInternalName(), "MORRIS_INSTRUCTION_NOTE");
	// Items.c of the original
	EXPECT_EQ(item->getItemClass(), uint32_t(IC_MISC));
	EXPECT_EQ(item->getCursor(), INVALIDCURS);
	EXPECT_EQ(item->getWeight(), 1);
	EXPECT_EQ(item->getPerPocket(), 1);
	EXPECT_EQ(item->getPrice(), 1);
	EXPECT_EQ(item->getCoolness(), 10);
	EXPECT_EQ(item->getFlags(), 0);
	EXPECT_EQ(item->getInventoryGraphicSmall().getPath(), "interface/mdp1items.sti");
	EXPECT_EQ(item->getInventoryGraphicSmall().getSubImageIndex(), 144);
	EXPECT_EQ(item->getInventoryGraphicBig().getPath(), "bigitems/p1item144.sti");
	// P1ITEMS 145 doesn't exist, the original showed what comes after it
	EXPECT_EQ(item->getTileGraphic().tileType, P2ITEMS);
	EXPECT_EQ(item->getTileGraphic().subIndex, 7);
}

TEST(UBMainQuest, heliCrashVideoPlaysOnceInAGame)
{
	g_gameStates.Clear();
	EXPECT_EQ(UB::HeliCrashVideo(), "intro/intro.mpg");
	EXPECT_FALSE(UB::WasHeliCrashVideoPlayed());
	EXPECT_TRUE(UB::TakeHeliCrashVideo());
	EXPECT_TRUE(UB::WasHeliCrashVideoPlayed());
	EXPECT_FALSE(UB::TakeHeliCrashVideo());

	// Also not after loading the game
	ST::string const saved = g_gameStates.Serialize();
	EXPECT_NE(saved.find("\"ub.quest.heli_intro_played\":true"), -1) << saved.c_str();
	g_gameStates.Clear();
	g_gameStates.Deserialize(saved);
	EXPECT_FALSE(UB::TakeHeliCrashVideo());

	// The rest of the main quest leaves it alone
	UB::SaveMainQuestState(MainQuestState{});
	EXPECT_TRUE(UB::WasHeliCrashVideoPlayed());
	g_gameStates.Clear();
}
