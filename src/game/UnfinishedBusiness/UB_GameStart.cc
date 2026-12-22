#include "UB_GameStart.h"

#include "Animation_Control.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "GameScreen.h"
#include "Handle_UI.h"
#include "Interface.h"
#include "Interface_Dialogue.h"
#include "Logger.h"
#include "Map_Information.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "NPC.h"
#include "Overhead.h"
#include "Player_Command.h"
#include "Quests.h"
#include "Random.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Soldier_Profile.h"
#include "Sound_Control.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Strategic_Turns.h"
#include "Timer_Control.h"
#include "UB_Dialogue.h"
#include "UB_Mercs.h"

#include <algorithm>
#include <map>
#include <optional>

INT16 UB::PickCrashGridNo(std::vector<INT16> const& taken)
{
	for (INT16 const gridNo : CRASH_SITE_GRIDNOS)
	{
		if (std::find(taken.begin(), taken.end(), gridNo) == taken.end()) return gridNo;
	}
	return CRASH_SITE_SPARE_GRIDNO;
}

void UB::PlaceAtCrashSite(SOLDIERTYPE& s)
{
	// The mercs themselves know which tiles are taken. Nothing else has to be
	// saved when the player saves and loads between hiring and arrival.
	std::vector<INT16> taken;
	CFOR_EACH_IN_TEAM(other, OUR_TEAM)
	{
		if (other == &s || other->ubStrategicInsertionCode != INSERTION_CODE_GRIDNO) continue;
		taken.push_back(static_cast<INT16>(other->usStrategicInsertionData));
	}
	s.ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
	s.usStrategicInsertionData = PickCrashGridNo(taken);
}

std::vector<UINT32> UB::PickGetUpDelays(size_t const mercs)
{
	// GetInitialHeliRandomTime() of the original draws until it hits a delay
	// not taken yet, and gives up after 1000 tries. Here it doesn't try once
	// all of them are taken.
	std::vector<UINT32> const squad(GET_UP_DELAYS, GET_UP_DELAYS + NUM_SQUAD_GET_UP_DELAYS);
	std::vector<UINT32> delays = InRandomOrder(squad);
	if (mercs <= delays.size())
	{
		delays.resize(mercs);
		return delays;
	}
	while (delays.size() < mercs) delays.push_back(1000 + Random(2000));
	return delays;
}


