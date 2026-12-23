#include "UB_Campaign.h"

#include "Campaign_Types.h"
#include "GameSettings.h"
#include "Queen_Command.h"
#include "Random.h"
#include "SaveLoadGameStates.h"
#include "StrategicMap.h"
#include "Strategic_Movement_Costs.h"
#include "UB_Quotes.h"
#include "UB_StrategicAI.h"

#include <string_theory/format>
#include <string_theory/string>

#include <algorithm>

static char const OWNED_SECTORS_KEY[] = "ub.owned_sectors";
static char const LIBERATED_KEY[] = "ub.liberated";

static constexpr std::array<UB::EnemyRange, 3> NONE{};

static constexpr UB::SectorEnemies SURFACE_ENEMIES[] = {
	// Easy, medium and hard for admins, troops and elites
	{ {  7,  8 }, NONE,                               NONE,                                  NONE                               },
	{ {  8,  8 }, NONE,                               {{ {  6, 4 }, { 13, 3 }, { 16, 6 } }}, {{ { 0, 0 }, { 0, 0 }, { 2, 2 } }} },
	{ {  9,  8 }, NONE,                               {{ { 10, 5 }, { 16, 4 }, { 19, 4 } }}, {{ { 1, 0 }, { 1, 0 }, { 3, 2 } }} },
	{ { 10,  8 }, NONE,                               {{ {  6, 5 }, {  9, 3 }, { 10, 4 } }}, {{ { 0, 0 }, { 0, 0 }, { 2, 4 } }} },
	{ { 11,  8 }, {{ { 1, 2 }, { 0, 0 }, { 0, 0 } }}, {{ {  6, 3 }, {  8, 3 }, { 10, 4 } }}, {{ { 0, 0 }, { 2, 2 }, { 4, 3 } }} },
	{ {  9,  9 }, NONE,                               {{ {  6, 5 }, {  9, 4 }, { 10, 4 } }}, {{ { 0, 0 }, { 0, 0 }, { 2, 4 } }} },
	{ { 10,  9 }, NONE,                               {{ { 13, 6 }, { 16, 4 }, { 14, 4 } }}, {{ { 0, 0 }, { 1, 3 }, { 5, 3 } }} },
	{ { 11,  9 }, NONE,                               {{ { 14, 7 }, { 16, 5 }, { 14, 4 } }}, {{ { 0, 0 }, { 2, 2 }, { 5, 4 } }} },
	{ { 12,  9 }, NONE,                               {{ {  8, 6 }, { 12, 5 }, { 12, 6 } }}, {{ { 0, 0 }, { 2, 2 }, { 3, 2 } }} },
	{ { 13,  9 }, NONE,                               NONE,                                  NONE                               },
	{ { 11, 10 }, NONE,                               {{ { 10, 6 }, { 10, 3 }, { 11, 5 } }}, {{ { 0, 0 }, { 3, 2 }, { 6, 3 } }} },
	{ { 12, 10 }, NONE,                               {{ { 12, 4 }, { 10, 4 }, { 11, 3 } }}, {{ { 0, 0 }, { 1, 2 }, { 3, 2 } }} },
	{ { 13, 10 }, NONE,                               {{ { 15, 6 }, { 16, 5 }, { 18, 4 } }}, {{ { 1, 0 }, { 5, 2 }, { 6, 3 } }} },
	{ { 15, 11 }, NONE,                               {{ { 14, 5 }, { 18, 3 }, { 17, 3 } }}, {{ { 0, 0 }, { 4, 2 }, { 8, 2 } }} },
};

// The same order as in the original, where H10 comes after I9
static constexpr SGPSector CAMPAIGN_ORDER[] = {
	{  7,  8 }, {  8,  8 }, {  9,  8 }, {  9,  9 }, { 10,  8 }, { 10,  9 }, { 11,  9 },
	{ 11, 10 }, { 12,  9 }, { 12, 10 }, { 13,  9 }, { 13, 10 },
	{ 13,  9, 1 }, { 13, 10, 1 }, { 14, 10, 1 }, { 14, 11, 1 },
	{ 15, 11 }, { 15, 11, 1 }, { 15, 11, 2 }, { 15, 12, 2 }, { 15, 12, 3 },
};

/** Progress for each sector of CAMPAIGN_ORDER. It doesn't always rise. */
static constexpr UINT8 PROGRESS[] = {
	44, 45, 55, 60, 58, 63, 65,
	70, 68, 70, 70, 75,
	72, 75, 80, 82,
	90, 85, 95, 98, 100,
};
static_assert(std::size(CAMPAIGN_ORDER) == std::size(PROGRESS));

