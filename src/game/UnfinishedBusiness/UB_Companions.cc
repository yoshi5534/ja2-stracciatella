#include "UB_Companions.h"

#include "Dialogue_Control.h"
#include "Soldier_Control.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"

#include <algorithm>

namespace UB
{

std::optional<UINT16> HireQuoteOf(UINT8 const profile)
{
	switch (profile)
	{
		case MANUEL:  return QUOTE_PRECEDENT_TO_REPEATING_ONESELF;
		case BIGGENS: return QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS;
		case TEX:     return QUOTE_DEATH_RATE_RENEWAL;
		default:      return std::nullopt;
	}
}


std::vector<UINT8> HireQuoteOrder(std::vector<UINT8> const& qualified_in_team_order, UINT8 const hired)
{
	std::vector<UINT8> order;
	bool gaston = false;
	for (UINT8 const profile : qualified_in_team_order)
	{
		if (profile == hired) continue;
		if (profile == GASTON)
		{
			gaston = true;
			continue;
		}
		order.push_back(profile);
	}
	if (gaston) order.push_back(GASTON);
	order.push_back(hired);
	return order;
}


void GreetRecruitedCharacter(SOLDIERTYPE& s)
{
	std::optional<UINT16> const quote = HireQuoteOf(s.ubProfile);
	if (!quote) return;

	std::vector<SOLDIERTYPE*> const mercs = QualifiedMercsInSector();
	std::vector<UINT8> qualified;
	for (SOLDIERTYPE const* const merc : mercs)
	{
		qualified.push_back(merc->ubProfile);
	}
	for (UINT8 const profile : HireQuoteOrder(qualified, s.ubProfile))
	{
		// HireQuoteOrder() names the recruited and the mercs in hand, nobody else
		SOLDIERTYPE const* const merc = profile == s.ubProfile ? &s :
			*std::find_if(mercs.begin(), mercs.end(), [profile](SOLDIERTYPE const* const m) { return m->ubProfile == profile; });
		TacticalCharacterDialogue(merc, *quote);
	}
}

}
