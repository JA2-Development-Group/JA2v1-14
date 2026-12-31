#ifndef _VEHICLES_H
#define _VEHICLES_H

#include "JA2Types.h"
#include "Strategic_Movement.h"

#include <string_theory/string>

#include <functional>
#include <vector>


// How many vehicles there may be at once: all of the player's, in any sector,
// and those of the loaded sector (the enemy's tanks, the ones nobody has boarded
// yet). One of the places is kept for the helicopter. At most 27: the team
// list's INT8 entries (MAX_CHARACTER_COUNT).
#define MAX_VEHICLES 27
#define MAX_PASSENGERS_IN_VEHICLE 84
// the tank's capacity (sBreathRed); a gas can at 100% holds half of it
#define VEHICLE_FULL_TANK 10000

// TEMPORARY FOR TESTING: in a new game the tank's profile is in A9, Omerta, so
// its placement in that sector's map file (a civilian, profile 232) gets added
#define TANK_IN_A9_FOR_TESTING 1
// TEMPORARY FOR TESTING: the same for the Eldorado, the Jeep and the Hummer
// and the chopper motorbike (civilians, profiles 161, 231, 160 and 233, in that
// map file; the Hummer may be used at once, FACT_OK_USE_HUMMER)
#define CARS_IN_A9_FOR_TESTING 1

// type of vehicles
enum{
	ELDORADO_CAR = 0,
	HUMMER,
	ICE_CREAM_TRUCK,
	JEEP_CAR,
	TANK_CAR,
	HELICOPTER,
	CHOPPER_CAR, // the chopper motorbike (body CHOPPER_M)
	TANK2_CAR,   // the player's second tank (docs/four-tanks-plan.md)
	TANK3_CAR,   // ... third
	TANK4_CAR,   // ... fourth
	M1025_CAR,   // the M1025, the 3D Hummer (body M1025, docs/m1025-separate-vehicle-plan.md)
	TANK5_CAR,   // the player's fifth tank, the M109A6 howitzer (docs/m109a6-paladin-pipeline-plan.md, E1)
	TANK6_CAR,   // ... sixth, the 2S19 Msta-S howitzer (docs/2s19-msta-pipeline-plan.md, E1)
	TIGR_CAR,    // the AMN 233114 Tigr-M (body TIGR_M, docs/tigr-m-pipeline-plan.md, E1)
	M923_CAR,    // the M923A2 cargo truck (body M923A2, docs/m923a2-pipeline-plan.md, E1)
	URAL_CAR,    // the Ural-4320 truck (body URAL4320, docs/ural-4320-pipeline-plan.md, E1)
	AH64_HELI,   // the AH-64D Apache Longbow (body AH64D, docs/ah-64d-apache-pipeline-plan.md, G1)
	MI24_HELI,   // the Mil Mi-24V Hind-E (body MI24V, docs/mi-24v-hind-e-pipeline-plan.md, G1)
	MH47_HELI,   // the MH-47E Chinook (body MH47E, docs/mh-47e-chinook-pipeline-plan.md, G1)
	MI26_HELI,   // the Mil Mi-26 Halo (body MI26, docs/mi-26-halo-pipeline-plan.md, G1)
	SU24_PLANE,  // the Sukhoi Su-24M Fencer-D, an aeroplane (body SU24M, docs/su-24m-fencer-pipeline-plan.md, G1)
	NUMBER_OF_TYPES_OF_VEHICLES,
};


// struct for vehicles
struct VEHICLETYPE
{
	PathSt  *pMercPath; // vehicle's stategic path list
	UINT8   ubMovementGroup; // the movement group this vehicle belongs to
	UINT8   ubVehicleType; // type of vehicle
	SGPSector sSector; // position on the Stategic Map
	BOOLEAN fBetweenSectors; // between sectors?
	GridNo   sGridNo; // location in tactical
	SOLDIERTYPE *pPassengers[MAX_PASSENGERS_IN_VEHICLE];
	BOOLEAN fDestroyed;
	UINT32  uiMovementSoundID;
	BOOLEAN fValid;
	BOOLEAN fHeadlights; // switched on (SHIFT+H; docs/m1a2-abrams-pipeline-plan.md, G4.3)
};

