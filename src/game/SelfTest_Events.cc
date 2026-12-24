#include "SelfTest_Events.h"
#include "SelfTest_World.h"

#include "BinaryProfileData.h"
#include "ContentManager.h"
#include "Directories.h"
#include "EMail.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameInstance.h"
#include "Items.h"
#include "MercProfile.h"
#include "Observable.h"
#include "Overhead.h"
#include "Quests.h"
#include "SGPFile.h"
#include "Soldier_Profile.h"
#include "Strategic_Movement.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <set>

extern Observable<STRATEGICEVENT*, BOOLEAN_S*> OnStrategicEvent;

using SelfTest::Check;

namespace
{

/** Events that only the Arulco campaign has */
constexpr StrategicEventKind ARULCO_EVENTS[] = {
	EVENT_MEANWHILE,
	EVENT_CREATURE_SPREAD,
	EVENT_CREATURE_NIGHT_PLANNING,
	EVENT_CREATURE_ATTACK,
	EVENT_EVALUATE_QUEEN_SITUATION,
	EVENT_CHECK_ENEMY_CONTROLLED_SECTOR,
	EVENT_ENRICO_MAIL,
	EVENT_SETUP_MINE_INCOME,
	EVENT_HANDLE_MINE_INCOME,
	EVENT_HANDLE_INSURED_MERCS,
};

/** Events that every campaign has each day or more often */
constexpr StrategicEventKind GENERAL_EVENTS[] = {
	EVENT_CHECKFORQUESTS,
	EVENT_DAILY_EARLY_MORNING_EVENTS,
	EVENT_DAILY_UPDATE_BOBBY_RAY_INVENTORY,
	EVENT_DAILY_UPDATE_OF_MERC_SITE,
	EVENT_MERC_DAILY_UPDATE,
	EVENT_HOURLY_UPDATE,
	EVENT_QUARTER_HOUR_UPDATE,
};

std::set<int> executed;


bool IsScheduled(StrategicEventKind const kind)
{
	for (STRATEGICEVENT const* i = gpEventList; i; i = i->next)
	{
		if (i->ubCallbackID == kind) return true;
	}
	return false;
}


void CheckHappens(StrategicEventKind const kind)
{
	Check(executed.count(kind) != 0, ST::format("event {} has happened", static_cast<int>(kind)));
	Check(IsScheduled(kind), ST::format("event {} is scheduled", static_cast<int>(kind)));
}


int CountMailsFrom(UINT8 const sender)
{
	int n = 0;
	for (Email const* i = pEmailList; i; i = i->Next)
	{
		if (i->ubSender == sender) ++n;
	}
	return n;
}


/** Does somebody on the team carry Enrico's letter? */
bool HasLetter()
{
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (FindObj(s, LETTER) != NO_SLOT) return true;
	}
	return false;
}

}


SelfTest::UBCharacter const SelfTest::UB_CHARACTERS[14] = {
	{ 57, "PGMALE4",  MercType::IMP  },
	{ 58, "GASTON",   MercType::MERC },
	{ 59, "STOGIE",   MercType::MERC },
	{ 60, "MANUEL",   MercType::RPC  },
	{ 61, "BIGGENS",  MercType::RPC  },
	{ 62, "JOHN_K",   MercType::RPC  },
	{ 63, "ROBOT_UB", MercType::RPC  },
	{ 64, "TEX",      MercType::RPC  },
	{ 65, "SLAY_UB",  MercType::RPC  },
	{ 73, "BETTY",    MercType::NPC  },
	{ 74, "RAUL",     MercType::NPC  },
	{ 75, "MORRIS",   MercType::NPC  },
	{ 76, "JERRY",    MercType::NPC  },
	{ 77, "RUDY",     MercType::NPC  },
};


void SelfTest::RecordEvents()
{
	executed.clear();
	OnStrategicEvent.addListener("selftest", [](STRATEGICEVENT* const e, BOOLEAN_S*) { executed.insert(e->ubCallbackID); });
}


