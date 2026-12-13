#pragma once

#include <string_theory/string>

#include <utility>
#include <vector>

/** Everything specific to the Unfinished Business campaign. */
namespace UB
{
	using ModList = std::vector<std::pair<ST::string, ST::string>>;

	/** Is the Unfinished Business mod part of the given mod list? */
	bool IsEnabledIn(ModList const& mods);

	/** Is Unfinished Business active in the running game? */
	bool IsActive();

	/** Virtual path of a map file of the Unfinished Business campaign. */
	ST::string MapResourcePath(ST::string const& mapName);
}
