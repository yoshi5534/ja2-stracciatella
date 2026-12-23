#include "UB_Companions.h"

#include "Assignments.h"
#include "ContentManager.h"
#include "Dialogue_Control.h"
#include "Exit_Grids.h"
#include "Explosion_Control.h"
#include "Finances.h"
#include "Game_Clock.h"
#include "GameInstance.h"
#include "Interface_Dialogue.h"
#include "LaptopSave.h"
#include "MessageBoxScreen.h"
#include "NewStrings.h"
#include "NPC.h"
#include "Overhead.h"
#include "Quests.h"
#include "RenderWorld.h"
#include "ScreenIDs.h"
#include "SaveLoadGameStates.h"
#include "SaveLoadMap.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "Sound_Control.h"
#include "SGPStrings.h"
#include "StrategicMap.h"
#include "Structure.h"
#include "Tactical_Save.h"
#include "TileDat.h"
#include "TileDef.h"
#include "UB_GameStart.h"
#include "UB_Mercs.h"
#include "UnfinishedBusiness.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace
{

/** The characters who have been put on the map, bits of UB::PLACED_* */
constexpr char PLACED_KEY[] = "ub.npc.placed";
/** The second trait of Tex before his camouflage, which he gets back when
 * he leaves the team */
constexpr char TEX_TRAIT_KEY[] = "ub.tex.trait2";

constexpr UINT8 BETTY = 73;
/** Betty's record that brings Tex out of her toilet to introduce himself */
constexpr UINT8 BETTYS_RECORD_TEX_INTRO = 11;
/** Tex's record after his camouflage, which recruits him */
constexpr UINT8 TEXS_RECORD_JOINS = 15;
/** Biggens has set off his bombs and the mine entrance in I13 has collapsed */
constexpr char DETONATED_KEY[] = "ub.biggens.detonated";
/** The rubble of the collapsed entrance, subindex of FIRSTOSTRUCT */
constexpr UINT16 COLLAPSED_ENTRANCE_SUBINDEX = 1;
/** The exit of I13-1 up to I13, which the collapse closes */
constexpr GridNo MINE_LEVEL_EXIT_GRIDNO = 12897;
/** The decorations of the tunnel in I13-1 that the collapse replaces */
struct MineTunnelChange { GridNo gridno; UINT16 before, after; };
constexpr MineTunnelChange MINE_TUNNEL_CHANGES[] = { { 13057, 1, 5 }, { MINE_LEVEL_EXIT_GRIDNO, 2, 6 } };
/** The records of a character asked to be paid: he turns away, he joins */
constexpr UINT8 RECORD_REFUSED_PAY = 0;
constexpr UINT8 RECORD_PAID = 1;

/** The character to whom the player has agreed a fee without the money,
 * until the box of ShowPendingCannotAffordBox() comes, and the one whose
 * record 0 the closing of that box brings */
UINT8 gCannotAffordPending = NO_PROFILE;
UINT8 gCannotAffordShown = NO_PROFILE;


UINT8 Placed()
{
	return g_gameStates.HasKey(PLACED_KEY) ? static_cast<UINT8>(g_gameStates.Get<int32_t>(PLACED_KEY)) : 0;
}


UINT8 PlacedBit(UINT8 const profile)
{
	switch (profile)
	{
		case UB::MANUEL: return UB::PLACED_MANUEL;
		case UB::TEX:    return UB::PLACED_TEX;
		default: throw std::logic_error("only Manuel and Tex are put on the map");
	}
}


void MarkPlaced(UINT8 const bit)
{
	g_gameStates.Set(PLACED_KEY, static_cast<int32_t>(Placed() | bit));
}


SGPSector const H10(10, MAP_ROW_H);
SGPSector const I9(9, MAP_ROW_I);
SGPSector const I10(10, MAP_ROW_I);


bool HasEntered(SGPSector const& sector)
{
	return GetSectorFlagStatus(sector, SF_HAS_ENTERED_TACTICAL);
}


bool HasBeenRecruitedOrKilled(MERCPROFILESTRUCT const& p)
{
	return p.ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED || p.bMercStatus == MERC_IS_DEAD || p.bLife <= 0;
}


/** Tex wears his camouflage from now on: his profile has it as second trait,
 * and ub.tex.trait2 the one he had before, the first time */
void PutCamouflageInTexsProfile()
{
	MERCPROFILESTRUCT& p = GetProfile(UB::TEX);
	if (p.bSkillTrait2 == CAMOUFLAGED) return;
	if (!g_gameStates.HasKey(TEX_TRAIT_KEY)) g_gameStates.Set(TEX_TRAIT_KEY, static_cast<int32_t>(p.bSkillTrait2));
	p.bSkillTrait2 = CAMOUFLAGED;
}

}