#define CFOR_EACH_PASSENGER(v, iter)                                                   \
	for (SOLDIERTYPE* const* iter = (v).pPassengers,                        \
		* const* const end__##iter = (v).pPassengers + GetVehicleSeats((v)); \
		iter != end__##iter;                                                            \
		++iter)                                                                         \
		if (!*iter) continue; else


// the list of vehicles
extern std::vector<VEHICLETYPE> pVehicleList;

#define VEHICLE2ID(v) static_cast<INT32>(&(v) - pVehicleList.data())

#define BASE_FOR_EACH_VEHICLE(type, iter) \
	for (type& iter : pVehicleList) \
		if (!iter.fValid) continue; else
#define FOR_EACH_VEHICLE( iter) BASE_FOR_EACH_VEHICLE(      VEHICLETYPE, iter)
#define CFOR_EACH_VEHICLE(iter) BASE_FOR_EACH_VEHICLE(const VEHICLETYPE, iter)


void SetVehicleValuesIntoSoldierType( SOLDIERTYPE *pVehicle );

// the entry of the list a new vehicle of the type gets, -1: the limit is reached
INT32 FreeVehicleSlot(std::vector<VEHICLETYPE> const&, UINT8 vehicle_type);

// add vehicle to list and return id value, -1: the limit (MAX_VEHICLES) is reached
INT32 AddVehicleToList(const SGPSector& sMap, GridNo sGridNo, UINT8 ubType);

// remove this vehicle from the list
void RemoveVehicleFromList(VEHICLETYPE&);

// clear out the vehicle list
void ClearOutVehicleList( void );

bool AnyAccessibleVehiclesInSoldiersSector(SOLDIERTYPE const&);

// is this vehicle in the same sector (not between sectors), and accesible
bool IsThisVehicleAccessibleToSoldier(SOLDIERTYPE const&, VEHICLETYPE const&);

// strategic mvt stuff
// move character path to the vehicle
BOOLEAN MoveCharactersPathToVehicle( SOLDIERTYPE *pSoldier );

// Return the vehicle, iff the vehicle ID is valid, NULL otherwise
VEHICLETYPE& GetVehicle(INT32 vehicle_id);

// Given this grunt, find out if asscoiated vehicle has a mvt group, if so,
// set this grunts mvt group to the vehicle.  For pathing purposes, will be
// reset to zero in copying of path
void SetUpMvtGroupForVehicle(SOLDIERTYPE*);

// find vehicle id of group with this vehicle
VEHICLETYPE& GetVehicleFromMvtGroup(GROUP const&);

// kill everyone in vehicle
BOOLEAN KillAllInVehicle(VEHICLETYPE const&);

// grab number of occupants in vehicles
INT32 GetNumberInVehicle(VEHICLETYPE const&);

// grab # in vehicle skipping EPCs (who aren't allowed to drive :-)
INT32 GetNumberOfNonEPCsInVehicle( INT32 iId );

// out of the vehicle onto the map, beside it. With no free place around it he
// stays inside (a message, FALSE); forced he gets out all the same, at the
// vehicle's own place
BOOLEAN ExitVehicle(SOLDIERTYPE*, bool forced = false);
// one aboard the helicopter in the loaded sector gets out in tactical, at this
// spot, onto a squad of his own (the checks: CanExitHelicopterInTactical())
bool ExitHelicopterAt(SOLDIERTYPE&, GridNo);


void VehicleTakeDamage(UINT8 ubID, UINT8 ubReason, INT16 sDamage, GridNo sGridNo, SOLDIERTYPE* att);
// Its life is 0: it blows up there, leaves its wreck, everybody aboard dies
void DestroyVehicle(VEHICLETYPE&, GridNo, INT8 level, SOLDIERTYPE* att);

// the soldiertype containing this tactical incarnation of this vehicle
SOLDIERTYPE& GetSoldierStructureForVehicle(VEHICLETYPE const&);

// does it need fixing?
bool DoesVehicleNeedAnyRepairs(VEHICLETYPE const&);

