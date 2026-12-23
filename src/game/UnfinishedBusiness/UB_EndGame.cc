#include "UB_EndGame.h"

#include "Assignments.h"
#include "Dialogue_Control.h"
#include "End_Game.h"
#include "Handle_UI.h"
#include "Logger.h"
#include "Overhead.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "StrategicMap.h"
#include "UB_MainQuest.h"
#include "UB_Mercs.h"

#include <map>


namespace
{

int g_goodbyes_done = 0;
bool g_goodbyes_underway = false;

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
	FadeOutToUBCredits();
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

}
