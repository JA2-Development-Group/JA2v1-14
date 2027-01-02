#pragma once
// The 3D helicopters (vehicles.json kind "helicopter"): their engines, rotors and
// height above the ground (docs/ah-64d-apache-pipeline-plan.md, sections 4 and 6).
// An order -- engines off, engines on, in the air -- and two numbers that follow
// it with the clock: how far the engines have run up and how high the helicopter
// is. Everything else is asked from them: may it drive, does it stand in the way,
// where is it drawn, which picture do the rotors show. The height is its own; the
// game's level (bLevel) stays 0.
// In the air it flies to any tile of the map in a straight line, over everything
// (stage G4): not along a path with the walking animations, but by the same clock.

#include "Isometric_Utils.h"
#include "JA2Types.h"
#include "Types.h"

#include <string_theory/string>

#include <array>
#include <functional>
#include <vector>

struct HelicopterLook;
struct HelicopterSideGun;
struct SOLDIERTYPE;
struct VEHICLETYPE;
struct VehiclePoint;


enum HelicopterOrder : UINT8
{
	HELI_ENGINES_OFF,
	HELI_ENGINES_ON,
	HELI_FLYING,
	HELI_FALLING, // shot down in the air (stage G8): the soldier's life is 0, its vehicle not yet destroyed
	NUM_HELICOPTER_ORDERS
};

enum HelicopterFlightFlags : UINT8
{
	HELI_ON_ITS_WAY   = 0x01, // it flies to HelicopterState::target
	HELI_BRAKES       = 0x02, // hard, to the target near it
	HELI_LANDS_ITSELF = 0x04, // to a place where it can land, nobody flies it
	HELI_PAYS         = 0x08, // for the Pilot's AP: the order was given in combat
	HELI_FLIGHT_FLAGS = 0x0f,
	// how it came by the strategic map (stage G9), until it is put into the sector:
	HELI_COMES_FLYING    = 0x10, // it hovers there
	HELI_COMES_TO_BATTLE = 0x20, // it does if the enemy is still there
	HELI_ARRIVAL_FLAGS   = 0x30,
	// it waits high above its sector on the strategic map, enemies are there and it
	// has not been told to go in; no part of the sector (Helicopter_Travel.cc)
	HELI_HOLDS_ABOVE     = 0x40,
	// ... only with it: the player was asked how (docs/helicopter-panel-plan.md, section 8),
	HELI_HAS_ASKED       = HELI_COMES_FLYING,
	// and has chosen to go in
	HELI_ENTERS          = HELI_COMES_TO_BATTLE,
	// an aeroplane above its sector (Aeroplane_Travel.cc) goes home to an airfield,
	AEROPLANE_GOES_HOME   = HELI_LANDS_ITSELF,
	// or back to the sector it left, for its way was cancelled
	AEROPLANE_TURNED_BACK = HELI_BRAKES,
	// above its target, whose strike has not been over yet (Aeroplane_Strike.cc)
	AEROPLANE_STRIKES     = HELI_ENTERS,
	// sent to another airfield, to land there; with AEROPLANE_GOES_HOME: enemies have taken that
	// one, it returns to where it took off
	AEROPLANE_MOVES       = HELI_ON_ITS_WAY,
	// it took off by an order on the strategic map and has reached no other sector yet
	AEROPLANE_JUST_LEFT   = HELI_PAYS,
	// the SAM site over the sector it is reaching has had its shot
	HELI_SHOT_AT         = 0x80
};