namespace
{

using CrashScene = std::map<ST::string, int32_t>;

/** The game clock at the last frame of the scene. Not saved: after loading,
 * the scene goes on from the first frame. */
std::optional<UINT32> g_last_frame;

/** Has the scene locked the interface? Not saved: a game loaded in the
 * middle of the scene ends a lock that the scene of the game before had
 * left, and locks again if it has the scene itself. */
bool g_locked = false;

/** Is the message about the antenna open? A message box can't be saved. */
bool g_transmitter_message_open = false;

/** The clock of the program since when nothing of Jerry's talk has been
 * going on. Not saved: loading ends the talk. */
std::optional<UINT32> g_talk_idle_since;


void Lock()
{
	guiPendingOverrideEvent = LU_BEGINUILOCK;
	g_locked = true;
}


void Unlock()
{
	if (!g_locked) return;
	g_locked = false;
	// In the enemy's turn the turn of the squad ends the lock
	if (gTacticalStatus.ubCurrentTeam == OUR_TEAM) guiPendingOverrideEvent = LU_ENDUILOCK;
}


CrashScene LoadCrashScene()
{
	if (!g_gameStates.HasKey(UB::CRASH_SCENE_KEY)) return {};
	return g_gameStates.GetMap<int32_t>(UB::CRASH_SCENE_KEY);
}


ST::string KeyOf(UINT8 const profile)
{
	return ST::string::from_uint(static_cast<unsigned>(profile));
}


/** The merc, or Jerry */
SOLDIERTYPE* SoldierOf(ST::string const& key)
{
	return FindSoldierByProfileID(static_cast<ProfileID>(key.to_uint()));
}


/** Can the merc still get up as the scene has it? A merc who has left, died
 * or is dying from the wounds of a battle is left to the ordinary rules. */
bool TakesPartInScene(SOLDIERTYPE const* const s)
{
	return s && s->bInSector && s->bLife >= OKLIFE && s->sSector == UB::CRASH_SITE_SECTOR;
}


bool IsLying(SOLDIERTYPE const& s)
{
	return s.bCollapsed && (s.usAnimState == STAND_FALLFORWARD_STOP || s.usAnimState == FALLBACKHIT_STOP);
}


void LieDown(SOLDIERTYPE& s)
{
	// On the back or on the stomach
	EVENT_InitNewSoldierAnim(&s, Random(100) < 50 ? STAND_FALLFORWARD_STOP : FALLBACKHIT_STOP, 1, TRUE);
	s.bCollapsed = TRUE;
}


void GetUp(SOLDIERTYPE& s)
{
	s.bCollapsed = FALSE;
	ChangeSoldierStance(&s, ANIM_STAND);
}


/** Up at the end of the scene. Jerry lands on the antenna of the laptop. */
void GetUpAfterCrash(SOLDIERTYPE& s)
{
	GetUp(s);
	if (s.ubProfile == UB::JERRY) PlayJA2SampleFromFile(UB::ANTENNA_SOUND, HIGHVOLUME, 1, MIDDLEPAN);
}


/** The merc no longer takes part in the scene. A merc who is fit but has
 * left the sector doesn't stay collapsed; a dying one is left to the
 * ordinary rules. */
void DropFromScene(SOLDIERTYPE* const s)
{
	if (!s || s->bLife < OKLIFE) return;
	if (s->bInSector)
	{
		GetUp(*s);
	}
	else
	{
		s->bCollapsed = FALSE;
	}
}


/** Everybody is up: the interface is free, and a little later the player
 * learns that Jerry has broken the antenna (DelayedMercQuote(JERRY, 0xffff,
 * 4) in Dialogue Control.c, active in the game as shipped). What the mercs
 * think of who else has arrived comes at the end of Jerry's talk. */
void EndCrashScene()
{
	SLOGI("Everybody has got up after the crash");
	g_last_frame.reset();
	Unlock();
	UB::SetJerryTalk(UB::JerryTalk::Waiting);
	UB::DelayedMercQuote(UB::JERRY, UB::DQ_JERRY_BROKE_TRANSMITTER, GetWorldTotalSeconds() + UB::TRANSMITTER_MESSAGE_DELAY);
}


/** Stores the scene, and ends it when the last merc is up */
void StoreCrashScene(CrashScene&& scene)
{
	bool const was_running = UB::IsCrashSceneRunning();
	bool const running = !scene.empty();
	g_gameStates.SetMap(UB::CRASH_SCENE_KEY, std::move(scene));
	if (was_running && !running) EndCrashScene();
}


/** The merc has said why on the way up, now the merc stands. The original
 * gets the merc up in the same way, through the queue of the dialogue
 * (DIALOGUE_SPECIAL_EVENT_MULTIPURPOSE in Dialogue Control.c). */
class DialogueEventGetUpAfterCrash : public CharacterDialogueEvent
{
	public:
		DialogueEventGetUpAfterCrash(SOLDIERTYPE& s) : CharacterDialogueEvent(s), profile_(s.ubProfile) {}

		bool Execute() override
		{
			if (!MayExecute()) return true;

			// Not in a game loaded since then
			CrashScene scene = LoadCrashScene();
			auto const it = scene.find(KeyOf(profile_));
			if (it == scene.end() || it->second != UB::GETTING_UP || soldier_.ubProfile != profile_) return false;

			scene.erase(it);
			if (TakesPartInScene(&soldier_)) GetUpAfterCrash(soldier_);
			StoreCrashScene(std::move(scene));
			return false;
		}

