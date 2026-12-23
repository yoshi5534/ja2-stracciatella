#include "SelfTest_Recruit.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_World.h"

#include "Dialogue_Control.h"
#include "Faces.h"
#include "Handle_UI.h"
#include "JAScreens.h"
#include "GameLoop.h"
#include "Merc_Hiring.h"
#include "Overhead.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Squads.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "UnfinishedBusiness.h"

#include <string_theory/format>

#include <algorithm>
#include <utility>
#include <vector>

using SelfTest::Check;

namespace
{

/** The player's own character of HireMercs() in Unfinished Business, a merc
 * of A.I.M. in Jagged Alliance 2 */
constexpr ProfileID FIRST_MERC = SelfTest::NUM_HIRED - 1;
/** A merc of A.I.M., without the quotes of Unfinished Business */
constexpr ProfileID AIM_MERC = 0;
/** Dimitri has the slot of Manuel in Jagged Alliance 2 */
static_assert(DIMITRI == UB::MANUEL);
/** Frames to wait in Jagged Alliance 2 for the helicopter to drop the squad */
constexpr int HELICOPTER_FRAMES = 2000;
/** The quotes of the recruiting in Unfinished Business */
constexpr UINT16 HIRE_QUOTES[] = { QUOTE_PRECEDENT_TO_REPEATING_ONESELF, QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS, QUOTE_DEATH_RATE_RENEWAL };


/** Frames to wait for the greetings, whose lines the test skips */
constexpr int GREETING_FRAMES = 1000;


std::vector<std::pair<UINT8, UINT16>> gQuotes;
/** The mercs whose faces have talked, in order */
std::vector<UINT8> gTalked;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}


/** The mercs who have said the quote, in the order they were queued */
std::vector<UINT8> Speakers(UINT16 const quote)
{
	std::vector<UINT8> speakers;
	for (auto const& [character, q] : gQuotes)
	{
		if (q == quote) speakers.push_back(character);
	}
	return speakers;
}


ST::string Describe(std::vector<UINT8> const& profiles)
{
	ST::string s;
	for (UINT8 const p : profiles) s += ST::format(" {}", p);
	return s.empty() ? ST::string(" nobody") : s;
}


bool HasSaidAnything(UINT8 const merc)
{
	return std::any_of(gQuotes.begin(), gQuotes.end(), [merc](auto const& q) { return q.first == merc; });
}


/** Hire a merc of M.E.R.C. who comes with the squad of a new game */
void HireForTheStart(ProfileID const id)
{
	MERCPROFILESTRUCT& p = GetProfile(id);
	p.bMercStatus           = MERC_OK;
	p.uiDayBecomesAvailable = 0;

	MERC_HIRE_STRUCT h{};
	h.ubProfileID               = id;
	h.sSector                   = g_merc_arrive_sector;
	h.iTotalContractLength      = 7;
	h.fCopyProfileItemsOver     = TRUE;
	h.uiTimeTillMercArrives     = GetMercArrivalTimeOfDay();
	h.ubInsertionCode           = INSERTION_CODE_ARRIVING_GAME;
	h.fUseLandingZoneForArrival = TRUE;
	h.bWhatKindOfMerc           = MERC_TYPE__MERC;
	Check(HireMerc(h) == MERC_HIRE_OK, ST::format("merc {} can be hired", id));
}


/** Recruit the character, who stands next to the selected merc, and record
 * the quotes that come with it */
void Recruit(ProfileID const id)
{
	SelfTest::AddDealer(id);
	gQuotes.clear();
	gOnCharacterDialogue = RecordQuote;
	Check(RecruitRPC(id) && FindSoldierByProfileIDOnPlayerTeam(id), ST::format("character {} is recruited", id));
	gOnCharacterDialogue = nullptr;
}


void CheckSpeakers(UINT16 const quote, std::vector<UINT8> const& expected, ST::string const& who)
{
	std::vector<UINT8> const speakers = Speakers(quote);
	Check(speakers == expected, ST::format("on recruiting {}, quote {} comes from{}, not from{}",
		who, quote, Describe(expected), Describe(speakers)));
}

}


