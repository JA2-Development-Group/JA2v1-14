#pragma once

#include <stdint.h>
#include <array>
#include <map>
#include <vector>
#include <string_theory/string>

#include "Arms_Dealer.h"

enum UIMode
{
	UI_Tactical,
	UI_Map
};

enum HotkeyModifier
{
	HKMOD_None,
	HKMOD_CTRL,
	HKMOD_SHIFT,
	HKMOD_ALT,
	HKMOD_CTRL_SHIFT
};

#define gamepolicy(element) (GCM->getGamePolicy()->element)

class GamePolicy
{
public:
	/** Check if a hotkey is enabled. */
	virtual bool isHotkeyEnabled(UIMode mode, HotkeyModifier modifier, uint32_t key) const = 0;
	// this could be defaulted in C++11
	virtual ~GamePolicy() {}

	bool f_draw_item_shadow;              /**< Draw shadows from the inventory items. */

	int32_t target_fps;
	double game_durations_multiplier;

	int32_t starting_cash_easy;
	int32_t starting_cash_medium;
	int32_t starting_cash_hard;

	uint16_t squad_size;

	// guns of one kind in one sector inventory slot unless weapons.json gives
	// the gun its own stackSize (docs/gun-stacking-plan.md, G3)
	uint8_t gun_stack_size;

	// the damage by a blast that breaks a tile of a flat roof
	// (docs/roof-destruction-plan.md, D2)
	uint32_t flat_roof_strength;

	// bullets are drawn from the muzzle of the weapon in the animation, where the
	// animation file has a <name>.muzzle.json; only the picture, not the flight
	// (docs/bullet-muzzle-start-plan.md); false: as in the original game
	bool bullet_from_muzzle;

