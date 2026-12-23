#pragma once

#include "Dialogue_Control.h"
#include "JA2Types.h"
#include "Types.h"
#include "UB_MainQuest.h"

#include <optional>

/** The quotes Unfinished Business has given the mercs about the places of
 * its campaign (Ja25_Tactical.c and strategicmap.c of the original). Only
 * call the functions that look at the game while Unfinished Business is
 * active. */
namespace UB
{
	/** Quotes of Unfinished Business behind the last one of Jagged Alliance 2,
	 * QUOTE_MERC_GONE_UP_IN_PRICE (116) */
	constexpr UINT16 QUOTE_ENTER_SECTOR_WITH_FAN_1 = 117;
	constexpr UINT16 QUOTE_ENTER_SECTOR_WITH_FAN_2 = 118;
	static_assert(QUOTE_MERC_GONE_UP_IN_PRICE == 116);

	/** A sector where a merc says something on the first entry. bit is the
	 * bit in the saved game state ub.quotes.sectors. */
	struct SectorQuote
	{
		UINT32 bit;
		UINT16 quote;

		bool operator==(SectorQuote const&) const = default;
	};

	/** How long after the entry the quote comes, in seconds */
	constexpr UINT32 SECTOR_QUOTE_DELAY = 2;

	/** The quote of the sector, PATCH185 of the original: H9, I9 and H10 (one
	 * bit for both), I10, J13 and J14-1, whose quote depends on the way through
	 * the fan (quote 0, see TunnelEntryQuote()). */
	std::optional<SectorQuote> SectorQuoteOf(SGPSector const& sector);

	/** What a merc says on entering J14-1: if the squad stopped the fan, with
	 * fewer mercs in the sector than on the team that not all made it, else
	 * that all did. Nothing after blowing the fan up. */
	std::optional<UINT16> TunnelEntryQuote(FanPassage passage, UINT32 in_sector, UINT32 on_team);

	/** The tactical map of the sector has been loaded, not from a saved game:
	 * on the first entry with a merc who has the quotes of Unfinished
	 * Business, he says that of the sector, later through DelayedMercQuote().
	 * Without such a merc the quote waits for a later entry. */
	void SayQuotesOnEnteringSector(SGPSector const& sector);

	/** Is it a sector where the first enemy brings quote 105, I9 and H10? */
	bool IsSeeEnemyQuoteSector(SGPSector const& sector);

	/** The merc sees the first enemy since the sector was entered or the last
	 * battle there ended. In I9 and H10 a merc of the first hire says quote
	 * 105 instead of QUOTE_SEE_ENEMY_VARIATION, once in a game. */
	void SaySeeEnemyQuote(SOLDIERTYPE& seer);

	/** The sector behind the crash site, where a merc warns not to wait long */
	constexpr SGPSector H8_SECTOR{8, 8, 0};

	/** Who warns not to wait long in H8: Gaston, Stogie and the player's own
	 * characters */
	bool IsH8WarningSpeaker(UINT8 profile, UINT8 merc_type);

	/** The warning comes so long after the player has taken H8, in minutes */
	constexpr UINT32 H8_WARNING_DELAY_MIN = 5 * 60;

	/** The player has taken H8, or lost it: the warning comes later
	 * (EVENT_UB_SECTOR_H8_DONT_WAIT_IN_SECTOR), each time. */
	void ScheduleH8Warning();

	/** The event of ScheduleH8Warning() has come. A merc in H8 warns not to
	 * wait there, unless the player has taken H9, enemies are in H8 or no
	 * merc is in H8. */
	void SayH8Warning();

	/** MainQuestFlag bits of MainQuestState::flags */
	void SetQuoteFlag(UINT32 flag);
	bool HasQuoteFlag(UINT32 flag);
}