// repair the vehicle
INT8 RepairVehicle(VEHICLETYPE const&, INT8 bTotalPts, BOOLEAN* pfNothingToRepair);

// repair points that restore one condition point of this vehicle
UINT8 GetVehicleRepairPointsDivisor(VEHICLETYPE const&);


//Save all the vehicle information to the saved game file
void SaveVehicleInformationToSaveGameFile(HWFILE);

//Load all the vehicle information From the saved game file
void LoadVehicleInformationFromSavedGameFile(HWFILE, UINT32 uiSavedGameVersion);

// take soldier out of vehicle
BOOLEAN TakeSoldierOutOfVehicle( SOLDIERTYPE *pSoldier );

// (the vehicle becomes the selected one only when the player had nobody but him selected)
bool PutSoldierInVehicle(SOLDIERTYPE&, VEHICLETYPE&);

void SetVehicleSectorValues(VEHICLETYPE&, const SGPSector& sMap);

void UpdateAllVehiclePassengersGridNo( SOLDIERTYPE *pSoldier );

void LoadVehicleMovementInfoFromSavedGameFile(HWFILE);
void NewSaveVehicleMovementInfoToSavedGameFile(HWFILE);
void NewLoadVehicleMovementInfoFromSavedGameFile(HWFILE);

BOOLEAN OKUseVehicle( UINT8 ubProfile );

BOOLEAN IsRobotControllerInVehicle( INT32 iId );

void AddVehicleFuelToSave(void);

bool SoldierMustDriveVehicle(SOLDIERTYPE const&, bool trying_to_travel);

// may this vehicle drive on the tactical map now? (driving plan, stage 1:
// IsDrivingVehicleBody(), fuel, someone aboard who can drive)
bool CanVehicleDriveInTactical(SOLDIERTYPE const& vs);
// is this vehicle driving on the tactical map now? (D13: nobody gets in or
// out and no items are passed then)
bool IsVehicleMoving(SOLDIERTYPE const& vs);

/** To which side a vehicle turns on its tile, 1 or -1: the quickest one, or the other
 * if only on that side its footprint has room in every direction on the way.
 * @param from, to of the 8 directions */