// Part of the vehicle's soldier and saved with it (LoadSaveSoldierType.cc)
struct HelicopterState
{
	UINT8 order       = HELI_ENGINES_OFF;
	UINT8 height_step = 0; // which of vehicles.json "flightHeights" it flies at
	FLOAT spin        = 0; // the engines' run up: 0 they stand still, 1 full speed
	FLOAT height      = 0; // screen pixels above the ground, without the hover's sway
	FLOAT climb       = 0; // how fast that changes, pixels a second, upwards positive
	FLOAT rotor       = 0; // where the main rotor is, degrees, anticlockwise from above
	FLOAT tail        = 0; // where the tail rotor is, degrees
	// its flight to another place; of an aeroplane in the air (HELI_HOLDS_ABOVE) the strategic
	// index of the airfield it took off from
	GridNo target     = 0;
	UINT8  flags      = 0; // HelicopterFlightFlags
	FLOAT  vx         = 0; // how fast it moves over the ground, world cells a second (10 a tile)
	FLOAT  vy         = 0;
	FLOAT  unpaid     = 0; // AP of its way so far that are not deducted yet
};

// Where it is over the world
struct HelicopterPlace
{
	double x, y; // world cells
	UINT8  hull; // the way its hull points, 32 steps clockwise, 0 north
	double turn; // seconds into the hull's next step
};


// ---- the course of the two numbers, without the game around them

// The share of the full speed the rotors turn at when the engines have run up this
// far: slow to begin with, even at the end
double HelicopterRotorShare(double spin);
// Seconds later: the engines run up or down, it climbs or goes down softly to where
// the order says, the rotors turn. It leaves the ground at full speed only, and off
// the ground the engines don't stop. rope_height: in the air this instead of its flight
// height, while soldiers go down a rope; 0: none do.
void AdvanceHelicopter(HelicopterState&, HelicopterLook const&, double seconds, double rope_height = 0);
// How high the order wants it now (0 on the ground)
double HelicopterWantedHeight(HelicopterState const&, HelicopterLook const&, double rope_height = 0);
// A storey, or half the lowest flight height if that is less: from there on it is
// drawn over everything and stands in nobody's way
double HelicopterClearHeight(HelicopterLook const&);
// What a saved game says, made sane
void CheckHelicopterState(HelicopterState&);

// Seconds later on its way to the target: first its hull turns there, then it speeds
// up, flies straight and brakes softly (the last tile and a half it slides, its hull
// doesn't turn any more). True when it is there: over the middle of the tile, at rest.
bool AdvanceHelicopterFlight(HelicopterState&, HelicopterLook const&, HelicopterPlace&, double seconds);
// The tile it comes to rest over when it brakes now, never farther than its target
GridNo HelicopterBrakingTile(HelicopterState const&, HelicopterPlace const&);
// The hull's direction (32) from one place to another; the game's direction (8)
// nearest to a hull's
UINT8 HelicopterCourse(double dx, double dy);
UINT8 HelicopterGameDirection(UINT8 hull);
// The tiles of a straight way, without the first one
std::vector<GridNo> HelicopterLineTiles(GridNo from, GridNo to);
// The Pilot's AP for it
INT16 HelicopterWayAP(HelicopterLook const&, GridNo from, GridNo to);

// The fall of one that was shot down (stage G8): from there to its crash place, faster
// and faster, its hull turning faster and faster clockwise -- against the main
// rotor, the tail rotor doesn't hold it any more
struct HelicopterFall
{
	double x0, y0, z0; // world cells; screen pixels above the world's bottom
	double x1, y1, z1;
	double vx, vy;     // cells a second at the beginning
	double hull;       // the hull's direction at the beginning, in the 32 steps
	double steps;      // so many of them it turns till it crashes
	double seconds;
};
struct HelicopterFallPoint
{
	double x, y, z;
	UINT8  hull;
};
// how long it falls from so many pixels
double HelicopterFallSeconds(double height);
// The steps of its turn from so high: so many that it crashes in that direction (8)
double HelicopterFallSteps(double hull, UINT8 direction, double height);
// where it is so many seconds after it was hit; from fall.seconds on: at its crash place
HelicopterFallPoint HelicopterFallAt(HelicopterFall const&, double seconds);

