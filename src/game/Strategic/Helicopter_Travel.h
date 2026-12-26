#pragma once
// The 3D helicopters (vehicles.json kind "helicopter") on the strategic map
// (docs/ah-64d-apache-pipeline-plan.md, stage G9): by air where the whole way leads
// through airspace free of the enemy's SAM sites, by the road like a car where not.
// Which of the two is in the group's ubTransportationMask (AIR or CAR) while it is on
// its way; before that the way itself says it. Nothing here is about Skyrider's.

#include "JA2Types.h"
#include "Types.h"

#include <string_theory/string>

struct GROUP;
struct HelicopterLook;
struct PathSt;
class SGPSector;


// the helicopter this group is the crew of; null: none
HelicopterLook const* TravellingHelicopter(GROUP const&);
// it is one and goes by air, now or on its last way
bool HelicopterGroupInAir(GROUP const&);
// it may fly there (and, whenever it has to, land there): no hostile SAM site covers
// it, and the sector is one people can be in
bool HelicopterMayCross(SGPSector const&);
// this way, planned or begun, is one by air
bool HelicopterPathIsByAir(GROUP const&, PathSt const*);
// the soldier (the helicopter itself or one aboard) and his way: by air
bool SoldierPathIsByAir(SOLDIERTYPE const&, PathSt const*);
// this soldier is one of the helicopters or aboard one
bool IsHelicopterTraveller(SOLDIERTYPE const&);

// The way for a click on the map: from the end of the way it has already, or in its
// place when that can't be continued by air (whole). Null: there is none, and
// HelicopterPathRefusal() says why.
PathSt* PlotHelicopterPath(GROUP const&, PathSt const* so_far, INT16 from, INT16 to, bool& whole);
ST::string const& HelicopterPathRefusal();

// A new way begins or the old one is put back: by air or by road
void SetHelicopterTravelMode(GROUP&, PathSt const*);
// The same for leaving the loaded sector over its edge (a strategic direction).
// False: it is in the air and can't be flown there, or too damaged to leave at all.
bool SetHelicopterExitMode(GROUP&, SOLDIERTYPE const&, UINT8 direction);

// Below the condition for flying it leaves its sector in no way, not by road either: it
// waits for its repair. Why, for the helicopter's soldier or one aboard; empty: it may go
ST::string WhyHelicopterStaysInSector(SOLDIERTYPE const&);
bool HelicopterStaysForRepairs(GROUP const&);

// the minutes and the fuel of one sector by air
INT32 HelicopterMinutesPerSector(GROUP const&);
INT16 HelicopterFuelForLeg(GROUP const&, UINT32 minutes);

// It reaches this sector in the air and flies on: nothing happens there
bool HelicopterFliesOver(GROUP const&, SGPSector const&);
// It would have to go on, but can't: it stays in this sector; says why
void StopHelicopterAtSector(GROUP&, SGPSector const&);

// It reaches this sector in the air, its last or not, and enemies are there: it stays
// above, no part of the sector, until the player has chosen how it goes in, it is sent
// elsewhere or the enemies are gone. Not when it can't fly on.
bool HelicopterWouldHoldAbove(GROUP const&, SGPSector const&);
// The same, it does now, the way ends (its place is up to date). With "Allow landing in
// enemy sectors" on the player is asked (docs/helicopter-panel-plan.md, section 8),
// with it off the Pilot refuses
void HelicopterBeginsToHold(GROUP&);
// that check box of this helicopter was clicked
void HelicopterLandingBoxChanged(SOLDIERTYPE&);
// Map screen and tactical, every frame: after that choice it goes in, and the player
// with it
void HandleHelicopterEntersSector();
// It does so now
bool HelicopterHoldsAbove(GROUP const&);
// this soldier is it or aboard it
bool SoldierHoldsAbove(SOLDIERTYPE const&);

// The airspace changed: whoever is in what is hostile now is shot at once a flight, and
// turns back if the hostile part is before it
void HelicoptersMindAirspace();
// The game's clock ran: fuel for those that hover in the loaded sector while the map
// screen is on, and for those that wait above one; these also may or must go down
void HelicoptersHoverOnMap(UINT32 seconds);
// Down on the ground: its tank is filled up from the gas cans in its own fuel
// slots, the only fuel it gets (docs/helicopter-panel-plan.md)
void HelicopterTakesFuelFromCans(SOLDIERTYPE&);