INT8 VehicleTurnSide(UINT8 from, UINT8 to, INT8 quickest, std::function<bool(UINT8 direction)> const& has_room);
// the vehicle types that drive in tactical (D1: Hummer, ice cream truck, tank; also
// the Eldorado and the Jeep)
bool VehicleDrivesInTactical(VEHICLETYPE const&);
// D1: the Hummer, the ice cream truck, the Eldorado, the Jeep and the player's tank
// (not the enemy's)
bool IsDrivingVehicleBody(SOLDIERTYPE const&);
// docs/vehicle-driver-ap-plan.md: game.json vehicle_ap_from_driver and a
// player's vehicle that drives in tactical
bool VehicleAPFromDriver(SOLDIERTYPE const& vehicle);
// its driver (the tank's Driver role, else the first seat), NULL if none
SOLDIERTYPE* VehicleDriver(VEHICLETYPE const&);
// Who speaks for a vehicle (arrival, confirmed orders): the Commander of a tank or a
// howitzer, else its Driver or Pilot. NULL in Skyrider's helicopter (he speaks himself),
// and when they can't speak
SOLDIERTYPE* VehicleSpeaker(VEHICLETYPE const&);
// the same for a group, NULL on foot
SOLDIERTYPE* VehicleSpeakerInGroup(GROUP const&);
// the vehicle's AP = its able driver's, 0 without one
void SyncVehicleAPFromDriver(SOLDIERTYPE& vehicle);
// the same for the vehicle this soldier drives, if he does
void SyncVehicleAPOfDriver(SOLDIERTYPE const& driver);
// The tank on the player's side, not the enemy's (tank cannon plan,
// docs/tank-cannon-firing-plan.md)
bool IsPlayerTank(SOLDIERTYPE const&);
// The tank's crew (docs/tank-crew-roles-plan.md): a seat is a role, seat 0 the
// Commander and so on, so nothing about it is saved but pPassengers
enum TankRole { TANK_COMMANDER, TANK_DRIVER, TANK_GUNNER, TANK_LOADER, NUM_TANK_ROLES };
bool IsTankVehicle(VEHICLETYPE const&);
// vehicles.json "kind": "tank" (docs/four-tanks-plan.md)
bool IsTankVehicleType(UINT8 vehicle_type);
// vehicles.json "tank" of the tank with this body (NULL: no tank has it)
struct TankLook;
TankLook const* PlayerTankLook(UINT8 body);
// that tank is drawn in layers (hull + turret), not the classic pictures
bool PlayerTankInLayers(UINT8 body);
// the vehicle type of the tank with this body (TANK_CAR when none has it)
UINT8 PlayerTankVehicleType(UINT8 body);
// A vehicle type's names: the translated pVehicleStrings, pShortVehicleStrings
// and zVehicleName, but a tank's (each its own, docs/four-tanks-plan.md D8) and
// those of a vehicle past the translated ones from its profile (full name,
// nickname, nickname)
ST::string const& VehicleLongName(UINT8 vehicle_type);
ST::string const& VehicleShortName(UINT8 vehicle_type);
ST::string const& VehicleSoldierName(UINT8 vehicle_type);
// Aboard the tank
bool IsTankCrewMember(SOLDIERTYPE const&);
// The tank's Gunner: not selected himself, a click on him selects the tank
bool SelectsTankAsGunner(SOLDIERTYPE const&);
// Who sits in that role's seat, or NULL
SOLDIERTYPE* GetTankCrewMember(VEHICLETYPE const&, TankRole);
// Someone sits there and can do the job: awake, able, not an EPC or the robot
bool IsTankRoleManned(VEHICLETYPE const&, TankRole);
bool TankCanMove(VEHICLETYPE const&); // Commander and Driver
// The same on the strategic map, where one asleep counts: a route wakes him, and
// PlayerSoldierTooTiredToTravel() answers for one who can't be woken
bool TankCanTravel(VEHICLETYPE const&);
bool TankCanFire(VEHICLETYPE const&); // all four
// The player's Hummer with its roof turret (docs/hummer-turret-plan.md, stage
// 3): seat 0 the Driver (as in any car), seat 1 the Gunner, the others
// passengers without a role
enum HummerRole { HUMMER_DRIVER, HUMMER_GUNNER, NUM_HUMMER_ROLES };
// a car drawn from a 3D model with a roof turret: the M1025, the Tigr-M (docs/tigr-m-pipeline-plan.md)
bool IsModelCarType(UINT8 vehicle_type);
// a truck drawn from a 3D model: the M923A2, the Ural-4320 (docs/ural-4320-pipeline-plan.md)
bool IsModelTruckType(UINT8 vehicle_type);
// a helicopter drawn from a 3D model: the AH-64D (docs/ah-64d-apache-pipeline-plan.md);
// not Skyrider's HELICOPTER
bool IsModelHelicopterType(UINT8 vehicle_type);
// ... an aeroplane, which is one of the above too (docs/su-24m-fencer-pipeline-plan.md, Aeroplane.h)
bool IsModelAeroplaneType(UINT8 vehicle_type);
// any vehicle but a tank drawn from a 3D model: the cars, the trucks and the helicopters
// above; a truck has no turret and not the Hummers' roles (docs/m923a2-pipeline-plan.md)
bool IsModelVehicleType(UINT8 vehicle_type);
// the classic Hummer or a 3D car, which follows its rules (docs/m1025-separate-vehicle-plan.md)
bool IsHummerVehicleType(UINT8 vehicle_type);
bool IsTurretHummer(VEHICLETYPE const&);
// Someone in the Gunner's seat who can do the job (awake, able, not an EPC or
// the robot, marksmanship above 0), or NULL
SOLDIERTYPE* GetHummerGunner(VEHICLETYPE const&);
// In the turret Hummer's Driver's or Gunner's seat
bool HasHummerRole(SOLDIERTYPE const&);
// The crew of a 3D helicopter (docs/ah-64d-apache-pipeline-plan.md, L12): seat 0 the
// Pilot, who is its Driver by the cars' rules, seat 1 the Co-Pilot (Gunner), and, of one
// that needs more people to fly ("minCrew"), the further ones up to that number, by the
// names of its "crewRoles"; the seats after them are passengers' without a role
enum HelicopterRole { HELICOPTER_PILOT, HELICOPTER_GUNNER, NUM_HELICOPTER_ROLES };
bool IsModelHelicopter(VEHICLETYPE const&);
// How many of its first seats are the crew's
INT32 HelicopterCrewSeats(VEHICLETYPE const&);
// In one of them
bool HasHelicopterRole(SOLDIERTYPE const&);
// The others aboard it, the only ones it can put down
std::vector<SOLDIERTYPE*> HelicopterSoldiersAboard(VEHICLETYPE const&);
// It takes off and flies only with "minCrew" (vehicles.json) people fit for it in its first
// seats; passengers don't replace them. Why it can't; empty: it can, or is no helicopter
ST::string WhyHelicopterCrewCantFly(VEHICLETYPE const&, bool ignore_asleep);
// Someone in its Gunner's seat (HelicopterGunSeat()) who can do the job, as GetHummerGunner(), or NULL
SOLDIERTYPE* GetHelicopterGunner(VEHICLETYPE const&, INT32 seat = HELICOPTER_GUNNER);
// The one at its other side gun, able or not, or NULL
SOLDIERTYPE* HelicopterOtherGunner(SOLDIERTYPE const& helicopter);
// How many of a vehicle's first seats are its crew's: all of a tank's, the Driver's and the
// Gunner's of a turret Hummer, a 3D helicopter's crew, the Driver's of every other one;
// none in Skyrider's helicopter, whose pilot is no merc. The seats after them are the
// passengers'
INT32 VehicleCrewSeats(VEHICLETYPE const&);
// Who gets out when all are told to at once: the passengers, and the crew only when there
// are none aboard. Asked anew each time, by the seats they sit in now
std::vector<SOLDIERTYPE*> WhoLeavesVehicleTogether(VEHICLETYPE const&);
// SOLDIER_DRIVER for the Driver's seat, SOLDIER_PASSENGER for the others
void UpdateTankCrewFlags(VEHICLETYPE const&);
// A car: the first seat is the Driver's, and nobody else drives
void UpdateCarDriverFlags(VEHICLETYPE const&);
bool CarCanMove(VEHICLETYPE const&);
// The same on the strategic map, as TankCanTravel(); a helicopter needs its whole crew
bool CarCanTravel(VEHICLETYPE const&);
// A vehicle without its Driver, the tank's Commander or a helicopter's crew goes nowhere: its route is
// cancelled
void CancelRouteWithoutDriver(VEHICLETYPE&);
// Gives a newly created player's tank its cannon (G3)
void EquipPlayerTank(SOLDIERTYPE&);
// The one in the Gunner's seat, who aims; NULL if he isn't able
SOLDIERTYPE* GetTankGunner(SOLDIERTYPE const& tank);
// The whole crew is able: the cannon and the machine gun need all four
bool PlayerTankCanFire(SOLDIERTYPE const& tank);