	// the weapon class animations (weapon-class-animations.json) in use
	// (docs/weapon-class-animations-plan.md, switch): false = none, the
	// original files; a class named in weapon_class_animations_classes with
	// false is off, every other class on
	bool weapon_class_animations;
	std::map<ST::string, bool> weapon_class_animations_classes;
	// docs/dual-burst-simultaneous-plan.md: two one-handed guns of one type fire
	// at once where the animation file has the pair frames; false: they fire
	// in turn as in the original game, also with the class files
	bool dual_burst_simultaneous;
	// docs/additional-animations-plan.md, stage 5: a prone merc with the prone
	// throw graphics throws lying down; false: he gets up to crouch
	bool prone_throw;
	// docs/viewport-upgrade-plan.md: the tactical world and the UI as two
	// layers composed on the GPU; false: one picture as in the original game
	bool viewport_layers;
	// docs/heavy-gunner-engine-plan.md: game.json heavy_gunner "graphics", the
	// folder of the heavy minigunner's pictures in anims/heavy_gunner (its size)
	ST::string heavy_gunner_graphics;
	// docs/heavy-gunner-engine-plan.md, stage 4: game.json heavy_gunner
	// "bullet_height", the height bullets fly at to its one "Body" zone (0 in
	// game.json: 127 x its size, at most 175)
	uint8_t heavy_gunner_bullet_height;
	// docs/tank-classic-graphics-switch-plan.md: the player's Hummer with its
	// roof turret and Gunner seat (docs/hummer-turret-plan.md); false = the
	// original unarmed Hummer
	bool hummer_turret;
	// docs/vehicle-driver-ap-plan.md, D8: a driving vehicle shares its driver's AP
	bool vehicle_ap_from_driver;
	// docs/vehicle-code-shadow-plan.md: a vehicle with shadow pictures
	// (<hull>_shd) gets its shadow drawn by the game; false: drawn without
	bool vehicle_code_shadow;
	// docs/tank-recoil-plan.md: the layered tank drawn pushed back from the
	// barrel after a cannon shot: distance in px (0: off), then the ms to go
	// back, to hold and to return
	uint32_t tank_recoil_distance;
	uint32_t tank_recoil_back;
	uint32_t tank_recoil_hold;
	uint32_t tank_recoil_return;
	// docs/m1a2-abrams-pipeline-plan.md, G2: px up at the recoil's top (0:
	// none) and the bounce past the rest place in % of the recoil (0: none)
	uint32_t tank_recoil_lift;
	uint32_t tank_recoil_bounce;
	// docs/m109a6-paladin-indirect-fire-plan.md, I6, I7: a missed arc shot lands up
	// to this % of the distance off its target, within the limits in tiles; the
	// chance lost when no merc sees the target
	double   howitzer_scatter_percent;
	uint32_t howitzer_scatter_min;
	uint32_t howitzer_scatter_max;
	uint32_t howitzer_unseen_penalty;
	// docs/tank-sight-plan.md, S1: tiles added to a looker's sight range when
	// the target is a player tank, and the range never below the minimum
	uint32_t tank_sight_seen_bonus;
	uint32_t tank_sight_seen_min;
	// docs/vehicle-crew-experience-plan.md: the share (percent of the Gunner's)
	// of an armed vehicle's kill and assist experience for the rest of its
	// crew, 0 = none; and the crew's role stats on those kills
	uint32_t vehicle_crew_kill_share;
	// docs/tank-commander-leadership-plan.md: a tank Commander's Leadership tiers,
	// ascending by min; empty = off
	struct LeadershipTier { uint8_t min; uint8_t sight; uint8_t ap; uint8_t hit; };
	std::vector<LeadershipTier> tank_commander_leadership;
	bool     vehicle_crew_role_stats;
	// docs/vehicle-particles-plan.md: vehicles' particles (exhaust, track
	// dust, shot dust and smoke, the shot's light) and their caps
	bool     vehicle_particles_exhaust;
	bool     vehicle_particles_track_dust;
	bool     vehicle_particles_shot_dust;
	bool     vehicle_particles_shot_light;
	uint32_t vehicle_particles_max_per_vehicle;
	uint32_t vehicle_particles_max_total;
	// a cannon shot's particles (game.json vehicle_particles "shot";
	// distances in metres past the muzzle, docs/vehicle-particles-plan.md)
	struct VehicleShotParticles
	{
		uint8_t smoke_puffs;    // out of the barrel, one after another along it
		double  smoke_step;     // metres between them
		uint8_t big_dust_puffs; // the blast's big dust on the ground (vp_shot_dust)
		double  big_dust_at;    // the first straight ahead, the others within dust_angle
		uint8_t dust_puffs;     // small dust (vp_dust) scattered on the ground
		uint8_t dust_angle;     // degrees to each side of the gun's line
		double  dust_from;      // their distance from-to
		double  dust_to;
	};
	VehicleShotParticles vehicle_particles_shot;
	// the exhaust's and the tracks' puffs while driving (game.json
	// vehicle_particles "exhaust_puffs", "track_puffs"; spreads in metres)
	struct VehicleDrivePuffs
	{
		uint16_t diesel_every_ms;  // the exhaust: a puff from each point this often
		uint16_t turbine_every_ms;
		uint8_t  exhaust_puffs;    // puffs from each point at a time
		double   exhaust_spread;   // scattered this far around the point
		uint8_t  start_puffs;      // a vehicle starting off: this many at once
		uint16_t start_after_ms;   // after standing this long (the tracks' dust starts at once too)
		uint16_t dust_every_ms;    // the tracks: a puff from each point this often
		uint8_t  dust_puffs;
		double   dust_spread;
	};
	VehicleDrivePuffs vehicle_particles_drive;
	// the particles' animation pace in percent (game.json vehicle_particles
	// "animation_speed"; above 100 faster, they fade out sooner), in the order
	// diesel, turbine, dust, shot_dust, muzzle_smoke, rocket_trail, rocket_launch, wreck_smoke, jet_blast
	std::array<uint16_t, 9> vehicle_particles_speed;
	// a vehicle's headlights (docs/m1a2-abrams-pipeline-plan.md, G4):
	// switched by SHIFT+H, a cone of light this many tiles long and this many
	// degrees to each side of the hull's axis, only in the dark
	bool     vehicle_headlights;
	// the T-90's Shtora jammers glow red on its turret (<turret>_stg, its
	// own layer; docs/t90-pipeline-plan.md)
	bool     tank_shtora_glow;
	// a turret's step (1/32 of a turn) in ms, the vehicle's own
	// (vehicles.json "turretStepMs") first; 0: one step a tick of the
	// vehicle's animation, as before (docs/turret-turn-speed.md)
	uint16_t vehicle_turret_step_ms;
	uint8_t  vehicle_headlights_length;
	uint8_t  vehicle_headlights_half_angle;
	// the dust a vehicle's tracks (and a shot) raise on each terrain, in %
	// (0 none, 100 full; indexed by the terrain id of GetTerrainType())
	std::array<uint8_t, 16> vehicle_particles_dust;
	// the terrains' names in game.json vehicle_particles "dust", by terrain id
	static char const* const TERRAIN_NAMES[11];
	// docs/tank-night-darkening.md: the layered player's tank drawn darker at
	// night: TANK_NIGHT_CLOCK from_hour to to_hour at tank_night_brightness,
	// TANK_NIGHT_LIGHT shaded by the ground's light under it, TANK_NIGHT_OFF
	// as any character
	enum { TANK_NIGHT_OFF = 0, TANK_NIGHT_CLOCK = 1, TANK_NIGHT_LIGHT = 2 };
	uint8_t  tank_night_mode;
	uint8_t  tank_night_from_hour;
	uint8_t  tank_night_to_hour;
	// game.json tank_brightness: the layered player's tank's brightness to its
	// pictures (the original colours), by day (always, but the clock's night)
	// and in the clock's night
	double   tank_day_brightness;
	double   tank_night_brightness;

