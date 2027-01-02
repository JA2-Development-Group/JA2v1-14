#pragma once
// Vehicles' particles: exhaust, track dust, shot dust and smoke as short full
// colour animations in the world, shaded by the ground's light, purely visual
// and not saved (docs/vehicle-particles-plan.md).

#include "JA2Types.h"
#include "Types.h"

struct ANITILE;
struct SOLDIERTYPE;
struct VehiclePoint;

enum class VehicleParticle : UINT8
{
	DIESEL,
	TURBINE,
	DUST,
	SHOT_DUST,
	MUZZLE_SMOKE,
	ROCKET_TRAIL,  // behind a helicopter's missile (Helicopter_Rockets.h)
	ROCKET_LAUNCH, // where it left
	WRECK_SMOKE,   // out of a helicopter that is shot down, over its wreck afterwards
	JET_BLAST,     // behind an aeroplane's afterburners on the runway (Aeroplane_TakeOff.h)
	COUNT
};

// The particle's picture: tilecache/vp_<kind>.png (tools/vehicle_particles/make_puffs.py)
char const* VehicleParticleFile(VehicleParticle);
char const* VehicleParticleName(VehicleParticle);
// its animation pace in percent: game.json vehicle_particles "animation_speed"
UINT16 VehicleParticleSpeed(VehicleParticle);

// A particle at the world position (world units, as a character's dXPos /
// dYPos) height pixels above the ground, on the ground floor: how long it
// lives (ms, its frames' durations), 0 when the place is off the map or its
// picture is missing. over: drawn over everything, also over a helicopter in the
// air; made: the animation itself (valid until its life ends).
UINT32 SpawnVehicleParticle(VehicleParticle, INT16 world_x, INT16 world_y, INT16 height,
	bool over = false, ANITILE** made = NULL);

// A vehicle's point ([forward, right, up] metres, vehicles.json "effects")
// at the hull's direction (32 steps, north 0, as ubHiResDirection): its
// offset from the vehicle's middle in world units and its height in pixels.
void VehiclePointPlace(VehiclePoint const&, UINT8 hires_direction, double units_per_metre,
	double& dx, double& dy, INT16& height);

// Where a crew member of a ground vehicle with a vehicles.json "sightPoint"
// looks from (docs/tank-sight-plan.md, S4): the tile and the eyes' height
// (height units, with the ground's); false for everybody else
bool CrewSightPoint(SOLDIERTYPE const&, GridNo& grid_no, FLOAT& z);
// The tile one's sight starts from: the sight point's, or his own
GridNo SightGridNo(SOLDIERTYPE const&);
// Which way a tank's crew member looks (docs/tank-sight-plan.md, S5): the
// Commander all around (DIRECTION_IRRELEVANT), the Gunner and the Loader the
// turret's direction, the Driver the hull's (8 directions); a Hummer's
// Driver the hull's, its Gunner the roof turret's (section 6); -1 for
// everybody else (his own direction)
INT8 CrewLookDirection(SOLDIERTYPE const&);
// The tiles a tank's Commander or Gunner sees further in the dark through the
// vehicle's night sights (vehicles.json "nightSight", docs/tank-sight-plan.md, S7); 0 else
UINT8 CrewNightSight(SOLDIERTYPE const&);
// A player tank or Hummer: its crew looks again when one's direction above changes
// (the turret or the hull turned)
void UpdateCrewLookDirections(SOLDIERTYPE const& vehicle);

// game.json vehicle_particles "dust": the chance (0-100) of dust on a terrain
UINT8 VehicleDustPercent(UINT8 terrain);
// The hull's direction (32 steps): ubHiResDirection, but for the classic
// tank (its frame shows the turret) its hull axis' front
// (docs/classic-tank-effects-plan.md)
UINT8 VehicleHullDirection(SOLDIERTYPE const&);
UINT8 TwoAxisHullDirection(UINT8 axis); // TANK_HULL_NS / TANK_HULL_EW
// whether a move of dx, dy (world units) goes against the hull's direction
bool VehicleMovesBackwards(UINT8 hires_direction, double dx, double dy);

// Each tactical update of a vehicle: its exhaust while it drives or turns, a
// burst when it starts off, the dust behind its tracks by the terrain
// (game.json vehicle_particles, the caps).
void UpdateVehicleParticles(SOLDIERTYPE&);

// The running gear layer (docs/m1a2-abrams-pipeline-plan.md, G3): each
// tactical update the distance a vehicle drove (backwards against) or its
// tracks turned in place moves its tracks along one link (vehicles.json
// "effects" "trackLink"); not saved.
void UpdateVehicleTrack(SOLDIERTYPE const&);
// its phase of phases (the layer's frames per direction)
UINT8 VehicleTrackPhase(SOLDIERTYPE const&, UINT16 phases);
// its wheels stand at the beginning of their turn, where it is now
void RestVehicleTrack(SOLDIERTYPE const&);
// the track's place after moving metres along a link of link metres, and its phase
double VehicleTrackAdvance(double along, double metres, double link);
UINT8 VehicleTrackPhaseOf(double along, double link, UINT16 phases);

