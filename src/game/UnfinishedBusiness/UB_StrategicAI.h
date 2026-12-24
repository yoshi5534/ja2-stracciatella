#pragma once

#include "Isometric_Utils.h"
#include "Types.h"

#include <array>
#include <functional>
#include <optional>
#include <span>
#include <vector>

/** The strategic AI of Unfinished Business. It has no garrisons and patrols,
 * it only attacks the sector of the campaign the player has got furthest to. */
namespace UB
{
	/** How the enemies attack a sector of the campaign */
	struct AttackRule
	{
		SGPSector sector;
		/** Number of soldiers: base + Random(random) */
		UINT8 base;
		UINT8 random;
		/** Added to the chance of an attack at every check */
		UINT8 increase;
		/** No attack while the chance is not above this */
		UINT8 minimum;
	};

	constexpr size_t NUM_ATTACK_RULES = 21;
	/** The highest chance of an attack, out of 120 */
	constexpr UINT8 MAX_ATTACK_CHANCE = 60;

	/** One rule for each sector of CampaignOrder(), in the same order. */
	std::span<AttackRule const> AttackRules();

	/** Time between two checks for an attack */
	UINT32 MinutesBetweenChecks(UINT8 difficulty);

	/** Where the attackers of a sector come from */
	struct AttackApproach
	{
		/** INSERTION_CODE_EAST or INSERTION_CODE_SOUTH, underground INSERTION_CODE_GRIDNO */
		UINT8 direction;
		/** The tile all of them arrive at instead of the edge, NOWHERE for none */
		GridNo gridno;
		/** The neighbour they set off from. Underground the level they come
		 * from, only for the record: they are in the sector at once. */
		SGPSector from;
	};

	/** How the enemies attack a sector, an index into AttackRules(). Into
	 * K15-1 they come another way once the player owns K15. */
	AttackApproach ApproachOf(size_t target, std::vector<SGPSector> const& owned);

	/** What the strategic AI remembers. Sectors are indices into AttackRules(). */
	struct AttackState
	{
		std::array<UINT8, NUM_ATTACK_RULES> chance{};
		/** An attack on the sector is on its way */
		std::array<bool, NUM_ATTACK_RULES> en_route{};
		/** In minutes of game time */
		UINT32 last_battle = 0;
		UINT32 last_check = 0;
		/** The sector of the last attack. At the start it is H7. */
		size_t last_target = 0;
		/** How often in a row the same sector was attacked */
		UINT32 counter = 0;
		/** The enemies in this sector seek the mercs at once */
		std::optional<size_t> seek;
		/** The tile the attackers of last_target arrive at, NOWHERE for the edge */
		GridNo gridno = NOWHERE;

		bool operator==(AttackState const&) const = default;
	};

	/** The state in the saved game states. Defaults where there is none. */
	AttackState LoadAttackState();
	void SaveAttackState(AttackState const& state);

	/** The sector the enemies attack: the one of the campaign the player has
	 * got furthest to, also underground. None if the player owns none. */
	std::optional<size_t> AttackTarget(std::vector<SGPSector> const& owned);

	enum class AttackDecision
	{
		/** The chance is too low or the roll too high. The chance keeps growing. */
		NotYet,
		/** The enemies would attack, but an attack on the target is on its way already */
		NoAttack,
		/** The enemies attack. Chance and counter of the target are updated. */
		Attack,
	};

	/** One check for an attack on the target. roll gives Random(120); as in
	 * the original it is called only once the chance is above the minimum. */
	AttackDecision RaiseAttackChance(AttackState& state, size_t target, std::function<UINT32()> const& roll);

	/** Number of soldiers of an attack, at most MAX_STRATEGIC_TEAM_SIZE.
	 * roll is Random(rule.random + 2 * counter). */
	UINT8 AttackSize(AttackRule const& rule, UINT32 counter, UINT32 roll);

	/** Start of a new game: no attack before the first battle could happen. */
	void InitAttackState();

	/** A sector changes its owner. Resets the times and chances unless it is a
	 * sector of the campaign with enemies in it. */
	void NoteOwnerChanged(SGPSector const& sector, bool had_enemies);

	/** In minutes after midnight: every day at 7:10 the enemies attack the
	 * crash site if the squad is still there. */
	constexpr UINT32 START_SECTOR_ATTACK_TIME = 7 * 60 + 10;

	/** Some of the enemies of H8 attack the crash site, if the squad stands
	 * there and the sector is loaded. Called by the daily event. */
	void AttackStartSectorIfStillThere();

	/** Check for an attack and start it. Call it once per frame. */
	void UpdateStrategicAI();

	/** An enemy group has arrived. If it was an attack, the next one may come. */
	void OnAttackersArrived(GROUP const& group);

	/** A group of troops that stands in the sector as if it had just arrived
	 * there, also underground, where enemy groups do not travel: the attackers
	 * of a sector underground. They come to fight the mercs there, but no
	 * battle begins by itself. */
	GROUP& CreateAttackersIn(SGPSector const& sector, UINT8 troops);

	/** The tile the attackers arrive at in the loaded sector. NOWHERE if they
	 * come from the edge, also if the tile cannot be walked on there. There is
	 * no edge underground: there it is the nearest tile somebody can stand on. */
	GridNo AttackGridNo();

	/** Enemies have arrived in the loaded sector, the tile is used up. */
	void ForgetAttackGridNo();

	struct EnemyCounts
	{
		UINT8 admins;
		UINT8 troops;
		UINT8 elites;

		UINT8 Total() const { return admins + troops + elites; }
		bool operator==(EnemyCounts const&) const = default;
	};

	/** The second level of the tunnel, between J14-1 and the complex */
	constexpr SGPSector SECOND_TUNNEL_SECTOR{14, 11, 1};
	/** The first level of the complex */
	constexpr SGPSector COMPLEX_SECTOR{15, 11, 1};

	/** The enemies that come into J14-1 or K14-1 when the fan is blown up */
	EnemyCounts TunnelEnemies(SGPSector const& tunnel, UINT8 difficulty);

	/** The fan has been blown up and the enemies have heard it. They come into
	 * the tunnels, unless the mercs have been in the complex. Into the tunnel
	 * the mercs are in they come later, they wait at its entrance. */
	void AddTunnelEnemies();

	/** J14-1 or K14-1 has been loaded. If the enemies came while mercs were in
	 * it, they wait at its entrance. */
	void MoveTunnelEnemiesToEntrance();

	/** The mercs cannot retreat from a battle in the sector (PATCH109):
	 * underground, in K15 and at the crash site. */
	bool IsRetreatForbidden(SGPSector const& sector);

	/** A battle in the sector cannot be resolved automatically (PATCH108,
	 * PATCH109): underground, in K15 and where the player attacks. */
	bool IsAutoResolveForbidden(SGPSector const& sector, bool player_attacks);

	/** Do the enemies in the sector seek the mercs when it is entered? */
	bool ShouldEnemiesSeek(SGPSector const& sector);

	/** The enemies in the loaded sector go to find the mercs. Only once for each attack. */
	void LetEnemiesSeek();
}
