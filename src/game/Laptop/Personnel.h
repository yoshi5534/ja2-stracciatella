#ifndef __PERSONNEL_H
#define __PERSONNEL_H

#include "JA2Types.h"

#include <string_theory/string>


void GameInitPersonnel(void);
void EnterPersonnel(void);
void ExitPersonnel(void);
void HandlePersonnel(void);
void RenderPersonnel(void);


// add character to:

// leaving for odd reasons
void AddCharacterToOtherList( SOLDIERTYPE *pSoldier );

// killed and removed
void AddCharacterToDeadList( SOLDIERTYPE *pSoldier );

// simply fired...but alive
void AddCharacterToFiredList( SOLDIERTYPE *pSoldier );

BOOLEAN RemoveNewlyHiredMercFromPersonnelDepartedList( UINT8 ubProfile );

// What the employment information shows of the contract and the daily rate
ST::string GetPersonnelContractString(SOLDIERTYPE const&);
ST::string GetPersonnelDailyRateString(SOLDIERTYPE const&);
ST::string GetPersonnelTotalCostString(SOLDIERTYPE const&);

// What the summary of the current team shows
struct PersonnelTeamCost
{
	INT32 daily;
	INT32 highest;
	INT32 lowest;
};
PersonnelTeamCost GetCostOfCurrentTeam();
// The label of the first line of the summary
ST::string GetPersonnelTeamCostLabel();

#endif
