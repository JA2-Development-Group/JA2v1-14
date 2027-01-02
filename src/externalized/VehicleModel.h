#pragma once

#include "Campaign_Types.h"
#include "JA2Types.h"
#include "Json.h"
#include "MercSystem.h"

#include <array>
#include <optional>
#include <utility>
#include <vector>

class ItemSystem;

// vehicles.json "kind" (docs/four-tanks-plan.md): a tank has the tank's
// rules (crew of 4 with roles, Armament box, cannon), a helicopter its Pilot,
// Gunner, rotors and flight (docs/ah-64d-apache-pipeline-plan.md), an aeroplane
// its crew, engines and racks (docs/su-24m-fencer-pipeline-plan.md), any other
// vehicle none of them
enum class VehicleKind : uint8_t { VEHICLE, TANK, HELICOPTER, AEROPLANE };

// vehicles.json "tank" (docs/four-tanks-plan.md, stage 2): a tank's body and
// look
struct TankLook
{
	uint8_t    body;      // its body type (a player's tank body)
	bool       layers;    // true: hull + turret; false: the classic pictures
	ST::string hull;      // layers: the hull's pictures (32 directions)
	ST::string turret;    // layers: the turret's pictures
	ST::string structure; // layers: its footprint (.JSD)
	// layers, optional: its burnt wreck's picture (8 directions; its footprint
	// tilecache/<the file's name>.jsd), the corpse it leaves and its dying picture
	// (docs/tank-wrecks-plan.md); empty: the classic wreck TANK2_DEAD
	ST::string wreck;
	// brightness to the pictures' colours by day / in the clock's night;
	// 0: game.json tank_brightness
	double     day_brightness;
	double     night_brightness;
	// its cannon, an item of the weapon type CANNON; 0: TANK_CANNON; may it be
	// fired while driving (docs/m109a6-paladin-pipeline-plan.md, E1, H7)
	uint16_t   cannon = 0;
	bool       fires_moving = true;
	// layers, optional: its elevating gun, a layer of its own over the turret (32
	// directions x elevations, <gun>.muzzle.json, <gun>_shd), the time of one
	// elevation step and the elevation at rest in degrees
	// (docs/m109a6-paladin-pipeline-plan.md, E2); empty: the gun is part of the turret
	ST::string gun;
	uint16_t   gun_step_ms = 60;
	double     gun_rest = 0;
	// its elevation by the target's distance when the cannon is aimed: [tiles,
	// degrees], rising by the tiles, straight between them; empty: it stays (E4)
	std::vector<std::pair<double, double>> gun_aim;
	// the same for a howitzer's high arc, from its least to its greatest range
	// (docs/m109a6-paladin-indirect-fire-plan.md); empty: it has none
	std::vector<std::pair<double, double>> gun_arc;
	// its travel lock (docs/m109a6-paladin-pipeline-plan.md, E3), pictures
	// <hull>_lck: the gun, at gun_rest while locked, rises to this elevation out
	// of the open clamp; the time of one of the lock's phases
	bool       gun_lock = false;
	double     gun_lock_clear = 0;
	uint16_t   gun_lock_step_ms = 120;
	// the elevation motor while the gun moves and the lock's clank; empty: silent (E6)
	ST::string gun_sound;
	ST::string gun_lock_sound;
};

// vehicles.json "effects" (docs/vehicle-particles-plan.md): the exhaust's
// kind and the points of the particles, each [forward, right, up] in metres
// from the vehicle's middle on the ground, unitsPerMetre world units a metre
// (10 x the pictures' scale)
enum class VehicleExhaust : uint8_t { NONE, DIESEL, TURBINE };

struct VehiclePoint
{
	double forward, right, up;
};

// "steer": the front wheels' own picture layer <hull>_str turns ahead of a turn
// (docs/m923a2-pipeline-plan.md, section 3); angles 0: none
struct VehicleSteer
{
	uint8_t  angles  = 0;  // the picture's positions from full left to full right, odd
	uint16_t step_ms = 55; // the time of one position (halved in turn-based combat)
	uint8_t  ahead   = 2;  // tiles of the path looked at
};

