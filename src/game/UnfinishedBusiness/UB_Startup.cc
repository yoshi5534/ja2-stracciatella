#include "UB_Startup.h"

#include "Logger.h"
#include "RustInterface.h"
#include "UnfinishedBusiness.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_messagebox.h>

#include <cstring>
#include <iterator>

char const UB::START_QUESTION[] = "Which game do you want to play?\n\nWelches Spiel möchtest du spielen?";

char const UB::SETTINGS_KEY[] = "ub_campaign";

static char const SETTINGS_VALUE_JA2[] = "ja2";
static char const SETTINGS_VALUE_UB[] = "ub";

UB::StartChoice UB::ChooseStart(bool const ub_data_dir_found, bool const ub_mod_in_settings, StoredChoice const stored)
{
	if (ub_mod_in_settings) return StartChoice::UnfinishedBusiness;
	if (!ub_data_dir_found) return StartChoice::JaggedAlliance2;
	switch (stored)
	{
		case StoredChoice::JaggedAlliance2:    return StartChoice::JaggedAlliance2;
		case StoredChoice::UnfinishedBusiness: return StartChoice::UnfinishedBusiness;
		case StoredChoice::Ask:                break;
	}
	return StartChoice::Ask;
}

std::optional<UB::Campaign> UB::CampaignForButton(int const button_id)
{
	switch (button_id)
	{
		case ASK_BUTTON_JA2: return Campaign::JaggedAlliance2;
		case ASK_BUTTON_UB:  return Campaign::UnfinishedBusiness;
		default:             return std::nullopt;
	}
}

UB::StoredChoice UB::StoredChoiceFromValue(char const* const value)
{
	if (value == nullptr) return StoredChoice::Ask;
	if (std::strcmp(value, SETTINGS_VALUE_JA2) == 0) return StoredChoice::JaggedAlliance2;
	if (std::strcmp(value, SETTINGS_VALUE_UB) == 0) return StoredChoice::UnfinishedBusiness;
	return StoredChoice::Ask;
}

char const* UB::SettingsValueOf(Campaign const campaign)
{
	return campaign == Campaign::UnfinishedBusiness ? SETTINGS_VALUE_UB : SETTINGS_VALUE_JA2;
}

UB::Campaign UB::ApplyStartChoice(EngineOptions* const params, AskCampaign const ask, StoredChoice const stored, StoreCampaign const store)
{
	bool const mod_in_settings = EngineOptions_isModEnabled(params, MOD_ID);
	bool const ub_data_dir_found = EngineOptions_hasUnfinishedBusinessDir(params);
	Campaign campaign = Campaign::JaggedAlliance2;
	switch (ChooseStart(ub_data_dir_found, mod_in_settings, stored))
	{
		case StartChoice::JaggedAlliance2:
			if (!ub_data_dir_found)
			{
				RustPointer<char> const ub_dir{ EngineOptions_getUnfinishedBusinessDataDir(params) };
				SLOGI("No Unfinished Business data folder at '{}', starting Jagged Alliance 2", ub_dir.get());
			}
			else
			{
				SLOGI("Jagged Alliance 2 is the remembered choice, starting it without asking");
			}
			return Campaign::JaggedAlliance2;

		case StartChoice::UnfinishedBusiness:
			if (mod_in_settings)
			{
				SLOGI("Unfinished Business is in the settings, starting it without asking");
				return Campaign::UnfinishedBusiness;
			}
			SLOGI("Unfinished Business is the remembered choice, starting it without asking");
			campaign = Campaign::UnfinishedBusiness;
			break;

		case StartChoice::Ask:
		{
			std::optional<Campaign> const answer = ask();
			if (!answer)
			{
				SLOGW("No answer to the question, starting Jagged Alliance 2 and asking again at the next start");
				return Campaign::JaggedAlliance2;
			}
			campaign = *answer;
			SLOGI("The player chose {}", campaign == Campaign::UnfinishedBusiness ? "Unfinished Business" : "Jagged Alliance 2");
			store(campaign);
			break;
		}
	}

	if (campaign == Campaign::UnfinishedBusiness) EngineOptions_pushMod(params, MOD_ID);
	return campaign;
}

std::optional<UB::Campaign> UB::AskCampaignWithMessageBox()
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
		SLOGW("Could not ask which game to play ({})", SDL_GetError());
		return std::nullopt;
	}
	return CampaignForButton(button_id);
}