void SelfTest::CheckNoArulcoEvents()
{
	for (auto const kind : GENERAL_EVENTS) CheckHappens(kind);
	for (auto const kind : ARULCO_EVENTS)
	{
		Check(executed.count(kind) == 0, ST::format("event {} has not happened", static_cast<int>(kind)));
		Check(!IsScheduled(kind), ST::format("event {} is not scheduled", static_cast<int>(kind)));
	}

	for (int i = 0; i < MAX_QUESTS; ++i)
	{
		// The main quest of Unfinished Business runs from the start of the game
		if (i == QUEST_DESTROY_MISSLES && UB::IsActive())
		{
			Check(gubQuest[i] == QUESTINPROGRESS, "the main quest is in progress");
			continue;
		}
		// The laptop breaks in the crash
		if (i == QUEST_FIX_LAPTOP && UB::IsActive())
		{
			Check(gubQuest[i] == QUESTINPROGRESS, "the laptop needs fixing");
			continue;
		}
		Check(gubQuest[i] == QUESTNOTSTARTED, ST::format("quest {} has not started", i));
	}

	for (UINT8 const sender : { RIS_EMAIL, KING_PIN, JOHN_KULBA, INSURANCE_COMPANY, BOBBY_R })
	{
		Check(CountMailsFrom(sender) == 0, ST::format("there is no mail from sender {}", sender));
	}
	// The call for help and the offer of A.I.M. at the start, the progress
	// mails of Jagged Alliance 2 don't come
	Check(CountMailsFrom(MAIL_ENRICO) == 1, ST::format("there is one mail from Enrico, not {}", CountMailsFrom(MAIL_ENRICO)));
	Check(CountMailsFrom(AIM_SITE) == 1, ST::format("there is one mail from A.I.M., not {}", CountMailsFrom(AIM_SITE)));
	Check(CountMailsFrom(CHAR_PROFILE_SITE) > 0, "there is the invitation of I.M.P.");
	// M.E.R.C. is in the bookmarks from the start
	Check(CountMailsFrom(SPECK_FROM_MERC) == 0, "Speck doesn't write");

	Check(!HasLetter(), "nobody has the letter of Enrico");

	CFOR_EACH_GROUP(g)
	{
		Check(g->fPlayer, ST::format("there is no enemy group in {}", g->ubSector));
	}

	Check(gubNumTerrorists == 0, "there are no terrorists");
	// Must not divide by their number
	MakeRemainingTerroristsTougher();

	// The characters of Unfinished Business wait where its profiles put them
	BinaryProfileData const ub_profiles = BinaryProfileData::deserialize(
		AutoSGPFile{ GCM->openGameResForReading(BINARYDATADIR "/ja25prof.dat") });
	ST::string placed;
	std::set<ProfileID> ub_placed;
	for (MercProfile const* const profile : GCM->listMercProfiles())
	{
		MERCPROFILESTRUCT const& p = profile->getStruct();
		if (!profile->isNPCorRPC() && !profile->isVehicle()) continue;
		if (!p.sSector.IsValid() || !IsInWorld(p.sSector)) continue;
		ProfileID const id = profile->getID();
		bool const ub_character = std::any_of(std::begin(UB_CHARACTERS), std::end(UB_CHARACTERS),
			[id](UBCharacter const& c) { return c.id == id; });
		if (ub_character && p.sSector == ub_profiles.getProfile(id)->sSector)
		{
			ub_placed.insert(id);
			continue;
		}
		placed += ST::format(" {} ({}) in {}", p.zNickname, id, p.sSector);
	}
	Check(placed.empty(), ST::format("no character of Arulco in the world, not{}", placed));
	// Manuel, Biggens, Betty, Raul, Morris, Jerry and Rudy
	std::set<ProfileID> const ub_expected{ 60, 61, 73, 74, 75, 76, 77 };
	auto const ids = [](std::set<ProfileID> const& set)
	{
		ST::string text;
		for (ProfileID const id : set) text += ST::format(" {}", id);
		return text;
	};
	Check(ub_placed == ub_expected, ST::format("the characters{} of Unfinished Business in the world, not{}",
		ids(ub_expected), ids(ub_placed)));

	Check(!GetProfile(IGGY).sSector.IsValid(), "Iggy is nowhere");
	for (Fact const fact : { FACT_MIKE_AVAILABLE_TO_ARMY, FACT_CLUB_OPEN, FACT_MUSEUM_OPEN })
	{
		Check(!gubFact[fact], ST::format("fact {} is not true", static_cast<int>(fact)));
	}
}


void SelfTest::CheckArulcoEvents()
{
	for (auto const kind : GENERAL_EVENTS) CheckHappens(kind);
	for (auto const kind : { EVENT_ENRICO_MAIL, EVENT_SETUP_MINE_INCOME, EVENT_HANDLE_INSURED_MERCS }) CheckHappens(kind);
	Check(IsScheduled(EVENT_EVALUATE_QUEEN_SITUATION), "the queen makes plans");
	Check(gubQuest[QUEST_DELIVER_LETTER] == QUESTINPROGRESS, "the letter has to be delivered");
	Check(HasLetter(), "somebody has the letter of Enrico");
	Check(CountMailsFrom(MAIL_ENRICO) >= 4, "there are the mails of Enrico");
	Check(CountMailsFrom(RIS_EMAIL) == 1, "there is the report about Arulco");
	Check(gubFact[FACT_CLUB_OPEN] && gubFact[FACT_MUSEUM_OPEN], "the club and the museum are open");
	// Elgin and two to four others
	Check(gubNumTerrorists >= 3 && gubNumTerrorists <= 5, ST::format("3 to 5 terrorists, not {}", gubNumTerrorists));
}