// Soldiers go down a rope out of it (docs/mi-24v-hind-e-pipeline-plan.md, stage G3).
// The rope is part of the soldier's animation: it hangs from so many pixels above his
// spot, a little left of its middle. For it the helicopter hovers low, broadside to the
// viewer, so that its nose and tail don't hide him, over a tile near the spot.
// (vehicles.json "dropDirections": to the right on the screen, to the left; one with a ramp
// away from the viewer, so that he sees them come out of its tail)
struct HelicopterDropPlace
{
	GridNo grid;   // NOWHERE: outside of the world
	double x, y;   // the cells in it where it hangs, so that the rope is right over the spot
	double height; // pixels above the ground
};
// Where the rope's point of its hull, turned that way, is at the rope's top
HelicopterDropPlace HelicopterPlaceForDrop(VehiclePoint const& rope, double units_per_metre, UINT8 hull, GridNo spot, double rope_top);
// Several ropes ("ropePoints") at once (docs/mh-47e-chinook-pipeline-plan.md, G3): the spot of
// each when the first one hangs over that spot: the tile below it, else the nearest free one
// beside that; NOWHERE: none is free, this rope isn't used
using HelicopterFreeSpot = std::function<bool(GridNo)>;
std::vector<GridNo> HelicopterDropSpots(HelicopterLook const&, double units_per_metre, UINT8 hull, GridNo first, HelicopterFreeSpot const&);
// The first one's spot, near the wanted one, with room for as many ropes as can be;
// NOWHERE: nothing free there
GridNo HelicopterDropCentre(HelicopterLook const&, double units_per_metre, UINT8 hull, GridNo wanted, HelicopterFreeSpot const&);

// Over the ramp in its tail instead ("rampWay", docs/mh-47e-chinook-pipeline-plan.md, G4): on
// the ground it lands for that, at a roof it hovers one storey high, the ramp's end on the
// roof's edge. They walk out in two files, 0 on its right side.
// How long the way is, in world cells along the hull; where one is after so many of them
double HelicopterRampLength(HelicopterLook const&, double units_per_metre);
VehiclePoint HelicopterRampPoint(HelicopterLook const&, double units_per_metre, size_t file, double cells);
// The tiles the files step onto when it stands on that one; NOWHERE: outside of the world
std::array<GridNo, 2> HelicopterRampTiles(HelicopterLook const&, double units_per_metre, UINT8 hull, GridNo base);

struct RotorPicture
{
	bool   smeared; // from the layer of the smeared pictures
	UINT16 frame;
};
// Are its wheels folded (HelicopterLayer::WHEELS_UP, only with that picture)? From this
// height on, in pixels, where the dust hides the change; one that falls keeps them so
constexpr FLOAT HELI_WHEELS_UP_HEIGHT = 40;
bool HelicopterWheelsUp(HelicopterState const&);
// The main rotor in the world, in HELI_ROTOR_PHASES steps from one blade to the
// next; its pictures do not turn with the hull, so the hull's direction (its frame,
// 32 steps) counts in here
UINT16 MainRotorPhase(double degrees, UINT8 blades, UINT8 hull_frame);
// Its picture: sharp while it turns slowly, then the one of the smear_levels smears
// that comes nearest to vehicles.json "smear" x its speed
RotorPicture MainRotorPicture(HelicopterState const&, HelicopterLook const&, UINT8 hull_frame, UINT16 smear_levels);
// The rear one's of two main rotors: geared to the first, it turns by the opposite angle, so
// that its blades always pass between the other's (docs/mh-47e-chinook-pipeline-plan.md, G1)
RotorPicture RearRotorPicture(HelicopterState const&, HelicopterLook const&, UINT8 hull_frame, UINT16 smear_levels);
// A gun in a side window ("sideGuns"): its direction at rest, straight out, and whether that
// side of the hull faces the viewer, so that the gun is drawn over the hull; both by the
// hull's frame (0 points up on the screen, each next one 11.25 degrees clockwise)
UINT8 HelicopterSideGunRest(UINT8 hull_frame, bool right);
bool HelicopterSideGunOverHull(UINT8 hull_frame, bool right);
// The tail rotor's picture among phases pictures of each direction
RotorPicture TailRotorPicture(HelicopterState const&, HelicopterLook const&, UINT8 hull_frame, UINT16 phases);


