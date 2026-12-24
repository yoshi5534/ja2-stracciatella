#include "SelfTest_Rules.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "AIInternals.h"
#include "Animation_Control.h"
#include "Animation_Data.h"
#include "GameLoop.h"
#include "Isometric_Utils.h"
#include "Timer_Control.h"
#include "Item_Types.h"
#include "Handle_Items.h"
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
#include "Strategic_Status.h"
#include "Text.h"
#include "UB_Rules.h"
#include "UnfinishedBusiness.h"
#include "World_Items.h"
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
 * to whine about it: they have done so already, as far as the game knows.
 * Afterwards the team and the reputation are as before. */
void CheckKilledCivilian()
{
	struct Saved { SOLDIERTYPE* s; UINT16 flags; MoraleState morale; };
	std::vector<Saved> saved;
	FOR_EACH_IN_TEAM(i, OUR_TEAM)
	{
		saved.push_back({ i, i->usQuoteSaidFlags, MoraleOf(*i) });
		i->usQuoteSaidFlags |= SOLDIER_QUOTE_SAID_LOW_MORAL;
	}
	UINT8 const reputation = gStrategicStatus.ubBadReputation;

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

	for (Saved const& m : saved)
	{
		SetMorale(*m.s, m.morale);
		m.s->usQuoteSaidFlags = m.flags;
	}
	gStrategicStatus.ubBadReputation = reputation;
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


/** A hostile civilian of the body without a profile and without anything in
 * his pockets, who has seen the merc */
SOLDIERTYPE& AddHostileCivilian(SOLDIERTYPE const& merc, GridNo const at, INT8 const body)
{
	BASIC_SOLDIERCREATE_STRUCT bp{};
	bp.bTeam            = CIV_TEAM;
	bp.bBodyType        = body;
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
 * which the AI thinks better from afar, if his body can throw: most bodies
 * of civilians can't. In Jagged Alliance 2 he has nothing to throw, as
 * before. EstimateThrowDamage() of Jagged Alliance 2 doesn't know rocks, it
 * is only asked in Unfinished Business. Returns the civilian who can throw
 * in Unfinished Business, otherwise nullptr. */
SOLDIERTYPE* CheckRocks()
{
	SOLDIERTYPE& merc = SelfTest::FirstMerc();
	SOLDIERTYPE& man = AddHostileCivilian(merc, TileAtDistance(merc, 6), MANCIV);
	Check(TossPocket(man) == NO_SLOT, "a civilian without anything has nothing to throw");
	CreateItem(ROCK, 100, &man.inv[HANDPOS]);
	Check(TossPocket(man) == NO_SLOT, "a civilian of a body that can't throw doesn't throw his rock");
	TacticalRemoveSoldier(man);

	SOLDIERTYPE& civ = AddHostileCivilian(merc, TileAtDistance(merc, 6), REGMALE);
	Check(TossPocket(civ) == NO_SLOT, "a civilian without anything has nothing to throw");
	CreateItem(ROCK, 100, &civ.inv[HANDPOS]);
	INT8 const expected = UB::IsActive() ? HANDPOS : NO_SLOT;
	INT8 const pocket = TossPocket(civ);
	Check(pocket == expected, ST::format("a civilian with a rock throws from pocket {}, not {}", expected, pocket));
	if (!UB::IsActive())
	{
		TacticalRemoveSoldier(civ);
		return nullptr;
	}
	INT32 const far = EstimateThrowDamage(&civ, HANDPOS, &merc, merc.sGridNo);
	Check(far == 100, ST::format("a rock from 6 tiles is worth 100, not {}", far));
	Check(TeleportSoldier(civ, TileAtDistance(merc, 3), true), "the civilian can go 3 tiles from the merc");
	INT32 const close = EstimateThrowDamage(&civ, HANDPOS, &merc, merc.sGridNo);
	Check(close == 10, ST::format("a rock from 3 tiles is worth 10, not {}", close));
	Check(TossPocket(civ) == HANDPOS, "the civilian throws the rock from 3 tiles");
	return &civ;
}


int RocksOnTheGround()
{
	int n = 0;
	CFOR_EACH_WORLD_ITEM(wi)
	{
		if (UB::IsRock(wi.o.usItem)) ++n;
	}
	return n;
}


/** A free tile 5 tiles from the civilian and 4 or more from every merc */
GridNo ThrowTarget(SOLDIERTYPE const& civ)
{
	for (GridNo g = 0; g < WORLD_MAX; ++g)
	{
		if (PythSpacesAway(civ.sGridNo, g) != 5 || !GridNoOnVisibleWorldTile(g) ||
			!IsLocationSittableExcludingPeople(g, FALSE) || WhoIsThere2(g, 0))
		{
			continue;
		}
		bool near_merc = false;
		CFOR_EACH_IN_TEAM(s, OUR_TEAM)
		{
			if (s->bInSector && PythSpacesAway(s->sGridNo, g) < 4) near_merc = true;
		}
		if (!near_merc) return g;
	}
	Check(false, "there is a free tile 5 tiles from the civilian, away from the squad");
	return NOWHERE;
}


/** The throw of the civilian is over: the rock has left his hand and lies on
 * the ground, he stands again and the game is no longer busy with it */
bool ThrowIsOver(SOLDIERTYPE const& civ, int const rocks_before, UINT8 const busy_before)
{
	return civ.inv[HANDPOS].usItem == NOTHING && civ.pTempObject == nullptr &&
		civ.usAnimState != THROW_ITEM && civ.usAnimState != LOB_ITEM &&
		civ.usPendingAnimation == NO_PENDING_ANIMATION &&
		gTacticalStatus.ubAttackBusyCount == busy_before && RocksOnTheGround() == rocks_before + 1;
}


/** A soldier of the team and the body who is not on the map, so that nobody
 * sees him and no battle starts */
SOLDIERTYPE& CreateOffMap(INT8 const team, INT8 const body, UINT8 const soldier_class)
{
	BASIC_SOLDIERCREATE_STRUCT bp{};
	bp.bTeam            = team;
	bp.bBodyType        = body;
	bp.bOrders          = STATIONARY;
	bp.bAttitude        = DEFENSIVE;
	bp.ubSoldierClass   = soldier_class;
	bp.ubCivilianGroup  = NON_CIV_GROUP;
	bp.usStartingGridNo = SelfTest::FirstMerc().sGridNo;
	SOLDIERCREATE_STRUCT pp{};
	CreateDetailedPlacementGivenBasicPlacementInfo(&pp, &bp);
	SOLDIERTYPE* const s = TacticalCreateSoldier(pp);
	Check(s != nullptr, ST::format("a soldier of team {} can be created", team));
	return *s;
}


/** The militia and a civilian who turn hostile turn against the player.
 * Profile 60 is Dimitri in Jagged Alliance 2, a rebel who turns against the
 * player and the enemy. */
void CheckHostileCharacters()
{
	SOLDIERTYPE& militia = CreateOffMap(MILITIA_TEAM, REGMALE, SOLDIER_CLASS_GREEN_MILITIA);
	MakeCivHostile(&militia);
	Check(militia.bSide == Side::ENEMY, ST::format("the militia turns against the player, side {}", static_cast<int>(militia.bSide)));
	TacticalRemoveSoldier(militia);

	SOLDIERTYPE& civ = CreateOffMap(CIV_TEAM, MANCIV, SOLDIER_CLASS_NONE);
	civ.bNeutral = TRUE;
	MakeCivHostile(&civ);
	Check(!civ.bNeutral && civ.bSide == Side::ENEMY, ST::format("a civilian turns against the player, side {}", static_cast<int>(civ.bSide)));
	if (UB::IsActive())
	{
		TacticalRemoveSoldier(civ);
		return;
	}

	civ.bNeutral  = TRUE;
	civ.bSide     = Side::ENEMY;
	civ.ubProfile = DIMITRI;
	MakeCivHostile(&civ);
	Check(!civ.bNeutral && civ.bSide == Side::HOSTILE, ST::format("profile 60 turns against the player and the enemy, side {}",
		static_cast<int>(civ.bSide)));
	civ.ubProfile = NO_PROFILE;
	TacticalRemoveSoldier(civ);
}

}


bool SelfTest::RulesStep()
{
	/** Real time for the helicopter of Jagged Alliance 2 to drop the first merc */
	constexpr UINT32 MAX_DROP_MS = 120000;
	/** Real time for a throw, the animations and the flight of the rock */
	constexpr UINT32 MAX_THROW_MS = 20000;
	static enum { START, LANDING, DROPPING, THROWING } phase = START;
	static UINT32 deadline = 0;
	static SOLDIERTYPE* civ = nullptr;
	static int rocks_before = 0;
	static UINT8 busy_before = 0;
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
		{
			if (!FirstMerc().bInSector)
			{
				Check(GetJA2Clock() < deadline, "the first merc is on the map");
				return false;
			}
			CheckKilledCivilian();
			CheckCamouflage();
			CheckHostileCharacters();
			civ = CheckRocks();
			if (!civ) return true;

			// The civilian throws as the AI has him do it. Neutral and unseen,
			// so that no battle starts on the way.
			civ->bNeutral = TRUE;
			civ->bSide = Side::FRIENDLY;
			civ->bOppList[FirstMerc().ubID] = NOT_HEARD_OR_SEEN;
			GridNo const target = ThrowTarget(*civ);
			rocks_before = RocksOnTheGround();
			busy_before = gTacticalStatus.ubAttackBusyCount;
			ItemHandleResult const result = HandleItem(civ, target, 0, civ->inv[HANDPOS].usItem, FALSE);
			Check(result == ITEM_HANDLE_OK, ST::format("the civilian can throw his rock at tile {}, not {}", target, static_cast<int>(result)));
			SLOGI("Self test: civilian on tile {} throws a rock at tile {}", civ->sGridNo, target);
			deadline = GetJA2Clock() + MAX_THROW_MS;
			phase = THROWING;
			return false;
		}

		case THROWING:
			if (!ThrowIsOver(*civ, rocks_before, busy_before))
			{
				Check(GetJA2Clock() < deadline, ST::format("the throw of the civilian is over (rock in hand {}, temp object {}, animation {}, pending {}, busy {}, rocks {} of {})",
					civ->inv[HANDPOS].usItem, civ->pTempObject != nullptr, civ->usAnimState, civ->usPendingAnimation,
					gTacticalStatus.ubAttackBusyCount, RocksOnTheGround(), rocks_before + 1));
				return false;
			}
			TacticalRemoveSoldier(*civ);
			return true;
	}
	return false;
}
