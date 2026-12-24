#include "SelfTest_Economy.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_World.h"

#include "Auto_Resolve.h"
#include "Button_System.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "JAScreens.h"
#include "Laptop.h"
#include "LaptopSave.h"
#include "Map_Screen_Helicopter.h"
#include "Map_Screen_Interface_Border.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Map_Screen_Interface_Map.h"
#include "MapScreen.h"
#include "Merc_Hiring.h"
#include "MercProfile.h"
#include "MineModel.h"
#include "Overhead.h"
#include "Player_Command.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "Quests.h"
#include "Soldier_Find.h"
#include "Soldier_Profile.h"
#include "StrategicMap.h"
#include "Strategic_Mines.h"
#include "Strategic_Movement.h"
#include "Strategic_Town_Loyalty.h"
#include "Town_Militia.h"
#include "UB_GameStart.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>

using SelfTest::Check;

namespace
{

SGPSector const H7 = UB::CRASH_SITE_SECTOR;
SGPSector const H8(8, 8);
SGPSector const DRASSEN_AIRPORT(13, 2);
SGPSector const DRASSEN_MINE(13, 4);


/** Does any merc of A.I.M. ask for a medical deposit? */
bool NeedsAnyDeposit()
{
	bool any = false;
	for (MercProfile const* const profile : GCM->listMercProfiles())
	{
		if (!profile->isAIMMerc()) continue;
		MERCPROFILESTRUCT const& p = profile->getStruct();
		Check((p.bMedicalDeposit != 0) == (p.sMedicalDepositAmount != 0),
			ST::format("the deposit of {} is consistent, not {} and {}", p.zNickname, p.bMedicalDeposit, p.sMedicalDepositAmount));
		// The price of a merc consists of these. In Unfinished Business the gear
		// is part of the one-time fee.
		Check(p.sSalary > 0 && p.uiWeeklySalary > 0 && (p.usOptionalGearCost > 0) != UB::IsActive(),
			ST::format("{} and the equipment have a price", p.zNickname));
		if (p.bMedicalDeposit) any = true;
	}
	return any;
}


void CheckNewGame()
{
	bool const ub = UB::IsActive();
	Check(NeedsAnyDeposit() != ub, ST::format("there are {}medical deposits", ub ? "no " : ""));

	Check(gMineStatus.size() == GCM->getMines().size(), "every mine has a state");
	auto const isEmpty = [](MINE_STATUS_TYPE const& m)
	{
		return m.fEmpty && m.uiMaxRemovalRate == 0 && m.uiRemainingOreSupply == 0;
	};
	auto const n_empty = std::count_if(gMineStatus.begin(), gMineStatus.end(), isEmpty);
	// San Mona
	auto const expected = ub ? gMineStatus.size() : 1;
	Check(static_cast<size_t>(n_empty) == expected, ST::format("{} mines are empty, not {}", expected, n_empty));
}


/** Take a sector from the enemy as if the player had won the battle for it. */
void Take(SGPSector const& sector)
{
	SECTORINFO& info = SectorInfo[sector.AsByte()];
	info.ubNumAdmins = info.ubNumTroops = info.ubNumElites = 0;
	Check(SetThisSectorAsPlayerControlled(sector, TRUE), ST::format("{} belonged to the enemy", sector));
	Check(!StrategicMap[sector.AsStrategicIndex()].fEnemyControlled, ST::format("{} belongs to the player", sector));
}


void CheckNoLoyalty()
{
	for (INT8 town = FIRST_TOWN; town < NUM_TOWNS; ++town)
	{
		TOWN_LOYALTY const& t = gTownLoyalty[town];
		Check(!t.fStarted && t.ubRating == 0 && t.sChange == 0, ST::format("there is no loyalty in town {}", town));
		Check(!t.fLiberatedAlready, ST::format("no report that town {} has been liberated", town));
	}
}


bool IsAnyMinerPlaced()
{
	for (ProfileID const miner : { FRED, OSWALD, CALVIN, CARL })
	{
		if (GetProfile(miner).sSector.IsValid()) return true;
	}
	return CheckFact(FACT_MINERS_PLACED, 0);
}


void CheckLandingZone(SGPSector const& expected)
{
	Check(g_merc_arrive_sector == expected, ST::format("the landing zone is in {}, not in {}", expected, g_merc_arrive_sector));
}


/** The squad is in H7, the only sector of the player. */
void CheckMovingLandingZone()
{
	CheckLandingZone(H7);
	for (char const* const name : { "H8", "H9", "I13", "A9", "G8" })
	{
		MoveLandingZone(SGPSector::FromShortString(name));
		CheckLandingZone(H7);
	}
}


/** The squad is in H8, which belongs to the player like H7. */
void CheckRerouting()
{
	MoveLandingZone(H8);
	CheckLandingZone(H8);
	MoveLandingZone(H7);
	CheckLandingZone(H7);
	MoveLandingZone(H8);
	CheckLandingZone(H8);
	CheckForValidArrivalSector();
	CheckLandingZone(H8);

	// As close to H8 as H7, but nobody can go there
	StrategicMapElement& g8 = StrategicMap[SGPSector(8, 7).AsStrategicIndex()];
	StrategicMapElement& h8 = StrategicMap[H8.AsStrategicIndex()];
	g8.fEnemyControlled = FALSE;
	h8.fEnemyControlled = TRUE;
	CheckForValidArrivalSector();
	CheckLandingZone(H7);
	g8.fEnemyControlled = TRUE;
	h8.fEnemyControlled = FALSE;
}


/** The squad has entered H8 after taking it. */
void CheckUB()
{
	Check(gWorldSector == H8, ST::format("the current sector is H8, not {}", gWorldSector));
	CheckNoLoyalty();
	Check(!IsAnyMinerPlaced(), "there are no miners");

	// Both towns
	for (char const* const name : { "H11", "I10", "I11", "I13" }) Take(SGPSector::FromShortString(name));
	CheckNoLoyalty();
	SetTownLoyalty(BALIME, 50);
	CheckNoLoyalty();

	// The data of the mod keeps the mines away from its sectors, so ask for theirs
	for (MineModel const* const mine : GCM->getMines())
	{
		SGPSector const sector(mine->entranceSector);
		HandleQuestCodeOnSectorEntry(sector);
		Check(!IsAnyMinerPlaced(), ST::format("there are no miners after entering {}", sector));
	}
	Check(PredictIncomeFromPlayerMines() == 0, "there is no income");

	for (int i = 0; i < 256; ++i)
	{
		Check(!MilitiaTrainingAllowedInSector(SGPSector(i)), ST::format("there is no militia in {}", SGPSector(i)));
	}

	Check(!LaptopSaveInfo.fBobbyRSiteCanBeAccessed, "Bobby Ray's is closed");
	Take(DRASSEN_AIRPORT);
	Check(!LaptopSaveInfo.fBobbyRSiteCanBeAccessed, "Bobby Ray's is closed although the player has the airport");

	SetUpHelicopterForPlayer(H8);
	Check(!fSkyRiderSetUp && iHelicopterVehicleId == -1, "there is no helicopter");
}


void CheckArulco()
{
	Take(DRASSEN_AIRPORT);
	Check(gTownLoyalty[DRASSEN].fStarted && gTownLoyalty[DRASSEN].ubRating > 0, "there is loyalty in Drassen");
	Check(LaptopSaveInfo.fBobbyRSiteCanBeAccessed, "Bobby Ray's is open");
	Check(MilitiaTrainingAllowedInSector(DRASSEN_AIRPORT), "there can be militia in Drassen");
	Check(MilitiaTrainingAllowedInSector(SGPSector(15, 4)), "there can be militia at a SAM site");
	Take(DRASSEN_MINE);
	Take(SGPSector(13, 3));
	Check(gTownLoyalty[DRASSEN].fLiberatedAlready, "Drassen has been liberated");

	Check(!IsAnyMinerPlaced(), "there are no miners yet");
	HandleQuestCodeOnSectorEntry(DRASSEN_MINE);
	Check(IsAnyMinerPlaced() && GetProfile(FRED).sSector == DRASSEN_MINE, "Fred is in the mine of Drassen");

	// The sector belongs to the enemy, only the airspace counts
	SGPSector const a10(10, 1);
	Check(StrategicMap[a10.AsStrategicIndex()].fEnemyControlled, "A10 belongs to the enemy");
	StrategicMap[a10.AsStrategicIndex()].fEnemyAirControlled = TRUE;
	MoveLandingZone(a10);
	CheckLandingZone(SGPSector(9, 1));
	StrategicMap[a10.AsStrategicIndex()].fEnemyAirControlled = FALSE;
	MoveLandingZone(a10);
	CheckLandingZone(a10);

	SetUpHelicopterForPlayer(DRASSEN_AIRPORT);
	Check(fSkyRiderSetUp && iHelicopterVehicleId != -1, "there is a helicopter");
}


/** Visit the sites that only Arulco has. Returns true after the last one. */
bool VisitSites()
{
	struct Site
	{
		int bookmark;
		LaptopMode mode;
	};
	static constexpr Site SITES[] = {
		{ BOBBYR_BOOKMARK,    LAPTOP_MODE_BOBBY_R },
		{ INSURANCE_BOOKMARK, LAPTOP_MODE_INSURANCE },
		{ FUNERAL_BOOKMARK,   LAPTOP_MODE_FUNERAL },
	};
	static size_t current = 0;
	static bool loading = false;

	// The connection is slow when it rains
	if (guiCurrentScreen == MSG_BOX_SCREEN) SelfTest::PressKey(SDLK_RETURN);
	// The page is entered after loading it, and after opening the browser when it is the first one
	static int frames = 0;
	if (guiCurrentScreen != LAPTOP_SCREEN || fLoadPendingFlag || guiCurrentLaptopMode != guiPreviousLaptopMode)
	{
		frames = 0;
		return false;
	}
	if (++frames < 30) return false;
	frames = 0;

	Site const& site = SITES[current];
	if (!loading)
	{
		GoToWebPage(site.bookmark);
		loading = true;
		return false;
	}
	loading = false;

	bool const closed = UB::IsActive() && site.bookmark != FUNERAL_BOOKMARK;
	LaptopMode const expected = closed ? LAPTOP_MODE_BROKEN_LINK : site.mode;
	Check(guiCurrentLaptopMode == expected, ST::format("site {} shows page {}, not {}", site.bookmark,
		static_cast<int>(expected), static_cast<int>(guiCurrentLaptopMode)));
	auto const& bookmarks = LaptopSaveInfo.iBookMarkList;
	bool const marked = std::find(std::begin(bookmarks), std::end(bookmarks), site.bookmark) != std::end(bookmarks);
	Check(marked != closed, ST::format("there is {} bookmark for site {}", closed ? "no" : "a", site.bookmark));
	return ++current == std::size(SITES);
}


void CheckMilitiaButton()
{
	bool const ub = UB::IsActive();
	GUIButtonRef const button = giMapBorderButtons[MAP_BORDER_MILITIA_BTN];
	Check(button && button->Enabled() != ub, ST::format("the militia button is {}", ub ? "disabled" : "enabled"));
	Check(giMapBorderButtons[MAP_BORDER_TEAMS_BTN]->Enabled(), "the team button is enabled");
	if (!ub) return;
	// The key that does the same
	SelfTest::PressKey(SDLK_Z);
}

}


