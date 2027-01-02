#pragma once
// The 3D helicopters (vehicles.json kind "helicopter") on the strategic map
// (docs/ah-64d-apache-pipeline-plan.md, stage G9): always by air and by Skyrider's rules,
// never by road as a car. They pass over every sector, keep out of airspace under the
// enemy's SAM sites where a way round exists, and are shot at in it.

#include "JA2Types.h"
#include "Types.h"

#include <string_theory/string>

struct GROUP;
struct HelicopterLook;
struct PathSt;
class SGPSector;


// the helicopter this group is the crew of; null: none
HelicopterLook const* TravellingHelicopter(GROUP const&);
// this soldier is one of the helicopters or aboard one
bool IsHelicopterTraveller(SOLDIERTYPE const&);

// The way for a click on the map: from the end of the way it has already. Null:
// there is none, and HelicopterPathRefusal() says why.
PathSt* PlotHelicopterPath(GROUP const&, PathSt const* so_far, INT16 from, INT16 to);
ST::string const& HelicopterPathRefusal();

// Below the condition for flying, without its crew ("minCrew") or without the fuel for one sector, it does not leave
// its sector. Why, for the helicopter's soldier or one aboard; empty: it may go
ST::string WhyHelicopterStaysInSector(SOLDIERTYPE const&);
// The same without the fuel: a way through several sectors ends here
bool HelicopterStaysOnItsWay(GROUP const&);

// the minutes and the fuel of one sector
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
// It comes down into the sector it waits above: it arrives there within a minute
void HelicopterEndsHold(GROUP&);
// An aeroplane has taken off: it is above its airfield, no longer in the sector, and
// burns fuel till it is sent elsewhere or goes down there again
void AeroplaneWaitsAboveAirfield(SOLDIERTYPE&);

// It reaches the airspace of this sector: a hostile SAM site there has one shot at it, as
// at Skyrider, however often it arrives until it leaves again. False: it is down.
bool HelicopterReachesAirspace(GROUP&, SGPSector const&);
void HelicopterLeavesAirspace(GROUP&);
// The game's clock ran: fuel for those that hover in the loaded sector while the map
// screen is on, and for those that wait above one; these also may or must go down
void HelicoptersHoverOnMap(UINT32 seconds);
// Down on the ground: its tank is filled up from the gas cans in its own fuel
// slots, the only fuel it gets (docs/helicopter-panel-plan.md)
void HelicopterTakesFuelFromCans(SOLDIERTYPE&);