	/* Battle */
	bool f_drop_everything;               /**< Enemy drop all equipment. */
	// an enemy never leaves behind an item below its enemyDropUnlockAtProgress
	// (docs/enemy-drop-progress-plan.md, D11)
	bool enemy_drop_unlock_by_progress;
	// Tony, Devin and Bobby Ray stock an item only once the game progress reaches its
	// shopStockUnlockAtProgress (docs/game-progress-plan.md, stage 3)
	bool shop_stock_unlock_by_progress;
	// Tony and Devin: shopStockUnlockAtProgress may be this many points above the game progress
	uint8_t shop_stock_unlock_lead;
	// the chances of the shops in percent (docs/shop-chances-plan.md)
	struct ShopChances
	{
		uint8_t bobby_ray;
		uint8_t dealers[NUM_ARMS_DEALERS];
		uint8_t staple; // staple items, in every shop
		uint8_t of(ArmsDealerID const dealer) const { return dealer == ARMS_DEALER_BOBBYR ? bobby_ray : dealers[dealer]; }
	};
	ShopChances shop_delivery_chance;  // starting stock and new orders
	ShopChances shop_sale_base_chance; // other customers: (this + shopStockUnlockAtProgress / 2) / 2
	// the orders of the shops (docs/shop-chances-plan.md)
	uint8_t shop_order_at_stock_percent;             // ordered at this part of the list amount or less
	uint16_t shop_delivery_hours_min;
	uint16_t shop_delivery_hours_max;
	std::vector<uint16_t> shop_order_amount_percent; // of the missing pieces, one is picked
	// guaranteed dealer deliveries (Tony's big gun, bar alcohol, Sam's jar, Franz's video
	// camera, Jake's gas cans); false: off, Jake's gas cans are normal stock after the Shank quest
	bool dealer_guaranteed_deliveries;
	bool f_all_dropped_visible;           /**< All dropped equipment is visible right away. */

	bool multiple_interrupts;             // can interrupt more than once per turn

	int8_t enemy_weapon_minimal_status;   /**< Minimal status of the enemy weapon (0 - 100). */

	bool gui_extras;                      /* graphical user interface cosmetic mod */
	bool extra_attachments;               // allow more item attachments options
	bool skip_sleep_explanation;          // skip annoying popups

	bool middle_mouse_look;               // Look cursor with middle mouse button
	bool can_enter_turnbased;             // 'd' can start turnbased if in real-time
	bool turnbased_starts_when_spotted;   // turns only when an enemy sees a merc (or an attack); a merc seeing an enemy stops in real time

