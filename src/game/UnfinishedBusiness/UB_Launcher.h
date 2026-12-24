#pragma once

#include "RustInterface.h"
#include "Types.h"
#include "UB_Startup.h"

#include <string_theory/string>

#include <vector>

/** Rules of the desktop launcher for choosing Unfinished Business.
 *
 * The list of mods stays the only source, the launcher only adds or removes
 * the mod. Built into the game (for the unit tests) and into the launcher. */
namespace UB
{
	/** Unfinished Business when the mod is in the list. */
	Campaign CampaignOfMods(std::vector<ST::string> const& mods);

	/** Unfinished Business puts the mod first (lowest priority, other mods
	 * can build on it) when it is missing, Jagged Alliance 2 removes every
	 * occurrence. The other mods keep their order. */
	std::vector<ST::string> ModsForCampaign(std::vector<ST::string> mods, Campaign campaign);

	enum class UBDataProblem { NoProblem, NoDirectory, NoMapsSlf };

	/** Checks the directory of EngineOptions_getUnfinishedBusinessDataDir. */
	UBDataProblem FindUBDataProblem(EngineOptions const* options);

	/** Warning before the start, {} is the directory. */
	extern char const LAUNCHER_MISSING_DATA[];
}