namespace UB
{

UINT8 CompanionsToPlace(SGPSector const& entered, UINT8 const placed, bool const tex_in_store)
{
	if (entered.z != 0) return 0;
	UINT8 place = 0;
	if (!(placed & PLACED_MANUEL) && (entered == H10 || entered == I9))
	{
		place |= PLACED_MANUEL;
	}
	if (!(placed & PLACED_TEX) && tex_in_store && entered == I10)
	{
		place |= PLACED_TEX;
	}
	return place;
}


void PlaceCompanionsOnFirstEntry(SGPSector const& entered)
{
	UINT8 const place = CompanionsToPlace(entered, Placed(), CheckFact(FACT_TEX_IS_IN_GAME_AND_ALIVE_IN_STORE, 0));
	if (place & PLACED_MANUEL) PlaceCompanion(MANUEL, entered);
	if (place & PLACED_TEX)    PlaceCompanion(TEX, entered);
}


void PlaceCompanion(UINT8 const profile, SGPSector const& sector)
{
	GetProfile(profile).sSector = sector;
	MarkPlaced(PlacedBit(profile));
}


void OnQuestCodeSectorExit(SGPSector const& old)
{
	if (old.z != 0) return;
	// Jerry stays behind at the crash site, and is gone when the squad
	// comes back
	if (old == CRASH_SITE_SECTOR) GetProfile(JERRY).sSector = SGPSector();
	for (UINT8 const profile : { TEX, MANUEL })
	{
		MERCPROFILESTRUCT& p = GetProfile(profile);
		if (p.sSector != old || p.ubLastDateSpokenTo == 0) continue;
		if (FindSoldierByProfileIDOnPlayerTeam(profile)) continue;
		// The player has talked to him and has left without him
		p.sSector = SGPSector();
	}
}


std::optional<UINT16> HireQuoteOf(UINT8 const profile)
{
	switch (profile)
	{
		case MANUEL:  return QUOTE_PRECEDENT_TO_REPEATING_ONESELF;
		case BIGGENS: return QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS;
		case TEX:     return QUOTE_DEATH_RATE_RENEWAL;
		default:      return std::nullopt;
	}
}


std::vector<UINT8> HireQuoteOrder(std::vector<UINT8> const& qualified_in_team_order, UINT8 const hired)
{
	std::vector<UINT8> order;
	bool gaston = false;
	for (UINT8 const profile : qualified_in_team_order)
	{
		if (profile == hired) continue;
		if (profile == GASTON)
		{
			gaston = true;
			continue;
		}
		order.push_back(profile);
	}
	if (gaston) order.push_back(GASTON);
	order.push_back(hired);
	return order;
}


void GreetRecruitedCharacter(SOLDIERTYPE& s)
{
	std::optional<UINT16> const quote = HireQuoteOf(s.ubProfile);
	if (!quote) return;

	std::vector<SOLDIERTYPE*> const mercs = QualifiedMercsInSector();
	std::vector<UINT8> qualified;
	for (SOLDIERTYPE const* const merc : mercs)
	{
		qualified.push_back(merc->ubProfile);
	}
	for (UINT8 const profile : HireQuoteOrder(qualified, s.ubProfile))
	{
		// HireQuoteOrder() names the recruited and the mercs in hand, nobody else
		SOLDIERTYPE const* const merc = profile == s.ubProfile ? &s :
			*std::find_if(mercs.begin(), mercs.end(), [profile](SOLDIERTYPE const* const m) { return m->ubProfile == profile; });
		TacticalCharacterDialogue(merc, *quote);
	}
}


void PlaceCompanionsOfOldSave()
{
	UINT8 const placed = Placed();
	if (!(placed & PLACED_MANUEL))
	{
		MERCPROFILESTRUCT const& manuel = GetProfile(MANUEL);
		bool const h10 = HasEntered(H10);
		bool const i9  = HasEntered(I9);
		if (h10 && !i9 && !HasBeenRecruitedOrKilled(manuel) && manuel.sSector == I9)
		{
			// The first entry would have put him in H10
			PlaceCompanion(MANUEL, H10);
		}
		else if (h10 || i9 || HasBeenRecruitedOrKilled(manuel))
		{
			MarkPlaced(PLACED_MANUEL);
		}
	}
	if (!(placed & PLACED_TEX))
	{
		if (HasBeenRecruitedOrKilled(GetProfile(TEX)))
		{
			MarkPlaced(PLACED_TEX);
		}
		else if (HasEntered(I10) && CheckFact(FACT_TEX_IS_IN_GAME_AND_ALIVE_IN_STORE, 0))
		{
			// He comes with the next entry, not to an I10 loaded now
			PlaceCompanion(TEX, I10);
		}
	}
}


void ReopenTexIntroOfOldSave()
{
	if (!HasNpcSaidQuoteBefore(BETTY, BETTYS_RECORD_TEX_INTRO)) return;
	MERCPROFILESTRUCT const& tex = GetProfile(TEX);
	if (tex.ubLastDateSpokenTo != 0 || HasBeenRecruitedOrKilled(tex)) return;
	SetQuoteRecordAsUnused(BETTY, BETTYS_RECORD_TEX_INTRO);
	// The record turned the user interface off for Tex, who never came out
	if (gWorldSector == I10) gTacticalStatus.uiFlags &= ~ENGAGED_IN_CONV;
}


void NoteBiggensOfOldSave()
{
	if (!(GetProfile(BIGGENS).ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED)) return;
	// He joined for nothing, which counts as paid
	SetFactTrue(FACT_BIGGENS_IS_ON_TEAM);
	if (FindSoldierByProfileIDOnPlayerTeam(BIGGENS) && CheckFact(FACT_FAN_STOPPPED, 0))
	{
		SetFactTrue(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED);
	}
}


void LetJerryLeaveCrashSiteOfOldSave()
{
	MERCPROFILESTRUCT& jerry = GetProfile(JERRY);
	if (jerry.sSector != CRASH_SITE_SECTOR || !HasEntered(CRASH_SITE_SECTOR)) return;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->sSector == CRASH_SITE_SECTOR && s->bLife > 0 && !s->fBetweenSectors && s->bAssignment != IN_TRANSIT) return;
	}
	jerry.sSector = SGPSector();
}