// ---- the helicopters in the game (every question is answered for anybody: no 3D
// helicopter is on the ground with its engines off)

// its data; NULL for everybody else
HelicopterLook const* HelicopterLookOf(SOLDIERTYPE const&);
// engines off and the rotors still, on the ground: it may drive
bool HelicopterIsParked(SOLDIERTYPE const&);
// it stands on the ground, not on its way up: people get in and out
bool HelicopterOnGround(SOLDIERTYPE const&);
// it stands in the way (its footprint is in the world): on the ground, on the first
// storey of its way up and all the way down
bool HasGroundFootprint(SOLDIERTYPE const&);
// it is drawn over everything instead of among the things on the ground
bool HelicopterDrawnInAir(SOLDIERTYPE const&);
// its hull points there (32 steps), the game's direction with it
void PointHelicopter(SOLDIERTYPE&, UINT8 hull);
// it may turn on the spot by an order: parked, or up in the air
bool HelicopterMayTurn(SOLDIERTYPE const&);
// its flight height in the units of sight and bullets (256 = one storey), 0 on the ground
FLOAT HelicopterHeightUnits(SOLDIERTYPE const&);
// how fast its rotors turn now, 0-1
double HelicopterRotorShareOf(SOLDIERTYPE const&);
// is there room under it to land: free, level and dry; the same for a tile it would
// stand on in one of the 8 directions
bool HelicopterMayLandHere(SOLDIERTYPE const&);
bool HelicopterMayLandAt(SOLDIERTYPE const&, GridNo, UINT8 direction);

// it is off the ground and takes orders for a flight, not for a drive: over the
// first storey of its way up or higher, not landing
bool HelicopterFlies(SOLDIERTYPE const&);
// it is flying to another place
bool HelicopterIsOnItsWay(SOLDIERTYPE const&);
// the same with somebody of our team and the fuel to fly it, and in combat our turn
bool HelicopterMayFly(SOLDIERTYPE const&);
// Its condition is too low to take off and to fly between sectors; one in the air may
// still fly within its sector and land (docs/helicopter-panel-plan.md, section 7)
bool HelicopterTooDamaged(SOLDIERTYPE const&);
// somebody aboard a helicopter that flies: his vehicle's soldier, otherwise NULL
SOLDIERTYPE* FlyingHelicopterWith(SOLDIERTYPE const&);

// The level of a target in the air, beside 0 (ground) and 1 (roof). Only for
// targets: never an index of a tile's levels, never a soldier's bLevel (G7)
constexpr INT8 TARGET_LEVEL_AIR = 2;

// the level to shoot at to hit this one
INT8 TargetLevelOf(SOLDIERTYPE const&);

// the flying helicopter whose hull is above this tile; null: none
SOLDIERTYPE* FlyingHelicopterOver(GridNo);

// its hull at this place: a line of fire's cell in the tile and its height above
// the world's bottom, in height units
bool HelicopterHullAt(SOLDIERTYPE const&, GridNo, INT8 los_x, INT8 los_y, INT32 height);

// the top of the highest flying helicopter above the world's bottom, in height
// units; 0: none flies
INT32 HighestFlyingHelicopterTop();

// where a round explodes on it, in pixels above its tile; 0: on the ground or roof
INT16 HelicopterBlastHeight(SOLDIERTYPE const&);
// the Pilot's AP for the flight to there
INT16 HelicopterFlightAP(SOLDIERTYPE const&, GridNo);

// Its life is 0: in the air it falls, blows up where it hits the ground (then
// DestroyVehicle()) and leaves its wreck there; nobody shoots or acts till then.
// True: it falls, already or from now on. False: it isn't in the air.
bool StartHelicopterFall(SOLDIERTYPE&, SOLDIERTYPE* att);
bool HelicopterIsFalling(SOLDIERTYPE const&);
// it blows up where its wreck has no room: over water, on a roof
bool HelicopterLeavesNoWreck(SOLDIERTYPE const&);
// It blows up, after its fall or on the ground: its rotors are silent, its wreck
// has room for its whole footprint and smokes
void HelicopterBlowsUp(SOLDIERTYPE&);
// the file of a wreck's footprint in the tile cache
ST::string HelicopterWreckFootprintName(UINT8 corpse_type);
// A new world: no fall of the old one goes on
void ResetHelicopterFalls();