struct VehicleEffects
{
	VehicleExhaust            exhaust = VehicleExhaust::NONE;
	double                    units_per_metre = 10;
	std::vector<VehiclePoint> exhaust_points;
	std::vector<VehiclePoint> track_points;       // the rear ends of the tracks (dust)
	std::vector<VehiclePoint> track_front_points; // their front ends (dust when reversing)
	double                    muzzle_up = 1.5;    // the cannon's muzzle above the ground, metres (shot smoke)
	double                    track_link = 0.15;  // one track link, metres (the running gear layer's phases)
	VehicleSteer              steer;
	std::vector<VehiclePoint> lamp_points;        // the headlights (their middle: the light's origin)
	// where the crew looks from (docs/tank-sight-plan.md, S4): the tile under
	// the point and the eyes "up" metres above the ground; none: the vehicle's
	// middle tile, crouched
	bool                      has_sight_point = false;
	VehiclePoint              sight_point{ 0, 0, 0 };
	// tiles the Commander and the Gunner see further in the dark through the
	// vehicle's night sights (docs/tank-sight-plan.md, S7), 0-20
	uint8_t                   night_sight = 0;
	// the picture's ground middle off the vehicle's place, in world units (from
	// "pictureShift" in screen pixels; the classic Hummer's art, docs/m1025-separate-vehicle-plan.md):
	// added to every point, whatever the direction
	double                    shift_x = 0;
	double                    shift_y = 0;
};

// "effects" of vehicles.json; std::runtime_error (DataError) when wrong
VehicleEffects ParseVehicleEffects(JsonObject const&);

// vehicles.json "helicopter" (docs/ah-64d-apache-pipeline-plan.md, section 8):
// the rotors and the flight of a "kind": "helicopter"
// "rockets" of a helicopter: the missiles under its wings, its second weapon
// (docs/ah-64d-apache-pipeline-plan.md, stage G6)
struct HelicopterRockets
{
	// "item": their launcher, a reloadable rocket launcher of weapons.json; as many
	// missiles as its ubMagSize; 0: none
	uint16_t                  item = 0;
	// "points": the middle of each missile on its rail, in the order they leave
	std::vector<VehiclePoint> points;
	// "picture": the flying missile, 32 directions x "angles" (degrees it dives,
	// rising from 0) x the flicker of its flame
	ST::string                picture;
	std::vector<double>       angles;
	// "flash": the launch flash, 32 directions x 2 sides (left, right) x its frames
	ST::string                flash;
	// the flight: tiles a second, and tiles a second gained in each second
	double                    start_speed  = 8;
	double                    acceleration = 32;
};

// one of "sideGuns": a gun in a side window
struct HelicopterSideGun
{
	bool       right = false; // "side": "left" or "right"
	ST::string picture;       // 32 directions x angles, as the gun under a nose
	uint16_t   item  = 0;     // "item", of the class gun; 0: none of them fires
	double     arc   = 60;    // "arc": the degrees it turns from straight out to the nose and to the tail
	uint8_t    gunner = 1;    // "gunner" less one: the seat of the one who fires it
};

// one of the "racks" of an aeroplane: the places under its wings and its hull for one kind of weapon
// (docs/su-24m-fencer-pipeline-plan.md, G1)
struct AeroplaneRack
{
	// "item": a reloadable rocket launcher of weapons.json; as many weapons as its ubMagSize
	uint16_t                  item = 0;
	// "points": the middle of each weapon, in the order they leave
	std::vector<VehiclePoint> points;
	// "flight", in an air strike (stage G5). "pictures": of the weapon in the air, <pictures>_prt, _psh
	// and _jet; "fallSeconds" till it hits; "releaseSeconds" before the aeroplane is above the target
	// (0: a bomb, it keeps the aeroplane's speed); "motorSeconds" after the release (-1: it has none)
	ST::string                pictures;
	double                    fall    = 1;
	double                    release = 0;
	double                    motor   = -1;
};

