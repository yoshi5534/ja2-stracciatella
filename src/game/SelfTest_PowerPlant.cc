#include "SelfTest_PowerPlant.h"
#include "SelfTest_Dealers.h"
#include "SelfTest_Game.h"
#include "SelfTest_Helpers.h"
#include "SelfTest_Sectors.h"
#include "SelfTest_World.h"

#include "Action_Items.h"
#include "Animation_Control.h"
#include "Campaign_Types.h"
#include "Dialogue_Control.h"
#include "Exit_Grids.h"
#include "Explosion_Control.h"
#include "Faces.h"
#include "Facts.h"
#include "GameScreen.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "GameLoop.h"
#include "Item_Types.h"
#include "Logger.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Overhead.h"
#include "Queen_Command.h"
#include "Render_Fun.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include "SaveLoadGameStates.h"
#include "Soldier_Add.h"
#include "Soldier_Ani.h"
#include "Soldier_Profile.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Init_List.h"
#include "Soldier_Tile.h"
#include "Sound_Control.h"
#include "Squads.h"
#include "Structure.h"
#include "Structure_Wrap.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "TileDat.h"
#include "TileDef.h"
#include "Timer_Control.h"
#include "UB_MainQuest.h"
#include "UB_Mercs.h"
#include "UB_Quotes.h"
#include "UB_StrategicAI.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"
#include "World_Items.h"

#include <string_theory/format>

#include <algorithm>
#include <iterator>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace SelfTest;

namespace
{

/** Frames until the mercs have said what they have to say */
constexpr int MAX_FRAMES_TALKING = 600;
/** Frames until the shocked merc has recovered */
constexpr int MAX_FRAMES_SHOCKED = 300;
/** Frames until a merc has walked to the exit and left */
constexpr int MAX_FRAMES_PASSING = 600;


/** The subtype of the fan structure on its tile, 0 for none */
UINT16 FanSubIndex()
{
	for (LEVELNODE const* n = gpWorldLevelData[UB::FAN_GRIDNO].pStructHead; n; n = n->pNext)
	{
		if (n->usIndex < NUMBEROFTILES && GetTileType(n->usIndex) == FIFTHOSTRUCT)
		{
			return GetTypeSubIndexFromTileIndex(FIFTHOSTRUCT, n->usIndex);
		}
	}
	return 0;
}


/** The fan runs and there is no way through it. */
void CheckFanRuns(ST::string const& when)
{
	Check(FanSubIndex() == UB::FAN_RUNNING_SUBINDEX, ST::format("the running fan is on tile {} {}, not subtype {}",
		UB::FAN_GRIDNO, when, FanSubIndex()));
	Check(!ExitGridAtGridNo(UB::FAN_EXIT_GRIDNO), ST::format("there is no exit on tile {} {}", UB::FAN_EXIT_GRIDNO, when));
	Check(UB::LoadMainQuestState().fan == UB::FanState::Running, ST::format("the fan runs {}", when));
}


/** The fan stands still and opens the way to the tunnel. */
void CheckFanStopped(ST::string const& when)
{
	Check(FanSubIndex() == UB::FAN_STOPPED_SUBINDEX, ST::format("the stopped fan is on tile {} {}, not subtype {}",
		UB::FAN_GRIDNO, when, FanSubIndex()));
	EXITGRID exit;
	Check(GetExitGrid(UB::FAN_EXIT_GRIDNO, &exit), ST::format("there is an exit on tile {} {}", UB::FAN_EXIT_GRIDNO, when));
	Check(exit.ubGotoSector == UB::TUNNEL_SECTOR && exit.usGridNo == UB::TUNNEL_ARRIVAL_GRIDNO,
		ST::format("the exit leads to J14-1 tile {} {}, not to {} tile {}",
		UB::TUNNEL_ARRIVAL_GRIDNO, when, exit.ubGotoSector.AsLongString(), exit.usGridNo));
	Check(CheckFact(FACT_FAN_STOPPPED, 0), ST::format("fact 422 is set {}", when));
	UB::MainQuestState const state = UB::LoadMainQuestState();
	Check(state.fan == UB::FanState::Stopped && state.fan_was_stopped, ST::format("the fan is stopped {}", when));
}


/** The enemy who started on the tile and is still alive, or nullptr */
SOLDIERTYPE* GuardFrom(GridNo const start)
{
	CFOR_EACH_SOLDIERINITNODE(n)
	{
		if (n->pBasicPlacement->usStartingGridNo != start || !n->pSoldier) continue;
		if (n->pSoldier->bLife >= OKLIFE) return n->pSoldier;
	}
	return nullptr;
}


int CountGuards()
{
	return std::count_if(std::begin(UB::FAN_GUARD_GRIDNOS), std::end(UB::FAN_GUARD_GRIDNOS),
		[](GridNo const g) { return GuardFrom(g) != nullptr; });
}


bool IsGuard(SOLDIERTYPE const& s)
{
	return std::any_of(std::begin(UB::FAN_GUARD_GRIDNOS), std::end(UB::FAN_GUARD_GRIDNOS),
		[&](GridNo const g) { return GuardFrom(g) == &s; });
}


/** The soldier dies the way the game lets everybody die who has no life left. */
void Kill(SOLDIERTYPE& s)
{
	s.bLife = 0;
	BOOLEAN made_corpse;
	HandleSoldierDeath(&s, &made_corpse);
	Check(s.uiStatusFlags & SOLDIER_DEAD, ST::format("{} is dead", s.name));
}


/** An enemy on the map who is not one of the four marked ones */
SOLDIERTYPE* OtherEnemy()
{
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE && !IsGuard(*s)) return s;
	}
	return nullptr;
}


/** Kill a marked enemy, if there is one left */
bool KillGuard()
{
	for (GridNo const g : UB::FAN_GUARD_GRIDNOS)
	{
		if (SOLDIERTYPE* const s = GuardFrom(g))
		{
			Kill(*s);
			return true;
		}
	}
	return false;
}


void EnterCombat()
{
	EnterCombatMode(OUR_TEAM);
	Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle is turn-based");
}


/** All teams have had their turn, the next one begins. The enemies know about
 * the squad and the squad has seen them, otherwise the battle would end. */
void EndTurn()
{
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE) s->bAlertStatus = STATUS_BLACK;
	}
	gTacticalStatus.bConsNumTurnsNotSeen = 0;
	BeginTeamTurn(LAST_TEAM + 1);
}


/** The enemies die one after the other, until the fan stops. While more than
 * 2 marked enemies are alive, the deaths of other enemies don't stop it. */
