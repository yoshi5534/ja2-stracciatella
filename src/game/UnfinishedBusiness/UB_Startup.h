#pragma once

struct EngineOptions;

/** Choosing between Jagged Alliance 2 and Unfinished Business at startup.
 *
 * On iOS there is no launcher and no way to edit ja2.json, so the game asks
 * which campaign to play when the Unfinished Business data is there. The
 * choice holds for this run only, ja2.json is never written. */
namespace UB
{
	enum class StartChoice { JaggedAlliance2, UnfinishedBusiness, Ask };

	/** Ask when the data directory is there and the mod is not in ja2.json.
	 * With the mod in ja2.json Unfinished Business starts without asking
	 * (missing data is reported by the VFS), without both Jagged Alliance 2. */
	StartChoice ChooseStart(bool ub_data_dir_found, bool ub_mod_in_settings);

	enum class Campaign { JaggedAlliance2, UnfinishedBusiness };

	constexpr int ASK_BUTTON_JA2 = 0;
	constexpr int ASK_BUTTON_UB = 1;

	/** The campaign of a button of the question. Anything else, also an
	 * error, is Jagged Alliance 2. */
	Campaign CampaignForButton(int button_id);

	/** The question, in English and German like the message about missing data. */
	extern char const START_QUESTION[];

	using AskCampaign = Campaign (*)();

	/** Decides the campaign from the options, asks only if needed and adds
	 * the mod to the options when Unfinished Business is chosen and the mod
	 * is not in them yet. Must run before the content manager is built. */
	Campaign ApplyStartChoice(EngineOptions* params, AskCampaign ask);

	/** Asks with an SDL message box, which works before SDL_Init. */
	Campaign AskCampaignWithMessageBox();
}
