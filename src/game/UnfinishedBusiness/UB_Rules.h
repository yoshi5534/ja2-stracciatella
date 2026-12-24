#pragma once

#include "Animation_Data.h"
#include "JA2Types.h"
#include "Types.h"

#include <optional>

/** Rules of the game that Unfinished Business changes (Morale.c,
 * Strategic Merc Handler.c, AIUtils.c, DecideAction.c, Attacks.c, Soldier
 * Create.c, Civ Quotes.c and Ja25_Tactical.c of the original): PATCH006,
 * PATCH016, PATCH139, PATCH144, PATCH150, PATCH160 and PATCH163. Only call
 * them while Unfinished Business is active. */
namespace UB
{
	/** The state of the fan of the power plant, see UB_MainQuest.h */
	enum class FanState;

	/** The change of morale of the event: -1 for a killed civilian, where
	 * Jagged Alliance 2 has -5 (PATCH016), the change of Jagged Alliance 2
	 * for all other events. */
	INT8 MoraleChange(UINT8 morale_event, INT8 ja2_change);

	/** How much camouflage a merc loses per hour, 2 in Jagged Alliance 2
	 * (PATCH163). Less than that left goes to 0. */
	constexpr INT8 CAMO_DECAY_PER_HOUR = 3;

	/** What the morale of a soldier of the AI depends on besides the odds */
	struct MoraleCondition
	{
		bool under_fire;
		/** Has just been hit: bShock > 0 */
		bool shocked;
		INT8 breath;
		INT8 life;
	};

	/** The morale category of a soldier of the AI after the condition, as
	 * CalcMorale() of the original changes it after the attitude and the
	 * class (PATCH139): not under fire +1, shocked -1, breath as in Jagged
	 * Alliance 2, life above 75 +1, below 40 -1 and below 28 one more and
	 * at best MORALE_WORRIED. Not limited to the categories yet. */
	INT8 AdjustAIMorale(INT8 category, MoraleCondition const&);

	/** How much a soldier of the AI at alert status red wants to seek, help,
	 * hide and watch */
	struct MoveTendency
	{
		INT8 seek, help, hide, watch;

		bool operator==(MoveTendency const&) const = default;
	};

	/** The tendencies after the morale (PATCH139): hopeless soldiers hide
	 * with 2, worried ones seek 2 less and hide 2 more, where Jagged Alliance
	 * 2 has 1. The other categories as in Jagged Alliance 2. */
	void ApplyRedMoraleTendency(INT8 morale, MoveTendency&);

	/** One of the two rocks, ROCK or ROCK2 (PATCH160) */
	bool IsRock(UINT16 item);

	/** What the AI expects of a rock that a civilian throws at an opponent
	 * at the given distance (PATCH160): little up close, where throwing
	 * looks dumb, much further away. */
	INT32 CivRockThrowDamage(UINT16 distance);

	/** The body of a civilian without a given body, for a roll of Random(100)
	 * (PATCH144): 20 % FATCIV, 40 % MANCIV, 20 % MINICIV and 20 % DRESSCIV.
	 * There are no kids. */
	SoldierBodyType RandomCivBodyType(UINT32 roll);

	/** The quotes of the civilians of Unfinished Business (PATCH150), where
	 * Jagged Alliance 2 has CIV_QUOTE_40 to CIV_QUOTE_43 unused */
	constexpr UINT8 CIV_QUOTE_ENEMY_CAN_FIGHT = 40;
	constexpr UINT8 CIV_QUOTE_ENEMY_GENERIC   = 41;
	constexpr UINT8 CIV_QUOTE_HURT            = 42;
	constexpr UINT8 CIV_QUOTE_NOT_ENEMY       = 43;

	/** What a civilian who is no soldier of the enemy says (PATCH150): a
	 * neutral one that he isn't an enemy, a hostile one with the body of a
	 * soldier that he can fight, otherwise that he is hurt or just hostile. */
	UINT8 CivQuoteForCivilian(bool neutral, SoldierBodyType body, bool hurt);

	/** How many entries the quote has: 14 for the quotes of the civilians of
	 * Unfinished Business, otherwise those of Jagged Alliance 2 */
	UINT8 CivQuoteEntries(UINT8 quote, UINT8 ja2_entries);

	/** Where the sound of the fan of the power plant plays in the loaded
	 * sector (PATCH006), as in the original: at its exit in J13 while it
	 * runs, where the squad arrives in J14-1 while it runs or stands still
	 * (it runs again once nobody is in J13). Not once it is blown up, nowhere
	 * else. */
	std::optional<GridNo> FanSoundGridNo(SGPSector const& loaded, FanState fan);
}
