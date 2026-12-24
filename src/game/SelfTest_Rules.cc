#include "SelfTest_Rules.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "AIInternals.h"
#include "Animation_Data.h"
#include "GameLoop.h"
#include "Isometric_Utils.h"
#include "Timer_Control.h"
#include "Item_Types.h"
#include "Items.h"
#include "Logger.h"
#include "Message.h"
#include "Morale.h"
#include "Overhead.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Find.h"
#include "Soldier_Profile.h"
#include "Soldier_Tile.h"
#include "Strategic_Merc_Handler.h"
#include "Text.h"
#include "UnfinishedBusiness.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <vector>

using SelfTest::Check;

namespace
{

/** What ScreenMsg() shows */
std::vector<ST::string> gMessages;

void RecordMessage(ST::string const& str)
{
	gMessages.push_back(str);
}


/** The morale of a merc, all that a morale event changes */
struct MoraleState
{
	INT8 tactical, strategic, delayed, morale;

	bool operator==(MoraleState const&) const = default;
};

MoraleState MoraleOf(SOLDIERTYPE const& s)
{
	return { s.bTacticalMoraleMod, s.bStrategicMoraleMod, s.bDelayedStrategicMoraleMod, s.bMorale };
}

void SetMorale(SOLDIERTYPE& s, MoraleState const& m)
{
	s.bTacticalMoraleMod = m.tactical;
	s.bStrategicMoraleMod = m.strategic;
	s.bDelayedStrategicMoraleMod = m.delayed;
	s.bMorale = m.morale;
}


/** A killed civilian changes the morale as a strategic event of -1 in
 * Unfinished Business, -5 in Jagged Alliance 2. Nobody of the team starts
 * to whine about it: they have done so already, as far as the game knows. */
void CheckKilledCivilian()
{
	std::vector<UINT16> flags;
	FOR_EACH_IN_TEAM(i, OUR_TEAM)
	{
		flags.push_back(i->usQuoteSaidFlags);
		i->usQuoteSaidFlags |= SOLDIER_QUOTE_SAID_LOW_MORAL;
	}

	SOLDIERTYPE& s = SelfTest::FirstMerc();
	INT8 const expected = UB::IsActive() ? -1 : -5;
	INT8 const other    = UB::IsActive() ? -5 : -1;
	MoraleState const before = MoraleOf(s);
	UpdateSoldierMorale(&s, STRATEGIC_MORALE_EVENT, expected);
	MoraleState const want = MoraleOf(s);
	SetMorale(s, before);
	UpdateSoldierMorale(&s, STRATEGIC_MORALE_EVENT, other);
	MoraleState const not_want = MoraleOf(s);
	SetMorale(s, before);
	Check(!(want == not_want), "a change of -1 and one of -5 make a difference");

	HandleMoraleEvent(&s, MORALE_KILLED_CIVILIAN, s.sSector);
	MoraleState const got = MoraleOf(s);
	SLOGI("Self test: killed civilian, strategic morale {} -> {}, morale {} -> {}",
		before.strategic, got.strategic, before.morale, got.morale);
	Check(got == want, ST::format("a killed civilian changes the morale as {} does, to {} {}, not {} {}",
		expected, want.strategic, want.morale, got.strategic, got.morale));
	SetMorale(s, before);
	RefreshSoldierMorale(&s);

	size_t n = 0;
	FOR_EACH_IN_TEAM(i, OUR_TEAM) i->usQuoteSaidFlags = flags[n++];
}


/** A merc of the team who doesn't keep his camouflage like Tex */
SOLDIERTYPE& MercWithoutCamouflageTrait()
{
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && !HAS_SKILL_TRAIT(s, CAMOUFLAGED)) return *s;
	}
	Check(false, "a merc without the camouflage trait is on the team");
	return SelfTest::FirstMerc();
}


/** An hour later the camouflage is as given, with or without the message
 * that it has worn off */
void CheckCamouflageHour(SOLDIERTYPE& s, INT8 const from, INT8 const to, bool const message)
{
	s.bCamo = from;
	gMessages.clear();
	gOnScreenMsg = RecordMessage;
	HourlyCamouflageUpdate();
	gOnScreenMsg = nullptr;
	Check(s.bCamo == to, ST::format("camouflage of {} is {} an hour later, not {}", from, to, s.bCamo));
	ST::string const worn_off = st_format_printf(g_langRes->Message[STR_CAMO_WORN_OFF], s.name);
	bool shown = false;
	for (ST::string const& m : gMessages) shown = shown || m == worn_off;
	Check(shown == message, ST::format("the message that the camouflage of {} has worn off {}",
		from, message ? "comes" : "doesn't come"));
}


void CheckCamouflage()
{
	SOLDIERTYPE& s = MercWithoutCamouflageTrait();
	if (UB::IsActive())
	{
		CheckCamouflageHour(s, 10, 7, false);
		CheckCamouflageHour(s, 4, 1, false);
		CheckCamouflageHour(s, 3, 0, true);
	}
	else
	{
		CheckCamouflageHour(s, 10, 8, false);
		CheckCamouflageHour(s, 3, 1, false);
		CheckCamouflageHour(s, 2, 0, true);
	}
	s.bCamo = 0;
	CreateSoldierPalettes(s);
}


