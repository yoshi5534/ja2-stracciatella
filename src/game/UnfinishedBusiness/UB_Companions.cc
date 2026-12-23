#include "UB_Companions.h"

#include "Dialogue_Control.h"
#include "Quests.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"

#include <algorithm>
#include <stdexcept>

namespace
{

/** The characters who have been put on the map, bits of UB::PLACED_* */
constexpr char PLACED_KEY[] = "ub.npc.placed";


UINT8 Placed()
{
	return g_gameStates.HasKey(PLACED_KEY) ? static_cast<UINT8>(g_gameStates.Get<int32_t>(PLACED_KEY)) : 0;
}


UINT8 PlacedBit(UINT8 const profile)
{
	switch (profile)
	{
		case UB::MANUEL: return UB::PLACED_MANUEL;
		case UB::TEX:    return UB::PLACED_TEX;
		default: throw std::logic_error("only Manuel and Tex are put on the map");
	}
}

}


namespace UB
{

UINT8 CompanionsToPlace(SGPSector const& entered, UINT8 const placed, bool const tex_in_store)
{
	if (entered.z != 0) return 0;
	UINT8 place = 0;
	if (!(placed & PLACED_MANUEL) && (entered == SGPSector(10, MAP_ROW_H) || entered == SGPSector(9, MAP_ROW_I)))
	{
		place |= PLACED_MANUEL;
	}
	if (!(placed & PLACED_TEX) && tex_in_store && entered == SGPSector(10, MAP_ROW_I))
	{
		place |= PLACED_TEX;
	}
	return place;
}


void PlaceCompanionsOnFirstEntry(SGPSector const& entered)
{
	UINT8 const place = CompanionsToPlace(entered, Placed(), CheckFact(FACT_TEX_IS_IN_GAME_AND_ALIVE_IN_STORE, 0));
	if (place & PLACED_MANUEL) PlaceCompanion(MANUEL, entered);
	if (place & PLACED_TEX)    PlaceCompanion(TEX, entered);
}


void PlaceCompanion(UINT8 const profile, SGPSector const& sector)
{
	GetProfile(profile).sSector = sector;
	g_gameStates.Set(PLACED_KEY, static_cast<int32_t>(Placed() | PlacedBit(profile)));
}


void OnQuestCodeSectorExit(SGPSector const& old)
{
	if (old.z != 0) return;
	for (UINT8 const profile : { TEX, MANUEL })
	{
		MERCPROFILESTRUCT& p = GetProfile(profile);
		if (p.sSector != old || p.ubLastDateSpokenTo == 0) continue;
		if (FindSoldierByProfileIDOnPlayerTeam(profile)) continue;
		// The player has talked to him and has left without him
		p.sSector = SGPSector();
	}
}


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
