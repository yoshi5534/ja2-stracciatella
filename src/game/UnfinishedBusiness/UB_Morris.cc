#include "UB_Morris.h"

#include "AI.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "Interface_Dialogue.h"
#include "JAScreens.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "NPC.h"
#include "Overhead.h"
#include "Random.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Tactical_Save.h"
#include "UB_Dialogue.h"
#include "UB_Mercs.h"
#include "WorldMan.h"

#include <algorithm>
#include <vector>

namespace
{

char const SAY_HI_KEY[]    = "ub.morris.say_hi";
char const HURT_KEY[]      = "ub.morris.hurt";
char const NOTE_MERC_KEY[] = "ub.morris.note_merc";

/** Morris' record that turns him hostile once the mercs have answered him */
constexpr UINT8 MORRIS_HOSTILE_RECORD = 2;
/** Morris' record with which he threatens a merc he has hurt. The data say
 * it once. */
constexpr UINT8 MORRIS_HURT_RECORD = 6;

/** When a merc asks once more for the note, in seconds of the game: sooner
 * in turn-based combat, as in the original */
constexpr UINT32 ASK_AGAIN_DELAY = 10;
constexpr UINT32 ASK_AGAIN_DELAY_IN_COMBAT = 3;
/** When the note is read out or shown, in seconds */
constexpr UINT32 NOTE_DELAY = 1;


bool SaysHi()
{
	return g_gameStates.HasKey(SAY_HI_KEY) && g_gameStates.Get<bool>(SAY_HI_KEY);
}


UINT8 ProfileOf(char const* const key)
{
	if (!g_gameStates.HasKey(key)) return NO_PROFILE;
	int32_t const p = g_gameStates.Get<int32_t>(key);
	return 0 <= p && p < NO_PROFILE ? static_cast<UINT8>(p) : NO_PROFILE;
}


void SetProfileOf(char const* const key, UINT8 const profile)
{
	g_gameStates.Set(key, static_cast<int32_t>(profile));
}


/** The mercs with the quotes of Unfinished Business in the sector who can
 * say something: a line for a merc without a face never plays, and keeps
 * the dialogue queue from ending. */
std::vector<SOLDIERTYPE*> Speakers()
{
	std::vector<SOLDIERTYPE*> mercs = UB::QualifiedMercsInSector();
	std::erase_if(mercs, [](SOLDIERTYPE const* s) { return !s->face; });
	return mercs;
}


SOLDIERTYPE* RandomSpeaker()
{
	std::vector<SOLDIERTYPE*> const mercs = Speakers();
	if (mercs.empty()) return nullptr;
	return mercs[Random(static_cast<UINT32>(mercs.size()))];
}


/** Morris alive in the loaded sector */
SOLDIERTYPE* LivingMorris()
{
	SOLDIERTYPE* const s = FindSoldierByProfileID(UB::MORRIS_PROFILE);
	return s && s->bInSector && s->bLife >= OKLIFE ? s : nullptr;
}


void NoteShown(MessageBoxReturnValue)
{
	UB::OnMorrisNoteRead();
}

}