/** A free tile at the given distance from the merc */
GridNo TileAtDistance(SOLDIERTYPE const& merc, INT16 const distance)
{
	for (GridNo g = 0; g < WORLD_MAX; ++g)
	{
		if (PythSpacesAway(merc.sGridNo, g) != distance || !GridNoOnVisibleWorldTile(g) ||
			!IsLocationSittableExcludingPeople(g, FALSE) || WhoIsThere2(g, 0))
		{
			continue;
		}
		return g;
	}
	Check(false, ST::format("there is a free tile {} tiles from {}", distance, merc.name));
	return NOWHERE;
}


/** A hostile civilian without a profile and without anything in his pockets,
 * who has seen the merc */
SOLDIERTYPE& AddHostileCivilian(SOLDIERTYPE const& merc, GridNo const at)
{
	BASIC_SOLDIERCREATE_STRUCT bp{};
	bp.bTeam            = CIV_TEAM;
	bp.bBodyType        = MANCIV;
	bp.bOrders          = STATIONARY;
	bp.bAttitude        = AGGRESSIVE;
	bp.ubCivilianGroup  = NON_CIV_GROUP;
	bp.usStartingGridNo = at;
	SOLDIERCREATE_STRUCT pp{};
	CreateDetailedPlacementGivenBasicPlacementInfo(&pp, &bp);
	for (OBJECTTYPE& o : pp.Inv) o = OBJECTTYPE{};
	SOLDIERTYPE* const civ = TacticalCreateSoldier(pp);
	Check(civ != nullptr, "a civilian can be created");
	AddSoldierToSector(civ);
	Check(civ->bInSector && civ->sGridNo == at, ST::format("the civilian stands on tile {}, not {}", at, civ->sGridNo));
	civ->bNeutral = FALSE;
	civ->bSide = Side::ENEMY;
	civ->bActionPoints = 20;
	civ->bOppList[merc.ubID] = SEEN_CURRENTLY;
	return *civ;
}


INT8 TossPocket(SOLDIERTYPE& civ)
{
	ATTACKTYPE toss{};
	CheckIfTossPossible(&civ, &toss);
	SLOGI("Self test: civilian on tile {} throws from pocket {}, possible {}, target {}, value {}",
		civ.sGridNo, toss.bWeaponIn, toss.ubPossible, toss.sTarget, toss.iAttackValue);
	return toss.bWeaponIn;
}


/** In Unfinished Business a hostile civilian throws the rock in his hand,
 * which the AI thinks better from afar. In Jagged Alliance 2 he has nothing
 * to throw, as before. EstimateThrowDamage() of Jagged Alliance 2 doesn't
 * know rocks, it is only asked in Unfinished Business. */
void CheckRocks()
{
	SOLDIERTYPE& merc = SelfTest::FirstMerc();
	SOLDIERTYPE& civ = AddHostileCivilian(merc, TileAtDistance(merc, 6));
	Check(TossPocket(civ) == NO_SLOT, "a civilian without anything has nothing to throw");

	CreateItem(ROCK, 100, &civ.inv[HANDPOS]);
	INT8 const expected = UB::IsActive() ? HANDPOS : NO_SLOT;
	INT8 const pocket = TossPocket(civ);
	Check(pocket == expected, ST::format("a civilian with a rock throws from pocket {}, not {}", expected, pocket));
	if (UB::IsActive())
	{
		INT32 const far = EstimateThrowDamage(&civ, HANDPOS, &merc, merc.sGridNo);
		Check(far == 100, ST::format("a rock from 6 tiles is worth 100, not {}", far));
		Check(TeleportSoldier(civ, TileAtDistance(merc, 3), true), "the civilian can go 3 tiles from the merc");
		INT32 const close = EstimateThrowDamage(&civ, HANDPOS, &merc, merc.sGridNo);
		Check(close == 10, ST::format("a rock from 3 tiles is worth 10, not {}", close));
		Check(TossPocket(civ) == HANDPOS, "the civilian throws the rock from 3 tiles");
	}
	TacticalRemoveSoldier(civ);
}

}


bool SelfTest::RulesStep()
{
	/** Real time for the helicopter of Jagged Alliance 2 to drop the first merc */
	constexpr UINT32 MAX_DROP_MS = 120000;
	static enum { START, LANDING, DROPPING } phase = START;
	static UINT32 deadline = 0;
	switch (phase)
	{
		case START:
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			phase = LANDING;
			return false;

		case LANDING:
			if (!Land()) return false;
			deadline = GetJA2Clock() + MAX_DROP_MS;
			phase = DROPPING;
			return false;

		case DROPPING:
			if (!FirstMerc().bInSector)
			{
				Check(GetJA2Clock() < deadline, "the first merc is on the map");
				return false;
			}
			CheckKilledCivilian();
			CheckCamouflage();
			CheckRocks();
			return true;
	}
	return false;
}