bool SelfTest::EconomyStep()
{
	static enum { START, LAPTOP, MAP, MAP_KEY, LANDING, BATTLE, SECTOR } phase = START;
	switch (phase)
	{
		case START:
			StartNewGame();
			CheckNewGame();
			HireMercs(0, NUM_HIRED);
			CFOR_EACH_IN_TEAM(s, OUR_TEAM)
			{
				if (UB::IsActive()) Check(s->usMedicalDeposit == 0, ST::format("there is no deposit for {}", s->name));
			}
			SetPendingNewScreen(LAPTOP_SCREEN);
			SELFTEST_PHASE(LAPTOP);
			return false;

		case LAPTOP:
			if (!VisitSites()) return false;
			PressKey(SDLK_ESCAPE);
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
			if (guiCurrentScreen == LAPTOP_SCREEN)
			{
				// The first key may only close the bookmarks
				if (IsSettledIn(LAPTOP_SCREEN)) PressKey(SDLK_ESCAPE);
				return false;
			}
			if (!IsSettledIn(MAP_SCREEN)) return false;
			CheckMilitiaButton();
			SELFTEST_PHASE(MAP_KEY);
			return false;

		case MAP_KEY:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Check(!fShowMilitia, "the map doesn't show militia");
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
		{
			if (!Land()) return false;
			if (!UB::IsActive())
			{
				CheckArulco();
				return true;
			}
			CheckMovingLandingZone();

			// Both squads walk to H8, as a player would do it
			SOLDIERTYPE const* const first  = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(0));
			SOLDIERTYPE const* const second = FindSoldierByProfileIDOnPlayerTeam(static_cast<ProfileID>(NUM_HIRED - 1));
			Check(first && second && first->ubGroupID != second->ubGroupID, "there are two squads");
			PlaceGroupInSector(*GetGroup(second->ubGroupID), H7, H8, false);
			PlaceGroupInSector(*GetGroup(first->ubGroupID), H7, H8, true);
			SELFTEST_PHASE(BATTLE);
			return false;
		}

		case BATTLE:
			if (!gfPreBattleInterfaceActive || !IsSettledIn(MAP_SCREEN)) return false;
			EliminateAllEnemies(H8);
			KillPreBattleInterface();
			ChangeSelectedMapSector(H8);
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(SECTOR);
			return false;

		case SECTOR:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckUB();
			CheckRerouting();
			return true;
	}
	return false;
}