void StopFanByKilling()
{
	CheckFanRuns("before the battle");
	while (CountGuards() > 2)
	{
		SOLDIERTYPE* const other = OtherEnemy();
		Check(other != nullptr, "there are other enemies");
		Kill(*other);
		CheckFanRuns(ST::format("after the death of an enemy who is not marked, while {} marked enemies are alive", CountGuards()));
		Check(KillGuard(), "a marked enemy is alive");
	}
	if (UB::LoadMainQuestState().fan == UB::FanState::Running)
	{
		// At most 2 marked enemies were alive from the start, any death stops the fan
		SOLDIERTYPE* const other = OtherEnemy();
		if (other) Kill(*other); else Check(KillGuard(), "an enemy is alive");
	}
	CheckFanStopped(ST::format("when {} marked enemies are alive", CountGuards()));
}


/** The fan never stops again. */
void CheckFanStopsNoMore(ST::string const& when)
{
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) EnterCombat();
	while (KillGuard()) CheckFanRuns(ST::format("{} when {} marked enemies are alive", when, CountGuards()));
	if (SOLDIERTYPE* const other = OtherEnemy()) Kill(*other);
	CheckFanRuns(when);
}


/** The mercs of the squad on the map, other than the first one */
SOLDIERTYPE& OtherMerc(int const n)
{
	int i = 0;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && s->bLife >= OKLIFE && s != &FirstMerc() && i++ == n) return *s;
	}
	throw std::runtime_error("expected: more mercs on the map");
}


/** The merc goes through the stopped fan alone, the way the player sends him:
 * he walks onto the exit in the fan and changes the sector once he is there. */
void SendThroughFan(SOLDIERTYPE& s)
{
	// Next to the fan, where the player clicks on the exit
	Check(TeleportSoldier(s, UB::FAN_EXIT_GRIDNO + WORLD_COLS, false), ST::format("{} can go to the fan", s.name));
	SelectSoldier(&s, SELSOLDIER_FORCE_RESELECT);
	JumpIntoAdjacentSector(255, JUMP_SINGLE_NO_LOAD, UB::FAN_EXIT_GRIDNO);
	Check(gubWaitingForAllMercsToExitCode == WAIT_FOR_MERCS_TO_WALK_TO_GRIDNO, ST::format("{} walks to the exit", s.name));
}


/** He has arrived in the tunnel where the exit leads, not stuck somewhere. */
void CheckThroughFan(SOLDIERTYPE const& s)
{
	Check(!s.bInSector, ST::format("{} has left J13", s.name));
	Check(s.sSector == UB::TUNNEL_SECTOR, ST::format("{} is in J14-1, not in {}", s.name, s.sSector.AsLongString()));
	Check(s.ubStrategicInsertionCode == INSERTION_CODE_GRIDNO && s.usStrategicInsertionData == UB::TUNNEL_ARRIVAL_GRIDNO,
		ST::format("{} arrives on tile {}, not {}", s.name, UB::TUNNEL_ARRIVAL_GRIDNO, s.usStrategicInsertionData));
}


/** A cuttable fence next to a tile where a merc can stand */
GridNo FindFence(GridNo& stand, UINT8& direction)
{
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		if (!IsCuttableWireFenceAtGridNo(g)) continue;
		for (UINT8 d = 0; d != NUM_WORLD_DIRECTIONS; d += 2)
		{
			GridNo const next = NewGridNo(g, DirectionInc(OppositeDirection(d)));
			if (next == g || !IsLocationSittable(next, 0)) continue;
			stand = next;
			direction = d;
			return g;
		}
	}
	return NOWHERE;
}


/** The merc who cuts the fence of the power plant gets a shock, the fence
 * stays. In Jagged Alliance 2 he would start to cut. */
void CheckFence()
{
	GridNo stand;
	UINT8 direction;
	GridNo const fence = FindFence(stand, direction);
	// J13 of Jagged Alliance 2 has no fence
	if (fence == NOWHERE && !UB::IsActive()) return;
	Check(fence != NOWHERE, "there is a fence to cut");
	SOLDIERTYPE& s = FirstMerc();
	Check(TeleportSoldier(s, stand, false), ST::format("{} can go to the fence", s.name));
	INT8 const life = s.bLife;
	EVENT_SoldierBeginCutFence(&s, fence, direction);
	if (!UB::IsActive())
	{
		Check(s.usAnimState == CUTTING_FENCE, ST::format("{} cuts the fence", s.name));
		return;
	}
	Check(s.usAnimState != CUTTING_FENCE, ST::format("{} does not cut the fence", s.name));
	Check(20 <= life - s.bLife && life - s.bLife < 40, ST::format("{} loses 20 to 39 life, not {}", s.name, life - s.bLife));
	Check(IsCuttableWireFenceAtGridNo(fence), ST::format("the fence on tile {} is still there", fence));
}


/** Load a saved game and go on in tactical, as the load screen does */
void Load(ST::string const& name)
{
	LoadSavedGame(name);
	UnPauseGame();
	EnterTacticalScreen();
}


void Save(ST::string const& name)
{
	Check(SaveGame(name, name), ST::format("the game can be saved as {}", name));
}


/** Frames until the explosion is over */
constexpr int MAX_FRAMES_EXPLODING = 600;

/** The player's own character of HireMercs(), who has the quotes of
 * Unfinished Business, without those about the running fan. He stands in
 * for Gaston, for whom the same rules hold. */
constexpr ProfileID IMP = NUM_HIRED - 1;
/** How long the alarm may take for two rings, in ms of GetJA2Clock() */
constexpr UINT32 MAX_MS_TWO_RINGS = 2 * UB::ALARM_INTERVAL_MS + 4000;


/** The quotes since the test began to listen */
std::vector<std::pair<ProfileID, UINT16>> gQuotes;

void RecordQuote(UINT8 const character, UINT16 const quote)
{
	gQuotes.emplace_back(character, quote);
}


/** Who has said the quote */
std::vector<ProfileID> SaidBy(UINT16 const quote)
{
	std::vector<ProfileID> who;
	for (auto const& [merc, q] : gQuotes)
	{
		if (q == quote) who.push_back(merc);
	}
	return who;
}


ST::string Heard()
{
	ST::string s;
	for (auto const& [merc, q] : gQuotes) s += ST::format(" {}:{}", merc, q);
	return s.empty() ? ST::string(" none") : s;
}


/** The rings of the alarm since the test began to count them */
int gRings = 0;
/** How often the sound of the fan has begun since the test last counted */
int gFanSamples = 0;

void RecordSample(char const* const file)
{
	ST::string const name = ST::string(file).to_lower();
	if (name == UB::ALARM_SOUND) ++gRings;
	if (name == UB::FAN_SOUND) ++gFanSamples;
}


/** The sound of the fan plays once, or not at all. Without Unfinished
 * Business there is no sound from a file. */
