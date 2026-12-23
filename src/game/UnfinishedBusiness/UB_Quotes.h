#pragma once

#include "Dialogue_Control.h"
#include "JA2Types.h"
#include "Types.h"
#include "UB_MainQuest.h"

#include <optional>

/** The quotes Unfinished Business has given the mercs about the places of
 * its campaign (Ja25_Tactical.c and strategicmap.c of the original). Only
 * call the functions that look at the game while Unfinished Business is
 * active. */
namespace UB
{
	/** Quotes of Unfinished Business behind the last one of Jagged Alliance 2,
	 * QUOTE_MERC_GONE_UP_IN_PRICE (116) */
	constexpr UINT16 QUOTE_ENTER_SECTOR_WITH_FAN_1 = 117;
	constexpr UINT16 QUOTE_ENTER_SECTOR_WITH_FAN_2 = 118;
	static_assert(QUOTE_MERC_GONE_UP_IN_PRICE == 116);

	/** A sector where a merc says something on the first entry. bit is the
	 * bit in the saved game state ub.quotes.sectors. */
	struct SectorQuote
	{
		UINT32 bit;
		UINT16 quote;

		bool operator==(SectorQuote const&) const = default;
	};

	/** How long after the entry the quote comes, in seconds */
	constexpr UINT32 SECTOR_QUOTE_DELAY = 2;

	/** The quote of the sector, PATCH185 of the original: H9, I9 and H10 (one
	 * bit for both), I10, J13 and J14-1, whose quote depends on the way through
	 * the fan (quote 0, see TunnelEntryQuote()). */
	std::optional<SectorQuote> SectorQuoteOf(SGPSector const& sector);

	/** What a merc says on entering J14-1: if the squad stopped the fan, with
	 * fewer mercs in the sector than on the team that not all made it, else
	 * that all did. Nothing after blowing the fan up. */
	std::optional<UINT16> TunnelEntryQuote(FanPassage passage, UINT32 in_sector, UINT32 on_team);

	/** The tactical map of the sector has been loaded, not from a saved game:
	 * on the first entry with a merc who has the quotes of Unfinished
	 * Business, he says that of the sector, later through DelayedMercQuote().
	 * Without such a merc the quote waits for a later entry. */
	void SayQuotesOnEnteringSector(SGPSector const& sector);

	/** Is it a sector where the first enemy brings quote 105, I9 and H10? */
	bool IsSeeEnemyQuoteSector(SGPSector const& sector);

	/** The merc sees the first enemy since the sector was entered or the last
	 * battle there ended. In I9 and H10 a merc of the first hire says quote
	 * 105 instead of QUOTE_SEE_ENEMY_VARIATION, once in a game. */
	void SaySeeEnemyQuote(SOLDIERTYPE& seer);

	/** The sector behind the crash site, where a merc warns not to wait long */
	constexpr SGPSector H8_SECTOR{8, 8, 0};

	/** Who warns not to wait long in H8: Gaston, Stogie and the player's own
	 * characters */
	bool IsH8WarningSpeaker(UINT8 profile, UINT8 merc_type);

	/** The warning comes so long after the player has taken H8, in minutes */
	constexpr UINT32 H8_WARNING_DELAY_MIN = 5 * 60;

	/** The player has taken H8, or lost it: the warning comes later
	 * (EVENT_UB_SECTOR_H8_DONT_WAIT_IN_SECTOR), each time. */
	void ScheduleH8Warning();

	/** The event of ScheduleH8Warning() has come. A merc in H8 warns not to
	 * wait there, unless the player has taken H9, enemies are in H8 or no
	 * merc is in H8. */
	void SayH8Warning();

	/** The guns that Unfinished Business has added, about which the mercs
	 * with its quotes say something once in a game (InitNewGunArray of the
	 * original, PATCH168). The place of a gun is its bit in the saved game
	 * state ub.quotes.guns. Barrett, Calico 960, PSG1, L85, TAR21, VAL
	 * silent, Micro Uzi, hand cannon (the musket of Raul's quest), Calico
	 * 950, Calico 900 as numbers: their names in UB_Items.h would bring the
	 * names of Item_Types.h into every user of this header. */
	constexpr UINT16 NEW_GUNS[10] = { 43, 44, 45, 46, 47, 48, 57, 63, 66, 67 };

	/** The place of the item in NEW_GUNS, none if it is no new gun */
	std::optional<UINT8> NewGunIndex(UINT16 item);

	/** What a merc says about the new gun: the musket of Raul's quest has a
	 * quote of its own. */
	UINT16 NewGunQuote(UINT16 item);

	/** The merc has taken the item into his inventory, from the ground or
	 * else (HandleNewGunComment of the original). The first time a new gun
	 * comes into the hands of a merc who comments on it, he says what he
	 * says about it, once in a game. Outside the tactical view and the map,
	 * as in a trade screen, or while the merc is created and has no face
	 * yet, the gun only counts as commented on. A merc who
	 * doesn't comment says that he has found something special, if he has
	 * that quote and picks the gun up from the ground. */
	void OnGunTaken(SOLDIERTYPE& s, UINT16 item, bool from_ground);

	/** Does the merc say something on seeing the fan in J13? A merc with the
	 * quotes of Unfinished Business does while it stands still, Manuel and
	 * some voices of I.M.P. also while it runs (HandleSeeingPowerGenFan of
	 * the original). */
	bool SaysFanHint(UINT8 profile, UINT8 merc_type, bool fan_stopped);

	/** How far from the soldier on the tile of the fan's action item another
	 * merc may stand to say it for him, in tiles */
	constexpr INT16 FAN_HINT_DISTANCE = 5;

