#include "UB_GameStart.h"

#include "Game_Clock.h"
#include "GameScreen.h"
#include "Overhead.h"
#include "Player_Command.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Control.h"
#include "Strategic.h"
#include "Strategic_Turns.h"

#include <algorithm>

INT16 UB::PickCrashGridNo(std::vector<INT16> const& taken)
{
	for (INT16 const gridNo : CRASH_SITE_GRIDNOS)
	{
		if (std::find(taken.begin(), taken.end(), gridNo) == taken.end()) return gridNo;
	}
	return CRASH_SITE_SPARE_GRIDNO;
}

void UB::PlaceAtCrashSite(SOLDIERTYPE& s)
{
	// The mercs themselves know which tiles are taken. Nothing else has to be
	// saved when the player saves and loads between hiring and arrival.
	std::vector<INT16> taken;
	CFOR_EACH_IN_TEAM(other, OUR_TEAM)
	{
		if (other == &s || other->ubStrategicInsertionCode != INSERTION_CODE_GRIDNO) continue;
		taken.push_back(static_cast<INT16>(other->usStrategicInsertionData));
	}
	s.ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
	s.usStrategicInsertionData = PickCrashGridNo(taken);
}

void UB::BeginAtCrashSite()
{
	SyncStrategicTurnTimes();
	// Nobody fought for this sector, so it doesn't count as a victory
	SetThisSectorAsPlayerControlled(CRASH_SITE_SECTOR, FALSE);
	// Show the crash site instead of one of the mercs
	gfGameScreenLocateToSoldier = FALSE;
	InternalLocateGridNo(CRASH_SITE_VIEW_GRIDNO, TRUE);
	SetGameTimeCompressionLevel(TIME_COMPRESS_X1);
}

void UB::InitNewGameState()
{
	g_gameStates.Set(STATE_VERSION_KEY, STATE_VERSION);
}