// "strike": its flight over the target, screen pixels a second and above the ground; its sound, and
// after how many seconds of it the aeroplane is overhead
struct AeroplaneStrikeLook
{
	double     speed      = 900;
	double     height     = 500;
	ST::string sound;
	double     sound_peak = 0;
};

// vehicles.json "aeroplane": what an aeroplane has and a helicopter has not
struct AeroplaneLook
{
	static constexpr size_t RACKS = 2;
	std::array<AeroplaneRack, RACKS> racks;
	// "takeOff" (stage G2), in tiles: the least runway it uses, "runwayLength" and "runwayWidth"; "run",
	// from where it stands till its main wheels leave the ground, "leastRun" on a shorter runway;
	// "speed" then, tiles a second
	uint8_t      runway_length = 70;
	uint8_t      runway_width  = 6;
	double       run           = 70;
	double       least_run     = 45;
	double       lift_off_speed = 36;
	// "wingSpan" with its wings spread for the take-off, metres
	double       wing_span     = 18;
	// "afterburnerSound": when they light; empty: silent
	ST::string   afterburner_sound;
	// "landing" (stage G6), in tiles: "run" on the ground till it stands, "leastRun" where the runway is
	// shorter; "speed" when its wheels touch it; "sound", "soundTouch" seconds of it before they do
	double       landing_run        = 60;
	double       least_landing_run  = 45;
	double       landing_speed      = 30;
	ST::string   landing_sound;
	double       landing_sound_touch = 0;
	AeroplaneStrikeLook strike;
};

