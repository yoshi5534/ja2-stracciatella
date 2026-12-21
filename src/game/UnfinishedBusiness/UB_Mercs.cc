#include "UB_Mercs.h"

#include "Overhead.h"
#include "Soldier_Control.h"
#include "StrategicMap.h"
#include "UnfinishedBusiness.h"

namespace
{

bool IsPlayerCharacter(UINT8 const merc_type)
{
	return merc_type == MERC_TYPE__PLAYER_CHARACTER;
}

}


namespace UB
{

bool IsQualifiedMerc(UINT8 const profile, UINT8 const merc_type)
{
	switch (profile)
	{
		case GASTON:
		case STOGIE:
		case TEX:
		case BIGGENS:
		case MANUEL:
			return true;
		default:
			return IsPlayerCharacter(merc_type);
	}
}


bool IsQualifiedGunCommenter(UINT8 const profile, UINT8 const merc_type)
{
	return profile == GASTON || profile == STOGIE || profile == TEX || IsPlayerCharacter(merc_type);
}


bool IsQualifiedInitialHire(UINT8 const profile, UINT8 const merc_type)
{
	return profile == GASTON || profile == STOGIE || IsPlayerCharacter(merc_type);
}


bool IsQualifiedForSeeingPowerGenFan(UINT8 const profile)
{
	// The I.M.P. voices 53 (man 3), 55 (woman 2) and 57 (man 4)
	return profile == MANUEL || profile == 53 || profile == 55 || profile == IMP_VOICE_4;
}


bool IsQualifiedMerc(SOLDIERTYPE const& s)
{
	return IsQualifiedMerc(s.ubProfile, s.ubWhatKindOfMercAmI);
}


std::vector<SOLDIERTYPE*> QualifiedMercsInSector()
{
	std::vector<SOLDIERTYPE*> mercs;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		// Not bInSector: the original also calls this while the sector is
		// being entered, before it is set.
		if (s->sSector != gWorldSector || s->bLife < OKLIFE || s->fBetweenSectors) continue;
		if (IsQualifiedMerc(*s)) mercs.push_back(s);
	}
	return mercs;
}


SOLDIERTYPE* RandomQualifiedMerc()
{
	std::vector<SOLDIERTYPE*> const mercs = QualifiedMercsInSector();
	if (mercs.empty()) return nullptr;
	return mercs[Random(static_cast<UINT32>(mercs.size()))];
}


ThreeSpeakers<SOLDIERTYPE*> ThreeRandomQualifiedMercs(bool const with_third)
{
	return ThreeOf(InRandomOrder(QualifiedMercsInSector()), with_third);
}

}