// Steering front wheels (vehicles.json "effects" "steer", <hull>_str;
// docs/m923a2-pipeline-plan.md, section 3): each frame they move at their own
// pace towards the next turn of the path, hold while the hull turns and go back
// to straight, also when the vehicle stands; not saved.
void UpdateVehicleSteering(SOLDIERTYPE const&);
// their position (0 full left ... the last full right, the middle straight) and
// how many there are (0: no steering wheels)
UINT8 VehicleSteerAngle(SOLDIERTYPE const&, UINT8& angles);
// Which way they turn: -1 left, 0 straight, 1 right. hull_turn: the turn being
// made, 1/32 of a circle, clockwise positive; path [index] the step being made
// (8 directions), the turns of the next ahead steps are added; reversing: the
// other way.
INT8 VehicleSteerTurn(INT8 hull_turn, UINT8 const* path, UINT8 index, UINT8 size, UINT8 ahead, bool reverse);
// one position nearer to it
UINT8 VehicleSteerStep(UINT8 angle, INT8 turn, UINT8 angles);
// the layer's frame, false if the picture does not have it
bool VehicleSteerFrame(UINT16 direction, UINT8 angle, UINT8 angles, UINT8 phase, UINT16 frames_per_dir, UINT32& frame);

// A player vehicle's headlights (vehicles.json "effects" "lampPoints",
// game.json vehicle_headlights; docs/m1a2-abrams-pipeline-plan.md, G4): SHIFT+H
// switches them; in the dark a cone of light from the lamps' middle along the
// hull, turned in 16 steps; on / off saved with the vehicle (VEHICLETYPE
// fHeadlights).
bool VehicleHasHeadlights(SOLDIERTYPE const&);
bool VehicleHeadlightsOn(SOLDIERTYPE const&);
// on and lit now (in the dark): its cone burns, its lamps glow
bool VehicleHeadlightsBurning(SOLDIERTYPE const&);
// on / off; whether they are on now
// The place of a turret's axis (its offset from the vehicle's middle on the
// screen, pixels) seen from the turret's direction, metres: forward and right
VehiclePoint TurretOffsetPoint(INT16 offset_x, INT16 offset_y, UINT8 hires_direction, double units_per_metre);
// How many of n dust puffs a gun at this elevation blows up: all level, none
// upright (n x cos squared)
UINT8 ShotDustPuffs(UINT8 n, double elevation_degrees);
bool ToggleVehicleHeadlights(SOLDIERTYPE const&);
// each tactical update: the cone follows the vehicle, burns only in the dark
void UpdateVehicleHeadlights(SOLDIERTYPE const&);
// the cone's direction (16 steps) of a hull direction (32 steps)
UINT8 VehicleHeadlightDirection(UINT8 hires_direction);

// A vehicle's cannon shot: smoke out of the muzzle, the blast's dust on the
// ground in front of it (by the terrain) and a short light at night
// (game.json vehicle_particles shot_dust, shot_light).
void StartVehicleShotEffects(SOLDIERTYPE const&);
// A shot's light at night there (world units), if game.json's shot_light allows it,
// for so long (0: a shot's 150 ms).
void StartVehicleShotLight(double world_x, double world_y, UINT32 ms = 0);
// The lights whose time is over go out.
void UpdateVehicleShotLights();
// A helicopter falls (Helicopter.h): a puff of black smoke out of each of its engines.
void PuffFallingHelicopter(SOLDIERTYPE const&);
// It is shot down in the air: one explosion in the middle of its engines, where it
// smokes from then on. A picture, a sound and a light at night only: it hurts nobody.
void BlastFallingHelicopter(SOLDIERTYPE const&);
// Its explosion burns on where the engines are now.
void MoveFallingHelicopterBlast(SOLDIERTYPE const&);
// It came down there: its wreck smokes for about a minute, not saved
// (docs/ah-64d-apache-pipeline-plan.md, G8). Each tactical pass: the next puffs.
void StartHelicopterWreckSmoke(SOLDIERTYPE const&);
void UpdateWreckSmoke();
// Milliseconds from one puff to the next so long after it came down: denser at
// first; 0: it is over
UINT32 WreckSmokePause(UINT32 passed_ms);

// A new world: no particle states, no shot lights.
void ResetVehicleParticles();

// Cheat (ALT+9 in cheat mode): the next kind of particle in the middle of the
// grid number, 20 px above the ground, named in a message.
void SpawnTestVehicleParticle(GridNo grid_no);