void CheckFanSound(bool const on, ST::string const& when)
{
	UINT32 const sounds = CountPositionSndsFromFile(UB::FAN_SOUND);
	Check(UB::IsFanSoundOn() == on && sounds == (on ? 1u : 0u),
		ST::format("the fan {} {}, not {} sounds", on ? "can be heard once" : "is silent", when, sounds));
}


/** The sound of the fan has begun since the last count, in the sector just entered */
void CheckFanSoundBegan(ST::string const& when)
{
	CheckFanSound(true, when);
	Check(gFanSamples > 0, ST::format("the sound of the fan begins {}", when));
	gFanSamples = 0;
}


SOLDIERTYPE& Merc(ProfileID const id)
{
	SOLDIERTYPE* const s = FindSoldierByProfileIDOnPlayerTeam(id);
	Check(s != nullptr, ST::format("merc {} is on the team", id));
	return *s;
}


bool IsFlagSet(UINT32 const flag)
{
	return UB::LoadMainQuestState().flags & flag;
}


void SetFlag(UINT32 const flag, bool const on)
{
	UB::MainQuestState state = UB::LoadMainQuestState();
	if (on) state.flags |= flag; else state.flags &= ~flag;
	UB::SaveMainQuestState(state);
}


/** Skip the line of the talking face, as the player can: without sound a
 * line lasts 60 ms of real time per character */
void SkipTalk()
{
	if (gpCurrentTalkingFace && gpCurrentTalkingFace->fTalking) InternalShutupaYoFace(gpCurrentTalkingFace, TRUE);
}


/** The merc steps on the action item of the fan in J13, which goes off with
 * the next frames */
void SeeFan(SOLDIERTYPE& s)
{
	GridNo tile = NOWHERE;
	CFOR_EACH_WORLD_BOMB(wb)
	{
		WORLDITEM const& w = GetWorldItem(wb.iItemIndex);
		if (w.o.usItem == ACTION_ITEM && w.o.bActionValue == ACTION_ITEM_SEE_POWER_GEN_FAN) tile = w.sGridNo;
	}
	Check(tile != NOWHERE, "J13 has the action item of the fan");
	Check(TeleportSoldier(s, tile, true), ST::format("{} can go to tile {}", s.name, tile));
	gQuotes.clear();
	SetOffBombsInGridNo(&s, tile, FALSE, 0);
}


/** Returns true once the action items that went off have done what they do */
bool ActionItemsDone(int& frames)
{
	if (gubElementsOnExplosionQueue == 0) return true;
	Check(++frames < MAX_FRAMES_EXPLODING, "the action item goes off");
	return false;
}


/** Manuel joins the team and stands 3 tiles from the merc, in the open */
SOLDIERTYPE& ManuelNear(SOLDIERTYPE const& s)
{
	GridNo near_tile = NOWHERE;
	for (GridNo g = 0; g != WORLD_MAX && near_tile == NOWHERE; ++g)
	{
		if (PythSpacesAway(s.sGridNo, g) == 3 && GetRoom(g) == NO_ROOM && IsLocationSittableExcludingPeople(g, 0)) near_tile = g;
	}
	Check(near_tile != NOWHERE, ST::format("there is a tile in the open 3 tiles from {}", s.name));
	SOLDIERCREATE_STRUCT c{};
	c.bTeam            = CIV_TEAM;
	c.ubProfile        = UB::MANUEL;
	c.sSector          = gWorldSector;
	c.sInsertionGridNo = near_tile;
	SOLDIERTYPE* const manuel = TacticalCreateSoldier(c);
	Check(manuel != nullptr, "Manuel can be created");
	AddSoldierToSector(manuel);
	Check(RecruitRPC(UB::MANUEL), "Manuel can be recruited");
	SOLDIERTYPE& m = Merc(UB::MANUEL);
	Check(TeleportSoldier(m, near_tile, true), ST::format("Manuel can go to tile {}", near_tile));
	return m;
}


/** A merc with the quotes of Unfinished Business says the quote about the
 * blown up fan 2 s after the explosion, which began at the given time of
 * the game and is over now: the event of DelayedMercQuote() waits, or it
 * has come already. The event is taken out, so that it does not come
 * later. */
void CheckFanBlownUpQuote(UINT32 const blast_began, ST::string const& when)
{
	UINT32 const now = GetWorldTotalSeconds();
	int events = 0;
	for (STRATEGICEVENT const* e = gpEventList; e; e = e->next)
	{
		if (e->ubCallbackID != EVENT_UB_DELAYED_MERC_QUOTE) continue;
		++events;
		ProfileID const merc = static_cast<ProfileID>(e->uiParam & 0xFFFF);
		UINT16 const quote = static_cast<UINT16>(e->uiParam >> 16);
		Check(merc == IMP && quote == QUOTE_ACCEPT_CONTRACT_RENEWAL &&
			blast_began + UB::FAN_BLOWN_UP_QUOTE_DELAY <= e->uiTimeStamp && e->uiTimeStamp <= now + UB::FAN_BLOWN_UP_QUOTE_DELAY,
			ST::format("merc {} says quote {} 2 s after the explosion {}, not {}:{} at {} (explosion at {}, now {})",
			IMP, QUOTE_ACCEPT_CONTRACT_RENEWAL, when, merc, quote, e->uiTimeStamp, blast_began, now));
	}
	DeleteAllStrategicEventsOfType(EVENT_UB_DELAYED_MERC_QUOTE);
	if (events == 0)
	{
		Check(SaidBy(QUOTE_ACCEPT_CONTRACT_RENEWAL) == std::vector<ProfileID>{ IMP },
			ST::format("merc {} has said quote {} {}, heard:{}", IMP, QUOTE_ACCEPT_CONTRACT_RENEWAL, when, Heard()));
	}
	else
	{
		Check(events == 1, ST::format("one quote comes after the explosion {}, not {}", when, events));
	}
}


/** What the alarm should bring with the second ring */
enum class AlarmCase { NoFact424, Fact424, BiggensExplained, Done };


/** Where the enemies wait in J14-1 when they came while mercs were there, as
 * in the original */
constexpr GridNo TUNNEL_ENTRANCE_GRIDNOS[] = {
	18200, 18360, 18520, 18199, 18359, 18519, 18198, 18358, 18518,
	18197, 18357, 18517, 18196, 18356, 18516, 18195, 18355, 18515,
	18194, 18354, 18514, 18193, 18353, 18513, 18035, 18034, 18033,
};

/** The same in K14-1, as in the original */
constexpr GridNo SECOND_TUNNEL_ENTRANCE_GRIDNOS[] = {
	4900, 4901, 4902, 4903, 4904, 5060, 5061, 5062, 5063, 5064,
	5220, 5221, 5222, 5223, 5224, 5380, 5381, 5382, 5383, 5384,
	5540, 5541, 5542, 5543, 5544, 5700, 5701, 5702, 5703, 5704,
};