// The order to fly there, in combat for the Pilot's AP. False (and says why): it can't.
bool HelicopterFlyTo(SOLDIERTYPE&, GridNo);
// It brakes and hovers over the next tiles. By an interrupt: its way may be resumed.
void StopHelicopterFlight(SOLDIERTYPE&, bool by_interrupt = false);
// The interrupt that stopped it came to nothing: it flies on. False: it wasn't on its way.
bool ResumeHelicopterFlight(SOLDIERTYPE&);

// Out of this one soldiers can go down a rope now
bool HelicopterMayDrop(SOLDIERTYPE const&);
// It flies to where the rope reaches this soldier's spot, on the ground or on a roof
// (level 1), and goes down for it; to be asked again until true: it hovers there. It
// costs no AP, nobody sees or hears anything meanwhile (IsHeliDropGoingOn()).
bool HelicopterHoversForDrop(SOLDIERTYPE&, SOLDIERTYPE const& next, GridNo spot, INT8 level);
// The same two for this helicopter, as it hangs or is going to
std::vector<GridNo> HelicopterDropSpots(SOLDIERTYPE const&, GridNo first, HelicopterFreeSpot const&);
GridNo HelicopterDropCentre(SOLDIERTYPE const&, GridNo wanted, HelicopterFreeSpot const&);
// so many of them can go down at once; 0: not one of these helicopters, or they only walk out
// over its ramp ("rampWay" without "ropePoints")
size_t HelicopterRopes(SOLDIERTYPE const&);
// Where it goes for the drop is known (it flies there, or is there)
bool HelicopterKnowsDropPlace(SOLDIERTYPE const&);
// The player skips the drop, or it takes too long: it is there at once, as after a whole
// drop -- over its place at its flight height, or landed for its ramp --, its door shut
void HelicopterIsThereAtOnce(SOLDIERTYPE&, INT8 level);
// All are down: it climbs to its flight height again and stays there; one that has landed for
// its ramp stays on the ground, its engines on
void HelicopterEndsDrop(SOLDIERTYPE&);

// It has a ramp one can walk over
bool HelicopterHasRampWay(SOLDIERTYPE const&);
struct HelicopterRampPlace
{
	GridNo                grid = NOWHERE; // the tile it stands on or over; NOWHERE: there is none
	UINT8                 hull = 0;       // one of "dropDirections"
	std::array<GridNo, 2> files{ { NOWHERE, NOWHERE } }; // NOWHERE: that file isn't used
};
// How far from the wanted spot the ramp's end may be, tiles
constexpr INT32 HELI_RAMP_TILES = 10;
// Where the ramp comes nearest to the wanted spot, on the ground or on a roof (level 1)
HelicopterRampPlace HelicopterRampPlaceNear(SOLDIERTYPE const&, GridNo wanted, INT8 level, HelicopterFreeSpot const&, INT32 most_tiles = HELI_RAMP_TILES);
// The same farther and farther away, up to the whole sector: for one without ropes
HelicopterRampPlace HelicopterRampPlaceAnywhere(SOLDIERTYPE const&, GridNo wanted, INT8 level, HelicopterFreeSpot const&);
// So many have room on it one behind the other
size_t HelicopterRampRoom(SOLDIERTYPE const&);
// Is there still room for it (files that aren't free any more are taken out)
bool HelicopterRampPlaceIsFree(SOLDIERTYPE const&, HelicopterRampPlace&, INT8 level, HelicopterFreeSpot const&);
// It flies there, lands or hovers and opens the ramp; to be asked again until true
bool HelicopterOpensRamp(SOLDIERTYPE&, HelicopterRampPlace const&, INT8 level);
// It is as good as there: on its way down to the ground or its ramp opens
bool HelicopterRampIsDecided(SOLDIERTYPE const&);
// This one comes out of the hold in this file
void HelicopterSendsOverRamp(SOLDIERTYPE&, SOLDIERTYPE const& man, size_t file);
// Who has come to the end of the way in this file; null: nobody
SOLDIERTYPE const* HelicopterRampEnds(SOLDIERTYPE const&, size_t file);
// He stands on his tile now
void HelicopterRampIsLeft(SOLDIERTYPE&, SOLDIERTYPE const& man);

