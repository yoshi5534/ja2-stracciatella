#pragma once

#include "Isometric_Utils.h"
#include "Types.h"

#include <vector>

/** The main quest of Unfinished Business: destroy the missiles. The squad gets
 * from the power plant in J13 through the fan into the tunnel in J14-1. The
 * quest and the fact the fan sets are QUEST_DESTROY_MISSLES in Quests.h and
 * FACT_FAN_STOPPPED in Facts.h. */
namespace UB
{
	/** The fan in J13, the base tile of its structure */
	constexpr GridNo FAN_GRIDNO = 10980;
	/** The exit to J14-1 while the fan stands still or is blown up */
	constexpr GridNo FAN_EXIT_GRIDNO = 10979;
	/** Where the squad arrives in J14-1 through the fan */
	constexpr GridNo TUNNEL_ARRIVAL_GRIDNO = 19749;

	enum class FanState { Running, Stopped, BlownUp };

	/** How the squad got through the fan */
	enum class FanPassage { NotYet, BlewUp, Stopped };

	/** Bits of MainQuestState::flags, with the values of uiJa25GeneralFlags in the original */
	enum MainQuestFlag : UINT32
	{
		/** The enemies in the complex heard the squad at the tunnel gate */
		MQF_NOISE_AT_TUNNEL_GATE      = 0x00000004,
		MQF_MONEY_IN_H9_PLACED        = 0x00000040,
		MQF_MONEY_IN_I10_PLACED       = 0x00000080,
		/** Enemies were added to J14-1 while the squad was there */
		MQF_ENEMIES_ADDED_TO_TUNNEL_1 = 0x00001000,
		/** Enemies were added to K14-1 while the squad was there */
		MQF_ENEMIES_ADDED_TO_TUNNEL_2 = 0x00002000,
	};

	/** What the main quest remembers */
	struct MainQuestState
	{
		FanState fan = FanState::Running;
		FanPassage passage = FanPassage::NotYet;
		/** The fan can be stopped only once in a game */
		bool fan_was_stopped = false;
		/** The value of turns when the fan stopped */
		INT32 turn_fan_stopped = 0;
		/** Turns of turn-based combat so far */
		INT32 turns = 0;
		/** MainQuestFlag bits */
		UINT32 flags = 0;

		bool operator==(MainQuestState const&) const = default;
	};

	/** The state in the saved game states. Defaults where there is none. */
	MainQuestState LoadMainQuestState();
	void SaveMainQuestState(MainQuestState const& state);

	/** How many turns the fan stands still before it runs again */
	UINT8 TurnsFanStaysStopped(UINT8 difficulty);

	/** Is the tile one of the nine of the fan, where an explosion blows it up? */
	bool IsFanGridNo(GridNo gridno);

	/** The quest to destroy the missiles begins with the game. */
	void StartMainQuest();

	struct MoneyPlacement
	{
		GridNo gridno;
		UINT32 amount;

		bool operator==(MoneyPlacement const&) const = default;
	};

	/** The money that lies in the sector when the squad enters it for the first
	 * time, in H9 and I10. Marks it in the state as placed, so it is there only
	 * once. */
	std::vector<MoneyPlacement> TakeMoneyOfFirstEntry(MainQuestState& state, SGPSector const& sector, UINT8 difficulty);

	/** Put the money of the first entry into the loaded sector. Not when a
	 * saved game is loaded. */
	void PlaceMoneyOfFirstEntry();
}
