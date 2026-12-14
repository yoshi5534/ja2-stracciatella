#include "UnfinishedBusiness.h"

#include "ContentManager.h"
#include "GameInstance.h"

/** The only place in C++ that knows the id of the Unfinished Business mod. */
static char const UB_MOD_ID[] = "unfinished-business";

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

ST::string UB::MapResourcePath(ST::string const& mapName)
{
	return "campaigns/unfinished business/" + mapName;
}
