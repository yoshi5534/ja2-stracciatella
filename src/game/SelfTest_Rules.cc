#include "SelfTest_Rules.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "AI.h"
#include "AIInternals.h"
#include "Animation_Control.h"
#include "Animation_Data.h"
#include "Auto_Resolve.h"
#include "Campaign_Types.h"
#include "Civ_Quotes.h"
#include "ContentManager.h"
#include "Directories.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "Isometric_Utils.h"
#include "Timer_Control.h"
#include "Item_Types.h"
#include "Handle_Items.h"
#include "Interface_Dialogue.h"
#include "Items.h"
#include "Logger.h"
#include "MapScreen.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Message.h"
#include "Morale.h"
#include "Overhead.h"
#include "Soldier_Add.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Find.h"
#include "Soldier_Init_List.h"
#include "Soldier_Profile.h"
#include "Soldier_Tile.h"
#include "Strategic_Merc_Handler.h"
#include "Strategic_Status.h"
#include "Strategic_Town_Loyalty.h"
#include "Text.h"
#include "UB_Campaign.h"
#include "UB_Rules.h"
#include "UnfinishedBusiness.h"
#include "World_Items.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <set>
#include <vector>

using SelfTest::Check;

namespace
{

/** What a neutral and a hostile civilian of the body MANCIV say in Jagged
 * Alliance 2 in Omerta, where the squad lands: its loyalty is extremely low
 * at the start */
constexpr UINT8 JA2_NEUTRAL_CIV_QUOTE = CIV_QUOTE_ADULTS_EXTREMLY_LOW_LOYALTY;
constexpr UINT8 JA2_HOSTILE_CIV_QUOTE = CIV_QUOTE_ADULTS_EXTREMLY_LOW_LOYALTY;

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


/** In Unfinished Business a civilian without a given body gets one of four,
 * never that of a kid. In Jagged Alliance 2 there are kids. */
void CheckCivilianBodies()
{
	std::set<INT8> bodies;
	for (int i = 0; i < 200; ++i)
	{
		BASIC_SOLDIERCREATE_STRUCT bp{};
		bp.bTeam            = CIV_TEAM;
		bp.bBodyType        = BODY_RANDOM;
		bp.ubSoldierClass   = SOLDIER_CLASS_NONE;
		bp.ubCivilianGroup  = NON_CIV_GROUP;
		bp.usStartingGridNo = SelfTest::FirstMerc().sGridNo;
		SOLDIERCREATE_STRUCT pp{};
		CreateDetailedPlacementGivenBasicPlacementInfo(&pp, &bp);
		bodies.insert(pp.bBodyType);
	}
	ST::string seen;
	for (INT8 const b : bodies) seen += ST::format(" {}", b);
	SLOGI("Self test: bodies of 200 random civilians:{}", seen);
	bool const kids = bodies.count(HATKIDCIV) != 0 || bodies.count(KIDCIV) != 0;
	if (UB::IsActive())
	{
		Check(!kids, "there are no kids among the civilians");
		Check(bodies == std::set<INT8>{ FATCIV, MANCIV, MINICIV, DRESSCIV },
			ST::format("the civilians have the bodies FATCIV, MANCIV, MINICIV and DRESSCIV, not{}", seen));
	}
	else
	{
		Check(kids, "there are kids among the civilians");
	}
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


/** The quote the box of the soldier shows, which closes again */
UINT8 SayCivQuote(SOLDIERTYPE& s, UINT8& entry)
{
	s.bCurrentCivQuote      = -1;
	s.bCurrentCivQuoteDelta = 0;
	StartCivQuote(&s);
	UINT8 quote = 0;
	Check(GetShownCivQuote(quote, entry), ST::format("the box of a soldier of team {} with body {} shows a quote", s.bTeam, s.ubBodyType));
	SLOGI("Self test: soldier of team {}, body {}, neutral {}, life {}/{} says quote {}, entry {}",
		s.bTeam, s.ubBodyType, s.bNeutral, s.bLife, s.bLifeMax, quote, entry);
	ShutDownQuoteBoxIfActive();
	return quote;
}


/** In Unfinished Business the civilians say the quotes 40 to 43, of 14
 * entries each: a neutral one that he isn't an enemy, a hostile and hurt one
 * that he is hurt. The soldiers of the enemy say what they say in Jagged
 * Alliance 2. */
void CheckCivQuotes()
{
	if (UB::IsActive())
	{
		for (UINT8 q = UB::CIV_QUOTE_ENEMY_CAN_FIGHT; q <= UB::CIV_QUOTE_NOT_ENEMY; ++q)
		{
			ST::string const file = ST::format(NPCDATADIR "/civ{02d}.edt", q);
			for (UINT8 e = 0; e < 14; ++e)
			{
				Check(!GCM->loadEncryptedString(file, 160 * e, 160).empty(), ST::format("{} has entry {}", file, e));
			}
		}
	}

	SOLDIERTYPE& civ = CreateOffMap(CIV_TEAM, MANCIV, SOLDIER_CLASS_NONE);
	civ.bNeutral = TRUE;
	UINT8 entry = 0;
	UINT8 quote = SayCivQuote(civ, entry);
	if (UB::IsActive())
	{
		Check(quote == UB::CIV_QUOTE_NOT_ENEMY, ST::format("a neutral civilian says quote 43, not {}", quote));
		Check(entry < 12, ST::format("he says one of the first 12 entries, not {}", entry));
	}
	else
	{
		Check(quote == JA2_NEUTRAL_CIV_QUOTE, ST::format("a neutral civilian says quote {}, not {}", JA2_NEUTRAL_CIV_QUOTE, quote));
	}

	civ.bNeutral = FALSE;
	civ.bSide    = Side::ENEMY;
	civ.bLife    = civ.bLifeMax - 1;
	quote = SayCivQuote(civ, entry);
	if (UB::IsActive())
	{
		Check(quote == UB::CIV_QUOTE_HURT, ST::format("a hostile civilian who is hurt says quote 42, not {}", quote));
	}
	else
	{
		Check(quote == JA2_HOSTILE_CIV_QUOTE, ST::format("a hostile civilian says quote {}, not {}", JA2_HOSTILE_CIV_QUOTE, quote));
	}
	TacticalRemoveSoldier(civ);

	SOLDIERTYPE& admin = CreateOffMap(ENEMY_TEAM, REGMALE, SOLDIER_CLASS_ADMINISTRATOR);
	admin.bAction = AI_ACTION_NONE;
	quote = SayCivQuote(admin, entry);
	Check(quote == CIV_QUOTE_ENEMY_ADMIN, ST::format("an administrator of the enemy says quote {}, not {}", CIV_QUOTE_ENEMY_ADMIN, quote));
	TacticalRemoveSoldier(admin);
}


/** The militia and a civilian who turn hostile turn against the player.
 * Profile 60 is Dimitri in Jagged Alliance 2, a rebel who turns against the
 * player and the enemy, and Manuel in Unfinished Business, who turns against
 * the player like every other civilian. */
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

	civ.bNeutral  = TRUE;
	civ.bSide     = Side::ENEMY;
	civ.ubProfile = DIMITRI;
	MakeCivHostile(&civ);
	Side const expected = UB::IsActive() ? Side::ENEMY : Side::HOSTILE;
	Check(!civ.bNeutral && civ.bSide == expected, ST::format("profile 60 turns against side {}, not {}",
		static_cast<int>(expected), static_cast<int>(civ.bSide)));
	civ.ubProfile = NO_PROFILE;
	TacticalRemoveSoldier(civ);
}


/** Profile 76 is Auntie in Jagged Alliance 2, whose action raises the
 * loyalty of Alma, and Jerry in Unfinished Business, which has no loyalty
 * actions. Afterwards Alma is as before. */
void CheckLoyaltyAction()
{
	TOWN_LOYALTY& alma = gTownLoyalty[ALMA];
	TOWN_LOYALTY const before = alma;
	alma.fStarted = TRUE;
	HandleNPCDoAction(AUNTIE, NPC_ACTION_BOOST_TOWN_LOYALTY, 0);
	bool const changed = alma.sChange != before.sChange || alma.ubRating != before.ubRating;
	alma = before;
	Check(changed != UB::IsActive(), ST::format("the loyalty action of profile 76 {} the loyalty of Alma",
		UB::IsActive() ? "doesn't change" : "changes"));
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
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			deadline = GetJA2Clock() + MAX_DROP_MS;
			SELFTEST_PHASE(DROPPING);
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
			CheckCivilianBodies();
			CheckCivQuotes();
			CheckHostileCharacters();
			CheckLoyaltyAction();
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
			SELFTEST_PHASE(THROWING);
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


namespace
{

/** The placements of the enemy team in the loaded sector that have a detailed placement */
int EnemyDetailedPlacements()
{
	int n = 0;
	CFOR_EACH_SOLDIERINITNODE(i)
	{
		if (i->pBasicPlacement->bTeam != ENEMY_TEAM) continue;
		if (i->pDetailedPlacement || i->pBasicPlacement->fDetailedPlacement) ++n;
	}
	return n;
}


/** The enemies on the loaded map */
int EnemiesOnMap()
{
	int n = 0;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife > 0) ++n;
	}
	return n;
}

}


