#include "SelfTest_Characters.h"
#include "SelfTest_Game.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "BinaryProfileData.h"
#include "ContentManager.h"
#include "Directories.h"
#include "Facts.h"
#include "GameInstance.h"
#include "Game_Clock.h"
#include "GameLoop.h"
#include "History.h"
#include "Isometric_Utils.h"
#include "Items.h"
#include "MapScreen.h"
#include "Overhead.h"
#include "QArray.h"
#include "Quests.h"
#include "Rotting_Corpses.h"
#include "SGPFile.h"
#include "Soldier_Add.h"
#include "Soldier_Create.h"
#include "Soldier_Find.h"
#include "Soldier_Profile.h"
#include "Strategic_Merc_Handler.h"
#include "StrategicMap.h"
#include "Text.h"
#include "UnfinishedBusiness.h"
#include "World_Items.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <iterator>

using SelfTest::Check;

namespace
{

constexpr ProfileID BIGGENS = 61; // Devin in Jagged Alliance 2
constexpr ProfileID JOHN_K = 62;  // the robot
constexpr ProfileID TEX = 64;     // Slay
constexpr ProfileID MORRIS = 75;  // Deidranna


/** The name of the character in the active campaign, for the messages */
ST::string Name(ProfileID const id)
{
	return GetProfile(id).zNickname;
}


/** A tile of the loaded sector where nobody of the squad can see what lies on it */
GridNo TileOutOfSight()
{
	for (GridNo g = 0; g < WORLD_MAX; ++g)
	{
		if (!GridNoOnVisibleWorldTile(g) || !IsLocationSittableExcludingPeople(g, FALSE)) continue;
		bool seen = false;
		CFOR_EACH_IN_TEAM(s, OUR_TEAM)
		{
			if (s->bInSector && PythSpacesAway(s->sGridNo, g) < 40) seen = true;
		}
		if (!seen) return g;
	}
	Check(false, "the sector has a tile far from the squad");
	return NOWHERE;
}


/** The character of the profile, as a civilian next to the squad */
SOLDIERTYPE& AddCharacter(ProfileID const id, GridNo const gridno = NOWHERE)
{
	SOLDIERCREATE_STRUCT c{};
	c.bTeam            = CIV_TEAM;
	c.ubProfile        = id;
	c.sSector          = gWorldSector;
	c.sInsertionGridNo = gridno != NOWHERE ? gridno : SelfTest::FirstMerc().sGridNo;
	SOLDIERTYPE* const s = TacticalCreateSoldier(c);
	Check(s != nullptr, ST::format("{} ({}) can be created", Name(id), id));
	AddSoldierToSector(s);
	Check(s->bInSector, ST::format("{} ({}) is in the sector", Name(id), id));
	return *s;
}


/** The character of the profile on the team, recruited as the player does */
SOLDIERTYPE& RecruitCharacter(ProfileID const id)
{
	AddCharacter(id);
	Check(RecruitRPC(id), ST::format("{} ({}) can be recruited", Name(id), id));
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(id);
	Check(s != nullptr, ST::format("{} ({}) is on the team", Name(id), id));
	return *s;
}


/** Biggens takes the place of Devin. Devin is set up to move around Arulco
 * and leaves the team when he has learned to hate a merc. */
void CheckBiggens()
{
	MERCPROFILESTRUCT const& p = GetProfile(BIGGENS);
	if (UB::IsActive())
	{
		auto const ub = BinaryProfileData::deserialize(AutoSGPFile{ GCM->openGameResForReading(BINARYDATADIR "/ja25prof.dat") });
		INT8 const data = ub.getProfile(BIGGENS)->bNPCData;
		Check(p.bNPCData == data, ST::format("Biggens has the NPC data {} of his profile, not {}", data, p.bNPCData));
	}
	else
	{
		// From 3 on, each morning brings Devin closer to his next move
		Check(p.bNPCData >= 3, ST::format("Devin is set up to move, NPC data at least 3, not {}", p.bNPCData));
	}

	SOLDIERTYPE& s = RecruitCharacter(BIGGENS);
	SOLDIERTYPE const& other = SelfTest::FirstMerc();
	MERCPROFILESTRUCT& hater = GetProfile(BIGGENS);
	// Only the merc he has learned to hate counts, and this is the last hour
	hater.bHatedCount[0] = 0;
	hater.bHatedCount[1] = 0;
	hater.bLearnToHate = other.ubProfile;
	hater.bLearnToHateCount = 1;
	hater.bLearnToHateTime = 2;
	gTacticalStatus.fEnemyInSector = FALSE;
	UpdateBuddyAndHatedCounters();
	Check(hater.bLearnToHateCount == 0, "the learned hate has run its time");
	bool const quits = s.ubLeaveHistoryCode == HISTORY_MERC_QUIT;
	Check(quits != UB::IsActive(), ST::format("{} leaves the team when he has learned to hate a merc: {}", Name(BIGGENS), quits));
}


/** Tex takes the place of Slay, who stays for a week and leaves one day */
void CheckTex()
{
	SOLDIERTYPE& s = RecruitCharacter(TEX);
	UINT8 colour;
	ST::string const departure = GetMapscreenMercDepartureString(s, &colour);
	bool const contract = departure != gpStrategicString[STR_PB_NOTAPPLICABLE_ABBREVIATION];
	Check(contract != UB::IsActive(), ST::format("{} has a contract in the map screen: {} ({})", Name(TEX), contract, departure));
	if (!UB::IsActive())
	{
		Check(s.iEndofContractTime == static_cast<INT32>(GetWorldTotalMin() + 7 * 24 * 60), "Slay stays for a week");
		// The last day of Slay has come
		s.iEndofContractTime = GetWorldTotalMin();
	}
	HandleSlayDailyEvent();
	bool const left = s.ubLeaveHistoryCode == HISTORY_SLAY_MYSTERIOUSLY_LEFT;
	Check(left != UB::IsActive(), ST::format("{} has mysteriously left the team: {}", Name(TEX), left));
}


/** John Kulba takes the place of the robot. When the robot has joined the
 * team, the next sector it enters takes it out of Madlab's workshop. */
void CheckJohnKulba()
{
	RecruitCharacter(JOHN_K);
	Check(!gubFact[FACT_ROBOT_RECRUITED_AND_MOVED], "the robot has not moved yet");
	// Madlab is not anywhere yet. A1 is not the start sector of either campaign.
	GetProfile(MADLAB).sSector = SGPSector(1, 1);
	HandleQuestCodeOnSectorEntry(gWorldSector);
	bool const moved = gubFact[FACT_ROBOT_RECRUITED_AND_MOVED];
	Check(moved != UB::IsActive(), ST::format("{} counts as the robot that moved: {}", Name(JOHN_K), moved));
}


/** Morris takes the place of Deidranna, whose things show when she dies */
void CheckMorris()
{
	GridNo const gridno = TileOutOfSight();
	SOLDIERTYPE& s = AddCharacter(MORRIS, gridno);
	GridNo const at = s.sGridNo;
	INT8 const slot = FindEmptySlotWithin(&s, BIGPOCK1POS, SMALLPOCK8POS);
	Check(slot != NO_SLOT, ST::format("{} has a free pocket", Name(MORRIS)));
	CreateItem(FIRSTAIDKIT, 100, &s.inv[slot]);
	s.bLife = 0;
	TurnSoldierIntoCorpse(s);
	int items = 0;
	int visible = 0;
	CFOR_EACH_WORLD_ITEM(wi)
	{
		if (wi.sGridNo != at) continue;
		++items;
		if (wi.bVisible == VISIBLE) ++visible;
	}
	Check(items > 0, ST::format("the things of {} lie on tile {}", Name(MORRIS), at));
	int const expected = UB::IsActive() ? 0 : items;
	Check(visible == expected, ST::format("{} of the {} things of {} show, not {}", expected, items, Name(MORRIS), visible));
}



/** The tables of the quotes for each profile give the characters of Unfinished
 * Business in the profiles 57 to 64 the values of the original, not those of
 * Ira, Carlos, Devin, the robot or Slay. */
void CheckQuoteTables()
{
	struct Expected { ProfileID id; INT8 head_shot_only; UINT8 gender, gun, dislike; };
	// Gaston/Carlos, Stogie/Ira, Biggens/Devin, Tex/Slay
	static Expected const ub[] = {
		{ 58, 1, 1, 62, 0 }, { 59, 1, 2, 62, 0 }, { 61, 1, 2, 61, 2 }, { 64, 1, 1, 62, 2 } };
	static Expected const ja2[] = {
		{ 58, 0, 0, 61, 2 }, { 59, 0, 0, 62, 4 }, { 61, 0, 0, 0, 0 }, { 64, 0, 0, 0, 0 } };
	Expected const* const first = UB::IsActive() ? std::begin(ub) : std::begin(ja2);
	for (Expected const* e = first; e != first + std::size(ub); ++e)
	{
		bool const ok =
			QuoteExpHeadShotOnly(e->id) == e->head_shot_only &&
			QuoteExpGenderCode(e->id) == e->gender &&
			QuoteExpGotGunOrUsedGun(e->id) == e->gun &&
			QuoteExpPassingDislike(e->id) == e->dislike;
		Check(ok, ST::format("profile {} has the quote values {} {} {} {}, not {} {} {} {}", e->id,
			e->head_shot_only, e->gender, e->gun, e->dislike,
			QuoteExpHeadShotOnly(e->id), QuoteExpGenderCode(e->id), QuoteExpGotGunOrUsedGun(e->id), QuoteExpPassingDislike(e->id)));
	}
	// The mercs of A.I.M. keep the shared values
	Check(QuoteExpPassingDislike(0) == QuoteExp_PassingDislike[0] && QuoteExpGotGunOrUsedGun(0) == QuoteExp_GotGunOrUsedGun[0],
		"profile 0 has the values of the shared tables");
}
}


bool SelfTest::CharactersStep()
{
	static bool started = false;
	if (!started)
	{
		StartNewGame();
		HireMercs(0, NUM_HIRED);
		SetPendingNewScreen(MAP_SCREEN);
		started = true;
		return false;
	}
	if (!Land()) return false;
	CheckBiggens();
	CheckTex();
	CheckJohnKulba();
	CheckMorris();
	CheckQuoteTables();
	return true;
}