/** When the player owns none of these sectors */
static constexpr UINT8 DEFAULT_PROGRESS = 50;


static bool Contains(std::vector<SGPSector> const& sectors, SGPSector const& sector)
{
	return std::find(sectors.begin(), sectors.end(), sector) != sectors.end();
}


std::span<UB::SectorEnemies const> UB::SurfaceEnemies()
{
	return SURFACE_ENEMIES;
}


void UB::InitSurfaceEnemies()
{
	size_t const difficulty = gGameOptions.ubDifficultyLevel - 1;
	auto const pick = [=](std::array<EnemyRange, 3> const& ranges) -> UINT8
	{
		EnemyRange const& range = ranges.at(difficulty);
		return range.base + Random(range.random);
	};
	for (auto const& e : SURFACE_ENEMIES)
	{
		SECTORINFO& sector = SectorInfo[e.sector.AsByte()];
		sector.ubNumAdmins = pick(e.admins);
		sector.ubNumTroops = pick(e.troops);
		sector.ubNumElites = pick(e.elites);
	}
}


std::span<SGPSector const> UB::CampaignOrder()
{
	return CAMPAIGN_ORDER;
}


UINT8 UB::ProgressFor(std::vector<SGPSector> const& owned)
{
	for (size_t i = std::size(CAMPAIGN_ORDER); i-- != 0;)
	{
		if (Contains(owned, CAMPAIGN_ORDER[i])) return PROGRESS[i];
	}
	return DEFAULT_PROGRESS;
}


void UB::SetSectorOwned(SGPSector const& sector, bool const owned)
{
	bool const enemies = NumEnemiesInAnySector(sector) != 0;
	// Sectors outside the campaign reset the attacks even with enemies in them
	NoteOwnerChanged(sector, enemies);
	if (enemies) return;

	// A merc warns not to wait in H8 after each change of its owner, as in
	// SetJa25SectorOwnedStatus() of the original
	if (sector == SGPSector(8, 8)) ScheduleH8Warning();

	std::vector<SGPSector> const before = OwnedSectors();
	std::vector<ST::string> names;
	for (SGPSector const& s : CAMPAIGN_ORDER)
	{
		if (s == sector ? owned : Contains(before, s)) names.push_back(ST::format("{}", s));
	}
	g_gameStates.SetVector(OWNED_SECTORS_KEY, std::move(names));

	// Ja25 Strategic Ai.c SetJa25SectorOwnedStatus(): never forgotten
	bool const counts = std::find(std::begin(CAMPAIGN_ORDER), std::end(CAMPAIGN_ORDER), sector) != std::end(CAMPAIGN_ORDER);
	if (owned && counts && !WasSectorLiberated(sector))
	{
		std::vector<ST::string> liberated;
		if (g_gameStates.HasKey(LIBERATED_KEY)) liberated = g_gameStates.GetVector<ST::string>(LIBERATED_KEY);
		liberated.push_back(ST::format("{}", sector));
		g_gameStates.SetVector(LIBERATED_KEY, std::move(liberated));
	}
}


bool UB::WasSectorLiberated(SGPSector const& sector)
{
	if (!g_gameStates.HasKey(LIBERATED_KEY)) return false;
	auto const names = g_gameStates.GetVector<ST::string>(LIBERATED_KEY);
	return std::find(names.begin(), names.end(), ST::format("{}", sector)) != names.end();
}


std::vector<SGPSector> UB::OwnedSectors()
{
	std::vector<SGPSector> owned;
	if (!g_gameStates.HasKey(OWNED_SECTORS_KEY)) return owned;

	auto const names = g_gameStates.GetVector<ST::string>(OWNED_SECTORS_KEY);
	for (SGPSector const& s : CAMPAIGN_ORDER)
	{
		if (std::find(names.begin(), names.end(), ST::format("{}", s)) != names.end()) owned.push_back(s);
	}
	return owned;
}


UINT8 UB::CampaignProgress()
{
	return ProgressFor(OwnedSectors());
}


bool UB::CanArriveIn(SGPSector const& sector)
{
	return sector.IsValid() && sector.z == 0 &&
		SectorIsPassable(sector.AsByte()) &&
		!StrategicMap[sector.AsStrategicIndex()].fEnemyControlled;
}