/** The enemies the strategic map has for a sector underground */
UB::EnemyCounts EnemiesIn(SGPSector const& sector)
{
	UNDERGROUND_SECTORINFO const* const u = FindUnderGroundSector(sector);
	Check(u != nullptr, ST::format("{} is a sector underground", sector.AsLongString()));
	return { u->ubNumAdmins, u->ubNumTroops, u->ubNumElites };
}


ST::string ToString(UB::EnemyCounts const& n)
{
	return ST::format("{} admins, {} troops, {} elites", n.admins, n.troops, n.elites);
}


/** The enemies that come into J14-1 when the fan is blown up, from the original */
UB::EnemyCounts FirstTunnelEnemies(int const difficulty)
{
	switch (difficulty)
	{
		case DIF_LEVEL_EASY:   return { 0, 6, 0 };
		case DIF_LEVEL_MEDIUM: return { 0, 6, 1 };
		default:               return { 0, 4, 4 };
	}
}


/** The enemies that come into K14-1 when the fan is blown up: base + Random(n), from the original */
void CheckSecondTunnelEnemies(int const difficulty, ST::string const& when)
{
	UB::EnemyCounts const n = EnemiesIn(UB::SECOND_TUNNEL_SECTOR);
	auto const in = [](UINT8 const v, UINT8 const base, UINT8 const random) { return base <= v && v < base + random; };
	bool const ok =
		difficulty == DIF_LEVEL_EASY   ? n.admins == 0 && in(n.troops, 7, 2) && n.elites == 0 :
		difficulty == DIF_LEVEL_MEDIUM ? n.admins == 0 && in(n.troops, 6, 2) && in(n.elites, 2, 2) :
		n.admins == 0 && n.troops == 6 && in(n.elites, 4, 3);
	Check(ok, ST::format("K14-1 has the enemies of the original {}, not {}", when, ToString(n)));
}


/** An explosive goes off on the base tile of the fan */
void BlowUpFan()
{
	IgniteExplosion(nullptr, 0, UB::FAN_GRIDNO, TNT, 0);
}


bool IsExplosionOver()
{
	return gTacticalStatus.ubAttackBusyCount == 0 && gubElementsOnExplosionQueue == 0;
}


/** The explosion has destroyed the running fan and left its wreck */
void CheckFanWreck(ST::string const& when)
{
	UINT16 const sub = FanSubIndex();
	Check(sub != UB::FAN_RUNNING_SUBINDEX && sub != UB::FAN_STOPPED_SUBINDEX,
		ST::format("the wreck of the fan is on tile {} {}, not subtype {}", UB::FAN_GRIDNO, when, sub));
}


/** The fan is blown up and the way to the tunnel open for good. Any damage
 * counts, as in the original, the fan need not be destroyed. */
void CheckFanBlownUp(ST::string const& when)
{
	EXITGRID exit;
	Check(GetExitGrid(UB::FAN_EXIT_GRIDNO, &exit), ST::format("there is an exit on tile {} {}", UB::FAN_EXIT_GRIDNO, when));
	Check(exit.ubGotoSector == UB::TUNNEL_SECTOR && exit.usGridNo == UB::TUNNEL_ARRIVAL_GRIDNO,
		ST::format("the exit leads to J14-1 tile {} {}, not to {} tile {}",
		UB::TUNNEL_ARRIVAL_GRIDNO, when, exit.ubGotoSector.AsLongString(), exit.usGridNo));
	UB::MainQuestState const state = UB::LoadMainQuestState();
	Check(state.fan == UB::FanState::BlownUp, ST::format("the fan is blown up {}", when));
	Check(state.passage == UB::FanPassage::BlewUp, ST::format("the squad gets through by blowing up the fan {}", when));
	Check(state.flags & UB::MQF_NOISE_AT_TUNNEL_GATE, ST::format("the enemies at the tunnel gate have heard it {}", when));
}


/** The whole squad goes through the fan to J14-1 */
void SquadThroughFan()
{
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!s->bInSector) continue;
		// Close to the fan, where the player clicks on the exit
		GridNo const g = FindGridNoFromSweetSpot(s, UB::FAN_EXIT_GRIDNO + WORLD_COLS, 5);
		Check(g != NOWHERE && TeleportSoldier(*s, g, false), ST::format("{} can go to the fan", s->name));
	}
	SelectSoldier(&FirstMerc(), SELSOLDIER_FORCE_RESELECT);
	JumpIntoAdjacentSector(255, JUMP_ALL_LOAD_NEW, UB::FAN_EXIT_GRIDNO);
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


/** The enemies on the loaded map who stand at most 2 tiles from one of the tiles */
int EnemiesNear(std::span<GridNo const> const gridnos)
{
	int n = 0;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (!s->bInSector || s->bLife == 0) continue;
		if (std::any_of(gridnos.begin(), gridnos.end(), [&](GridNo const g) { return PythSpacesAway(s->sGridNo, g) <= 2; })) ++n;
	}
	return n;
}

}