namespace UB
{

NoteStep NoteStepOnTaking(MorrisNote const note, bool const taker_qualified, bool const qualified_in_sector)
{
	if (note == MorrisNote::NewMerc || note == MorrisNote::Finished) return NoteStep::Nothing;
	if (taker_qualified) return NoteStep::NewMercReads;
	if (qualified_in_sector) return note == MorrisNote::OldMercSaidQuote ? NoteStep::Nothing : NoteStep::AskForNewMerc;
	return NoteStep::ShowNote;
}


void OnMorrisNoteTaken(SOLDIERTYPE const& taker)
{
	MainQuestState state = LoadMainQuestState();
	SOLDIERTYPE* const speaker = RandomSpeaker();
	UINT32 const now = GetWorldTotalSeconds();
	switch (NoteStepOnTaking(state.note, IsQualifiedMerc(taker), speaker != nullptr))
	{
		case NoteStep::Nothing:
			return;

		case NoteStep::NewMercReads:
			state.note = MorrisNote::NewMerc;
			DelayedMercQuote(taker.ubProfile, DQ_NEW_MERC_SAY_NOTE_QUOTES, now + NOTE_DELAY);
			break;

		case NoteStep::AskForNewMerc:
		{
			state.note = MorrisNote::OldMercSaidQuote;
			TacticalCharacterDialogue(speaker, QUOTE_RENEWING_CAUSE_BUDDY_1_ON_TEAM);
			// Fixed: the original kept the number of the soldier where it
			// later looked for a profile
			SetProfileOf(NOTE_MERC_KEY, speaker->ubProfile);
			bool const in_combat = gTacticalStatus.uiFlags & INCOMBAT;
			DelayedMercQuote(NO_PROFILE, DQ_MORRIS_NOTE_NEW_MERC_DELAY, now + (in_combat ? ASK_AGAIN_DELAY_IN_COMBAT : ASK_AGAIN_DELAY));
			break;
		}

		case NoteStep::ShowNote:
			state.note = MorrisNote::Finished;
			DelayedMercQuote(taker.ubProfile, DQ_MORRIS_NOTE_DISPLAY_NOTE_1, now + NOTE_DELAY);
			break;
	}
	SaveMainQuestState(state);
}


void SayNoteQuotes(UINT8 const profile)
{
	// HandleNewMercSayingContentsOfMorrisNote of the original
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(profile);
	if (!s || !s->bInSector || !s->face || s->bLife < OKLIFE)
	{
		// Nobody can read it out, as in a game saved before, or he has left
		// L15-3 meanwhile: the panel opens, now or on entering L15-3
		OnMorrisNoteRead();
		return;
	}
	TacticalCharacterDialogue(s, QUOTE_MERC_LEAVING_ALSUCO_SOON);
	TacticalCharacterDialogue(s, QUOTE_MERC_GONE_UP_IN_PRICE);
	// Once he has read it out
	DialogueEvent::Add(new DialogueEventCallback<OnMorrisNoteRead>());
}


void AskForNoteAgain()
{
	// HandleCommanderMorrisNewMercWantsNoteDelayedSpeech of the original
	MorrisNote const note = LoadMainQuestState().note;
	if (note == MorrisNote::NewMerc || note == MorrisNote::Finished) return;

	std::vector<SOLDIERTYPE*> const speakers = Speakers();
	UINT8 const asked = ProfileOf(NOTE_MERC_KEY);
	auto const i = std::find_if(speakers.begin(), speakers.end(), [=](SOLDIERTYPE const* s) { return s->ubProfile == asked; });
	SOLDIERTYPE* const speaker = i != speakers.end() ? *i : RandomSpeaker();
	if (!speaker) return;
	SetProfileOf(NOTE_MERC_KEY, speaker->ubProfile);
	TacticalCharacterDialogue(speaker, QUOTE_RENEWING_CAUSE_BUDDY_1_ON_TEAM);
}


void ShowMorrisNote()
{
	// One message of our own instead of the two of the original (plan
	// decision 3 of stage 3c)
	DoScreenIndependantMessageBox(*GCM->getNewString(NS_MORRIS_NOTE), MSG_BOX_FLAG_OK, NoteShown);
	// Without a message, as when another one is open, the panel opens at once
	if (gMsgBox.ExitCallback != NoteShown) OnMorrisNoteRead();
}


void OnMercSeesMorris(SOLDIERTYPE const& seer)
{
	if (seer.usQuoteSaidExtFlags & SOLDIER_QUOTE_SAID_EXT_MORRIS) return;
	if (GetProfile(MORRIS_PROFILE).ubMiscFlags2 & PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE) return;
	if (QualifiedMercsInSector().empty()) return;
	g_gameStates.Set(SAY_HI_KEY, true);
}


void HandleMorrisHi()
{
	if (!SaysHi() || guiCurrentScreen != GAME_SCREEN) return;
	SOLDIERTYPE* const morris = LivingMorris();
	if (!morris)
	{
		// He has died or the squad has left him: no stale key in the save.
		// Seeing him again sets it again, unless he has greeted already.
		g_gameStates.Set(SAY_HI_KEY, false);
		return;
	}

	MERCPROFILESTRUCT& profile = GetProfile(MORRIS_PROFILE);
	if (!(profile.ubMiscFlags2 & PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE))
	{
		// He greets the nearest merc. His scripts have no record for this
		// approach, so he says his quote 0.
		GridNo const gridno = ClosestPC(morris, nullptr);
		if (gridno == NOWHERE) return;
		SOLDIERTYPE* const merc = WhoIsThere2(gridno, 0);
		if (!merc) return;
		InitiateConversation(morris, merc, NPC_INITIAL_QUOTE);
		profile.ubMiscFlags2 |= PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE;
		return;
	}

	// Not while the talk menu is open, as the original may
	if (gfInTalkPanel || gTacticalStatus.uiFlags & ENGAGED_IN_CONV) return;
	for (SOLDIERTYPE* const s : Speakers())
	{
		TacticalCharacterDialogue(s, QUOTE_JOINING_CAUSE_LEARNED_TO_LIKE_BUDDY_ON_TEAM);
		s->usQuoteSaidExtFlags |= SOLDIER_QUOTE_SAID_EXT_MORRIS;
	}
	TriggerNPCRecord(MORRIS_PROFILE, MORRIS_HOSTILE_RECORD);
	g_gameStates.Set(SAY_HI_KEY, false);
}


void OnSoldierHurtBy(SOLDIERTYPE const& victim, SOLDIERTYPE const& attacker)
{
	if (attacker.ubProfile != MORRIS_PROFILE || victim.bTeam != OUR_TEAM || victim.ubProfile == NO_PROFILE) return;
	if (victim.bLife > 0)
	{
		SetProfileOf(HURT_KEY, victim.ubProfile);
	}
	else if (ProfileOf(HURT_KEY) == victim.ubProfile)
	{
		// He has killed the merc he would have threatened
		SetProfileOf(HURT_KEY, NO_PROFILE);
	}
}


void OnMorrisTurn()
{
	if (ProfileOf(HURT_KEY) == NO_PROFILE) return;
	// Fixed: the original never forgets whom he has hurt and checks a flag
	// it never sets. The record is said once anyway.
	SetProfileOf(HURT_KEY, NO_PROFILE);
	TriggerNPCRecord(MORRIS_PROFILE, MORRIS_HURT_RECORD);
}


void OnMorrisDied()
{
	if (SOLDIERTYPE* const s = RandomSpeaker()) TacticalCharacterDialogue(s, QUOTE_LEARNED_TO_HATE_MERC_1_ON_TEAM_WONT_RENEW);
}


void NoteMorrisOfOldSave()
{
	MERCPROFILESTRUCT& morris = GetProfile(MORRIS_PROFILE);
	if (morris.bMercStatus == MERC_IS_DEAD || GetSectorFlagStatus(MISSILE_SECTOR, SF_HAS_ENTERED_TACTICAL) ||
		LoadMainQuestState().note != MorrisNote::NotPickedUp)
	{
		morris.ubMiscFlags2 |= PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE;
	}
}

}
