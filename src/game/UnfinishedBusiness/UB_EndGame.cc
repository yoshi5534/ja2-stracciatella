#include "UB_EndGame.h"

#include "Assignments.h"
#include "Dialogue_Control.h"
#include "EMail.h"
#include "End_Game.h"
#include "Game_Clock.h"
#include "Handle_UI.h"
#include "Logger.h"
#include "Overhead.h"
#include "Quests.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Soldier_Profile.h"
#include "StrategicMap.h"
#include "UB_Laptop.h"
#include "UB_MainQuest.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"

#include <map>


namespace
{

int g_goodbyes_done = 0;
bool g_goodbyes_underway = false;
/** gfPlayersLaptopWasntWorkingAtEndOfGame of the original */
bool g_no_laptop_credits = false;

}


namespace UB
{

bool CanSayGoodbye(SOLDIERTYPE const& s)
{
	if (s.bLife < OKLIFE) return false;
	if (AM_AN_EPC(&s) || s.uiStatusFlags & (SOLDIER_VEHICLE | SOLDIER_ROBOT)) return false;
	if (!s.face) return false;
	switch (s.bAssignment)
	{
		case IN_TRANSIT:
		case ASSIGNMENT_POW:
		case ASSIGNMENT_DEAD:
			return false;
		default:
			return true;
	}
}


std::vector<GoodbyeLine> GoodbyeLines(std::vector<GoodbyeSpeaker> const& team_in_order)
{
	std::vector<GoodbyeLine> lines;
	for (GoodbyeSpeaker const& s : team_in_order)
	{
		if (IsQualifiedMerc(s.profile, s.merc_type)) lines.push_back({ s.profile, QUOTE_RENEWING_CAUSE_BUDDY_2_ON_TEAM });
	}
	for (GoodbyeSpeaker const& s : team_in_order)
	{
		lines.push_back({ s.profile, QUOTE_END_GAME_COMMENT });
	}
	return lines;
}


std::vector<SOLDIERTYPE*> GoodbyeSpeakers()
{
	std::vector<SOLDIERTYPE*> speakers;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (CanSayGoodbye(*s)) speakers.push_back(s);
	}
	return speakers;
}


void SayGoodbyes()
{
	std::vector<SOLDIERTYPE*> const speakers = GoodbyeSpeakers();
	std::vector<GoodbyeSpeaker> team;
	for (SOLDIERTYPE const* const s : speakers) team.push_back({ s->ubProfile, s->ubWhatKindOfMercAmI });

	// Each profile is on the team only once
	std::map<UINT8, SOLDIERTYPE const*> by_profile;
	for (SOLDIERTYPE const* const s : speakers) by_profile[s->ubProfile] = s;

	std::vector<GoodbyeLine> const lines = GoodbyeLines(team);
	SLOGI("The {} mercs of Unfinished Business say {} goodbyes", speakers.size(), lines.size());
	g_goodbyes_underway = true;
	for (GoodbyeLine const& l : lines)
	{
		// What TacticalCharacterDialogue turns down, such as a gassed merc,
		// is left out; the end goes on anyway
		TacticalCharacterDialogue(by_profile.at(l.profile), l.quote);
	}

	// MULTIPURPOSE_SPECIAL_EVENT_TEAM_MEMBERS_DONE_TALKING of the original
	DialogueEvent::Add(new DialogueEventCallback<OnGoodbyesDone>());
}


void OnGoodbyesDone()
{
	++g_goodbyes_done;
	g_goodbyes_underway = false;
	SLOGI("The goodbyes of Unfinished Business are over");
	guiPendingOverrideEvent = LU_ENDUILOCK;
	HandleTacticalUI();
	if (IsLaptopBroken())
	{
		// Only here: the credits after the laptop at the end are the usual ones
		NoteLaptopBrokenAtEnd();
		FadeOutToUBCredits();
	}
	else
	{
		FadeOutToUBEndLaptop();
	}
}


MailText EndGameMail(bool const miguel_alive, bool const manuel_alive, bool const manuel_hired)
{
	// In the order of the original
	if (!miguel_alive && !manuel_hired) return MAIL_CONGRATS;
	if (miguel_alive && !manuel_hired) return MAIL_CONGRATS_MIGUEL_SICK;
	if (miguel_alive && !manuel_alive) return MAIL_CONGRATS_MIGUEL_MANUEL_DEAD;
	if (miguel_alive) return MAIL_CONGRATS_MIGUEL_MANUEL_ALIVE;
	if (!manuel_alive) return MAIL_CONGRATS_MANUEL_DEAD;
	return MAIL_CONGRATS_MANUEL_ALIVE;
}


void AddEndGameMail()
{
	// Without the import of a saved game Miguel is always alive
	bool const miguel_alive = !gubFact[FACT_PLAYER_IMPORTED_SAVE_MIGUEL_DEAD];
	MERCPROFILESTRUCT const& manuel = GetProfile(MANUEL);
	bool const manuel_alive = manuel.bMercStatus != MERC_IS_DEAD;
	bool const manuel_hired = manuel.ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED;
	MailText const mail = EndGameMail(miguel_alive, manuel_alive, manuel_hired);
	SLOGI("Enrico congratulates by mail {} (Miguel {}, Manuel {}, {})", mail.offset,
		miguel_alive ? "alive" : "dead", manuel_alive ? "alive" : "dead", manuel_hired ? "hired" : "never hired");
	AddEmail(mail.offset, mail.length, MAIL_ENRICO, GetWorldTotalMin());
}


bool AreGoodbyesUnderway()
{
	// Not in a game loaded or started anew during the goodbyes, which
	// empties the dialogue queue before OnGoodbyesDone() comes
	return g_goodbyes_underway && IsEndingUnderway() && gWorldSector == FINAL_SECTOR;
}


int GoodbyesDone()
{
	return g_goodbyes_done;
}


void NoteLaptopBrokenAtEnd()
{
	g_no_laptop_credits = true;
}


bool TakeNoLaptopCredits()
{
	bool const no_laptop = g_no_laptop_credits;
	g_no_laptop_credits = false;
	return no_laptop;
}


void ResetEnding()
{
	ForgetEndingWait();
	g_goodbyes_underway = false;
	g_no_laptop_credits = false;
}

}