void FlushTexsToilet()
{
	PlayJA2SampleFromFile(TEX_TOILET_SOUND, HIGHVOLUME, 1, MIDDLEPAN);
}


void MarkTexIntroduced()
{
	GetProfile(TEX).ubLastDateSpokenTo = GetWorldDay();
}


void CamouflageTex()
{
	SOLDIERTYPE* const tex = FindSoldierByProfileID(TEX);
	if (tex)
	{
		tex->bCamo = 100;
		CreateSoldierPalettes(*tex);
	}
	// Tex is still a character of the scripts, about to be recruited
	PutCamouflageInTexsProfile();
	DeleteTalkingMenu();
	// His line gives the pause in which he puts it on, as in the original
	TriggerNPCRecord(TEX, TEXS_RECORD_JOINS);
}


bool IsRecordAllowed(UINT8 const npc, UINT8 const record)
{
	if (npc != BETTY || record != BETTYS_RECORD_TEX_INTRO) return true;
	SOLDIERTYPE const* const tex = FindSoldierByProfileID(TEX);
	// He has to be able to walk out of the toilet to Betty
	return tex && tex->bInSector && tex->bLife >= OKLIFE && tex->bTeam != OUR_TEAM;
}


bool HasCamouflagedFace(UINT8 const profile)
{
	return profile == TEX && GetProfile(TEX).bSkillTrait2 == CAMOUFLAGED;
}


void BeforeRPCRecruited(UINT8 const profile)
{
	if (profile == TEX) PutCamouflageInTexsProfile();
}


ST::string HireForFeePrompt(UINT8 const profile)
{
	MERCPROFILESTRUCT const& p = GetProfile(profile);
	return st_format_printf(*GCM->getNewString(NS_UB_HIRE_FOR_ONE_TIME_FEE), p.zNickname, ST::format("${}", p.sSalary));
}


void OnPayingRPCAnswered(UINT8 const profile, bool const yes)
{
	if (!yes)
	{
		TriggerNPCRecord(profile, RECORD_REFUSED_PAY);
		return;
	}
	INT16 const fee = GetProfile(profile).sSalary;
	if (LaptopSaveInfo.iCurrentBalance < fee)
	{
		gCannotAffordPending = profile;
		return;
	}
	AddTransactionToPlayersBook(PAYMENT_TO_NPC, profile, GetWorldTotalMin(), -fee);
	TriggerNPCRecord(profile, RECORD_PAID);
	if (profile == BIGGENS) SetFactTrue(FACT_BIGGENS_IS_ON_TEAM);
}


void ShowPendingCannotAffordBox()
{
	if (gCannotAffordPending == NO_PROFILE) return;
	// DoMessageBox() shows no second box: wait until the one that is up closes
	if (gMsgBox.BackRegion.uiFlags & MSYS_REGION_EXISTS) return;
	gCannotAffordShown = gCannotAffordPending;
	gCannotAffordPending = NO_PROFILE;
	ST::string const text = st_format_printf(*GCM->getNewString(NS_UB_CANNOT_AFFORD_NPC), GetProfile(gCannotAffordShown).zNickname);
	DoMessageBox(MSG_BOX_BASIC_STYLE, text, GAME_SCREEN, MSG_BOX_FLAG_OK, [](MessageBoxReturnValue)
	{
		TriggerNPCRecord(gCannotAffordShown, RECORD_REFUSED_PAY);
	});
}