	private:
		UINT8 const profile_;
};


/** The time is up for the merc: say why, then get up */
void BeginToGetUp(SOLDIERTYPE& s)
{
	// Gaston, Stogie and the player's own characters have a quote for it.
	// Fixed: the original also asks Jerry for it, whose kind of merc reads
	// as a player's own character, but he has no such quote.
	if (s.bTeam == OUR_TEAM && UB::IsQualifiedInitialHire(s.ubProfile, s.ubWhatKindOfMercAmI))
	{
		TacticalCharacterDialogue(&s, QUOTE_REPUTATION_REFUSAL);
	}
	else
	{
		DoMercBattleSound(&s, BATTLE_SOUND_CURSE1);
	}
	DialogueEvent::Add(new DialogueEventGetUpAfterCrash(s));
}


/** A merc of the squad in the loaded sector who is awake, at random.
 * RandomSoldierIdForAnyMercInSector of the original, which draws from an
 * empty list when everybody there is unconscious. */
SOLDIERTYPE* RandomMercInSector()
{
	std::vector<SOLDIERTYPE*> mercs;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!s->bInSector || s->bLife < CONSCIOUSNESS) continue;
		if (s->uiStatusFlags & SOLDIER_VEHICLE || AM_A_ROBOT(s)) continue;
		mercs.push_back(s);
	}
	if (mercs.empty()) return nullptr;
	return mercs[Random(static_cast<UINT32>(mercs.size()))];
}


/** Is the squad with Jerry at the crash site, so that the message about the
 * antenna and his talk belong where they come? */
bool IsSquadWithJerry()
{
	if (!gfWorldLoaded || gWorldSector != UB::CRASH_SITE_SECTOR) return false;
	SOLDIERTYPE const* const jerry = FindSoldierByProfileID(UB::JERRY);
	return jerry && jerry->bInSector && jerry->bLife >= OKLIFE;
}


/** The squad is not with Jerry when the message is due, such as when the
 * player went to the map at once and left H7: what the crash has changed
 * stays, but nobody is told about the antenna, and nobody talks. The
 * original shows the message and the rest of the talk in whatever sector
 * comes next. */
void EndJerrysTalkSilently()
{
	SLOGI("The squad is not with Jerry at the crash site, his talk about the antenna ends without a word");
	if (gubQuest[QUEST_FIX_LAPTOP] == QUESTNOTSTARTED) StartQuest(QUEST_FIX_LAPTOP, SGPSector(-1, -1));
	UB::SetJerryTalk(UB::JerryTalk::Done);
}


/** The player has read the message: Jerry's record 10 (action 301), as
 * InitJerriesSpeechCallBack of the original */
void TransmitterMessageRead(MessageBoxReturnValue)
{
	g_transmitter_message_open = false;
	UB::SetJerryTalk(UB::JerryTalk::Talking);
	// Without Jerry nobody can talk about him
	if (!FindSoldierByProfileID(UB::JERRY))
	{
		UB::EndJerrysTalk();
		return;
	}
	TriggerNPCRecord(UB::JERRY, 10);
}


/** A merc has heard the antenna break (DisplayJerryBreakingLaptopTransmitterPopup
 * of the original). The original shows its own text in a box at the top of
 * the tactical view, here it is a message of our own, after any talk. */
void ShowTransmitterMessage()
{
	if (g_transmitter_message_open || DialogueActive() || gfInTalkPanel) return;
	if (!IsSquadWithJerry())
	{
		EndJerrysTalkSilently();
		return;
	}
	// Not in the middle of a battle: after it, if the squad is still there
	if (gTacticalStatus.uiFlags & INCOMBAT) return;
	SOLDIERTYPE const* const s = RandomMercInSector();
	if (!s)
	{
		// The original stops here. Nobody is there to talk with Jerry.
		EndJerrysTalkSilently();
		return;
	}
	g_transmitter_message_open = true;
	DoScreenIndependantMessageBox(st_format_printf(*GCM->getNewString(NS_JERRY_BROKE_TRANSMITTER), s->name), MSG_BOX_FLAG_OK, TransmitterMessageRead);
}