// Its sliding doors (docs/mi-24v-sliding-doors-plan.md), a helicopter with the pictures
// "_dor" has them: open only while soldiers go down out of it, on the side to the viewer.
// The rope hangs from the winch over the door ("ropePoint") then. A ramp in the tail (the
// pictures "_rmp") is such a door too.
constexpr size_t HELI_MOST_ROPES = 3; // of "ropePoints"
constexpr UINT8 HELI_DOOR_PHASES = 16; // pictures for each of the two directions, the last one open
// The first frames of the animation HELIDROP, before the man hangs on the rope whole: he
// is in the doorway instead, and the rope goes down
constexpr UINT16 HELI_ROPE_FIRST_FRAME = 19;
// This one goes down now, on this of its ropes
void HelicopterSendsDown(SOLDIERTYPE&, SOLDIERTYPE const& man, size_t rope = 0);
// The last one is down: the ropes go up, the door shuts; to be asked again until true
bool HelicopterShutsDoor(SOLDIERTYPE&);
struct HelicopterDropView
{
	UINT8 door;  // 0: shut, 1 to HELI_DOOR_PHASES
	bool  ready; // wide open, for those who go down
	struct Rope
	{
		double             out; // pixels of it out of the winch, without a man on it
		SOLDIERTYPE const* man; // in the doorway or on the rope
	};
	Rope ropes[HELI_MOST_ROPES];
	// over the ramp: how far its extensions are unfolded, 0 to HELI_RAMP_EXTENSION_PHASES, ...
	UINT8 extensions;
	// ... its clamshell doors, 0 to HELI_DOOR_PHASES, ...
	UINT8 clamshell;
	// ... and who walks on it or stands before it
	struct Walker
	{
		SOLDIERTYPE const* man;
		size_t             file;
		double             cells; // so far along the way
		bool               off;   // on the map already
	};
	std::vector<Walker> walkers;
};
HelicopterDropView HelicopterDropShown(SOLDIERTYPE const&);
// He is drawn with the helicopter he comes out of: in front of its hull (one that has just
// stepped off the ramp onto a roof, too)
bool IsOnHelicopterRope(SOLDIERTYPE const& man);
// one of "ropePoints", on the side to the viewer
VehiclePoint HelicopterRopePoint(HelicopterLook const&, size_t rope, UINT8 hull);
// Meanwhile its side guns together fire short bursts to cover them: a flash and a
// sound only, no bullets, no ammunition and nobody hears it. The time of this gun's flash,
// over and over during a burst; -1: it doesn't fire
INT32 HelicopterCoverFlashTime(SOLDIERTYPE const&, size_t side_gun);
// How far above his animation's place a man on the rope is, in the frame it shows: at first
// so far that his rope begins at the winch (gap pixels higher), then he slides down
INT32 HelicopterRopeRise(UINT16 frame, INT32 gap);

// Page Up / the stance button up: starts the engines, takes off, climbs to the next
// flight height; Page Down / the button down: one height down, lands, stops the
// engines. Says why not. In combat for the Pilot's AP.
void HelicopterUp(SOLDIERTYPE&);
void HelicopterDown(SOLDIERTYPE&);
// whether these orders are possible at all now (the buttons)
bool HelicopterCanGoUp(SOLDIERTYPE const&);
bool HelicopterCanGoDown(SOLDIERTYPE const&);