bool SelfTest::FanStep(int const difficulty)
{
	static enum { START, LANDING, MAP, PLACED, ENTERING, SHOCKED, ARRIVED, PASSING, LOADED_BEFORE_STOP,
		LOADED_STOPPED, SEEING_STOPPED, SEEING_STOPPED_AGAIN, ALARM_RESET, ALARM, AFTER_ALARM, LOADED_AFTER_STOP,
		LOADED_TO_END_BATTLE, PASSING_AFTER_BATTLE, LOADED_TO_GO_THROUGH, IN_TUNNEL, BACK_MAP, BACK_PLACED, BACK,
		SEEING_RUNNING, SEEING_WITH_MANUEL, SEEING_AGAIN, LOADED_RUNNING, TUNNEL_MAP, TUNNEL_PLACED, IN_RUNNING_TUNNEL,
		POWER_PLANT_MAP, POWER_PLANT_PLACED, IN_POWER_PLANT } phase = START;
	static int frames = 0;
	static SOLDIERTYPE* passer = nullptr;
	static AlarmCase alarm = AlarmCase::NoFact424;
	static UINT32 alarm_since = 0;
	SGPSector const j13 = UB::POWER_PLANT_SECTOR;
	// Turns the stopped fan stands still, as in the original
	int const turns = difficulty == DIF_LEVEL_HARD ? 1 : 2;
	switch (phase)
	{
		case START:
			StartNewGame(difficulty);
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			// A merc with the quotes of Unfinished Business goes along
			if (UB::IsActive()) SwapIntoFirstSquad(IMP);
			LeaveSector();
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Place(j13, SGPSector(12, j13.y));
			frames = 0;
			SELFTEST_PHASE(PLACED);
			return false;

		case PLACED:
			// The tactical view opens once nobody is talking anymore
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter J13");
				return false;
			}
			gOnSampleFromFile = RecordSample;
			gFanSamples = 0;
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(ENTERING);
			return false;

		case ENTERING:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(j13);
			if (UB::IsActive()) CheckFanSoundBegan("on entering J13");
			CheckFence();
			frames = 0;
			SELFTEST_PHASE(SHOCKED);
			return false;

		case SHOCKED:
			// The shock is over when the merc can act again
			if (gTacticalStatus.ubAttackBusyCount != 0)
			{
				Check(++frames < MAX_FRAMES_SHOCKED, "the shock is over");
				return false;
			}
			SELFTEST_PHASE(ARRIVED);
			return false;

		case ARRIVED:
		{
			if (!UB::IsActive())
			{
				// Everybody dies and the turns go by, but nothing happens to the fan
				if (NumCapableEnemyInSector() != 0) EnterCombat();
				FOR_EACH_SOLDIER(s)
				{
					if (s->bTeam != OUR_TEAM && s->bInSector && s->bLife > 0) Kill(*s);
				}
				for (int i = 0; i != 3; ++i) EndTurn();
				Check(!CheckFact(FACT_FAN_STOPPPED, 0), "Jagged Alliance 2 has not set fact 422");
				Check(!ExitGridAtGridNo(UB::FAN_EXIT_GRIDNO), ST::format("there is no exit on tile {}", UB::FAN_EXIT_GRIDNO));
				Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
				CheckFanSound(false, "in Jagged Alliance 2");
				Check(gFanSamples == 0, "Jagged Alliance 2 plays no sound of the fan");
				gOnSampleFromFile = nullptr;
				return true;
			}

			// Without turn-based combat the fan does not stop
			Check(!(gTacticalStatus.uiFlags & INCOMBAT), "there is no battle yet");
			// The map has more places for enemies than there are enemies. Some of
			// the marked places may stay empty.
			SLOGI("Self test: {} marked enemies in J13", CountGuards());
			Check(OtherEnemy() != nullptr, "there are other enemies");
			Kill(*OtherEnemy());
			CheckFanRuns("after a death outside of turn-based combat");
			EnterCombat();
			Save("beforestop");

			// The fan stops and the turns go by
			StopFanByKilling();
			CheckFanSound(false, "once the fan stands still");
			Check(!CheckFact(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED, 0), "the fan stops without Biggens on the team, fact 423 stays false");
			for (int i = 1; i < turns; ++i)
			{
				EndTurn();
				CheckFanStopped(ST::format("after {} turns", i));
			}
			// It waits for a merc on his way through it
			passer = &OtherMerc(0);
			SendThroughFan(*passer);
			EndTurn();
			CheckFanStopped(ST::format("after {} turns while {} walks to the exit", turns, passer->name));
			frames = 0;
			SELFTEST_PHASE(PASSING);
			return false;
		}

		case PASSING:
		{
			if (gubWaitingForAllMercsToExitCode != 0)
			{
				Check(++frames < MAX_FRAMES_PASSING, ST::format("{} gets through the fan", passer->name));
				return false;
			}
			CheckThroughFan(*passer);

			// Another one stays on the exit, inside the fan. It runs again and he has to leave it.
			SOLDIERTYPE& stayer = OtherMerc(0);
			Check(TeleportSoldier(stayer, UB::FAN_EXIT_GRIDNO, true), ST::format("{} can stand on the exit", stayer.name));
			EndTurn();
			CheckFanRuns(ST::format("after {} turns", turns + 1));
			CheckFanSound(true, "once the fan runs again");
			Check(!UB::IsFanGridNo(stayer.sGridNo) && PythSpacesAway(stayer.sGridNo, UB::FAN_EXIT_GRIDNO) <= 2,
				ST::format("{} stands next to the fan, not on tile {}", stayer.name, stayer.sGridNo));
			CheckFanStopsNoMore("after it has run again");

			// Back to before the fan stopped
			Load("beforestop");
			SELFTEST_PHASE(LOADED_BEFORE_STOP);
			return false;
		}

		case LOADED_BEFORE_STOP:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle goes on after loading");
			CheckFanSound(true, "after loading with the fan running");
			// This time Biggens is on the team when the fan stops
			Check(!CheckFact(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED, 0), "fact 423 is false before the fan stops");
			AddDealer(UB::BIGGENS);
			Check(RecruitRPC(UB::BIGGENS), "Biggens joins the team");
			// The greetings, which the test recruit checks
			EmptyDialogueQueue();
			StopFanByKilling();
			Check(CheckFact(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED, 0), "the fan stops with Biggens on the team, which sets fact 423");
			Save("stopped");
			Load("stopped");
			SELFTEST_PHASE(LOADED_STOPPED);
			return false;

		case LOADED_STOPPED:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			Check(gTacticalStatus.uiFlags & INCOMBAT, "the battle goes on after loading");
			CheckFanStopped("after loading");
			CheckFanSound(false, "after loading with the fan standing still");
			// At the stopped fan a merc with the quotes of Unfinished Business says something
			Check(!IsFlagSet(UB::MQF_FAN_SEEN), "nobody has seen the fan yet");
			gOnCharacterDialogue = RecordQuote;
			SeeFan(Merc(IMP));
			frames = 0;
			SELFTEST_PHASE(SEEING_STOPPED);
			return false;

		case SEEING_STOPPED:
			if (!ActionItemsDone(frames)) return false;
			Check(SaidBy(QUOTE_HATE_MERC_2_ON_TEAM_WONT_RENEW) == std::vector<ProfileID>{ IMP },
				ST::format("on the action item at the stopped fan merc {} says quote {}, heard:{}", IMP, QUOTE_HATE_MERC_2_ON_TEAM_WONT_RENEW, Heard()));
			Check(IsFlagSet(UB::MQF_FAN_SEEN), "the fan counts as seen");
			SeeFan(Merc(IMP));
			frames = 0;
			SELFTEST_PHASE(SEEING_STOPPED_AGAIN);
			return false;

		case SEEING_STOPPED_AGAIN:
			if (!ActionItemsDone(frames)) return false;
			Check(gQuotes.empty(), ST::format("nobody says anything at the fan the second time, heard:{}", Heard()));
			// The alarm, with Biggens and the player's character on the team
			Check(!CheckFact(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING, 0), "the squad knows nothing about the fan yet (fact 424)");
			Check(!IsFlagSet(UB::MQF_BIGGENS_EXPLAINED_FAN), "Biggens has not explained the fan");
			gOnSampleFromFile = RecordSample;
			alarm = AlarmCase::NoFact424;
			SELFTEST_PHASE(ALARM_RESET);
			return false;

		case ALARM_RESET:
		{
			// The count of rings starts again once the fan does not stand still
			UB::MainQuestState state = UB::LoadMainQuestState();
			if (state.fan == UB::FanState::Stopped)
			{
				state.fan = UB::FanState::Running;
				UB::SaveMainQuestState(state);
				return false;
			}
			state.fan = UB::FanState::Stopped;
			UB::SaveMainQuestState(state);
			if (alarm == AlarmCase::Fact424) SetFactTrue(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING);
			if (alarm == AlarmCase::BiggensExplained)
			{
				SetFactFalse(FACT_PLAYER_KNOWS_ABOUT_FAN_STOPPING);
				SetFlag(UB::MQF_BIGGENS_EXPLAINED_FAN, true);
			}
			gQuotes.clear();
			gRings = 0;
			alarm_since = GetJA2Clock();
			SELFTEST_PHASE(ALARM);
			return false;
		}

		case ALARM:
		{
			SkipTalk();
			if (gRings < 2)
			{
				Check(GetJA2Clock() - alarm_since < MAX_MS_TWO_RINGS, ST::format("the alarm rings twice in {} ms, not {} times", MAX_MS_TWO_RINGS, gRings));
				return false;
			}
			std::vector<ProfileID> const first = SaidBy(QUOTE_PERSONALITY_BIAS_WITH_MERC_1);
			std::vector<ProfileID> const second = SaidBy(QUOTE_PERSONALITY_BIAS_WITH_MERC_2);
			switch (alarm)
			{
				case AlarmCase::NoFact424:
					Check(first == std::vector<ProfileID>{ IMP } && second.empty(),
						ST::format("with the second ring merc {} says quote {}, never Biggens, heard:{}", IMP, QUOTE_PERSONALITY_BIAS_WITH_MERC_1, Heard()));
					alarm = AlarmCase::Fact424;
					break;
				case AlarmCase::Fact424:
					Check(first.empty() && second.size() == 1 && (second[0] == IMP || second[0] == UB::BIGGENS),
						ST::format("with fact 424 a merc says quote {} with the second ring, heard:{}", QUOTE_PERSONALITY_BIAS_WITH_MERC_2, Heard()));
					alarm = AlarmCase::BiggensExplained;
					break;
				default:
					Check(first.empty() && second.empty(),
						ST::format("once Biggens has explained the fan nobody says anything with the alarm, heard:{}", Heard()));
					alarm = AlarmCase::Done;
					break;
			}
			if (alarm != AlarmCase::Done)
			{
				SELFTEST_PHASE(ALARM_RESET);
				return false;
			}
			SetFlag(UB::MQF_BIGGENS_EXPLAINED_FAN, false);
			alarm_since = 0;
			SELFTEST_PHASE(AFTER_ALARM);
			return false;
		}

		case AFTER_ALARM:
			// The battle ends
			ExitCombatMode();
			CheckFanRuns("after the battle");
			CheckFanSound(true, "once the fan runs after the battle");
			Save("afterstop");
			Load("afterstop");
			SELFTEST_PHASE(LOADED_AFTER_STOP);
			return false;

		case LOADED_AFTER_STOP:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanRuns("after loading");
			CheckFanSound(true, "after saving and loading in J13");
			CheckFanStopsNoMore("after loading");

			// Once more with the fan standing still. The battle ends while a merc walks to the exit.
			Load("stopped");
			SELFTEST_PHASE(LOADED_TO_END_BATTLE);
			return false;

		case LOADED_TO_END_BATTLE:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanStopped("after loading");
			passer = &OtherMerc(0);
			SendThroughFan(*passer);
			ExitCombatMode();
			CheckFanStopped(ST::format("while {} walks to the exit after the battle", passer->name));
			frames = 0;
			SELFTEST_PHASE(PASSING_AFTER_BATTLE);
			return false;

		case PASSING_AFTER_BATTLE:
			if (gubWaitingForAllMercsToExitCode != 0)
			{
				Check(++frames < MAX_FRAMES_PASSING, ST::format("{} gets through the fan", passer->name));
				return false;
			}
			CheckThroughFan(*passer);
			// The others stay in J13 and see it run again
			CheckFanRuns(ST::format("after {} got through it after the battle", passer->name));
			CheckFanSound(true, "once the fan runs after the battle");

			// Once more with the fan standing still, and the whole squad goes through it
			Load("stopped");
			SELFTEST_PHASE(LOADED_TO_GO_THROUGH);
			return false;

		case LOADED_TO_GO_THROUGH:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanStopped("after loading");
			Check(UB::LoadMainQuestState().passage == UB::FanPassage::NotYet, "the squad has not got through the fan yet");
			gFanSamples = 0;
			SquadThroughFan();
			frames = 0;
			SELFTEST_PHASE(IN_TUNNEL);
			return false;

		case IN_TUNNEL:
			if (gWorldSector != UB::TUNNEL_SECTOR || !IsSettledIn(GAME_SCREEN))
			{
				Check(++frames < MAX_FRAMES_PASSING, "the squad gets through the fan");
				return false;
			}
			CheckSquadIn(UB::TUNNEL_SECTOR);
			Check(PythSpacesAway(FirstMerc().sGridNo, UB::TUNNEL_ARRIVAL_GRIDNO) <= 5,
				ST::format("the squad arrives near tile {}, not on {}", UB::TUNNEL_ARRIVAL_GRIDNO, FirstMerc().sGridNo));
			// Nobody was left in J13 to see the fan run again
			Check(UB::LoadMainQuestState().fan == UB::FanState::Stopped, "the fan in J13 still stands still");
			Check(UB::LoadMainQuestState().passage == UB::FanPassage::Stopped, "the squad got through the stopped fan");
			// As in the original: the fan runs again once nobody is in J13
			CheckFanSoundBegan("in J14-1 while the fan stands still");
			LeaveSector();
			SELFTEST_PHASE(BACK_MAP);
			return false;

		case BACK_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Place(j13, SGPSector(12, j13.y));
			frames = 0;
			SELFTEST_PHASE(BACK_PLACED);
			return false;

		case BACK_PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter J13 again");
				return false;
			}
			gFanSamples = 0;
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(BACK);
			return false;

		case BACK:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(j13);
			CheckFanRuns("when the squad comes back");
			CheckFanSoundBegan("when the squad comes back to J13");
			// At the running fan the player's character of this test says nothing
			SetFlag(UB::MQF_FAN_SEEN, false);
			gOnCharacterDialogue = RecordQuote;
			SeeFan(Merc(IMP));
			frames = 0;
			SELFTEST_PHASE(SEEING_RUNNING);
			return false;

		case SEEING_RUNNING:
			if (!ActionItemsDone(frames)) return false;
			Check(gQuotes.empty(), ST::format("merc {} says nothing at the running fan, heard:{}", IMP, Heard()));
			Check(!IsFlagSet(UB::MQF_FAN_SEEN), "the fan does not count as seen");
			// Manuel near him does
			ManuelNear(Merc(IMP));
			SeeFan(Merc(IMP));
			frames = 0;
			SELFTEST_PHASE(SEEING_WITH_MANUEL);
			return false;

		case SEEING_WITH_MANUEL:
			if (!ActionItemsDone(frames)) return false;
			Check(SaidBy(QUOTE_HATE_MERC_2_ON_TEAM_WONT_RENEW) == std::vector<ProfileID>{ UB::MANUEL },
				ST::format("Manuel 3 tiles away says quote {} at the running fan, heard:{}", QUOTE_HATE_MERC_2_ON_TEAM_WONT_RENEW, Heard()));
			Check(IsFlagSet(UB::MQF_FAN_SEEN), "the fan counts as seen");
			SeeFan(Merc(IMP));
			frames = 0;
			SELFTEST_PHASE(SEEING_AGAIN);
			return false;

		case SEEING_AGAIN:
			if (!ActionItemsDone(frames)) return false;
			Check(gQuotes.empty(), ST::format("nobody says anything at the fan the second time, heard:{}", Heard()));
			gOnCharacterDialogue = nullptr;

			// Loaded in J13 with the fan running, then into J14-1 and back
			Load("afterstop");
			SELFTEST_PHASE(LOADED_RUNNING);
			return false;

		case LOADED_RUNNING:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanRuns("after loading");
			CheckFanSound(true, "after loading in J13");
			LeaveSector();
			SELFTEST_PHASE(TUNNEL_MAP);
			return false;

		case TUNNEL_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Place(UB::TUNNEL_SECTOR, SGPSector(13, 10, 1));
			frames = 0;
			SELFTEST_PHASE(TUNNEL_PLACED);
			return false;

		case TUNNEL_PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter J14-1");
				return false;
			}
			gFanSamples = 0;
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(IN_RUNNING_TUNNEL);
			return false;

		case IN_RUNNING_TUNNEL:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(UB::TUNNEL_SECTOR);
			CheckFanSoundBegan("in J14-1 while the fan runs");
			LeaveSector();
			SELFTEST_PHASE(POWER_PLANT_MAP);
			return false;

		case POWER_PLANT_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Place(j13, SGPSector(12, j13.y));
			frames = 0;
			SELFTEST_PHASE(POWER_PLANT_PLACED);
			return false;

		case POWER_PLANT_PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter J13 from J14-1");
				return false;
			}
			gFanSamples = 0;
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(IN_POWER_PLANT);
			return false;

		case IN_POWER_PLANT:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(j13);
			CheckFanSoundBegan("back in J13 from J14-1");
			gOnSampleFromFile = nullptr;
			return true;
	}
	return false;
}