struct HelicopterLook
{
	// "rotor", the main one: its blades, its hub (a point as those of "effects"),
	// its radius in metres (it blows up dust in a ring there; 0: none), its full
	// speed in degrees a second and the arc in degrees each blade is smeared over
	// at full speed (0: drawn sharp at any speed); "clockwise": it turns so, seen from
	// above (else anticlockwise, as the American ones)
	uint8_t      blades       = 4;
	VehiclePoint hub{ 0, 0, 0 };
	double       rotor_radius = 0;
	double       rotor_speed  = 760;
	double       rotor_smear  = 22;
	bool         rotor_clockwise = false;
	// "rearRotor": a second main rotor, as fast as the first one with the same blades, but
	// turning the other way (docs/mh-47e-chinook-pipeline-plan.md); instead of a tail rotor
	bool         has_rear_rotor = false;
	VehiclePoint rear_hub{ 0, 0, 0 };
	// "tailRotor": the degrees after which its picture repeats, its full speed
	double       tail_repeat  = 180;
	double       tail_speed   = 1350;
	// the engines' start and stop; the climb to the lowest flight height
	uint16_t     spin_up_ms   = 4500;
	uint16_t     spin_down_ms = 4500;
	uint16_t     climb_ms     = 2600;
	// "flightHeights": screen pixels above the ground, rising; Page Up and Page
	// Down go from one to the next
	std::vector<uint16_t> flight_heights;
	// how far it sways up and down while it hovers, in screen pixels
	double       hover_sway = 1.6;
	// turn-based: AP the Pilot pays for starting or stopping the engines, for
	// taking off or climbing to the next height, for landing or going down
	uint8_t      engine_ap   = 10;
	uint8_t      take_off_ap = 10;
	uint8_t      landing_ap  = 10;
	// to another place in the air: its speed in tiles a second, the Pilot's AP a tile
	// (turn-based), the fuel of 100 tiles and of a minute in the air (real time), both
	// of a tank of 10000
	double       flight_speed              = 10;
	double       flight_ap_per_tile        = 0.5;
	uint16_t     flight_fuel_per_100_tiles = 600;
	uint16_t     hover_fuel_per_minute     = 60;
	// on the strategic map by air: the minutes and the fuel of a sector (stage G9)
	uint8_t      minutes_per_sector        = 10;
	uint16_t     fuel_per_sector           = 600;
	// "panel": its own inventory panel on the tactical screen, a 1920x284 file of the
	// interface folder (docs/helicopter-panel-plan.md); empty: the tank's or the Hummer's
	ST::string   panel;
	// "landingCostMapEdges", "landingCostAnywhere": dollars for a landing in a sector
	// with enemies
	uint32_t     landing_cost_map_edges = 0;
	uint32_t     landing_cost_anywhere  = 0;
	// "minCrew": so many people fit for it must be in its first seats, the Pilot's, the 2nd
	// Pilot's (Gunner) and so on; with fewer it doesn't start or fly
	uint8_t      min_crew = 2;
	// "crewRoles": the names of these seats, as many as "minCrew"; empty: the Pilot and the
	// Co-Pilot (Gunner)
	std::vector<ST::string> crew_roles;
	// "dropsSoldiers": those aboard beyond its crew can go down ropes in a sector with
	// enemies, in one of these two zones (docs/helicopter-panel-plan.md, section 8)
	bool         drops_soldiers = false;
	// "ropePoint": the lower edge of its hull where their rope hangs, beside the door; of
	// one with sliding doors the hook of the winch over its right door. "ropePoints": as many
	// ropes as points, the first one hangs over the chosen spot (docs/mh-47e-chinook-pipeline-plan.md, G3)
	std::vector<VehiclePoint> rope_points{ { 0, 0, 1 } };
	static constexpr size_t   MOST_ROPES = 3;
	// "dropDirections": the two directions of its hull (of the 32) while they go down; the
	// second one is the first one's mirror image on the screen
	std::array<uint8_t, 2> drop_directions{ { 4, 20 } };
	// "doorway": the open door, metres from that hook to its edges; all 0: no doors. Of a
	// ramp: "front" the way they come along it, "down" its floor below the hooks
	struct { double back = 0, front = 0, down = 0, up = 0; } doorway;
	// "rampWay": the way over its ramp for those who walk out instead, from the hold to the
	// ground behind it, metres; "right" is how far each of the two files goes from the middle.
	// Empty: they don't walk out (docs/mh-47e-chinook-pipeline-plan.md, G4)
	std::vector<VehiclePoint> ramp_way;
	// "rampDoors": the ground below its open clamshell doors, metres: no walls and trees may stand
	// there; all 0: none (docs/mi-26-halo-pipeline-plan.md, G2)
	struct { double front = 0, back = 0, side = 0; } ramp_doors;
	// the rotor's sound, repeated while it turns; empty: silent
	ST::string   rotor_sound;
	// "gunItem": the gun under its nose (the "turret" picture), an item of the class
	// gun; 0: unarmed. "gunArc": the degrees it turns to each side of the nose (G5)
	uint16_t     gun_item = 0;
	double       gun_arc  = 90;
	// "sideGuns": at most one on each side
	std::vector<HelicopterSideGun> side_guns;
	HelicopterRockets rockets;
	// only an aeroplane's: it has no rotors, guns or drops, and its engines are the
	// "rotor" here (their time to start and stop, their sound)
	std::optional<AeroplaneLook> aeroplane;
};

// "helicopter" of vehicles.json; std::runtime_error (DataError) when wrong
HelicopterLook ParseHelicopterLook(JsonObject const&);

// "aeroplane" of vehicles.json, the items of its racks left out; the same when wrong
HelicopterLook ParseAeroplaneLook(JsonObject const&);

