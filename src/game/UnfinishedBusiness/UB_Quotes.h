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

	/** The guns that Unfinished Business has added, about which the mercs
	 * with its quotes say something once in a game (InitNewGunArray of the
	 * original, PATCH168). The place of a gun is its bit in the saved game
	 * state ub.quotes.guns. Barrett, Calico 960, PSG1, L85, TAR21, VAL
	 * silent, Micro Uzi, hand cannon (the musket of Raul's quest), Calico
	 * 950, Calico 900 as numbers: their names in UB_Items.h would bring the
	 * names of Item_Types.h into every user of this header. */
	constexpr UINT16 NEW_GUNS[10] = { 43, 44, 45, 46, 47, 48, 57, 63, 66, 67 };

	/** The place of the item in NEW_GUNS, none if it is no new gun */
	std::optional<UINT8> NewGunIndex(UINT16 item);

	/** What a merc says about the new gun: the musket of Raul's quest has a
	 * quote of its own. */
	UINT16 NewGunQuote(UINT16 item);

	/** The merc has taken the item into his inventory, from the ground or
	 * else (HandleNewGunComment of the original). The first time a new gun
	 * comes into the hands of a merc who comments on it, he says what he
	 * says about it, once in a game. Outside the tactical view and the map,
	 * as in a trade screen, the gun only counts as commented on. A merc who
	 * doesn't comment says that he has found something special, if he has
	 * that quote and picks the gun up from the ground. */
	void OnGunTaken(SOLDIERTYPE& s, UINT16 item, bool from_ground);

	/** MainQuestFlag bits of MainQuestState::flags */
	void SetQuoteFlag(UINT32 flag);
	bool HasQuoteFlag(UINT32 flag);
}