/** Jerry's talk runs through his records 10 and 11 and the queue of the
 * dialogue. Should they be cut off on the way, such as by a record that
 * cannot be said or a queue emptied by a battle, nothing would end it, and
 * the mercs would never say what they think of the others. The original has
 * the same gap. So the talk ends when nothing of it has been going on for a
 * while. */
void WatchJerrysTalk()
{
	bool const idle = UB::GetJerryTalk() == UB::JerryTalk::Talking &&
		DialogueQueueIsEmptyAndNobodyIsTalking() && !gfInTalkPanel &&
		!(gTacticalStatus.uiFlags & ENGAGED_IN_CONV);
	if (!idle)
	{
		g_talk_idle_since.reset();
		return;
	}
	UINT32 const now = GetJA2Clock();
	if (!g_talk_idle_since) g_talk_idle_since = now;
	if (now - *g_talk_idle_since < UB::JERRY_TALK_TIMEOUT) return;
	SLOGW("Jerry's talk after the crash was cut off, it ends now");
	g_talk_idle_since.reset();
	UB::EndJerrysTalk();
}

}


void UB::BeginAtCrashSite()
{
	SyncStrategicTurnTimes();
	// Nobody fought for this sector, so it doesn't count as a victory
	SetThisSectorAsPlayerControlled(CRASH_SITE_SECTOR, FALSE);
	// Show the crash site instead of one of the mercs
	gfGameScreenLocateToSoldier = FALSE;
	InternalLocateGridNo(CRASH_SITE_VIEW_GRIDNO, TRUE);
	SetGameTimeCompressionLevel(TIME_COMPRESS_X1);

	// HandleInitialEventsInHeliCrash() of the original: the mercs are hurt,
	// out of breath and have no action points left. The original gives the
	// delays out when the mercs are hired, here they are given out at the
	// landing, to the mercs who have got there.
	std::vector<SOLDIERTYPE*> squad;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->uiStatusFlags & SOLDIER_VEHICLE || !TakesPartInScene(s)) continue;
		squad.push_back(s);
	}
	std::vector<UINT32> const delays = PickGetUpDelays(squad.size());
	CrashScene scene;
	for (size_t i = 0; i < squad.size(); ++i)
	{
		SOLDIERTYPE& s = *squad[i];
		s.bLife         -= static_cast<INT8>(3 + Random(5));
		s.sBreathRed     = static_cast<INT16>((15 + Random(15)) * 100);
		s.bActionPoints  = 0;
		LieDown(s);
		scene[KeyOf(s.ubProfile)] = static_cast<int32_t>(delays[i]);
	}

	// UpdateJerryMiloInInitialSector of the original: Jerry lies there too
	// and gets up last
	SOLDIERTYPE* const jerry = FindSoldierByProfileID(JERRY);
	if (jerry && TakesPartInScene(jerry))
	{
		LieDown(*jerry);
		scene[KeyOf(JERRY)] = static_cast<int32_t>(GET_UP_DELAYS[NUM_SQUAD_GET_UP_DELAYS] + 800 + Random(400));
	}
	// The antenna of the laptop breaks under him, the internet is gone
	StartQuest(QUEST_FIX_LAPTOP, SGPSector(-1, -1));

	g_last_frame.reset();
	StoreCrashScene(std::move(scene));
	if (IsCrashSceneRunning()) Lock();
}


bool UB::IsLyingAfterCrash(SOLDIERTYPE const& s)
{
	if (!g_gameStates.HasKey(CRASH_SCENE_KEY)) return false;
	return LoadCrashScene().count(KeyOf(s.ubProfile)) != 0;
}


bool UB::IsCrashSceneRunning()
{
	return g_gameStates.HasKey(CRASH_SCENE_KEY) && !LoadCrashScene().empty();
}