	bool ai_better_aiming_choice;         // decide where to shoot depending on to-hit probability if random choice is being made
	bool ai_go_prone_more_often;          // especially when already facing the right direction
	int8_t threshold_cth_head;            // threshold AI always take head shots, increase game difficulty
	int8_t threshold_cth_legs;            // threshold AI switch to leg shots from torso

	bool avoid_ambushes;                  // AI able to recognize and avoid ambushes on seeing friendlies' corpses
	bool stay_on_rooftop;                 // AI on guard on rooftop are disallowed to go down

	int8_t enemy_elite_minimum_level;     // increase challenge: minimum experience level for enemy elite soldier
	int8_t enemy_elite_maximum_level;     // maximum experience level for enemy elite soldier

	bool imp_load_saved_merc_by_nickname; // IMP merc is saved and can be loaded at IMP creation if has same nickname
	bool imp_load_keep_inventory;         // IMP merc gets inventory from last save game
	bool pablo_wont_steal;                // Packages not stolen

	float critical_damage_head_multiplier;//Head damage multiplier. Vanilla 1.5
	float critical_damage_legs_multiplier;//Legs damage multiplier. Vanilla 0.5
	int8_t chance_to_hit_minimum;         //Minimum chance to hit (0 - chance_to_hit_maximum) vanilla 1
	int8_t chance_to_hit_maximum;         //Maximum chance to hit (chance_to_hit_minimum - 100) vanilla 99

	int8_t aim_bonus_per_std_ap;          // Aim bonus % for first 4 AP (aim clicks) spent
	int8_t aim_bonus_sniperscope;         // Flat bonus after at suitable range
	int8_t aim_bonus_laserscope;          // Aim bonus in the dark
	int16_t range_penalty_silencer;        // Absolute penalty to range from silencer
	int16_t range_bonus_barrel_extender;   // Aim bonus from extender

	bool always_show_cursor_in_tactical;  // Always show mouse cursor during tactical view (if false, no mourse cursor is shown when moving in real-time mode, selecting a merc, etc)
	bool show_hit_chance;                 // Show chance-to-hit when pressing 'F' and next to mouse cursor when preparing an attack

	float website_loading_time_scale;     // Scales the loading time of websites on the laptop. Lower value means faster loading. Setting this to 0.0 removes the loading entirely.

	bool diagonally_interactable_doors;   // Open doors without exposing your mercs too much. Also affects switches.

	/* IMP */
	int8_t imp_attribute_max;             // IMP character attribute maximum 0 to 100, vanilla 85
	int8_t imp_attribute_min;             // IMP character attribute minimum 0 to imp_attribute_max, vanilla 35
	int32_t imp_attribute_bonus;          // IMP character attribute unallocated bonus points, vanilla 40
	int32_t imp_attribute_zero_bonus;     // IMP character attribute points given instead of imp_attribute_min, vanilla 15
	bool imp_pick_skills_directly;        // Use the IMP_SkillTrait selection screen from JA2.5, skipping the personality quiz, vanilla falase

	/* M.E.R.C. */
	uint8_t merc_online_min_days;         // The earliest day on or after which M.E.R.C. goes online
	uint8_t merc_online_max_days;         // The latest day on or before which M.E.R.C. goes online

	// Difficulty / Campaign Progress
	float progress_weight_kills;         // Weight of kill count on campaign progress
	float progress_weight_control;       // Weight of area control on campaign progress
	float progress_weight_income;        // Weight of income on campaign progress
	int8_t kills_per_point_easy;             // Kills per point for difficulty Easy
	int8_t kills_per_point_medium;             // Kills per point for difficulty Medium
	int8_t kills_per_point_hard;             // Kills per point for difficulty Hard
	int8_t progress_event_madlab_min;     // Minimum first progress to trigger event Quest Madlab
	int8_t progress_event_mike_min;       // Minimum first progress to trigger event Mike
	int8_t progress_event_iggy_min;       // Minimum first progress to trigger event Iggy
	uint8_t game_progress_sector_percent; // Drop progress per first tactical visit of a town/SAM sector
	uint8_t game_progress_quest_percent;  // Drop progress per completed quest

