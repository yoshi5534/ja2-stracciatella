#include "UB_Startup.h"

#include "Logger.h"
#include "RustInterface.h"
#include "UnfinishedBusiness.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_messagebox.h>

#include <iterator>

char const UB::START_QUESTION[] = "Which game do you want to play?\n\nWelches Spiel möchtest du spielen?";

UB::StartChoice UB::ChooseStart(bool const ub_data_dir_found, bool const ub_mod_in_settings)
{
	if (ub_mod_in_settings) return StartChoice::UnfinishedBusiness;
	if (ub_data_dir_found) return StartChoice::Ask;
	return StartChoice::JaggedAlliance2;
}

UB::Campaign UB::CampaignForButton(int const button_id)
{
	return button_id == ASK_BUTTON_UB ? Campaign::UnfinishedBusiness : Campaign::JaggedAlliance2;
}

UB::Campaign UB::ApplyStartChoice(EngineOptions* const params, AskCampaign const ask)
{
	bool const mod_in_settings = EngineOptions_isModEnabled(params, MOD_ID);
	switch (ChooseStart(EngineOptions_hasUnfinishedBusinessDir(params), mod_in_settings))
	{
		case StartChoice::JaggedAlliance2:
		{
			RustPointer<char> const ub_dir{ EngineOptions_getUnfinishedBusinessDataDir(params) };
			SLOGI("No Unfinished Business data folder at '{}', starting Jagged Alliance 2", ub_dir.get());
			return Campaign::JaggedAlliance2;
		}

		case StartChoice::UnfinishedBusiness:
			SLOGI("Unfinished Business is in the settings, starting it without asking");
			return Campaign::UnfinishedBusiness;

		case StartChoice::Ask:
			break;
	}

	Campaign const campaign = ask();
	if (campaign == Campaign::UnfinishedBusiness)
	{
		SLOGI("The player chose Unfinished Business");
		if (!mod_in_settings) EngineOptions_pushMod(params, MOD_ID);
	}
	else
	{
		SLOGI("The player chose Jagged Alliance 2");
	}
	return campaign;
}

UB::Campaign UB::AskCampaignWithMessageBox()
{
	SDL_MessageBoxButtonData const buttons[] = {
		{ SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, ASK_BUTTON_JA2, "Jagged Alliance 2" },
		{ 0, ASK_BUTTON_UB, "Unfinished Business" },
	};
	SDL_MessageBoxData const data = {
		SDL_MESSAGEBOX_INFORMATION | SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT,
		nullptr,
		"JA2 Stracciatella",
		START_QUESTION,
		static_cast<int>(std::size(buttons)),
		buttons,
		nullptr
	};

	int button_id = -1;
	if (!SDL_ShowMessageBox(&data, &button_id))
	{
		SLOGW("Could not ask which game to play ({}), starting Jagged Alliance 2", SDL_GetError());
		return Campaign::JaggedAlliance2;
	}
	return CampaignForButton(button_id);
}
