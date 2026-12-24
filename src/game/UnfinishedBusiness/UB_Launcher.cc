#include "UB_Launcher.h"

#include "UnfinishedBusiness.h"

#include <algorithm>

char const UB::LAUNCHER_MISSING_DATA[] =
	"Unfinished Business data not found in:\n{}\n\n"
	"Choose the folder with MAPS.SLF in the Data tab, or copy it as Data-UB next to Data.";

UB::Campaign UB::CampaignOfMods(std::vector<ST::string> const& mods)
{
	bool const ub = std::find(mods.begin(), mods.end(), MOD_ID) != mods.end();
	return ub ? Campaign::UnfinishedBusiness : Campaign::JaggedAlliance2;
}

std::vector<ST::string> UB::ModsForCampaign(std::vector<ST::string> mods, Campaign const campaign)
{
	if (campaign == Campaign::UnfinishedBusiness)
	{
		if (CampaignOfMods(mods) != Campaign::UnfinishedBusiness) mods.insert(mods.begin(), MOD_ID);
	}
	else
	{
		std::erase(mods, ST::string(MOD_ID));
	}
	return mods;
}

UB::UBDataProblem UB::FindUBDataProblem(EngineOptions const* const options)
{
	if (!EngineOptions_hasUnfinishedBusinessDir(options)) return UBDataProblem::NoDirectory;
	RustPointer<char> const dir{ EngineOptions_getUnfinishedBusinessDataDir(options) };
	if (!checkIfRelativePathExists(dir.get(), "maps.slf", true)) return UBDataProblem::NoMapsSlf;
	return UBDataProblem::NoProblem;
}
