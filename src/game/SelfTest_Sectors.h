#pragma once

#include "JA2Types.h"

/** The self tests that take the squad through the sectors of Unfinished
 * Business. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** The merc with the first profile, who leads the squad */
	SOLDIERTYPE& FirstMerc();

	/** The merc of the profile goes into the squad of FirstMerc(), in the
	 * same sector, and the last one of that squad into his. With
	 * HireMercs(0, NUM_HIRED) the player's own character, who has the quotes
	 * of Unfinished Business, is not in the first squad. */
	void SwapIntoFirstSquad(ProfileID id);

	/** Back to the map. A battle in the sector would keep the squad from entering
	 * any other one, so it ends here, as if the squad had slipped away. */
	void LeaveSector();

	/** Place the squad in the sector and select it on the map. Returns the number
	 * of enemies the strategic map has for the sector. */
	UINT8 Place(SGPSector const& sector, SGPSector const& from);

	/** The sector is loaded and the squad stands on the map. */
	void CheckSquadIn(SGPSector const& sector);

	/** The squad enters every sector of Unfinished Business in the tactical view,
	 * one after the other, and meets as many enemies as the strategic map
	 * promises. Called once per frame, returns true at the end. */
	bool SectorsStep(int difficulty);

	/** The squad walks from H7 to J13 with orders on the map, one sector at a
	 * time. Called once per frame, returns true at the end. */
	bool MarchStep();
}