// ---- the gun under its nose (stage G5): the turret layer before the hull, in 32
// directions and at the angles of its pictures. It points ahead and level, turns
// with the hull and, when it fires, on its own: to the target's side as far as
// vehicles.json "gunArc", never through the tail, and down to it. Ones beyond the
// arc the hull turns to first, where it may (HelicopterMayTurn()).

// How far a direction is to the side of the hull's, in steps of the 32, clockwise:
// -16 to 15
INT32 HelicopterGunSide(UINT8 direction, UINT8 hull);
// The angle below the horizon, in degrees, of a target tiles away from a gun so many
// screen pixels above it; 0 at its height or below
double HelicopterGunAngle(double height, double tiles);
// The gun's next direction and that towards which it turns: one step to the side
UINT8 NextHelicopterGunDirection(UINT8 gun, UINT8 wanted, UINT8 hull);

// it has one: vehicles.json "gunItem", or "sideGuns" with an item
bool HasHelicopterGun(SOLDIERTYPE const&);

// ---- guns in its side windows (vehicles.json "sideGuns", docs/mh-47e-chinook-pipeline-plan.md,
// G2). Each has its own item, gunner, direction and angle, and turns to both sides of
// straight out. The one in HANDPOS is the one that fires: ubTurretDirection and
// ubGunStep are its; the other one waits in SECONDHANDPOS and swings back.
// All below about "the gun" is about the one in HANDPOS.

// The one in HANDPOS; NULL: it has none that fires
HelicopterSideGun const* HelicopterSideGunInHand(SOLDIERTYPE const&);
// How many of them fire
size_t HelicopterArmedSideGuns(SOLDIERTYPE const&);
// The player takes the other one: it comes into HANDPOS and stays the one that fires (to a
// target on the other side the hull turns)
void TakeOtherHelicopterSideGun(SOLDIERTYPE&);
// Where one of them points, one of the 32 directions, and its angle's picture
void HelicopterSideGunAim(SOLDIERTYPE const&, size_t gun, UINT8& direction, UINT8& step);
// Its direction at rest: the nose's, or straight out of its window
UINT8 HelicopterGunRest(SOLDIERTYPE const&);
// The seat of the one who fires the gun
INT32 HelicopterGunSeat(SOLDIERTYPE const&);
// The direction of the gun of the one in that seat; -1: he has none
INT32 HelicopterGunDirectionOf(SOLDIERTYPE const&, INT32 seat);
// The gun's pictures (the turret layer)
UINT16 HelicopterGunSurface(SOLDIERTYPE const&);

// its gun reaches a target there without a turn of the hull
bool HelicopterGunReaches(SOLDIERTYPE const&, GridNo target);
// Why it can't fire at a target there now, for the player; empty: it can
ST::string HelicopterCannotFire(SOLDIERTYPE const&, GridNo target);
// The gun turns to the target, on the storey the shot is aimed at (bTargetLevel);
// some seconds after the shot it points ahead again
void AimHelicopterGun(SOLDIERTYPE&, GridNo target);
// it points at what it was aimed at last (or can't get any nearer): fire
bool HelicopterGunOnTarget(SOLDIERTYPE const&);
// it is about to fire, or fires: no order for the flight meanwhile
bool HelicopterFires(SOLDIERTYPE const&);

// Each tactical pass: the clock moves it on
void UpdateHelicopter(SOLDIERTYPE&);
// Put into a sector: on the ground, engines off; hovering where it came to in the air
void ResetHelicopter(SOLDIERTYPE&);
// Its group reached a sector on the strategic map; loaded: it is the one on the screen
void HelicopterArrives(SOLDIERTYPE&, bool loaded);
// It is out of the loaded sector and on its way
void HelicopterLeavesSector(SOLDIERTYPE&);
// The battle it came to in the air is over before anybody looked: it has landed
void HelicopterForgetsBattle(SOLDIERTYPE&);
// Leaving the tactical screen, another world: no rotor is heard (the next update
// starts the sound again)
void StopHelicopterSounds();