// The player's tank fires its cannon in real time without stopping
// (docs/tank-firing-while-moving-plan.md, stages 3-4): the order waits for the
// turret, the shot needs no animation and starts no turns by itself
bool TankFiresOnTheMove(SOLDIERTYPE const& tank, UINT16 item);
// false: refused (a message says why)
bool OrderTankShotOnTheMove(SOLDIERTYPE& tank, GridNo target, INT8 level);
// every tick, before its turret turns
void HandleTankShotOnTheMove(SOLDIERTYPE& tank);
void DropTankShotOnTheMove(SOLDIERTYPE& tank);
// the cannon is reloading after a shot on the move (stage 5: the cursor)
bool TankCannonReloading(SOLDIERTYPE const& tank);
// an armed vehicle drives with a weapon that doesn't fire on the move (the
// machine gun, the turret Hummer's roof gun): the X, and a click says so
bool VehicleCantFireDriving(SOLDIERTYPE const& vs);
// docs/hummer-turret-plan.md, stage 4: the player's Hummer with its roof
// turret fires the turret's machine gun, mounted in HANDPOS (H4 A)
bool IsPlayerTurretHummer(SOLDIERTYPE const&);
void EquipPlayerHummer(SOLDIERTYPE&);
// docs/ah-64d-apache-pipeline-plan.md, G5: the player's 3D helicopter with a gun
// (vehicles.json "gunItem"), mounted in HANDPOS; with "rockets" (G6) their launcher in
// SECONDHANDPOS: SwapTankWeapons() changes them over
bool IsPlayerArmedHelicopter(SOLDIERTYPE const&);
void EquipPlayerHelicopter(SOLDIERTYPE&);
// A weapon in each hand, one of them fires: the tank, the helicopter with missiles
bool HasTwoVehicleWeapons(SOLDIERTYPE const&);
// The player's armed vehicles: the tank, the turret Hummer, the helicopter
bool IsPlayerArmedVehicle(SOLDIERTYPE const&);
// Their Gunner (the tank's, the Hummer's or the helicopter's seat), NULL if he isn't
// able
SOLDIERTYPE* GetVehicleGunner(SOLDIERTYPE const& vs);
// The tank with its whole crew, the Hummer and the helicopter with their Gunner
bool PlayerVehicleCanFire(SOLDIERTYPE const& vs);
// A click on him selects the vehicle: the tank's or the Hummer's Gunner
bool SelectsVehicleAsGunner(SOLDIERTYPE const&);
// A magazine for the armed vehicle's gun in that hand (tank: both, Hummer: HANDPOS), or
// a missile for the helicopter's launcher
bool IsVehicleGunReload(SOLDIERTYPE const&, OBJECTTYPE const& ammo, INT8 slot);
// Who gets the credit for a shot: the gunner for the player's armed vehicles
// (or the vehicle if nobody is able), everyone else himself
SOLDIERTYPE* ShooterFor(SOLDIERTYPE*);
// the rest of an armed player vehicle's crew share its kill or assist: each
// able one aboard gets game.json vehicle_crew_experience kill_share percent of
// gunner_exp, the Gunner's (docs/vehicle-crew-experience-plan.md); with
// role_stats a tank's Commander also gets role_chances of Leadership and its
// Loader of Strength (D3: kills only, 0 for an assist)
void CreditVehicleCrew(SOLDIERTYPE* attacker, UINT16 gunner_exp, UINT16 role_chances);
// the game.json tank_commander_leadership tier of the able Commander of the
// player's tank whose crew member or vehicle soldier s is, zeros without one
// (docs/tank-commander-leadership-plan.md)
struct TankLeadershipBonus { UINT8 sight; UINT8 ap; UINT8 hit; };
TankLeadershipBonus TankCommanderLeadership(SOLDIERTYPE const& s);
// the Leadership's AP for s if he drives a player tank sharing his pool (L3),
// the Leadership's sight tiles for s if he is its Commander (L5); else 0
UINT8 TankDriverLeadershipAP(SOLDIERTYPE const& s);
UINT8 TankCommanderLeadershipSight(SOLDIERTYPE const& s);
// Whether a soldier sees the target now; a vehicle has no sight of its own, so
// for it, whether anyone aboard does
bool SeesCurrently(SOLDIERTYPE const& s, SOLDIERTYPE const& target);
// getting out in tactical (D15): out of combat always; in combat on our turn,
// his interrupt, and the AP (the message with explain) -- charged after
bool MayExitVehicleInTactical(SOLDIERTYPE const& s, bool explain);
void ChargeVehicleExit(SOLDIERTYPE& s);
// getting in or out of a vehicle in combat (D15, changed 2026-10-29)
#define AP_ENTER_EXIT_VEHICLE 5
void ChargeVehicleEntry(SOLDIERTYPE& s);
// the APs this merc needs to get into this vehicle: the walk up to it (his
// movement mode) plus AP_ENTER_EXIT_VEHICLE in combat; -1 if he can't get there
INT16 GetAPsToEnterVehicle(SOLDIERTYPE& s, SOLDIERTYPE const& vs, GridNo* action_pos);
// fuel one tile of driving to this gridno costs (vehicles.json
// tacticalFuelPerTile, twice off the road), and spending it (D11)
INT16 VehicleTacticalFuelCost(SOLDIERTYPE const& vs, GridNo);
void  SpendVehicleFuelInTactical(SOLDIERTYPE& vs, INT16 fuel);