class VehicleModel
{
public:
	VehicleModel(ST::string enterSound, ST::string movementSound, ProfileID profileID, VehicleMovementType movementType, uint16_t armourType, uint8_t seats, uint8_t repairPointsDivisor, uint8_t slotLimitMultiplier, uint16_t tacticalFuelPer100Tiles, uint8_t travelTimePerSector, uint8_t fuelPerTravelMinute, uint8_t gunStackBigPocket, uint8_t gunStackSmallPocket, VehicleKind kind = VehicleKind::VEHICLE);
	static const VehicleModel* deserialize(const JsonValue& obj, const ItemSystem* itemSystem, const MercSystem* mercSystem);
	static void validateData(const std::vector<const VehicleModel*>& vehicles);

	const ST::string   enter_sound;
	const ST::string   move_sound;
	const ProfileID profile;
	const VehicleMovementType   movement_type;
	const uint16_t  armour_type;
	const uint8_t   seats;
	// repair points that restore one point of the vehicle's condition
	const uint8_t   repair_points_divisor;
	// a merc's per-pocket item limit times this is the vehicle's (cargo)
	const uint8_t   slot_limit_multiplier;
	// fuel (of 10000, a full tank) 100 tiles of driving on the tactical map
	// cost on a road; twice that off the road
	const uint16_t  tactical_fuel_per_100_tiles;
	// minutes a CAR or TRACKED vehicle takes for a road sector on the strategic map
	const uint8_t   travel_time_per_sector;
	// fuel (of 10000, a full tank) one minute of strategic travel costs
	const uint8_t   fuel_per_travel_minute;
	// guns of one kind in one big / small cargo slot, never more than the
	// gun's own stack size; big 0 = the gun's stack size
	// (docs/gun-stacking-plan.md, G9)
	const uint8_t   gun_stack_big_pocket;
	const uint8_t   gun_stack_small_pocket;
	const VehicleKind kind;

	bool isTank()       const { return kind == VehicleKind::TANK; }
	bool isHelicopter() const { return kind == VehicleKind::HELICOPTER; }
	bool isAeroplane()  const { return kind == VehicleKind::AEROPLANE; }

	// a tank's look (only for "kind": "tank")
	std::optional<TankLook> tank_look;
	// a helicopter's rotors and flight, an aeroplane's engines and racks (only for
	// "kind": "helicopter" and "aeroplane")
	std::optional<HelicopterLook> helicopter_look;
	// a 3D car's (the M1025's, the Tigr-M's) hull picture (its wheels, lamps and shadow by
	// its name) and roof turret picture, vehicles.json "hull" and "turret"; empty: the
	// code's (docs/m1025-separate-vehicle-plan.md, section 8; docs/tigr-m-pipeline-plan.md);
	// the 3D trucks' hull only (docs/m923a2-pipeline-plan.md, docs/ural-4320-pipeline-plan.md);
	// a helicopter's hull and the gun under its nose (docs/ah-64d-apache-pipeline-plan.md)
	ST::string hull;
	ST::string turret;
	// exhaust and dust (docs/vehicle-particles-plan.md); none by default
	VehicleEffects effects;
	// its turret's step (1/32 of a turn) in ms; 0: game.json
	// vehicle_turret_step_ms (docs/turret-turn-speed.md)
	uint16_t turret_step_ms = 0;
	// how fast its cannon shot's picture plays (the flash, the gun's recoil
	// frames and push): 2 twice as fast, 0.5 twice as slow; vehicles.json
	// "flashSpeed" 0.1-10, default 1 (docs/vehicle-flash-and-move-speed-plan.md)
	double flash_speed = 1.0;
	// how fast it drives across the tactical screen (its move ticks come this
	// many times as often; AP and fuel as they are): vehicles.json "moveSpeed"
	// 0.1-10, default 1 (docs/vehicle-flash-and-move-speed-plan.md)
	double move_speed = 1.0;
	// a vehicle's (not a tank's: its "tank" block) brightness to its pictures'
	// colours by day / in the clock's night, "brightness": { "day", "night" };
	// 0: game.json tank_brightness (docs/hummer-3d-pipeline-plan.md, H-G2)
	double day_brightness = 0;
	double night_brightness = 0;
};
