#pragma once
// The combat aeroplanes (vehicles.json kind "aeroplane"; docs/su-24m-fencer-pipeline-plan.md).
// An aeroplane goes through the 3D helicopters' machinery (Helicopter.h): its engines run up
// and stop, it is boarded, repaired, hit and drawn as they are. Here is what it does otherwise.
// It drives with its engines running, not without them. It carries two racks, missiles and
// bombs, which only an air strike uses. It takes off only from an airfield. Nothing here knows
// any one type: all that differs between them is in vehicles.json.

#include "JA2Types.h"
#include "Types.h"

#include <string_theory/string>

#include <cstddef>

struct OBJECTTYPE;
struct SOLDIERTYPE;


// fuel of a tank of 10000 it needs to take off (85 %)
constexpr INT32 AEROPLANE_TAKE_OFF_FUEL    = 8500;
constexpr INT32 AEROPLANE_TAKE_OFF_WEAPONS = 1;
// the pictures of its hanging weapons: two of each rack
constexpr size_t AEROPLANE_WEAPONS = 4;
// the small flames in its nozzles: the pictures of their flicker, a picture's time, and the share
// of the engines' full speed they burn from
constexpr UINT16 AEROPLANE_NOZZLE_PHASES   = 8;
constexpr UINT32 AEROPLANE_NOZZLE_PHASE_MS = 50;
constexpr double AEROPLANE_NOZZLE_SPIN     = 0.35;


bool IsPlayerAeroplane(SOLDIERTYPE const&);

// Its racks into both hands, the missiles' first, new ones with all their weapons; those it has
// already stay as they are
void EquipPlayerAeroplane(SOLDIERTYPE&);

// Which of its racks the item is; -1: none
INT32 AeroplaneRackOf(SOLDIERTYPE const&, UINT16 item);
// how many weapons hang on it, and on both
INT32 AeroplaneWeaponsLeft(SOLDIERTYPE const&, size_t rack);
INT32 AeroplaneWeaponsLeft(SOLDIERTYPE const&);
// the weapon this rack takes; NOTHING: it has none
UINT16 AeroplaneWeaponOf(SOLDIERTYPE const&, size_t rack);
// One leaves its rack: the item; NOTHING: the rack is empty
UINT16 AeroplaneReleasesWeapon(SOLDIERTYPE&, size_t rack);
// Which of them hang there, a bit each in the order of their pictures (<hull>_wpn, <hull>_wps):
// the first rack's left and right one, then the second one's. The left one leaves first.
UINT8 AeroplaneWeaponsShown(INT32 first_rack, INT32 second_rack);
UINT8 AeroplaneWeaponsShown(SOLDIERTYPE const&);

// The picture of the flames in its nozzles now, 0 ... AEROPLANE_NOZZLE_PHASES - 1; -1: none
INT32 AeroplaneNozzlePhase(SOLDIERTYPE const&, UINT32 now);

// It stands on the ground with its engines run up: it may drive and turn
bool AeroplaneMayTaxi(SOLDIERTYPE const&);
// A vehicle may drive and turn on the ground as its kind does: a helicopter with its rotors still,
// an aeroplane with its engines running; always true for the others
bool AircraftMayDrive(SOLDIERTYPE const&);

// Why it can't take off, in the order the plan names (section 6); empty: it can. Only a flight to
// another airfield needs no weapon. By an order on the strategic map its crew is woken for it, as a
// helicopter's
ST::string WhyAeroplaneCantTakeOff(SOLDIERTYPE const&, bool needs_weapon = true, bool from_map = false);
// Page Up while its engines run
void AeroplaneTakesOff(SOLDIERTYPE&);

// It leaves a sector only in the air
ST::string AeroplaneStaysInSectorText();

// A helicopter's message in an aeroplane's words
ST::string AircraftText(bool aeroplane, ST::string const& text);
ST::string AircraftText(SOLDIERTYPE const&, ST::string const& text);

// Its hands hold what is built into it: nobody takes it out, and it stays in the wreck
bool HasBuiltInWeapons(SOLDIERTYPE const&);