	// Enemy and militia equipment by game progress (docs/enemy-equipment-progress-plan.md)
	struct OffsetRange { int8_t min; int8_t max; };
	// by editor equipment level: bad, poor, average, good, great (E7)
	OffsetRange enemy_equipment_level_offsets[5];
	// by soldier type for strategically created soldiers: admin, army, elite (E8)
	OffsetRange enemy_equipment_type_offsets[3];
	// by difficulty, enemies only: easy, experienced, expert (E9)
	int8_t enemy_equipment_difficulty_offsets[3];

	// Enemy Elite Heavy (docs/enemy-elite-heavy-plan.md): one in every elites_per_heavy
	// elites of a sector, plus the difficulty modifier (easy, experienced, expert) once
	// the sector has at least elites_per_heavy elites
	bool enemy_elite_heavy_enabled;
	uint8_t enemy_elite_heavy_elites_per_heavy;
	int8_t enemy_elite_heavy_difficulty_modifiers[3];

	// Enemy ammo by chance table (docs/enemy-ammo-chances-plan.md): row by progress
	// (0-9, 10-19, ..., 90-100), columns REGULAR, HP, AP, SUPER_AP in percent
	uint8_t enemy_ammo_type_chances[10][4];
	uint8_t enemy_ammo_buckshot_chance; // shotguns: buckshot / flechette, rest the others
	uint8_t enemy_ammo_he_chance;       // rockets: HE, rest HEAT

	// AP to reload a weapon by its type (weapons.json internalType, HEAVY_WEAPON for the
	// heavy weapons and launchers); a weapon's own ubAPCostPerReload wins
	// (docs/weapon-reload-ap-plan.md)
	std::map<ST::string, uint8_t> weapon_reload_ap;

	int8_t unhired_merc_deaths_easy;       // Maximum unhired mercs KIA difficulty Easy
	int8_t unhired_merc_deaths_medium;       // Maximum unhired mercs KIA difficulty Medium
	int8_t unhired_merc_deaths_hard;       // Maximum unhired mercs KIA difficulty Hard

	uint16_t start_sector;        // Starting sector
	bool reveal_start_sector;     // Should the start sector radar map be shown at start

	/* Militia recruitment (buying militia instead of training it) */
	bool militia_recruitment;                 // Train > Militia opens the recruitment panel, the militia training is off
	int32_t militia_recruit_price[4];         // base price of one militia, per rank (green, regular, elite, elite heavy)
	uint8_t militia_recruit_leadership_max[4];// leadership brackets (upper bounds) for the price modifiers
	int32_t militia_recruit_price_percent[4]; // price in percent of the base price, per leadership bracket

	/* Watching a militia battle (autoresolve's "Watch the battle") */
	bool militia_watch_realtime;              // the watched battle is fought in real time, without turns
	uint16_t militia_watch_ai_delay_ms;       // real time: the time between two decisions of a soldier in the battle (both sides)

	/* Militia AI */
	bool militia_explosives_spare_friends;    // the militia don't throw / fire explosives at targets with friends near them

	////////////////////////////////////////////////////////////
	//
	////////////////////////////////////////////////////////////
};


// docs/heavy-gunner-engine-plan.md, stage 4: the heavy minigunner's size from
// its pictures' folder name ("x1_3" 1.3, "x2" 2.0; 1.3 for any other name)
inline double HeavyGunnerSizeOf(ST::string const& folder)
{
	char const* p = folder.c_str();
	if (*p != 'x' || p[1] < '1' || p[1] > '9') return 1.3;
	double size = p[1] - '0';
	if (p[2] == '\0') return size;
	if (p[2] != '_' || p[3] < '0' || p[3] > '9' || p[4] != '\0') return 1.3;
	return size + (p[3] - '0') / 10.0;
}

// ... and the height its bullets fly at: the torso's 127 x the size, at most
// 175 (a standing soldier's structure ends at 191)
inline uint8_t HeavyGunnerBulletHeight(double const size)
{
	double const h = 127.0 * size + 0.5;
	return uint8_t(h > 175.0 ? 175.0 : h < 31.0 ? 31.0 : h);
}