bool SelfTest::DetailPlacementsStep()
{
	/** Real time until the squad may enter the sector, once nobody talks anymore */
	constexpr UINT32 MAX_WAIT_MS = 60000;
	static enum { START, LANDING, MAP, PLACED, ENTERING } phase = START;
	static enum { H8_NEVER_LIBERATED, H9_BEFORE, H9_LIBERATED } visit = H8_NEVER_LIBERATED;
	static UINT32 deadline = 0;
	static int h9_detailed = 0;
	SGPSector const H7(7, 8);
	SGPSector const H8(8, 8);
	SGPSector const H9(9, 8);
	SGPSector const& sector = visit == H8_NEVER_LIBERATED ? H8 : H9;
	switch (phase)
	{
		case START:
			if (!UB::IsActive())
			{
				SLOGI("Self test: only Unfinished Business drops detailed placements this way");
				return true;
			}
			StartNewGame();
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			LeaveSector();
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			if (visit == H9_LIBERATED)
			{
				// The squad has taken H9, then the enemies have come back
				SECTORINFO& info = SectorInfo[H9.AsByte()];
				UINT8 const admins = info.ubNumAdmins, troops = info.ubNumTroops, elites = info.ubNumElites;
				EliminateAllEnemies(H9);
				UB::SetSectorOwned(H9, true);
				Check(UB::WasSectorLiberated(H9), "H9 has been liberated");
				info.ubNumAdmins = admins;
				info.ubNumTroops = troops;
				info.ubNumElites = elites;
			}
			Check(Place(sector, visit == H8_NEVER_LIBERATED ? H7 : H8) > 0, ST::format("{} has enemies", sector.AsShortString()));
			deadline = GetJA2Clock() + MAX_WAIT_MS;
			SELFTEST_PHASE(PLACED);
			return false;

		case PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(GetJA2Clock() < deadline, ST::format("the squad can enter {}", sector.AsShortString()));
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(ENTERING);
			return false;

		case ENTERING:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(sector);
			int const detailed = EnemyDetailedPlacements();
			int const enemies = EnemiesOnMap();
			SLOGI("Self test: {} enemies in {}, {} placements of the enemy team with details", enemies, sector.AsShortString(), detailed);
			Check(enemies > 0, ST::format("the enemies stand in {}", sector.AsShortString()));
			switch (visit)
			{
				case H8_NEVER_LIBERATED:
					Check(!UB::WasSectorLiberated(H8) && detailed > 0, "H8, never liberated, keeps the detailed placements of its enemies");
					visit = H9_BEFORE;
					break;
				case H9_BEFORE:
					Check(!UB::WasSectorLiberated(H9) && detailed > 0, "H9 has detailed placements of its enemies before it is liberated");
					h9_detailed = detailed;
					visit = H9_LIBERATED;
					break;
				case H9_LIBERATED:
					Check(detailed == 0, ST::format("liberated H9 drops the detailed placements of its enemies, not {} of {}", detailed, h9_detailed));
					return true;
			}
			LeaveSector();
			SELFTEST_PHASE(MAP);
			return false;
		}
	}
	return false;
}
