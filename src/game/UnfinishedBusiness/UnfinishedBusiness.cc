#include "UnfinishedBusiness.h"

#include "Assignments.h"
#include "CharProfile.h"
#include "ContentManager.h"
#include "Directories.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "NPC.h"
#include "Quests.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "UB_Companions.h"
#include "UB_Dealers.h"
#include "UB_GameStart.h"
#include "UB_Laptop.h"
#include "UB_MainQuest.h"
#include "UB_Morris.h"
#include "UB_QuestMails.h"
#include "UB_Quotes.h"

#include <array>
#include <optional>
#include <utility>
#include <variant>

/** The only place in C++ that knows the id of the Unfinished Business mod. */
static char const UB_MOD_ID[] = "unfinished-business";

/** The first version of the mod whose saves have OLDEST_READABLE_STATE_VERSION */
static constexpr std::array<int, 3> MOD_VERSION_OF_OLDEST_READABLE_STATE{0, 11, 0};

bool UB::IsEnabledIn(ModList const& mods)
{
	for (auto const& mod : mods)
	{
		if (mod.first == UB_MOD_ID) return true;
	}
	return false;
}

bool UB::IsActive()
{
	return IsEnabledIn(GCM->getEnabledMods());
}

bool UB::CanLoadSave(ModList const& save_mods, bool const ub_active)
{
	return IsEnabledIn(save_mods) == ub_active;
}

/** Major, minor and patch of a version such as "0.2.0". Missing parts are 0. */
static std::array<int, 3> ParseVersion(ST::string const& version)
{
	std::array<int, 3> parts{};
	auto const split = version.split('.');
	for (size_t i = 0; i < parts.size() && i < split.size(); ++i)
	{
		parts[i] = split[i].to_int();
	}
	return parts;
}

/** The version in the game states of a save, if it can be read */
static std::optional<int32_t> ReadStateVersion(SavedGameStates const& states)
{
	if (!states.HasKey(UB::STATE_VERSION_KEY)) return std::nullopt;
	try
	{
		return states.Get<int32_t>(UB::STATE_VERSION_KEY);
	}
	catch (std::bad_variant_access const&)
	{
		return std::nullopt;
	}
}

/** The version of Unfinished Business in a mod list, if it has the mod */
static std::optional<std::array<int, 3>> ModVersionIn(UB::ModList const& mods)
{
	for (auto const& mod : mods)
	{
		if (mod.first == UB_MOD_ID) return ParseVersion(mod.second);
	}
	return std::nullopt;
}

UB::SaveAge UB::AgeOfSave(SavedGameStates const& save_states, ModList const& save_mods, ModList const& running_mods)
{
	if (auto const version = ReadStateVersion(save_states))
	{
		return *version < OLDEST_READABLE_STATE_VERSION ? SaveAge::OLDER :
			*version > STATE_VERSION ? SaveAge::NEWER : SaveAge::READABLE;
	}

	// No version that can be read, so use the version of the mod
	auto const saved = ModVersionIn(save_mods);
	// Not a save of Unfinished Business, CanLoadSave() refuses it
	if (!saved) return SaveAge::READABLE;
	if (*saved < MOD_VERSION_OF_OLDEST_READABLE_STATE) return SaveAge::OLDER;
	auto const running = ModVersionIn(running_mods);
	return running && *saved > *running ? SaveAge::NEWER : SaveAge::READABLE;
}

int32_t UB::StateVersionOf(SavedGameStates const& save_states)
{
	return ReadStateVersion(save_states).value_or(OLDEST_READABLE_STATE_VERSION);
}

/** Version 12 has the crash at the landing: the mercs and Jerry lie on the
 * ground, Jerry breaks the antenna of the laptop and talks with the squad. A
 * save before the landing has all of it to come, only Jerry needs his place
 * at the crash site. A save after the landing gets it as over, and the
 * laptop broken. */
static void MigrateTo12()
{
	bool const landed = !DidGameJustStart() || UB::WasHeliCrashVideoPlayed();
	if (!landed)
	{
		UB::PlaceJerryAtCrashSite();
		return;
	}
	// Nobody lies on the ground in a save of version 11. A later save that
	// only lacks its version keeps its scene, and Jerry talks after it.
	if (UB::GetJerryTalk() == UB::JerryTalk::None && !UB::IsCrashSceneRunning())
	{
		UB::SetJerryTalk(UB::JerryTalk::Done);
	}
	UB::BreakLaptopOfOldSave();
	// Version 11 had no message that all are dead, and it only comes with a
	// death
	UB::CheckWhetherPlayerHasLost();
}

/** Version 13 has the mails and gifts that follow quest 24, and fact 420 for
 * Betty's dead bloodcats. A save whose laptop works, fixed in version 12 or
 * by the step to it, gets the mails of the fixed laptop once, with the mails
 * of the sectors entered before. The replies of A.I.M. and the I.M.P.
 * reminder came with version 12 already. A save with Betty's bloodcats dead
 * gets fact 420 and her goods. */
static void MigrateTo13()
{
	if (gubQuest[QUEST_FIX_LAPTOP] == QUESTDONE)
	{
		// Both send each mail once per game
		UB::SendQuestMailsOfFixedLaptop();
		UB::SendSectorMails(nullptr, true);
	}
	UB::NoteDeadBloodcatsOfOldSave();
}