	/** A soldier has stepped on the action item ACTION_ITEM_SEE_POWER_GEN_FAN
	 * in J13: he or a merc near him who may say something about the fan says
	 * it, once in a game. Until one has said it, it comes again. */
	void OnSeeingFan(GridNo gridno);

	/** The alarm of the stopped fan in J13 rings so often, in ms of
	 * GetJA2Clock() */
	constexpr UINT32 ALARM_INTERVAL_MS = 4000;
	/** In SOUNDS.SLF of Unfinished Business */
	constexpr char ALARM_SOUND[] = "sounds/alarmfan.wav";

	/** Once per frame in the tactical view (HandlePowerGenAlarm of the
	 * original): while J13 is loaded and the fan stands still the alarm
	 * rings, and with the second ring a merc says that it is the fan, unless
	 * Biggens has explained it on entering J13. Neither the count of rings nor
	 * their time is saved; the count starts again once the fan does not
	 * stand still. */
	void HandleFanAlarm();

	/** The fan has been blown up: a merc says something about it later */
	void SayFanBlownUp();

	/** The merc s fails to open a door in K14-1, the sector of the tunnel
	 * gate, or gives up on it (HandlePlayerSayingQuoteWhenFailingToOpenGateInTunnel
	 * of the original, which doesn't look at s either): unless the squad in
	 * the sector has wire cutters, a merc with the quotes of Unfinished
	 * Business says that it should look for another way, with every failure
	 * until an attempt with once. Returns whether he does, and with once
	 * that the attempt is given up. Fixed: without a merc to say it the
	 * original gave up the attempt all the same and read soldier 255. */
	bool SayGateHint(SOLDIERTYPE const& s, bool once);

	/** A soldier has stepped on the action item ACTION_ITEM_SEE_FORTIFIED_DOOR
	 * in K15-1: he or another merc says something about the door, once in a
	 * game, also when nobody can. */
	void OnSeeingFortifiedDoor(GridNo gridno);

	/** The switch in K15 has opened the fortified door: a merc says something
	 * about it. */
	void SayFortifiedDoorOpened();

	/** The surface of the complex, where a merc says that the enemies are all dead */
	constexpr SGPSector COMPLEX_TOP_SECTOR{15, 11, 0};

	/** Are all enemies in the sector dead, as the original counts it
	 * (HandleWhenCertainPercentageOfEnemiesDie)? men are those of the enemy
	 * team in the sector, the dead one still among them, killed the enemies
	 * killed there so far, him already among them. Never without enemies. */
	bool AreAllEnemiesDead(UINT32 men, UINT32 killed);

	/** A soldier who is not one of the player's has died. In K15 the last
	 * enemy brings a quote of a merc, once in a game, later through
	 * DelayedMercQuote(). */
	void OnComplexTopDeath();

	/** The quote about the dead enemies in K15 comes so long after the death, in seconds */
	constexpr UINT32 COMPLEX_TOP_QUOTE_DELAY = 5;
	/** The quote about the blown up fan comes so long after the explosion, in seconds */
	constexpr UINT32 FAN_BLOWN_UP_QUOTE_DELAY = 2;

	/** What a merc says when the player wants to dismiss him where he may
	 * not leave the team, from column 14 on (HaveMercSayWhyHeWontLeave of
	 * the original): a merc with the quotes of Unfinished Business has a
	 * quote of his own. */
	UINT16 RefusalToLeaveQuote(UINT8 profile, UINT8 merc_type);

	/** Is the player told after a battle that someone else is in the
	 * sector? Only in Manuel's sector while he has not been recruited
	 * (CanMsgBoxForPlayerToBeNotifiedOfSomeoneElseInSector of the original).
	 * `loaded` is the loaded sector, `manuel_sector` that of his profile. */
	bool ShouldTellOfSomeoneInSector(SGPSector const& loaded, SGPSector const& manuel_sector, bool manuel_recruited);

	/** How long after the battle the player is told so, in seconds */
	constexpr UINT32 SOMEONE_IN_SECTOR_DELAY = 10;

	/** The player has won a battle in the loaded sector: in Manuel's sector
	 * the box of ShouldTellOfSomeoneInSector() comes later, through
	 * EVENT_UB_DELAY_SOMEONE_IN_SECTOR_MSGBOX. */
	void OnBattleWon();

	/** The event of OnBattleWon() has come: if Manuel is still to be found
	 * in the loaded sector, the box is to come once nothing else goes on
	 * (ub.quotes.someone_box, saved). */
	void NoteSomeoneInSector();

	/** Once per frame in the tactical view: the box of NoteSomeoneInSector()
	 * comes once no bandaging, dialogue, message box or menu is going on,
	 * if Manuel is still to be found in the loaded sector. */
	void ShowPendingSomeoneInSectorBox();

	/** A game saved by a version without the quotes of the mercs (before
	 * version 15): what the squad is past counts as said. The quotes of the
	 * sectors entered, quote 105 if I9 or H10 has been entered, Biggens'
	 * explanation of the fan if J13 has been entered or the squad knows about
	 * the fan (fact 424), the fan seen if it has stood still, the squad has
	 * gone through it or owns J13, the gate if K15-1 has been entered or is
	 * owned, the fortified door also if it is open, the dead enemies in K15
	 * if it has been liberated, and every new gun that a merc of the team
	 * carries. */
	void NoteQuotesOfOldSave();

	/** MainQuestFlag bits of MainQuestState::flags */
	void SetQuoteFlag(UINT32 flag);
	bool HasQuoteFlag(UINT32 flag);
}
