#pragma once

#include <optional>

struct EngineOptions;

/** Choosing between Jagged Alliance 2 and Unfinished Business at startup.
 *
 * On iOS there is no launcher and no way to edit ja2.json, so the game asks
 * which campaign to play when the Unfinished Business data is there. The
 * answer is remembered in the app's preferences, which the iOS Settings app
 * shows (Settings.bundle); ja2.json is never written. */
namespace UB
{
	enum class StartChoice { JaggedAlliance2, UnfinishedBusiness, Ask };

	/** The remembered choice. Ask when nothing is remembered yet or the
	 * player set it back to asking in the Settings app. */
	enum class StoredChoice { Ask, JaggedAlliance2, UnfinishedBusiness };

	/** With the mod in ja2.json Unfinished Business starts without asking
	 * (missing data is reported by the VFS). Without the data directory
	 * Jagged Alliance 2 starts, whatever is remembered. Otherwise the
	 * remembered choice starts, or the question comes if there is none. */
	StartChoice ChooseStart(bool ub_data_dir_found, bool ub_mod_in_settings, StoredChoice stored);

	enum class Campaign { JaggedAlliance2, UnfinishedBusiness };

	constexpr int ASK_BUTTON_JA2 = 0;
	constexpr int ASK_BUTTON_UB = 1;

	/** The campaign of a button of the question, none for any other id. */
	std::optional<Campaign> CampaignForButton(int button_id);

	/** The question, in English and German like the message about missing data. */
	extern char const START_QUESTION[];

	/** Key and values of the choice in the app's preferences. They must match
	 * cmake/ios/Settings.bundle/Root.plist. */
	extern char const SETTINGS_KEY[];

	/** The remembered choice of a preferences value. Anything unknown,
	 * also no value, is Ask. */
	StoredChoice StoredChoiceFromValue(char const* value);

	/** The preferences value that remembers a campaign. */
	char const* SettingsValueOf(Campaign campaign);

	/** Returns no campaign when the question could not be asked. */
	using AskCampaign = std::optional<Campaign> (*)();
	using StoreCampaign = void (*)(Campaign);

	/** Decides the campaign from the options and the remembered choice, asks
	 * only if needed, remembers the answer with store and adds the mod to the
	 * options when Unfinished Business is chosen and the mod is not in them
	 * yet. If the question cannot be asked, Jagged Alliance 2 starts and
	 * nothing is remembered. Must run before the content manager is built. */
	Campaign ApplyStartChoice(EngineOptions* params, AskCampaign ask, StoredChoice stored, StoreCampaign store);

	/** Asks with an SDL message box, which works before SDL_Init. */
	std::optional<Campaign> AskCampaignWithMessageBox();

	/** Read and write the choice in the app's preferences (iOS only,
	 * UB_Startup_ios.cc). */
	StoredChoice LoadStoredChoice();
	void StoreChoice(Campaign campaign);
}