/** Version 14 has Manuel and Tex on the sectors the squad enters first,
 * Biggens' fee and his bombs. A save that has entered H10, I9 or I10
 * before gets its companions there as if the first entry had put them, and
 * Betty's introduction of Tex, if it came without him. A save with Biggens
 * recruited has his fee as paid, and fact 423 if the fan stopped with him on
 * the team. ub.biggens.detonated and ub.tex.trait2 need no step: actions
 * 305 and 309 did nothing before. */
static void MigrateTo14()
{
	UB::PlaceCompanionsOfOldSave();
	UB::ReopenTexIntroOfOldSave();
	UB::NoteBiggensOfOldSave();
}


/** Version 15 has the quotes of the mercs, Morris' talk and Jerry gone
 * from H7 once the squad has left. A save that has gone past a place
 * where a merc says something once has it as said, a save past Morris has
 * his greeting as said, and a save made after the squad left H7 has Jerry
 * gone. The other new keys of ub.quotes and ub.morris need no step: their
 * defaults are right, and ub.quest.note keeps 1 for the panel open. */
static void MigrateTo15()
{
	UB::LetJerryLeaveCrashSiteOfOldSave();
	UB::NoteQuotesOfOldSave();
	UB::NoteMorrisOfOldSave();
}


void UB::MigrateLoadedState(int32_t const save_version)
{
	// The steps for later versions, oldest first
	if (save_version < 12) MigrateTo12();
	if (save_version < 13) MigrateTo13();
	if (save_version < 14) MigrateTo14();
	if (save_version < 15) MigrateTo15();

	if (save_version < STATE_VERSION)
	{
		// The save has the NPC scripts of its own version. Every later version
		// may have repaired some, so the records of the game data take their
		// place, but what was said stays said.
		RefreshAllNPCScripts();
	}
	g_gameStates.Set(STATE_VERSION_KEY, STATE_VERSION);
}

ST::string UB::MapResourcePath(ST::string const& mapName)
{
	return "campaigns/unfinished business/" + mapName;
}

/** Data files of Jagged Alliance 2 and the files of Unfinished Business that take their place */
static std::pair<char const*, char const*> const UB_DATA_FILES[] =
{
	{ BINARYDATADIR "/prof.dat",     BINARYDATADIR "/ja25prof.dat" },
	{ BINARYDATADIR "/quests.edt",   BINARYDATADIR "/quests25.edt" },
	{ BINARYDATADIR "/itemdesc.edt", BINARYDATADIR "/itmdsc25.edt" },
	{ BINARYDATADIR "/aimpol.edt",   BINARYDATADIR "/aimpol25.edt" },
	{ BINARYDATADIR "/imptext.edt",  BINARYDATADIR "/imptxt25.edt" },
	{ BINARYDATADIR "/email.edt",    BINARYDATADIR "/email25.edt" },
	{ BINARYDATADIR "/ris.edt",      BINARYDATADIR "/ris25.edt" },
};

ST::string UB::DataFile(ST::string const& name, bool const ub_active)
{
	if (!ub_active) return name;
	for (auto const& [ja2_file, ub_file] : UB_DATA_FILES)
	{
		if (name.compare_i(ja2_file) == 0) return ub_file;
	}
	return name;
}


UB::EnricoFile UB::EnricoBackgroundFile(bool const ub_active)
{
	// Laptop/files.c of the original: LENGTH_OF_ENRICO_FILE 39 (JA2 68),
	// the text from ris25.edt (the row of UB_DATA_FILES)
	ST::string const text = DataFile(BINARYDATADIR "/ris.edt", ub_active);
	if (ub_active) return { text, 39, LAPTOPDIR "/traconamap.sti", false };
	return { text, 68, LAPTOPDIR "/arucofilesmap.sti", true };
}


bool UB::PlaysOldBattleSound(UINT8 const voice, UINT32 const roll)
{
	// Tactical/Soldier Control.c of the original
	return 51 <= voice && voice < IMP_VOICE_4 && roll < 50;
}


bool UB::SaysUnderHeavyFire(UINT8 const voice, bool const ub_active)
{
	// Tactical/Overhead.c of the original
	return !ub_active || voice != IMP_VOICE_4;
}


bool UB::CanMercLeaveTeam(SOLDIERTYPE const& s)
{
	// Strategic/Assignments.c of the original: in or past the tunnels
	return !IsActive() || s.sSector.x < 14;
}


bool UB::IsDismissedBeforeArrival(SOLDIERTYPE const& s)
{
	return IsActive() && s.bAssignment == IN_TRANSIT;
}


INT32 UB::FeeOf(SOLDIERTYPE const& s)
{
	// Laptop/personnel.c and Strategic/mapscreen.c of the original
	MERCPROFILESTRUCT const& p = GetProfile(s.ubProfile);
	switch (s.ubWhatKindOfMercAmI)
	{
		case MERC_TYPE__PLAYER_CHARACTER: return COST_OF_PROFILE;
		case MERC_TYPE__AIM_MERC:
		case MERC_TYPE__MERC:             return p.uiWeeklySalary;
		default:                          return p.sSalary;
	}
}