bool SelfTest::RecruitStep()
{
	static enum { START, LAND, SELECT, GREETINGS } phase = START;
	static int frames = 0;
	bool const ub = UB::IsActive();
	switch (phase)
	{
		case START:
			StartNewGame();
			// The order of the team: the player's own character, the merc of
			// A.I.M., Gaston, Stogie
			HireMercs(FIRST_MERC, FIRST_MERC + 1);
			HireMercs(AIM_MERC, AIM_MERC + 1);
			if (ub)
			{
				HireForTheStart(UB::GASTON);
				HireForTheStart(UB::STOGIE);
			}
			SetPendingNewScreen(MAP_SCREEN);
			phase = LAND;
			return false;

		case LAND:
			if (!Land(HeliCrashVideo::Broken, ub ? 4 : 2)) return false;
			phase = SELECT;
			return false;

		case SELECT:
		{
			// Without Unfinished Business the merc can be selected once he
			// stands after the helicopter has dropped him
			SOLDIERTYPE* const first = FindSoldierByProfileIDOnPlayerTeam(FIRST_MERC);
			Check(first != nullptr, "the first merc is on the team");
			SelectSoldier(first, SELSOLDIER_FORCE_RESELECT);
			if (GetSelectedMan() != first)
			{
				Check(++frames < HELICOPTER_FRAMES, ST::format("the first merc can be selected (in sector {})", first->bInSector));
				return false;
			}
			if (!ub)
			{
				Recruit(DIMITRI);
				for (UINT16 const q : HIRE_QUOTES)
				{
					Check(Speakers(q).empty(), ST::format("recruiting Dimitri brings no quote {} in Jagged Alliance 2", q));
				}
				return true;
			}

			Recruit(UB::MANUEL);
			CheckSpeakers(QUOTE_PRECEDENT_TO_REPEATING_ONESELF, { FIRST_MERC, UB::STOGIE, UB::GASTON, UB::MANUEL }, "Manuel");
			Check(!HasSaidAnything(AIM_MERC), "the merc of A.I.M. says nothing on recruiting Manuel");

			// Gaston is somewhere else now, in a squad of his own: Tex joins
			// the current squad, which brings its members to his sector
			SOLDIERTYPE* const gaston = FindSoldierByProfileIDOnPlayerTeam(UB::GASTON);
			Check(gaston != nullptr, "Gaston is on the team");
			Check(AddCharacterToUniqueSquad(gaston) != -1, "Gaston gets a squad of his own");
			Check(gaston->bAssignment != CurrentSquad(), "Gaston is not in the current squad");
			// Only Gaston's own sector, which QualifiedMercsInSector() looks
			// at; his squad and its group stay in the loaded sector, so that
			// nothing else moves before the sector is put back
			SGPSector const sector = gaston->sSector;
			gaston->sSector = SGPSector(1, 1, 0);
			Recruit(UB::TEX);
			Check(gaston->sSector != gWorldSector, "Gaston has stayed out of the loaded sector");
			gaston->sSector = sector;
			CheckSpeakers(QUOTE_DEATH_RATE_RENEWAL, { FIRST_MERC, UB::STOGIE, UB::MANUEL, UB::TEX }, "Tex without Gaston in the sector");
			Check(!HasSaidAnything(AIM_MERC), "the merc of A.I.M. says nothing on recruiting Tex");
			Check(!HasSaidAnything(UB::GASTON), "Gaston, elsewhere, says nothing on recruiting Tex");

			// Gaston is back, the recruited greet the next one
			Recruit(UB::BIGGENS);
			CheckSpeakers(QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS, { FIRST_MERC, UB::STOGIE, UB::MANUEL, UB::TEX, UB::GASTON, UB::BIGGENS }, "Biggens");
			gTalked.clear();
			frames = 0;
			phase = GREETINGS;
			return false;
		}

		case GREETINGS:
		{
			// The greetings play one after the other and leave the game
			// usable, the test skips each line as a player can
			Check((gTacticalStatus.uiFlags & ENGAGED_IN_CONV) == 0 && gCurrentUIMode != LOCKUI_MODE,
				"the greetings do not lock the user interface");
			if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking)
			{
				UINT8 const talking = gpCurrentTalkingFace->ubCharacterNum;
				if (gTalked.empty() || gTalked.back() != talking) gTalked.push_back(talking);
				InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
			}
			if (!DialogueQueueIsEmptyAndNobodyIsTalking())
			{
				Check(++frames < GREETING_FRAMES, ST::format("the greetings are over within {} frames, talked so far:{}", GREETING_FRAMES, Describe(gTalked)));
				return false;
			}
			// The greetings to Manuel, Tex and Biggens, as they were queued
			std::vector<UINT8> const expected = {
				FIRST_MERC, UB::STOGIE, UB::GASTON, UB::MANUEL,
				FIRST_MERC, UB::STOGIE, UB::MANUEL, UB::TEX,
				FIRST_MERC, UB::STOGIE, UB::MANUEL, UB::TEX, UB::GASTON, UB::BIGGENS };
			Check(gTalked == expected, ST::format("the greetings are spoken by{}, not by{}", Describe(expected), Describe(gTalked)));
			Check(guiCurrentScreen == GAME_SCREEN, "the tactical screen stays after the greetings");
			return true;
		}
	}
	return false;
}
