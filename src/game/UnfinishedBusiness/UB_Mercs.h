#pragma once

#include "Random.h"
#include "Types.h"

#include <vector>

struct SOLDIERTYPE;

/** The mercs who say the quotes that Unfinished Business has added
 * (Ja25_Tactical.c of the original). Only call the functions that look at
 * the team while Unfinished Business is active. */
namespace UB
{
	/** Does the merc have the quotes of Unfinished Business? Gaston, Stogie,
	 * Tex, Biggens, Manuel and the player's own characters do.
	 * IsSoldierQualifiedMerc of the original, which also names John Kulba,
	 * who only comes with the import of a Jagged Alliance 2 save. */
	bool IsQualifiedMerc(UINT8 profile, UINT8 merc_type);

	/** Does the merc comment on the guns that Unfinished Business has added?
	 * Gaston, Stogie, Tex and the player's own characters. */
	bool IsQualifiedGunCommenter(UINT8 profile, UINT8 merc_type);

	/** Does the merc say the quotes about the first hire? Gaston, Stogie and
	 * the player's own characters. */
	bool IsQualifiedInitialHire(UINT8 profile, UINT8 merc_type);

	/** Does the merc say something on seeing the fan of the power plant,
	 * whether it runs or not? Manuel and the I.M.P. voices 53, 55 and 57. */
	bool IsQualifiedForSeeingPowerGenFan(UINT8 profile);

	bool IsQualifiedMerc(SOLDIERTYPE const&);

	/** The mercs of the player with the quotes of Unfinished Business who
	 * are alive in the loaded sector and not on the way, in the order of the
	 * team. GetNumSoldierIdAndProfileIdOfTheNewMercsOnPlayerTeam of the
	 * original. */
	std::vector<SOLDIERTYPE*> QualifiedMercsInSector();

	/** One of QualifiedMercsInSector() at random, nullptr if there is none.
	 * RandomSoldierIdFromNewMercsOnPlayerTeam and
	 * RandomProfileIdFromNewMercsOnPlayerTeam of the original. */
	SOLDIERTYPE* RandomQualifiedMerc();

	/** The items in a random order, drawn as the original draws them:
	 * Random() until it hits an item not drawn yet. */
	template<typename T> std::vector<T> InRandomOrder(std::vector<T> const& items)
	{
		UINT32 const n = static_cast<UINT32>(items.size());
		std::vector<bool> drawn(n, false);
		std::vector<T> order;
		for (UINT32 i = 0; i < n; ++i)
		{
			for (;;)
			{
				UINT32 const r = Random(n);
				if (drawn[r]) continue;
				drawn[r] = true;
				order.push_back(items[r]);
				break;
			}
		}
		return order;
	}

	/** Up to three speakers and how many different ones they are */
	template<typename T> struct ThreeSpeakers
	{
		T first{};
		T second{};
		/** Only filled when asked for */
		T third{};
		int different = 0;
	};

	/** Up to three speakers out of the items, which are in random order
	 * already, as Get3RandomQualifiedMercs of the original picks them. With
	 * one item it is the first and the second speaker. With two the second
	 * one or the first one, at random, is also the third. */
	template<typename T> ThreeSpeakers<T> ThreeOf(std::vector<T> const& in_random_order, bool const with_third)
	{
		ThreeSpeakers<T> s;
		size_t const n = in_random_order.size();
		if (n == 0) return s;
		s.first = in_random_order[0];
		s.different = 1;
		if (n >= 2)
		{
			s.second = in_random_order[1];
			++s.different;
		}
		else
		{
			s.second = in_random_order[0];
		}
		if (with_third)
		{
			if (n >= 3)
			{
				s.third = in_random_order[2];
				++s.different;
			}
			else if (n == 2)
			{
				s.third = in_random_order[Chance(50) ? 1 : 0];
			}
		}
		return s;
	}

	/** Get3RandomQualifiedMercs of the original: up to three of
	 * QualifiedMercsInSector(), in random order. */
	ThreeSpeakers<SOLDIERTYPE*> ThreeRandomQualifiedMercs(bool with_third);
}