void OnFanStopped()
{
	if (FindSoldierByProfileIDOnPlayerTeam(BIGGENS)) SetFactTrue(FACT_BIGGENS_ON_TEAM_AND_FAN_STOPPED);
}


void OnMercRemoved(SOLDIERTYPE const& s)
{
	if (s.ubProfile != TEX) return;
	GetProfile(TEX).bSkillTrait2 = g_gameStates.HasKey(TEX_TRAIT_KEY) ?
		static_cast<INT8>(g_gameStates.Get<int32_t>(TEX_TRAIT_KEY)) : static_cast<INT8>(NO_SKILLTRAIT);
}


bool IsMineExitBlocked(SGPSector const& sector, GridNo const exit, bool const biggens_on_team, bool const collapsed)
{
	if (sector != MINE_SECTOR || biggens_on_team || collapsed) return false;
	return std::find(std::begin(MINE_EXIT_GRIDNOS), std::end(MINE_EXIT_GRIDNOS), exit) != std::end(MINE_EXIT_GRIDNOS);
}


bool ShouldStopOnBiggensActionItem(UINT8 const record)
{
	if (HasNpcSaidQuoteBefore(BIGGENS, record)) return false;
	return !FindSoldierByProfileIDOnPlayerTeam(BIGGENS) && GetProfile(BIGGENS).bLife > 0;
}


void OnBiggensActionItem(GridNo const gridno, UINT8 const record)
{
	if (!ShouldStopOnBiggensActionItem(record)) return;
	SOLDIERTYPE* const s = WhoIsThere2(gridno, 0);
	if (s && s->bTeam == OUR_TEAM) EVENT_StopMerc(s, gridno, s->bDirection);
	TriggerNPCRecord(BIGGENS, record);
}


void BiggensDetonatesBombs()
{
	SetOffBombsByFrequency(FindSoldierByProfileID(BIGGENS), BIGGENS_BOMB_FREQUENCY);
}


void OnMineEntranceExplosion(GridNo const gridno, SOLDIERTYPE const* const owner)
{
	if (owner || gridno != MINE_ENTRANCE_BLAST_GRIDNO || gWorldSector != MINE_SECTOR) return;
	CollapseMineEntrance();
}


void CollapseMineEntrance()
{
	if (IsMineEntranceCollapsed()) return;
	g_gameStates.Set(DETONATED_KEY, true);

	ApplyMapChangesToMapTempFile app;
	AddStructToHead(COLLAPSED_ENTRANCE_GRIDNO, GetTileIndexFromTypeSubIndex(FIRSTOSTRUCT, COLLAPSED_ENTRANCE_SUBINDEX));
	for (GridNo const exit : MINE_EXIT_GRIDNOS)
	{
		RemoveExitGridFromWorld(exit);
		AddRemoveExitGridToUnloadedMapTempFile(exit, MINE_SECTOR);
	}
	gpWorldLevelData[COLLAPSED_ENTRANCE_GRIDNO].uiFlags |= MAPELEMENT_REVEALED;
	gTacticalStatus.uiFlags |= NOHIDE_REDUNDENCY;
	InvalidateWorldRedundency();
	SetRenderFlags(RENDER_FLAG_FULL);
	RecompileLocalMovementCostsFromRadius(COLLAPSED_ENTRANCE_GRIDNO, 5);

	// The tunnel in I13-1 ends in the rubble, without the exit up
	for (MineTunnelChange const& c : MINE_TUNNEL_CHANGES)
	{
		RemoveStructFromUnLoadedMapTempFile(c.gridno, GetTileIndexFromTypeSubIndex(FIRSTDECORATIONS, c.before), MINE_LEVEL);
		AddStructToUnLoadedMapTempFile(c.gridno, GetTileIndexFromTypeSubIndex(FIRSTDECORATIONS, c.after), MINE_LEVEL);
	}
	AddRemoveExitGridToUnloadedMapTempFile(MINE_LEVEL_EXIT_GRIDNO, MINE_LEVEL);
}


bool KeepsMineRubble(STRUCTURE& s)
{
	if (gWorldSector != MINE_SECTOR || !IsMineEntranceCollapsed()) return false;
	STRUCTURE* const base = FindBaseStructure(&s);
	if (!base || base->sGridNo != COLLAPSED_ENTRANCE_GRIDNO) return false;
	LEVELNODE const* const node = FindLevelNodeBasedOnStructure(base);
	return node && node->usIndex == GetTileIndexFromTypeSubIndex(FIRSTOSTRUCT, COLLAPSED_ENTRANCE_SUBINDEX);
}


bool IsMineEntranceCollapsed()
{
	return g_gameStates.HasKey(DETONATED_KEY) && g_gameStates.Get<bool>(DETONATED_KEY);
}

}
