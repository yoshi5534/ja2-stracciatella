#ifndef _STRATEGIC_MERC_HANDLER_H_
#define _STRATEGIC_MERC_HANDLER_H_

#include "JA2Types.h"

void StrategicHandlePlayerTeamMercDeath(SOLDIERTYPE&);
void MercDailyUpdate(void);
void MercsContractIsFinished(SOLDIERTYPE* s);
void RPCWhineAboutNoPay(SOLDIERTYPE&);
void MercComplainAboutEquipment(ProfileID);
BOOLEAN SoldierHasWorseEquipmentThanUsedTo( SOLDIERTYPE *pSoldier );
void UpdateBuddyAndHatedCounters( void );
void HourlyCamouflageUpdate();
/** Unfinished Business: the laptop works again. The mercs who came back from
 * a job while it was broken reply to the messages the player left them. */
void HandleAddingAnyAimAwayEmailsWhenLaptopGoesOnline();
#endif