bool SelfTest::FanBlastStep(int const difficulty)
{
	static enum { START, LANDING, MAP, PLACED, ENTERING, BLASTING, LOADED_BLOWN, BACK_MAP, BACK_PLACED, BACK, IN_TUNNEL,
		LOADED_BEFORE_BLAST, PASSING, BLASTING_STOPPED, IN_TUNNEL_AGAIN, SECOND_MAP, SECOND_PLACED, IN_SECOND } phase = START;
	static int frames = 0;
	static SOLDIERTYPE* passer = nullptr;
	// The enemies came into K14-1 while mercs were there (plan decision 5)
	static bool added_to_second = false;
	static UINT32 blast_began = 0;
	SGPSector const j13 = UB::POWER_PLANT_SECTOR;
	UB::EnemyCounts const first = FirstTunnelEnemies(difficulty);
	switch (phase)
	{
		case START:
			StartNewGame(difficulty);
			HireMercs(0, NUM_HIRED);
			SetPendingNewScreen(MAP_SCREEN);
			SELFTEST_PHASE(LANDING);
			return false;

		case LANDING:
			if (!Land()) return false;
			// A merc with the quotes of Unfinished Business goes along
			if (UB::IsActive()) SwapIntoFirstSquad(IMP);
			LeaveSector();
			SELFTEST_PHASE(MAP);
			return false;

		case MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Place(j13, SGPSector(12, j13.y));
			frames = 0;
			SELFTEST_PHASE(PLACED);
			return false;

		case PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter J13");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(ENTERING);
			return false;

		case ENTERING:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(j13);
			if (UB::IsActive())
			{
				Check(EnemiesIn(UB::TUNNEL_SECTOR) == UB::EnemyCounts{}, "J14-1 has no enemies yet");
				Check(EnemiesIn(UB::SECOND_TUNNEL_SECTOR) == UB::EnemyCounts{}, "K14-1 has no enemies yet");
				CheckFanSound(true, "on entering J13");
				Save("beforeblast");
			}
			gOnCharacterDialogue = RecordQuote;
			gQuotes.clear();
			blast_began = GetWorldTotalSeconds();
			BlowUpFan();
			frames = 0;
			SELFTEST_PHASE(BLASTING);
			return false;

		case BLASTING:
			if (!IsExplosionOver())
			{
				Check(++frames < MAX_FRAMES_EXPLODING, "the explosion is over");
				return false;
			}
			if (!UB::IsActive())
			{
				Check(!ExitGridAtGridNo(UB::FAN_EXIT_GRIDNO), ST::format("there is no exit on tile {}", UB::FAN_EXIT_GRIDNO));
				Check(!g_gameStates.Serialize().contains("\"ub."), "Jagged Alliance 2 has no state of Unfinished Business");
				Check(SaidBy(QUOTE_ACCEPT_CONTRACT_RENEWAL).empty(), "in Jagged Alliance 2 nobody says anything about the fan");
				CheckFanSound(false, "in Jagged Alliance 2");
				gOnCharacterDialogue = nullptr;
				return true;
			}
			CheckFanBlownUp("after the explosion");
			CheckFanSound(false, "once the fan is blown up");
			CheckFanWreck("after the explosion");
			CheckFanBlownUpQuote(blast_began, "on blowing up the fan");
			gOnCharacterDialogue = nullptr;
			Check(EnemiesIn(UB::TUNNEL_SECTOR) == first, ST::format("J14-1 has the enemies of the original, not {}", ToString(EnemiesIn(UB::TUNNEL_SECTOR))));
			CheckSecondTunnelEnemies(difficulty, "");
			Check(!(UB::LoadMainQuestState().flags & (UB::MQF_ENEMIES_ADDED_TO_TUNNEL_1 | UB::MQF_ENEMIES_ADDED_TO_TUNNEL_2)),
				"no enemies wait at the entrances, nobody was in the tunnels");
			Save("blown");
			Load("blown");
			SELFTEST_PHASE(LOADED_BLOWN);
			return false;

		case LOADED_BLOWN:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckFanBlownUp("after loading");
			CheckFanWreck("after loading");
			CheckFanSound(false, "after loading with the fan blown up");
			LeaveSector();
			SELFTEST_PHASE(BACK_MAP);
			return false;

		case BACK_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Place(j13, SGPSector(12, j13.y));
			frames = 0;
			SELFTEST_PHASE(BACK_PLACED);
			return false;

		case BACK_PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter J13 again");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(BACK);
			return false;

		case BACK:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(j13);
			CheckFanBlownUp("when the squad comes back");
			CheckFanWreck("when the squad comes back");
			CheckFanSound(false, "when the squad comes back to the blown up fan");
			SquadThroughFan();
			frames = 0;
			SELFTEST_PHASE(IN_TUNNEL);
			return false;

		case IN_TUNNEL:
			if (gWorldSector != UB::TUNNEL_SECTOR || !IsSettledIn(GAME_SCREEN))
			{
				Check(++frames < MAX_FRAMES_PASSING, "the squad gets through the fan");
				return false;
			}
			CheckSquadIn(UB::TUNNEL_SECTOR);
			Check(UB::LoadMainQuestState().passage == UB::FanPassage::BlewUp, "the squad got through by blowing up the fan");
			CheckFanSound(false, "in J14-1 with the fan blown up");
			Check(EnemiesOnMap() == first.Total(), ST::format("{} enemies are in J14-1, not {}", first.Total(), EnemiesOnMap()));

			// Once more: a merc goes through the stopped fan, then the others blow it up
			Load("beforeblast");
			SELFTEST_PHASE(LOADED_BEFORE_BLAST);
			return false;

		case LOADED_BEFORE_BLAST:
			if (!IsSettledIn(GAME_SCREEN)) return false;
			EnterCombat();
			StopFanByKilling();
			passer = &OtherMerc(0);
			SendThroughFan(*passer);
			frames = 0;
			SELFTEST_PHASE(PASSING);
			return false;

		case PASSING:
			if (gubWaitingForAllMercsToExitCode != 0)
			{
				Check(++frames < MAX_FRAMES_PASSING, ST::format("{} gets through the fan", passer->name));
				return false;
			}
			CheckThroughFan(*passer);
			Check(UB::LoadMainQuestState().passage == UB::FanPassage::Stopped, "the merc got through the stopped fan");
			BlowUpFan();
			frames = 0;
			SELFTEST_PHASE(BLASTING_STOPPED);
			return false;

		case BLASTING_STOPPED:
		{
			if (!IsExplosionOver())
			{
				Check(++frames < MAX_FRAMES_EXPLODING, "the explosion is over");
				return false;
			}
			// The same explosive only damages the stopped fan. That is enough, as in the original.
			CheckFanBlownUp("after the stopped fan has been blown up");
			// The enemies come into the tunnel the merc is in, all of them troops
			UB::EnemyCounts const in_first = EnemiesIn(UB::TUNNEL_SECTOR);
			Check(in_first == UB::EnemyCounts{ 0, first.Total(), 0 },
				ST::format("J14-1 has {} troops, not {}", first.Total(), ToString(in_first)));
			CheckSecondTunnelEnemies(difficulty, "when a merc is in J14-1");
			Check(UB::LoadMainQuestState().flags & UB::MQF_ENEMIES_ADDED_TO_TUNNEL_1, "the enemies in J14-1 will wait at the entrance");
			Check(UB::ShouldEnemiesSeek(UB::TUNNEL_SECTOR), "the enemies in J14-1 will seek the mercs");
			CheckFanSound(false, "once the stopped fan is blown up");
			// The fan does not run again
			for (int i = 0; i != 3; ++i) EndTurn();
			CheckFanBlownUp("after 3 turns");
			SquadThroughFan();
			frames = 0;
			SELFTEST_PHASE(IN_TUNNEL_AGAIN);
			return false;
		}

		case IN_TUNNEL_AGAIN:
			if (gWorldSector != UB::TUNNEL_SECTOR || !IsSettledIn(GAME_SCREEN))
			{
				Check(++frames < MAX_FRAMES_PASSING, "the squad gets through the fan");
				return false;
			}
			CheckSquadIn(UB::TUNNEL_SECTOR);
			Check(EnemiesOnMap() == first.Total(), ST::format("{} enemies are in J14-1, not {}", first.Total(), EnemiesOnMap()));
			CFOR_EACH_IN_TEAM(s, ENEMY_TEAM)
			{
				if (!s->bInSector || s->bLife == 0) continue;
				bool const at_entrance = std::any_of(std::begin(TUNNEL_ENTRANCE_GRIDNOS), std::end(TUNNEL_ENTRANCE_GRIDNOS),
					[&](GridNo const g) { return PythSpacesAway(s->sGridNo, g) <= 2; });
				Check(at_entrance, ST::format("the enemy on tile {} waits at the entrance of J14-1", s->sGridNo));
			}

			// Into K14-1. Only the flag of K14-1 moves its enemies to its entrance,
			// the original asks for the one of J14-1 (plan decision 5).
			LeaveSector();
			SELFTEST_PHASE(SECOND_MAP);
			return false;

		case SECOND_MAP:
			if (!IsSettledIn(MAP_SCREEN)) return false;
			Check(Place(UB::SECOND_TUNNEL_SECTOR, UB::TUNNEL_SECTOR) != 0, "K14-1 has enemies");
			frames = 0;
			SELFTEST_PHASE(SECOND_PLACED);
			return false;

		case SECOND_PLACED:
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL))
			{
				Check(++frames < MAX_FRAMES_TALKING, "the squad can enter K14-1");
				return false;
			}
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			SELFTEST_PHASE(IN_SECOND);
			return false;

		case IN_SECOND:
		{
			if (!IsSettledIn(GAME_SCREEN)) return false;
			CheckSquadIn(UB::SECOND_TUNNEL_SECTOR);
			int const enemies = EnemiesOnMap();
			int const near = EnemiesNear(SECOND_TUNNEL_ENTRANCE_GRIDNOS);
			SLOGI("Self test: {} of {} enemies in K14-1 at the entrance", near, enemies);
			Check(enemies > 0, "there are enemies in K14-1");
			if (added_to_second)
			{
				Check(near == enemies, ST::format("all {} enemies wait at the entrance of K14-1, not {}", enemies, near));
				return true;
			}
			Check(near < enemies, "the flag of J14-1 does not move the enemies in K14-1 to the entrance");

			// Once more, as if the enemies had come into K14-1 while mercs were there
			UB::MainQuestState state = UB::LoadMainQuestState();
			state.flags &= ~UINT32(UB::MQF_ENEMIES_ADDED_TO_TUNNEL_1);
			state.flags |= UB::MQF_ENEMIES_ADDED_TO_TUNNEL_2;
			UB::SaveMainQuestState(state);
			added_to_second = true;
			LeaveSector();
			SELFTEST_PHASE(SECOND_MAP);
			return false;
		}
	}
	return false;
}
