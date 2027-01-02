#pragma once
// The combat aeroplanes on the strategic map (docs/su-24m-fencer-pipeline-plan.md, section 7).
// They fly as the 3D helicopters do (Helicopter_Travel.h): over every sector, by the same SAM
// rules. But they come down only at an airfield (airfields.json), always with fuel for the way
// back planned in, and go home by themselves. An order takes them off from the ground too
// (section 14). Its kind follows from where it leads: to an airfield without enemies the aeroplane
// moves and lands there, any other sector it strikes. Nothing here knows any one type.

#include "JA2Types.h"
#include "Types.h"

#include <string_theory/string>

#include <vector>

struct GROUP;
struct PathSt;
struct SOLDIERTYPE;


// An airfield as one of those it could go home to
struct AirfieldWay
{
	SGPSector sector;
	INT32     legs; // sectors to fly; 0: it is above it, -1: there is no way
	bool      free; // no enemies there
};

// Which one it goes home to: the nearest without enemies its fuel reaches; else the nearest it
// reaches, enemies or not; else the nearest. -1: there is no way to any
INT32 ChooseAirfield(std::vector<AirfieldWay> const&, INT32 most_legs);

// What is left of the aeroplane's condition, or of a crew member's health, after a landing among enemies
INT8 LifeAfterEmergencyLanding(INT8 life);

// this group flies an aeroplane
bool IsAeroplaneGroup(GROUP const&);
// this soldier is an aeroplane or aboard one
bool IsAeroplaneTraveller(SOLDIERTYPE const&);

// The way for a click on the map, as PlotHelicopterPath(): from the ground only when it could take
// off, only with fuel for it and from its end to
// the nearest airfield without enemies. Null: the text says why
PathSt* PlotAeroplanePath(GROUP const&, PathSt const* so_far, INT16 from, INT16 to, ST::string& refusal);
// the player has confirmed a new way for it: it no longer goes home
void AeroplaneGetsOrder(GROUP&);
// It was on the ground and sets out: in the air from now on, without the take-off being seen
void AeroplaneLeavesByMap(GROUP&);
// It has done so this very minute, and its way is cancelled: it is still where it was
bool AeroplaneNeverTookOff(GROUP const&);
// its way was cancelled, it goes back to the sector it left
void AeroplaneTurnsBack(GROUP&);

// It stays in the air over this sector: always, but at the airfield it goes home to, or was sent to
// and finds without enemies
bool AeroplaneFliesOver(GROUP const&, SGPSector const&);
// It has reached a sector in the air and its place is up to date: it goes on, waits there or goes
// home (its path is changed, the caller sets the group on its way). True: it lands here now
bool AeroplaneReachesSector(GROUP&);
// The game's clock ran while it waits in the air, its fuel for that is spent already
void AeroplaneWaits(GROUP&);
// It is above its target, and the strike is not over yet
bool AeroplaneIsToStrike(GROUP const&);
// The strike is over or called off: it goes home
void AeroplaneHasStruck(GROUP&);
// This sector is about to be struck: an aeroplane is above it for that, or arrives this very minute.
// Whoever else arrives there waits outside till it is over
bool AeroplaneStrikesFirst(SGPSector const&);
// A click on the sector it waits above, an airfield without enemies: the player is asked. False: not now
bool AskForAeroplaneLanding(SOLDIERTYPE const&);

// It comes down in the sector it is put into now: it and its crew get their place on the runway,
// and are hurt when enemies are there. Or it never took off: only the place on the runway
void AeroplaneLands(GROUP&, bool never_took_off);
// The place for it, or one aboard it, whose insertion code is INSERTION_CODE_GRIDNO with no tile:
// in the loaded map
GridNo AeroplaneInsertionTile(SOLDIERTYPE&);