void UB::HandleCrashScene()
{
	if (GetJerryTalk() == JerryTalk::Message) ShowTransmitterMessage();
	WatchJerrysTalk();
	if (!IsCrashSceneRunning()) return;

	// The original counts real time, and stops the clock of each merc while
	// somebody talks. The game clock stands still while the game is paused.
	UINT32 const now = GetJA2Clock();
	UINT32 const elapsed = g_last_frame && now >= *g_last_frame ? std::min(now - *g_last_frame, 1000U) : 0;
	g_last_frame = now;
	bool const talking = DialogueActive();
	// The queue may have been emptied before the merc got up, such as when a
	// battle begins
	bool const queue_empty = DialogueQueueIsEmptyAndNobodyIsTalking();

	CrashScene scene = LoadCrashScene();
	for (auto it = scene.begin(); it != scene.end();)
	{
		SOLDIERTYPE* const s = SoldierOf(it->first);
		if (!TakesPartInScene(s))
		{
			DropFromScene(s);
			it = scene.erase(it);
			continue;
		}
		if (it->second == GETTING_UP && queue_empty)
		{
			GetUpAfterCrash(*s);
			it = scene.erase(it);
			continue;
		}
		if (it->second != GETTING_UP && !talking)
		{
			it->second -= static_cast<int32_t>(elapsed);
			if (it->second <= 0)
			{
				it->second = GETTING_UP;
				BeginToGetUp(*s);
			}
		}
		++it;
	}
	StoreCrashScene(std::move(scene));

	// The explosion queue and the turns of the teams end the lock, it stays
	if (IsCrashSceneRunning() && (!gfDisableRegionActive || guiPendingOverrideEvent == LU_ENDUILOCK))
	{
		Lock();
	}
}


void UB::ResumeCrashSceneAfterLoad()
{
	g_last_frame.reset();
	g_transmitter_message_open = false;
	g_talk_idle_since.reset();
	// The rest of the talk is not in the save, its end comes at once
	if (GetJerryTalk() == JerryTalk::Talking) EndJerrysTalk();
	if (GetJerryTalk() == JerryTalk::Message && !IsSquadWithJerry()) EndJerrysTalkSilently();
	if (!IsCrashSceneRunning())
	{
		Unlock();
		return;
	}

	CrashScene scene = LoadCrashScene();
	for (auto it = scene.begin(); it != scene.end();)
	{
		SOLDIERTYPE* const s = SoldierOf(it->first);
		if (!TakesPartInScene(s))
		{
			DropFromScene(s);
			it = scene.erase(it);
			continue;
		}
		if (it->second == GETTING_UP)
		{
			// What the merc was saying is not in the save
			GetUpAfterCrash(*s);
			it = scene.erase(it);
			continue;
		}
		if (!IsLying(*s)) LieDown(*s);
		++it;
	}
	StoreCrashScene(std::move(scene));
	if (IsCrashSceneRunning()) Lock();
}


void UB::PlaceJerryAtCrashSite()
{
	MERCPROFILESTRUCT& p = GetProfile(JERRY);
	p.sSector                  = CRASH_SITE_SECTOR;
	p.sGridNo                  = JERRY_GRIDNO;
	p.fUseProfileInsertionInfo = TRUE;
	p.ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
	p.usStrategicInsertionData = JERRY_GRIDNO;
}


void UB::InitNewGameState()
{
	g_gameStates.Set(STATE_VERSION_KEY, STATE_VERSION);
}


UB::JerryTalk UB::GetJerryTalk()
{
	if (!g_gameStates.HasKey(JERRY_TALK_KEY)) return JerryTalk::None;
	return static_cast<JerryTalk>(g_gameStates.Get<int32_t>(JERRY_TALK_KEY));
}


void UB::SetJerryTalk(JerryTalk const talk)
{
	g_gameStates.Set(JERRY_TALK_KEY, static_cast<int32_t>(talk));
}


bool UB::IsJerryTalkPending()
{
	JerryTalk const talk = GetJerryTalk();
	return talk != JerryTalk::None && talk != JerryTalk::Done;
}


void UB::JerryBrokeTransmitter()
{
	if (GetJerryTalk() != JerryTalk::Waiting) return;
	if (!IsSquadWithJerry())
	{
		EndJerrysTalkSilently();
		return;
	}
	SetJerryTalk(JerryTalk::Message);
}
