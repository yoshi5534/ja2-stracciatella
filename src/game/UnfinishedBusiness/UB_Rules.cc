#include "UB_Rules.h"

#include "Item_Types.h"
#include "Morale.h"
#include "Overhead_Types.h"
#include "UB_MainQuest.h"

namespace UB
{

INT8 MoraleChange(UINT8 const morale_event, INT8 const ja2_change)
{
	return morale_event == MORALE_KILLED_CIVILIAN ? -1 : ja2_change;
}


INT8 AdjustAIMorale(INT8 category, MoraleCondition const& c)
{
	// if soldier is currently not under fire
	if (!c.under_fire) ++category;

	// if he's just been shot, reduce morale
	if (c.shocked) --category;

	// if still full of energy
	if (c.breath > 75)
	{
		++category;
	}
	else
	{
		// if getting a bit low on breath
		if (c.breath < 40) --category;
		// if getting REALLY low on breath
		if (c.breath < 10) --category;
	}

	// if still very healthy
	if (c.life > 75)
	{
		++category;
	}
	else
	{
		// if getting a bit low on life
		if (c.life < 40) --category;
		// if getting REALLY low on life
		if (c.life < 28)
		{
			--category;
			if (category > MORALE_WORRIED) category = MORALE_WORRIED;
		}
	}
	return category;
}


void ApplyRedMoraleTendency(INT8 const morale, MoveTendency& t)
{
	switch (morale)
	{
		case MORALE_HOPELESS:  t.seek  = -99; t.help  = -99; t.hide  = +2; t.watch  = -99; break;
		case MORALE_WORRIED:   t.seek += -2;  t.help +=  0;  t.hide += +2; t.watch +=  +1; break;
		case MORALE_NORMAL:    break;
		case MORALE_CONFIDENT: t.seek += +1;  t.help +=  0;  t.hide += -1; t.watch +=   0; break;
		case MORALE_FEARLESS:  t.seek += +1;  t.help +=  0;  t.hide  = -1; t.watch +=   0; break;
	}
}


bool IsRock(UINT16 const item)
{
	return item == ROCK || item == ROCK2;
}


INT32 CivRockThrowDamage(UINT16 const distance)
{
	// Civilians throw rocks rather from afar, up close it looks dumb
	return distance < 5 ? 10 : 100;
}


SoldierBodyType RandomCivBodyType(UINT32 const roll)
{
	if (roll < 20) return FATCIV;
	if (roll < 60) return MANCIV;
	if (roll < 80) return MINICIV;
	return DRESSCIV;
}


UINT8 CivQuoteForCivilian(bool const neutral, SoldierBodyType const body, bool const hurt)
{
	if (neutral) return CIV_QUOTE_NOT_ENEMY;
	// The civilian can fight
	if (body == REGMALE || body == REGFEMALE || body == BIGMALE) return CIV_QUOTE_ENEMY_CAN_FIGHT;
	if (hurt) return CIV_QUOTE_HURT;
	return CIV_QUOTE_ENEMY_GENERIC;
}


UINT8 CivQuoteEntries(UINT8 const quote, UINT8 const ja2_entries)
{
	return CIV_QUOTE_ENEMY_CAN_FIGHT <= quote && quote <= CIV_QUOTE_NOT_ENEMY ? 14 : ja2_entries;
}


std::optional<GridNo> FanSoundGridNo(SGPSector const& loaded, FanState const fan)
{
	// strategicmap.c HandlePowerGenFanSoundModification() and
	// HandleFirstPartOfTunnelFanSound(), Ja25_Tactical.c StopPowerGenFan()
	if (loaded == POWER_PLANT_SECTOR && fan == FanState::Running) return FAN_EXIT_GRIDNO;
	if (loaded == TUNNEL_SECTOR && fan != FanState::BlownUp) return TUNNEL_ARRIVAL_GRIDNO;
	return std::nullopt;
}

}
