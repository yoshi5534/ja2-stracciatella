#pragma once

#include "Keys.h"
#include "Soldier_Profile_Type.h"
#include "NPC.h"

enum NewStrings
{
	NS_SOLDIER_EQUIPS_ITEM,
	NS_SOLDIER_REMOVES_ITEM,
	NS_SOMEONE_ELSE_IN_SECTOR,
	NS_INVALID_DROPOFF_SECTOR,
	NS_DIAGONALITY_WARNING,
	// Unfinished Business: a merc has picked up Morris' note in L15-3
	NS_MORRIS_NOTE,
	// Unfinished Business: A.I.M. hires for a one-time fee, with the gear
	NS_AIM_ONE_TIME_FEE,
	NS_AIM_GEAR_INCLUDED,
	// Unfinished Business: nobody leaves the team from column 14 on. Since stage 5e only when the merc can't say why himself
	NS_MERC_WONT_LEAVE_THIS_FAR_EAST,
	// Unfinished Business: personnel shows the average fee of the team instead of the daily cost
	NS_PERSONNEL_AVERAGE_COST,
	// Unfinished Business: the I.M.P. site asks for portrait, voice, specialties and attributes in this order
	NS_IMP_NEXT_PORTRAIT,
	NS_IMP_NEXT_VOICE,
	NS_IMP_NEXT_SPECIALTIES,
	NS_IMP_NEXT_ATTRIBUTES,
	// Unfinished Business: Jerry has broken the antenna of the laptop getting up after the crash
	NS_JERRY_BROKE_TRANSMITTER,
	// Unfinished Business: the transmitter bought from Betty fixes the laptop
	NS_TRANSMITTER_FITTED_TO_LAPTOP,
	// Unfinished Business: no merc is left and the broken laptop hires nobody new
	NS_NO_MERCS_AND_NO_LAPTOP,
	// Unfinished Business: the sender of Miguel's mails, a name in the code of the original
	NS_UB_MAIL_SENDER_MIGUEL,
	// Unfinished Business: the question of actions 211/212, a one-time fee instead of a daily salary (nickname, amount)
	NS_UB_HIRE_FOR_ONE_TIME_FEE,
	// Unfinished Business: the player has agreed to the fee but has not got the money (nickname)
	NS_UB_CANNOT_AFFORD_NPC,
	// Unfinished Business: the short label of the fee in the files of M.E.R.C.
	NS_MERC_FILES_FEE,

	NS__LAST
};

// door menu
const ST::string GetModifiersForLockExam(SOLDIERTYPE* const s, DOOR* const d);
const ST::string GetModifiersForLockForceOpen(SOLDIERTYPE* const s, DOOR* const d, bool isCrowbarUsed);
const ST::string GetModifiersForLockUntrap(SOLDIERTYPE* const s, DOOR* const d);
const ST::string GetModifiersForLockPicking(SOLDIERTYPE* const s, DOOR* const d);
const ST::string GetModifiersForLockBlowUp(SOLDIERTYPE* const s);
// attribute list
const ST::string GetModifiersForEffectiveAttributes(SOLDIERTYPE* const s, Attributes const attrName);
// dialogue menu
const ST::string GetModifiersForDialogue(SOLDIERTYPE* const playerChar, SOLDIERTYPE* const npcChar, Approach const apprName);