bool IsEnoughSpaceInVehicle(VEHICLETYPE const&);

BOOLEAN IsSoldierInThisVehicleSquad(const SOLDIERTYPE* pSoldier, INT8 bSquadNumber);

SOLDIERTYPE*  PickRandomPassengerFromVehicle( SOLDIERTYPE *pSoldier );

bool DoesVehicleGroupHaveAnyPassengers(GROUP const&);

void SetSoldierExitHelicopterInsertionData(SOLDIERTYPE*);
// Takes one aboard the helicopter out onto a helicopter run's rope
// (INSERTION_CODE_CHOPPER -> AddMercToHeli(), placed by HandleHeliDrop()),
// into a squad of his own
bool PutHelicopterPassengerOnRope(SOLDIERTYPE&);

void HandleVehicleMovementSound(const SOLDIERTYPE*, BOOLEAN fOn);

UINT16 GetVehicleArmour(UINT8 vehicle_id);

UINT8 GetVehicleSeats(VEHICLETYPE const&);

// The helicopter's soldier: strategic only (team list row, condition), it never
// enters tactical
bool IsHelicopterSoldier(SOLDIERTYPE const&);
SOLDIERTYPE* GetHelicopterSoldier();
// The helicopter's cargo has 8 slots: small pockets 1-4 and big pockets 1-4
bool IsHelicopterCargoSlot(INT8 slot);
// The Hummer's soldier; the slots a vehicle may have: big pockets 1-8, small
// pockets 1-16 and the fuel slots, small pockets 17-19 (gas cans only) -- which
// of them each vehicle has: IsVehicleCargoSlot()
// (the 3D trucks too: the Hummer's inventory panel and cargo slots)
bool IsHummerSoldier(SOLDIERTYPE const&);
// ... the ice cream truck's (the same slots, fuel too)
bool IsIceTruckSoldier(SOLDIERTYPE const&);
// ... the Eldorado's (8 cargo slots only: big and small pockets 1-4, and
// the fuel slots)
bool IsEldoradoSoldier(SOLDIERTYPE const&);
// ... the Jeep's (6 cargo slots: big pockets 1-2, small pockets 1-4, and 2 fuel
// slots)
bool IsJeepSoldier(SOLDIERTYPE const&);
// ... the tank's (8 cargo slots: big pockets 1-8, and 2 fuel slots); the helicopter's
// with missiles too: its panel has places for two weapons
bool IsTankSoldier(SOLDIERTYPE const&);
bool HasTankPanel(UINT8 vehicle_type);
// any of them: the vehicles with cargo and fuel slots
bool HasVehicleCargoSlots(SOLDIERTYPE const&);
// a slot the vehicle can hold items in
bool IsVehicleCargoSlot(SOLDIERTYPE const&, INT8 slot);
// A passenger (not the driver) of a ground vehicle: he may be selected on his
// own (passenger shooting plan, docs/vehicle-passenger-shooting-plan.md)
bool IsSelectablePassenger(SOLDIERTYPE const&);
// ... and, except in the tank, shoot from inside
bool CanShootFromVehicle(SOLDIERTYPE const&);
// ... and such a passenger is crouched (passenger shooting, stage 2): set at
// once, without the kneeling animation; only in the tactical screen
void CrouchShootingPassenger(SOLDIERTYPE&);
bool IsHummerCargoSlot(INT8 slot);
bool IsHummerFuelSlot(INT8 slot);
// An empty tank is filled up from the gas cans in the Hummer's fuel slots
// (top to bottom, a stack's last can first; empty cans go), with a message.
// True if any fuel went in.
bool RefuelVehicleFromGasCansIfEmpty(SOLDIERTYPE& vs);
// ... and a tank not yet full, when a can is put into a fuel slot
bool TopUpVehicleFromGasCans(SOLDIERTYPE& vs);

void InitVehicles(void);

#endif
