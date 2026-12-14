#pragma once

/** The self tests that take the squad through the sectors of Unfinished
 * Business. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** The squad enters every sector of Unfinished Business in the tactical view,
	 * one after the other, and meets as many enemies as the strategic map
	 * promises. Called once per frame, returns true at the end. */
	bool SectorsStep(int difficulty);

	/** The squad walks from H7 to J13 with orders on the map, one sector at a
	 * time. Called once per frame, returns true at the end. */
	bool MarchStep();
}
