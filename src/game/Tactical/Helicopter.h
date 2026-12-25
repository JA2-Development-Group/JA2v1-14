#pragma once
// The 3D helicopters (vehicles.json kind "helicopter"): their engines, rotors and
// height above the ground (docs/ah-64d-apache-pipeline-plan.md, sections 4 and 6).
// An order -- engines off, engines on, in the air -- and two numbers that follow
// it with the clock: how far the engines have run up and how high the helicopter
// is. Everything else is asked from them: may it drive, does it stand in the way,
// where is it drawn, which picture do the rotors show. The height is its own; the
// game's level (bLevel) stays 0.

#include "Types.h"

struct HelicopterLook;
struct SOLDIERTYPE;
struct VEHICLETYPE;


enum HelicopterOrder : UINT8
{
	HELI_ENGINES_OFF,
	HELI_ENGINES_ON,
	HELI_FLYING,
	NUM_HELICOPTER_ORDERS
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
};


// ---- the course of the two numbers, without the game around them

// The share of the full speed the rotors turn at when the engines have run up this
// far: slow to begin with, even at the end
double HelicopterRotorShare(double spin);
// Seconds later: the engines run up or down, it climbs or goes down softly to where
// the order says, the rotors turn. It leaves the ground at full speed only, and off
// the ground the engines don't stop.
void AdvanceHelicopter(HelicopterState&, HelicopterLook const&, double seconds);
// How high the order wants it now (0 on the ground)
double HelicopterWantedHeight(HelicopterState const&, HelicopterLook const&);
// A storey, or half the lowest flight height if that is less: from there on it is
// drawn over everything and stands in nobody's way
double HelicopterClearHeight(HelicopterLook const&);
// What a saved game says, made sane
void CheckHelicopterState(HelicopterState&);

struct RotorPicture
{
	bool   smeared; // from the layer of the smeared pictures
	UINT16 frame;
};
// The main rotor in the world, in HELI_ROTOR_PHASES steps from one blade to the
// next; its pictures do not turn with the hull, so the hull's direction (its frame,
// 32 steps) counts in here
UINT16 MainRotorPhase(double degrees, UINT8 blades, UINT8 hull_frame);
// Its picture: sharp while it turns slowly, then the one of the smear_levels smears
// that comes nearest to vehicles.json "smear" x its speed
RotorPicture MainRotorPicture(HelicopterState const&, HelicopterLook const&, UINT8 hull_frame, UINT16 smear_levels);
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
// it may turn on the spot by an order: parked, or up in the air
bool HelicopterMayTurn(SOLDIERTYPE const&);
// its flight height in the units of sight and bullets (256 = one storey), 0 on the ground
FLOAT HelicopterHeightUnits(SOLDIERTYPE const&);
// how fast its rotors turn now, 0-1
double HelicopterRotorShareOf(SOLDIERTYPE const&);
// The highest 3D helicopter in this sector: pixels above the ground, 0 for one that
// stands there, -1 without any
INT32 HighestHelicopter();
// is there room under it to land: free, level and dry
bool HelicopterMayLandHere(SOLDIERTYPE const&);

// Page Up / the stance button up: starts the engines, takes off, climbs to the next
// flight height; Page Down / the button down: one height down, lands, stops the
// engines. Says why not. In combat for the Pilot's AP.
void HelicopterUp(SOLDIERTYPE&);
void HelicopterDown(SOLDIERTYPE&);
// whether these orders are possible at all now (the buttons)
bool HelicopterCanGoUp(SOLDIERTYPE const&);
bool HelicopterCanGoDown(SOLDIERTYPE const&);

// Each tactical pass: the clock moves it on
void UpdateHelicopter(SOLDIERTYPE&);
// Put into a sector: on the ground, engines off
void ResetHelicopter(SOLDIERTYPE&);
// Leaving the tactical screen, another world: no rotor is heard (the next update
// starts the sound again)
void StopHelicopterSounds();
