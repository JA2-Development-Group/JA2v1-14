#include "ItemModel.h"
#include "Aeroplane.h"
#include "MagazineModel.h"
#include "Map_Grid.h"
#include "WeaponModels.h"
#include "Items.h"
#include "LoadSaveVehicleType.h"
#include "Map_Screen_Interface_Map.h"
#include "SaveLoadGame.h"
#include "Vehicles.h"
#include "Handle_UI.h"
#include "Helicopter.h"
#include "Helicopter_Rockets.h"
#include "Interface_Panels.h"
#include "Helicopter_Travel.h"
#include "Strategic_Pathing.h"
#include "Assignments.h"
#include "Strategic_Movement.h"
#include "Squads.h"
#include "Map_Screen_Helicopter.h"
#include "Game_Clock.h"
#include "Overhead.h"
#include "Soldier_Profile.h"
#include "Sound_Control.h"
#include "SoundMan.h"
#include "Soldier_Add.h"
#include "PathAI.h"
#include "Strategic.h"
#include "Isometric_Utils.h"
#include "Interface.h"
#include "Random.h"
#include "Text.h"
#include "Message.h"
#include "MapScreen.h"
#include "Font_Control.h"
#include "Explosion_Control.h"
#include "TileDef.h"
#include "Animation_Control.h"
#include "Points.h"
#include "Overhead_Types.h"
#include "WorldDef.h"
#include "StrategicMap.h"
#include "Campaign.h"
#include "Campaign_Types.h"
#include "Sys_Globals.h"
#include "Map_Screen_Interface.h"
#include "JAScreens.h"
#include "Quests.h"
#include "Tactical_Save.h"
#include "Soldier_Macros.h"
#include "OppList.h"
#include "Soldier_Ani.h"
#include "Soldier_Control.h"
#include "Timer_Control.h"
#include "Weapons.h"
#include "WorldMan.h"
#include "Debug.h"
#include "ScreenIDs.h"

#include "ContentManager.h"
#include "GameInstance.h"
#include "policy/GamePolicy.h"
#include "ShippingDestinationModel.h"
#include "VehicleModel.h"

#include <stdexcept>
#include <vector>


INT8 gubVehicleMovementGroups[ MAX_VEHICLES ];

// damage to a destroyed vehicle's cargo: 2 x the blast damage of its
// GREAT_BIG_EXPLOSION (50), the factor items lying at an explosion get
#define VEHICLE_CARGO_EXPLOSION_DAMAGE 100

// the list of vehicle slots
std::vector<VEHICLETYPE> pVehicleList;


// Loop through and create a few soldier squad ID's for vehicles ( max # 3 )
void InitVehicles(void)
{
	INT32 cnt;
	for( cnt = 0; cnt <  MAX_VEHICLES; cnt++ )
	{
		// create mvt groups
		GROUP* const g = CreateNewVehicleGroupDepartingFromSector(SGPSector(1, 1));
		g->fPersistant = TRUE;
		gubVehicleMovementGroups[cnt] = g->ubGroupID;
	}
}


void SetVehicleValuesIntoSoldierType(SOLDIERTYPE* const vs)
{
	const VEHICLETYPE* const v = &pVehicleList[vs->bVehicleID];
	vs->name = VehicleSoldierName(v->ubVehicleType);
	vs->ubProfile           = GCM->getVehicle(v->ubVehicleType)->profile;
	vs->sBreathRed          = 10000; // Init fuel
	vs->bBreath             = 100;
	vs->ubWhatKindOfMercAmI = MERC_TYPE__VEHICLE;
}


INT32 FreeVehicleSlot(std::vector<VEHICLETYPE> const& vehicles, UINT8 const vehicle_type)
{
	INT32 const size       = static_cast<INT32>(vehicles.size());
	INT32       first_free = size;
	INT32       count      = 0;
	bool        helicopter = vehicle_type == HELICOPTER;
	for (INT32 i = size - 1; i >= 0; --i)
	{
		if (vehicles[i].fValid)
		{
			++count;
			if (vehicles[i].ubVehicleType == HELICOPTER) helicopter = true;
		}
		else
		{
			first_free = i;
		}
	}
	// the last place is kept for the helicopter: Skyrider comes in any game
	INT32 const limit = helicopter ? MAX_VEHICLES : MAX_VEHICLES - 1;
	return count < limit ? first_free : -1;
}


INT32 AddVehicleToList(const SGPSector& sMap, const GridNo sGridNo, const UINT8 ubType)
{
	INT32 const vid = FreeVehicleSlot(pVehicleList, ubType);
	if (vid == -1)
	{
		SLOGW("No place for a vehicle of type {}: there are {} already", ubType, MAX_VEHICLES);
		return -1;
	}
	if (vid == static_cast<INT32>(pVehicleList.size())) pVehicleList.push_back(VEHICLETYPE{});
	VEHICLETYPE* const v = &pVehicleList[vid];

	// found a slot
	*v = VEHICLETYPE{};
	v->ubMovementGroup = 0;
	v->sSector         = sMap;
	v->sGridNo         = sGridNo;
	v->fValid          = TRUE;
	v->ubVehicleType   = ubType;
	v->pMercPath       = NULL;
	v->fDestroyed      = FALSE;
	v->ubMovementGroup = gubVehicleMovementGroups[vid];

	// ATE: Add movement mask to group...
	GROUP* const g = GetGroup(v->ubMovementGroup);
	// This is okay, no groups exist, so simply return.
	if (!g && gfEditMode) return vid;
	Assert(g);

	// ARM: setup group movement defaults
	g->ubTransportationMask = GCM->getVehicle(ubType)->movement_type;
	g->ubSector             = sMap;
	g->ubNext               = sMap;
	g->uiTraverseTime       = 0;
	g->uiArrivalTime        = 0;

	return vid;
}


void RemoveVehicleFromList(VEHICLETYPE& v)
{
	v.pMercPath = ClearStrategicPathList(v.pMercPath, 0);
	v = VEHICLETYPE{};
}


void ClearOutVehicleList(void)
{
	if (pVehicleList.size() == 0) return;

	FOR_EACH_VEHICLE(v)
	{
		v.pMercPath = ClearStrategicPathList(v.pMercPath, 0);
	}

	pVehicleList.clear();
}


bool IsThisVehicleAccessibleToSoldier(SOLDIERTYPE const& s, VEHICLETYPE const& v)
{
	return !s.fBetweenSectors &&
		!v.fBetweenSectors &&
		s.sSector == v.sSector &&
		// (one that waits above the sector: only for those aboard)
		(s.iVehicleId == VEHICLE2ID(v) || !IsModelHelicopter(v) || !HelicopterHoldsAbove(*GetGroup(v.ubMovementGroup))) &&
		OKUseVehicle(GCM->getVehicle(v.ubVehicleType)->profile);
}


// The player's vehicles that enemies fight while there is a crew aboard; empty ones,
// and all the others, are neutral
static bool IsFoughtWithCrew(SOLDIERTYPE const& vs)
{
	return IsPlayerTank(vs) || (IsModelHelicopterBody(vs.ubBodyType) && vs.bTeam != ENEMY_TEAM);
}


// The player's selection when somebody gets in (docs/vehicle-groups-plan.md, section 1): he leaves
// it, and nobody else is touched by that. The others of his group stay selected, one of them
// becomes the current one. The vehicle is selected only after the last one the player had, which
// is what this returns
static bool LeaveSelectionForVehicle(SOLDIERTYPE& s, SOLDIERTYPE const& vs)
{
	SOLDIERTYPE* next = nullptr;
	FOR_EACH_IN_TEAM(o, OUR_TEAM)
	{
		if (o == &s || o == &vs || !o->bInSector || !(o->uiStatusFlags & SOLDIER_MULTI_SELECTED)) continue;
		// (a merc before a vehicle, as in EndMultiSoldierSelection())
		if (!next || (next->uiStatusFlags & SOLDIER_VEHICLE && !(o->uiStatusFlags & SOLDIER_VEHICLE))) next = o;
	}

	SOLDIERTYPE const* const sel = GetSelectedMan();
	if (next)
	{
		s.uiStatusFlags &= ~SOLDIER_MULTI_SELECTED;
		if (sel == &s) SelectSoldier(next, SELSOLDIER_NONE);
		return false;
	}

	if (s.uiStatusFlags & SOLDIER_MULTI_SELECTED) ResetMultiSelection();
	return !sel || sel == &s || sel == &vs;
}


// selects: whether the vehicle became the selected one
static bool AddSoldierToVehicle(SOLDIERTYPE& s, VEHICLETYPE& v, bool& selects)
{
	selects = false;

	// ok now check if any free slots in the vehicle

	SOLDIERTYPE* vs = 0;
	if (!IsHelicopter(v))
	{
		vs = &GetSoldierStructureForVehicle(v);
		// an empty vehicle needs a squad of its own, and one more stays free for
		// those who get out
		if (GetNumberInVehicle(v) == 0 && vs->bAssignment >= ON_DUTY && CountEmptySquads() < 2)
		{
			ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, "Not enough free squads for another vehicle.");
			return false;
		}
		if (vs->bTeam != OUR_TEAM)
		{
			// (it takes a place of the team, too: without one it would be gone)
			if (PlayerTeamFull())
			{
				ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, "Your team is full: there is no place for another vehicle.");
				return false;
			}
			// Change sides
			vs = ChangeSoldierTeam(vs, OUR_TEAM);
			// add it to mapscreen list
			fReBuildCharacterList = TRUE;
		}

		// the turret Hummer's roof gun: given again on boarding, the change of
		// sides above copies the old soldier's inventory over the new one
		// (docs/hummer-turret-plan.md, H4)
		if (IsPlayerTurretHummer(*vs)) EquipPlayerHummer(*vs);
		if (IsPlayerArmedHelicopter(*vs)) EquipPlayerHelicopter(*vs);
		if (IsPlayerAeroplane(*vs)) EquipPlayerAeroplane(*vs);

		// with a crew, the player's tank can fire and be fought (G5), and so can a
		// helicopter (docs/ah-64d-apache-pipeline-plan.md, G7)
		if (IsFoughtWithCrew(*vs) && vs->bNeutral)
		{
			SetSoldierNonNeutral(vs);
			RecalculateOppCntsDueToNoLongerNeutral(vs);
		}

		// If vehicle is empty, add to unique squad now that it has somebody in it!
		if (GetNumberInVehicle(v) == 0)
		{
			// 2 ) Add to unique squad...
			AddCharacterToUniqueSquad(vs);

			// ATE: OK funcky stuff here!
			// We have now a guy on a squad group, remove him!
			RemovePlayerFromGroup(*vs);

			// I really have vehicles.
			// ONLY add to vehicle group once!
			GROUP& g = *GetGroup(v.ubMovementGroup);
			if (!DoesPlayerExistInPGroup(g, *vs))
			{
				//NOW.. add guy to vehicle group....
				AddPlayerToGroup(g, *vs);
			}
			else
			{
				vs->ubGroupID = v.ubMovementGroup;
			}
		}
	}

	// check if the grunt is already here
	CFOR_EACH_PASSENGER(v, i)
	{
		if (*i == &s) return true; // guy found, no need to add
	}

	// no seat for him: no selection of the vehicle and no sound of getting in
	if (!IsEnoughSpaceInVehicle(v)) return false;

	if (vs)
	{
		// can't call SelectSoldier in mapscreen, that will initialize interface panels!!!
		if (guiCurrentScreen == GAME_SCREEN)
		{
			selects = LeaveSelectionForVehicle(s, *vs);
			if (selects) SelectSoldier(vs, SELSOLDIER_FORCE_RESELECT);
		}

		PlayLocationJA2Sample(vs->sGridNo, GCM->getVehicle(v.ubVehicleType)->enter_sound, HIGHVOLUME, 1);
	}

	// A newcomer takes the first empty seat, and nobody ever changes seats (the
	// team panel's slots are the seats; in the tank they are its roles, crew plan, R8)
	INT32 const seats = GetVehicleSeats(v);
	INT32 first_seat = 0;
	while (first_seat < seats && v.pPassengers[first_seat]) ++first_seat;
	for (INT32 i = first_seat; i < seats; ++i)
	{
		v.pPassengers[i] = &s;

		if (s.bAssignment == VEHICLE)
		{
			TakeSoldierOutOfVehicle(&s);
			// NOTE: This will leave the soldier on a squad.  Must be done PRIOR TO
			// and in AS WELL AS the call to RemoveCharacterFromSquads() that's coming
			// up, to permit direct vehicle->vehicle reassignment!
		}

		// if in a squad, remove from squad, if not, then check if in mvt group, if
		// so, move and destroy group
		if (s.bAssignment < ON_DUTY)
		{
			RemoveCharacterFromSquads(&s);
		}
		else if (s.ubGroupID != 0)
		{
			// destroy group and set to zero
			RemoveGroup(*GetGroup(s.ubGroupID));
			s.ubGroupID = 0;
		}

		if (s.bAssignment != VEHICLE || s.iVehicleId != VEHICLE2ID(v))
		{
			SetTimeOfAssignmentChangeForMerc(&s);
		}

		ChangeSoldiersAssignment(&s, VEHICLE);

		s.iVehicleId = VEHICLE2ID(v);

		// if vehicle is part of mvt group, then add character to mvt group
		if (v.ubMovementGroup != 0)
		{
			AddPlayerToGroup(*GetGroup(v.ubMovementGroup), s);
		}

		// Who drives: the seat decides, in the cars the first one
		if (IsTankVehicle(v))
		{
			UpdateTankCrewFlags(v);
		}
		else if (IsHelicopter(v))
		{
			s.uiStatusFlags |= GetNumberInVehicle(v) == 1 ?
				SOLDIER_DRIVER : SOLDIER_PASSENGER;
		}
		else
		{
			UpdateCarDriverFlags(v);
		}

		RemoveSoldierFromGridNo(s);

		if (vs)
		{
			// Set gridno for vehicle.....
			EVENT_SetSoldierPositionXY(&s, vs->dXPos, vs->dYPos, SSP_NONE);

			// Stop from any movement.....
			EVENT_StopMerc(&s);

			// a passenger who may shoot from inside crouches
			CrouchShootingPassenger(s);

			// can't call SetCurrentSquad OR SelectSoldier in mapscreen,
			// that will initialize interface panels!!!
			if (selects)
			{
				SetCurrentSquad(vs->bAssignment, TRUE);
			}
			else if (guiCurrentScreen == GAME_SCREEN && CurrentSquad() == vs->bAssignment)
			{
				// (one of its passengers is selected: the newcomer beside him in the panel)
				CheckForAndAddMercToTeamPanel(vs);
			}
		}

		return true;
	}

	// no slots, leave
	return false;
}


// set while ExitHelicopterAt() takes one out: his insertion data is its spot
static bool g_exit_helicopter_at = false;


void SetSoldierExitHelicopterInsertionData(SOLDIERTYPE* const s)
{
	// already put on the map (one aboard in the loaded sector has no place on
	// it yet, UpdateHelicopterInTactical())
	if (s->bInSector && s->pLevelNode) return;
	if (g_exit_helicopter_at) return;

	auto shippingDest = GCM->getPrimaryShippingDestination();
	if (s->sSector == shippingDest->deliverySector)
	{
		// This is Drassen, make insertion gridno specific
		s->ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
		s->usStrategicInsertionData = MapGrid(s->sSector, 10125);
	}
	else
	{
		// Not anything different here - just use center gridno
		s->ubStrategicInsertionCode = INSERTION_CODE_CENTER;
	}
}


static void TeleportVehicleToItsClosestSector(UINT8 ubGroupID);


// remove soldier from vehicle
static SOLDIERTYPE* VehicleSoldierOrNull(VEHICLETYPE const&);


static bool RemoveSoldierFromVehicle(SOLDIERTYPE& s)
{
	VEHICLETYPE& v = GetVehicle(s.iVehicleId);

	// now look for the grunt
	INT32 const seats = GetVehicleSeats(v);
	INT32 seat = 0;
	for (;; ++seat)
	{
		if (seat == seats) return false;
		if (v.pPassengers[seat] != &s) continue;
		v.pPassengers[seat] = 0;
		break;
	}

	RemovePlayerFromGroup(s);

	s.ubGroupID      = 0;
	s.sSector        = v.sSector;
	s.uiStatusFlags &= ~(SOLDIER_DRIVER | SOLDIER_PASSENGER);

	if (IsHelicopter(v))
	{
		// The vehicle the helicopter? It can continue moving when no soldiers
		// aboard (Skyrider remains)
		if (s.bLife >= OKLIFE)
		{
			// Mark the sector as visited (flying around in the chopper doesn't, so
			// this does it as soon as we get off it)
			SetSectorFlag(s.sSector, SF_ALREADY_VISITED);
		}

		SetSoldierExitHelicopterInsertionData(&s);

		// Update in sector if this is the current sector
		if (s.sSector == gWorldSector)
		{
			UpdateMercInSector(s, gWorldSector);
		}
	}
	else
	{
		CancelRouteWithoutDriver(v);
		// the driver got out: the vehicle has no AP of its own
		// (docs/vehicle-driver-ap-plan.md)
		if (SOLDIERTYPE* const vs = VehicleSoldierOrNull(v)) SyncVehicleAPFromDriver(*vs);

		// check if anyone left in vehicle
		CFOR_EACH_PASSENGER(v, i) return true;

		SOLDIERTYPE& vs = GetSoldierStructureForVehicle(v);

		// an empty tank or helicopter is neutral again (G5)
		if (IsFoughtWithCrew(vs) && vs.bLife > 0 && !vs.bNeutral)
		{
			SetSoldierNeutral(&vs);
			RecalculateOppCntsDueToBecomingNeutral(&vs);
		}

		// and he has a route set
		if (GetLengthOfMercPath(&vs) > 0)
		{
			// cancel the entire path (also handles reversing directions)
			CancelPathForVehicle(v, FALSE);
		}

		if (v.fBetweenSectors)
		{
			// The vehicle was abandoned between sectors. Teleport it to the closer of
			// its current and next sectors (it beats having it arrive empty later)
			TeleportVehicleToItsClosestSector(vs.ubGroupID);
		}

		// Remove vehicle from squad
		RemoveCharacterFromSquads(&vs);
		// ATE: Add him back to vehicle group!
		GROUP& g = *GetGroup(v.ubMovementGroup);
		if (!DoesPlayerExistInPGroup(g, vs)) AddPlayerToGroup(g, vs);
		ChangeSoldiersAssignment(&vs, ASSIGNMENT_EMPTY);
	}
	return true;
}


BOOLEAN MoveCharactersPathToVehicle(SOLDIERTYPE* const s)
{
	if (!s) return FALSE;

	// check if character is in fact in a vehicle
	INT32 vid;
	if (s->uiStatusFlags & SOLDIER_VEHICLE)
	{
		vid = s->bVehicleID;
	}
	else if (s->bAssignment == VEHICLE)
	{
		vid = s->iVehicleId;
	}
	else
	{
		s->pMercPath = ClearStrategicPathList(s->pMercPath, 0);
		return FALSE;
	}

	VEHICLETYPE& v = GetVehicle(vid);

	ClearStrategicPathList(v.pMercPath, v.ubMovementGroup);
	v.pMercPath = CopyPaths(s->pMercPath);

	s->pMercPath = ClearStrategicPathList(s->pMercPath, 0);
	return TRUE;
}


void SetUpMvtGroupForVehicle(SOLDIERTYPE* const s)
{
	INT32 vid;
	// Check if character is in fact in a vehicle
	if      (s->uiStatusFlags &  SOLDIER_VEHICLE) vid = s->bVehicleID;
	else if (s->bAssignment   == VEHICLE)         vid = s->iVehicleId;
	else                                          return;
	VEHICLETYPE& v = GetVehicle(vid);
	ClearStrategicPathList(s->pMercPath, s->ubGroupID);
	s->pMercPath = CopyPaths(v.pMercPath);
	s->ubGroupID = v.ubMovementGroup;
}


VEHICLETYPE& GetVehicle(INT32 const vehicle_id)
{
	Assert(pVehicleList.size() <= INT32_MAX);
	if (0 <= vehicle_id && vehicle_id < static_cast<INT32>(pVehicleList.size()))
	{
		VEHICLETYPE& v = pVehicleList[vehicle_id];
		if (v.fValid) return v;
	}
	throw std::logic_error("Invalid vehicle ID");
}


VEHICLETYPE& GetVehicleFromMvtGroup(GROUP const& g)
{
	// given the id of a mvt group, find a vehicle in this group
	FOR_EACH_VEHICLE(v)
	{
		if (v.ubMovementGroup == g.ubGroupID) return v;
	}
	throw std::logic_error("Group does not contain a vehicle");
}


// Kill this person in the vehicle
static bool KillPersonInVehicle(SOLDIERTYPE& s)
{
	if (s.bLife == 0) return false; // Guy is dead, leave
	// Otherwise hurt him
	SoldierTakeDamage(&s, 100, 100, TAKE_DAMAGE_BLOODLOSS, 0);
	return true;
}


BOOLEAN KillAllInVehicle(VEHICLETYPE const& v)
{
	// go through list of occupants and kill them
	CFOR_EACH_PASSENGER(v, i)
	{
		if (!KillPersonInVehicle(**i)) return FALSE;
	}
	return TRUE;
}


INT32 GetNumberInVehicle(VEHICLETYPE const& v)
{
	// go through list of occupants in vehicles and count them
	INT32 count = 0;
	CFOR_EACH_PASSENGER(v, i) ++count;
	return count;
}


INT32 GetNumberOfNonEPCsInVehicle( INT32 iId )
{
	// go through list of occupants in vehicles and count them
	VEHICLETYPE const& v = GetVehicle(iId);

	INT32 count = 0;
	CFOR_EACH_PASSENGER(v, i)
	{
		const SOLDIERTYPE* const s = *i;
		if (!AM_AN_EPC(s)) ++count;
	}
	return count;
}


BOOLEAN IsRobotControllerInVehicle( INT32 iId )
{
	VEHICLETYPE const& v = GetVehicle(iId);
	CFOR_EACH_PASSENGER(v, i)
	{
		if (ControllingRobot(*i)) return TRUE;
	}
	return FALSE;
}


bool AnyAccessibleVehiclesInSoldiersSector(SOLDIERTYPE const& s)
{
	CFOR_EACH_VEHICLE(v)
	{
		if (IsThisVehicleAccessibleToSoldier(s, v)) return true;
	}
	return false;
}


bool IsEnoughSpaceInVehicle(VEHICLETYPE const& v)
{
	return GetNumberInVehicle(v) != GetVehicleSeats(v);
}


BOOLEAN TakeSoldierOutOfVehicle(SOLDIERTYPE* const s)
{
	// if not in vehicle, don't take out, not much point, now is there?
	if (s->bAssignment != VEHICLE) return FALSE;

	// A dead one (killed with the vehicle) is only taken off it: getting out
	// onto the map would give him a squad of his own, whose group placed in
	// the sector unloads it at once when nobody is left alive -- in the
	// middle of the attack, without the lost battle's handling (the map
	// screen stayed locked, the battle music on)
	if (s->bLife == 0 && !InHelicopter(*s))
	{
		if (!RemoveSoldierFromVehicle(*s)) return FALSE;
		s->iVehicleId = -1;
		return TRUE;
	}

	if (s->sSector == gWorldSector &&
		s->bInSector &&
		!InHelicopter(*s)) // helicopter isn't a soldiertype instance
	{
		return ExitVehicle(s, true);
	}
	else
	{
		return RemoveSoldierFromVehicle(*s);
	}
}


bool ExitHelicopterAt(SOLDIERTYPE& s, GridNo const grid_no)
{
	if (!InHelicopter(s)) return false;

	// put on the map once, at the spot, by the helicopter branch of
	// RemoveSoldierFromVehicle() (UpdateMercInSector(), which gives him a merc
	// slot again)
	s.ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
	s.usStrategicInsertionData = grid_no;
	s.sInsertionGridNo         = grid_no;
	RemoveMercSlot(&s);
	g_exit_helicopter_at = true;
	bool const out = RemoveSoldierFromVehicle(s);
	g_exit_helicopter_at = false;
	if (!out) return false;

	s.iVehicleId = -1;
	HandleSight(s, SIGHT_LOOK | SIGHT_RADIO);
	if (guiCurrentScreen == GAME_SCREEN) AddCharacterToSquadInSector(&s);
	else AddCharacterToUniqueSquad(&s);

	// can't call SetCurrentSquad OR SelectSoldier in mapscreen, that will initialize interface panels!!!
	if (guiCurrentScreen == GAME_SCREEN)
	{
		SetCurrentSquad(s.bAssignment, TRUE);
		SelectSoldier(&s, SELSOLDIER_FORCE_RESELECT);
	}
	return true;
}


bool PutHelicopterPassengerOnRope(SOLDIERTYPE& s)
{
	bool const model = s.bAssignment == VEHICLE && IsModelHelicopter(GetVehicle(s.iVehicleId));
	if (!InHelicopter(s) && !model) return false;

	// the helicopter branch of RemoveSoldierFromVehicle() hands him to the
	// run (UpdateMercInSector()); the run puts him on the map
	s.ubStrategicInsertionCode = INSERTION_CODE_CHOPPER;
	RemoveMercSlot(&s);
	g_exit_helicopter_at = true;
	bool const out = RemoveSoldierFromVehicle(s);
	g_exit_helicopter_at = false;
	if (!out) return false;
	// (a 3D one is left as any vehicle)
	if (model) UpdateMercInSector(s, gWorldSector);

	s.iVehicleId = -1;
	AddCharacterToUniqueSquad(&s);
	return true;
}


bool PutSoldierInVehicle(SOLDIERTYPE& s, VEHICLETYPE& v)
{
	bool selects;
	if (!AddSoldierToVehicle(s, v, selects)) return false;

	if (selects &&
		s.sSector == gWorldSector &&
		!IsHelicopter(v) &&
		guiCurrentScreen == GAME_SCREEN)
	{
		SetCurrentInterfacePanel(TEAM_PANEL);
	}

	return true;
}


BOOLEAN ExitVehicle(SOLDIERTYPE* const s, bool const forced)
{
	SOLDIERTYPE& vs = GetSoldierStructureForVehicle(GetVehicle(s->iVehicleId));

	GridNo sGridNo = FindGridNoFromSweetSpotWithStructDataFromSoldier(s, s->usUIMovementMode, 5, 3, &vs);
	if (sGridNo == NOWHERE)
	{
		// ATE: BUT we need a place, widen the search
		sGridNo = FindGridNoFromSweetSpotWithStructDataFromSoldier(s, s->usUIMovementMode, 20, 3, &vs);
	}
	if (sGridNo == NOWHERE)
	{
		if (!forced)
		{
			ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, "No free place to get out at.");
			return FALSE;
		}
		sGridNo = vs.sGridNo;
	}

	RemoveSoldierFromVehicle(*s);

	s->sInsertionGridNo         = sGridNo;
	s->ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
	s->usStrategicInsertionData = s->sInsertionGridNo;
	s->iVehicleId               = -1;

	//AllTeamsLookForAll( FALSE );
	s->bOppList[vs.ubID] = 1;

	// Add to sector....
	EVENT_SetSoldierPosition(s, sGridNo, SSP_NONE);

	// out of the vehicle standing (a passenger crouched inside, stage 2)
	if (gAnimControl[s->usAnimState].ubEndHeight != ANIM_STAND)
	{
		EVENT_InitNewSoldierAnim(s, STANDING, 0, TRUE);
	}

	// Update visiblity.....
	HandleSight(*s, SIGHT_LOOK | SIGHT_RADIO);

	if (guiCurrentScreen == GAME_SCREEN) AddCharacterToSquadInSector(s);
	else AddCharacterToUniqueSquad(s);

	// can't call SetCurrentSquad OR SelectSoldier in mapscreen, that will initialize interface panels!!!
	if (guiCurrentScreen == GAME_SCREEN)
	{
		SetCurrentSquad(s->bAssignment, TRUE);
		SelectSoldier(s, SELSOLDIER_FORCE_RESELECT);
	}

	UINT8 ubVehicleType = pVehicleList[vs.bVehicleID].ubVehicleType;
	PlayLocationJA2Sample(vs.sGridNo, GCM->getVehicle(ubVehicleType)->enter_sound, HIGHVOLUME, 1);
	return TRUE;
}


static void HandleCriticalHitForVehicleInLocation(UINT8 ubID, INT16 sDmg, GridNo sGridNo, SOLDIERTYPE* att);


void VehicleTakeDamage(const UINT8 ubID, const UINT8 ubReason, const INT16 sDamage, const GridNo sGridNo, SOLDIERTYPE* const att)
{
	if ( ubReason != TAKE_DAMAGE_GAS )
	{
		PlayLocationJA2Sample(sGridNo, S_METAL_IMPACT3, MIDVOLUME, 1);
	}

	// check if there was in fact damage done to the vehicle
	if( ( ubReason == TAKE_DAMAGE_HANDTOHAND ) || ( ubReason == TAKE_DAMAGE_GAS ) )
	{
		// nope
		return;
	}

	if (!pVehicleList[ubID].fDestroyed)
	{
		switch( ubReason )
		{
			case( TAKE_DAMAGE_GUNFIRE ):
			case( TAKE_DAMAGE_EXPLOSION):
			case( TAKE_DAMAGE_STRUCTURE_EXPLOSION):

			HandleCriticalHitForVehicleInLocation(ubID, sDamage, sGridNo, att);
			break;
		}
	}
}


// handle crit hit to vehicle in this location
static void HandleCriticalHitForVehicleInLocation(const UINT8 ubID, const INT16 sDmg, const GridNo sGridNo, SOLDIERTYPE* const att)
{
	// check state the armor was s'posed to be in vs. the current state..the difference / orig state is % chance
	// that a critical hit will occur
	VEHICLETYPE& v  = pVehicleList[ubID];
	SOLDIERTYPE& vs = GetSoldierStructureForVehicle(v);

	if (sDmg > vs.bLife)
	{
		vs.bLife = 0;
	}
	else
	{
		// Decrease Health
		vs.bLife -= sDmg;
	}

	if (vs.bLife < OKLIFE) vs.bLife = 0;

	//Show damage
	vs.sDamage += sDmg;

	if (vs.bInSector && vs.bVisible != -1)
	{
		// If we are already dead, don't show damage!
		if ( sDmg != 0 )
		{
			// Display damage

			// Set Damage display counter
			vs.fDisplayDamage = TRUE;
			vs.bDisplayDamageCount = 0;

			vs.sDamageX = vs.sBoundingBoxOffsetX;
			vs.sDamageY = vs.sBoundingBoxOffsetY;
		}
	}

	if (vs.bLife == 0 && !v.fDestroyed)
	{
		// a 3D helicopter in the air falls first and calls DestroyVehicle() when it
		// hits the ground (docs/ah-64d-apache-pipeline-plan.md, G8)
		if (!StartHelicopterFall(vs, att)) DestroyVehicle(v, sGridNo, 0, att);
	}
}


void DestroyVehicle(VEHICLETYPE& v, GridNo const grid, INT8 const level, SOLDIERTYPE* const att)
{
	if (v.fDestroyed) return;
	v.fDestroyed = TRUE;
	SOLDIERTYPE& vs = GetSoldierStructureForVehicle(v);

	// The explosion damages the cargo, which is dropped with the wreck: like
	// items lying where something blows up, twice the blast's damage
	// (explosives aboard may go off, too). Not for the enemy's tanks.
	CheckEquipmentForDamage(&vs, VEHICLE_CARGO_EXPLOSION_DAMAGE);

	// Explode vehicle...
	IgniteExplosion(att, 0, grid, GREAT_BIG_EXPLOSION, level);

	HelicopterBlowsUp(vs);

	BOOLEAN fMadeCorpse = FALSE;
	CheckForAndHandleSoldierDeath(&vs, &fMadeCorpse);

	KillAllInVehicle(v);

	// the helicopter's wreck and cargo are on the ground now; the rest as
	// when it is shot down (Skyrider dies)
	if (IsHelicopter(v)) HelicopterDestroyedInTactical();
}


bool DoesVehicleNeedAnyRepairs(VEHICLETYPE const& v)
{
	// the helicopter's condition is its soldier's (if it got one)
	if (IsHelicopter(v))
	{
		SOLDIERTYPE const* const hs = GetHelicopterSoldier();
		return hs && hs->bLife != hs->bLifeMax;
	}

	// get the vehicle soldiertype
	SOLDIERTYPE const& vs = GetSoldierStructureForVehicle(v);
	return vs.bLife != vs.bLifeMax;
}


UINT8 GetVehicleRepairPointsDivisor(VEHICLETYPE const& v)
{
	return GCM->getVehicle(v.ubVehicleType)->repair_points_divisor;
}


INT8 RepairVehicle(VEHICLETYPE const& v, INT8 const bRepairPtsLeft, BOOLEAN* const pfNothingToRepair)
{
	INT8 bRepairPtsUsed = 0;
	INT8 bOldLife;

	if (!DoesVehicleNeedAnyRepairs(v)) return bRepairPtsUsed;

	// get the vehicle soldiertype
	SOLDIERTYPE& vs = GetSoldierStructureForVehicle(v);

	bOldLife = vs.bLife;

	// Repair
	INT8 const divisor = GetVehicleRepairPointsDivisor(v);
	vs.bLife += bRepairPtsLeft / divisor;

	// Check
	if (vs.bLife > vs.bLifeMax) vs.bLife = vs.bLifeMax;

	// Calculate pts used;
	bRepairPtsUsed = (vs.bLife - bOldLife) * divisor;

	// ARM: personally, I'd love to know where in Arulco the mechanic gets the PARTS to do this stuff, but hey, it's a game!
	*pfNothingToRepair = !DoesVehicleNeedAnyRepairs(v);

	return( bRepairPtsUsed );
}


SOLDIERTYPE& GetSoldierStructureForVehicle(VEHICLETYPE const& v)
{
	FOR_EACH_SOLDIER(s)
	{
		if (!(s->uiStatusFlags & SOLDIER_VEHICLE)) continue;
		if (s->bVehicleID != VEHICLE2ID(v))        continue;
		return *s;
	}
	throw std::logic_error("Vehicle has no corresponding soldier");
}


void SaveVehicleInformationToSaveGameFile(HWFILE const f)
{
	//Save the number of elements
	Assert(pVehicleList.size() <= UINT8_MAX);
	UINT8 numVehicles = static_cast<UINT8>(pVehicleList.size());
	f->write(&numVehicles, sizeof(UINT8));

	//loop through all the vehicles and save each one
	for (const VEHICLETYPE& v : pVehicleList)
	{
		//save if the vehicle spot is valid
		f->write(&v.fValid, sizeof(BOOLEAN));
		if (!v.fValid) continue;

		InjectVehicleTypeIntoFile(f, &v);
		SaveMercPath(f, v.pMercPath);
	}
}


void LoadVehicleInformationFromSavedGameFile(HWFILE const hFile, UINT32 const uiSavedGameVersion)
{
	ClearOutVehicleList();

	//Load the number of elements
	UINT8 numVehicles = 0;
	hFile->read(&numVehicles, sizeof(UINT8));
	if (numVehicles == 0) return;

	//allocate memory to hold the vehicle list
	pVehicleList.assign(numVehicles, VEHICLETYPE{});

	//loop through all the vehicles and load each one
	for (VEHICLETYPE& v : pVehicleList)
	{
		//Load if the vehicle spot is valid
		hFile->read(&v.fValid, sizeof(BOOLEAN));
		if (!v.fValid) continue;

		ExtractVehicleTypeFromFile(hFile, &v, uiSavedGameVersion);
		LoadMercPath(hFile, &v.pMercPath);
	}
}


void SetVehicleSectorValues(VEHICLETYPE& v, const SGPSector& sMap)
{
	v.sSector = sMap;

	ProfileID vehicleProfile = GCM->getVehicle(v.ubVehicleType)->profile;
	MERCPROFILESTRUCT& p = GetProfile(vehicleProfile);
	p.sSector = sMap;

	if (IsHelicopter(v))
	{ // its soldier shows the helicopter's position in the team list
		if (SOLDIERTYPE* const hs = GetHelicopterSoldier())
		{
			hs->sSector         = sMap;
			hs->fBetweenSectors = FALSE;
		}
	}

	// Go through list of mercs in vehicle and set all their states as arrived
	CFOR_EACH_PASSENGER(v, i)
	{
		SOLDIERTYPE& s = **i;
		s.sSector        = sMap;
		s.fBetweenSectors = FALSE;
	}
}


void UpdateAllVehiclePassengersGridNo(SOLDIERTYPE* const vs)
{
	// If not a vehicle, ignore!
	if (!(vs->uiStatusFlags & SOLDIER_VEHICLE)) return;
	VEHICLETYPE const& v = pVehicleList[vs->bVehicleID];

	// Loop through passengers and update each guy's position
	CFOR_EACH_PASSENGER(v, i)
	{
		EVENT_SetSoldierPositionXY(*i, vs->dXPos, vs->dYPos, SSP_NONE);
	}
}


void LoadVehicleMovementInfoFromSavedGameFile(HWFILE const hFile)
{
	INT32 cnt;

	//Load in the Squad movement id's
	hFile->read(gubVehicleMovementGroups, sizeof(INT8) * 5);

	for( cnt = 5; cnt <  MAX_VEHICLES; cnt++ )
	{
		// create mvt groups
		GROUP* const g = CreateNewVehicleGroupDepartingFromSector(SGPSector(1, 1));
		g->fPersistant = TRUE;
		gubVehicleMovementGroups[cnt] = g->ubGroupID;
	}
}


void NewSaveVehicleMovementInfoToSavedGameFile(HWFILE const hFile)
{
	//Save all the vehicle movement id's
	hFile->write(gubVehicleMovementGroups, sizeof(INT8) * MAX_VEHICLES);
}


void NewLoadVehicleMovementInfoFromSavedGameFile(HWFILE const hFile)
{
	//Load in the Squad movement id's
	hFile->read(gubVehicleMovementGroups, sizeof(INT8) * MAX_VEHICLES);
}


BOOLEAN OKUseVehicle( UINT8 ubProfile )
{
	if ( ubProfile == PROF_HUMMER )
	{
		return( CheckFact( FACT_OK_USE_HUMMER, NO_PROFILE ) );
	}
	else if ( ubProfile == PROF_ICECREAM )
	{
		return( CheckFact( FACT_OK_USE_ICECREAM, NO_PROFILE ) );
	}
	else if ( ubProfile == PROF_HELICOPTER )
	{
		// don't allow mercs to get inside vehicle if it's grounded (enemy controlled, Skyrider owed money, etc.)
		return( CanHelicopterFly() );
	}
	else
	{
		return( TRUE );
	}
}


static void TeleportVehicleToItsClosestSector(const UINT8 ubGroupID)
{
	GROUP  *pGroup = NULL;
	UINT32 uiTimeToNextSector;
	UINT32 uiTimeToLastSector;
	SGPSector sPrev, sNext;

	pGroup = GetGroup( ubGroupID );
	Assert( pGroup );

	Assert(pGroup->uiTraverseTime > 0 && pGroup->uiTraverseTime != TRAVERSE_TIME_IMPOSSIBLE);

	Assert( pGroup->uiArrivalTime >= GetWorldTotalMin() );
	uiTimeToNextSector = pGroup->uiArrivalTime - GetWorldTotalMin();

	Assert( pGroup->uiTraverseTime >= uiTimeToNextSector );
	uiTimeToLastSector = pGroup->uiTraverseTime - uiTimeToNextSector;

	if ( uiTimeToNextSector >= uiTimeToLastSector )
	{
		// go to the last sector
		sPrev = pGroup->ubNext;
		sNext = pGroup->ubSector;
	}
	else
	{
		// go to the next sector
		sPrev = pGroup->ubSector;
		sNext = pGroup->ubNext;
	}

	// make it arrive immediately, not eventually (it's driverless)
	pGroup->setArrivalTime(GetWorldTotalMin());

	// change where it is and where it's going, then make it arrive there.  Don't check for battle
	PlaceGroupInSector(*pGroup, sPrev, sNext, false);
}


void AddVehicleFuelToSave( )
{
	CFOR_EACH_VEHICLE(v)
	{
		if (IsHelicopter(v)) continue;
		SOLDIERTYPE& vs = GetSoldierStructureForVehicle(v);
		// Init fuel!
		vs.sBreathRed = 10000;
		vs.bBreath    = 100;
	}
}


static bool CanSoldierDriveVehicle(SOLDIERTYPE const& s, INT32 const vehicle_id, bool const ignore_asleep)
{
	return s.bAssignment == VEHICLE            && // In a vehicle?
		vehicle_id == s.iVehicleId         && // In this vehicle?
		vehicle_id != iHelicopterVehicleId && // Only Skyrider can pilot the helicopter
		(ignore_asleep || !s.fMercAsleep)  &&
		!IsMechanical(s)                   && // Vehicles, robot, and EPCs can't drive
		!AM_AN_EPC(&s)                     &&
		s.bLife >= OKLIFE                  && // Too wounded to drive?
		s.bBreathMax > BREATHMAX_ABSOLUTE_MINIMUM; // Too tired to drive?
}


INT16 VehicleTacticalFuelCost(SOLDIERTYPE const& vs, GridNo const grid_no)
{
	INT32 per_100_tiles = GCM->getVehicle(pVehicleList[vs.bVehicleID].ubVehicleType)->tactical_fuel_per_100_tiles;
	switch (gpWorldLevelData[grid_no].ubTerrainID)
	{
		case PAVED_ROAD:
		case DIRT_ROAD: break;
		default:        per_100_tiles *= 2; break; // off the road (D4)
	}
	// a fraction of a unit (the tank counts whole ones): now and then one more,
	// right on average
	INT32 const remainder = per_100_tiles % 100;
	return static_cast<INT16>(per_100_tiles / 100 + (remainder != 0 && Random(100) < static_cast<UINT32>(remainder) ? 1 : 0));
}


void SpendVehicleFuelInTactical(SOLDIERTYPE& vs, INT16 const fuel)
{
	vs.sBreathRed = std::max(0, vs.sBreathRed - fuel);
	vs.bBreath    = (vs.sBreathRed + 99) / 100;
	fInterfacePanelDirty = DIRTYLEVEL2;
	// run dry: the Hummer's gas cans, if it carries any
	RefuelVehicleFromGasCansIfEmpty(vs);
}


static SOLDIERTYPE* VehicleSoldierOrNull(VEHICLETYPE const& v);


// D15 (changed 2026-10-29): in combat getting in or out takes the merc's own
// turn and AP_ENTER_EXIT_VEHICLE (5); getting in, also the walk up to it
bool MayExitVehicleInTactical(SOLDIERTYPE const& s, bool const explain)
{
	// nobody jumps out of a helicopter (docs/ah-64d-apache-pipeline-plan.md)
	if (s.iVehicleId != -1)
	{
		SOLDIERTYPE const* const vs = VehicleSoldierOrNull(GetVehicle(s.iVehicleId));
		if (vs && !HelicopterOnGround(*vs))
		{
			if (explain) ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, "Nobody gets out while the helicopter is in the air.");
			return false;
		}
	}
	// he may need a new squad; the last one out of a car leaves the car's
	if (CountEmptySquads() == 0 && s.iVehicleId != -1)
	{
		VEHICLETYPE const& v = GetVehicle(s.iVehicleId);
		if (IsHelicopter(v) || GetNumberInVehicle(v) > 1)
		{
			if (explain) ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, "No free squad to get out into.");
			return false;
		}
	}
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) return true;
	if (gTacticalStatus.ubCurrentTeam != OUR_TEAM || !OK_INTERRUPT_MERC(&s)) return false;
	return EnoughPoints(&s, AP_ENTER_EXIT_VEHICLE, 0, explain);
}


void ChargeVehicleExit(SOLDIERTYPE& s)
{
	if (gTacticalStatus.uiFlags & INCOMBAT) DeductPoints(&s, AP_ENTER_EXIT_VEHICLE, 0);
}


void ChargeVehicleEntry(SOLDIERTYPE& s)
{
	if (gTacticalStatus.uiFlags & INCOMBAT) DeductPoints(&s, AP_ENTER_EXIT_VEHICLE, 0);
}


INT16 GetAPsToEnterVehicle(SOLDIERTYPE& s, SOLDIERTYPE const& vs, GridNo* const action_pos)
{
	// (a helicopter in the air can't be got into)
	GridNo const pos = HelicopterOnGround(vs) ?
		FindGridNoFromSweetSpotWithStructDataFromSoldier(&s, s.usUIMovementMode, 5, 0, &vs) : NOWHERE;
	if (action_pos) *action_pos = pos;
	if (pos == NOWHERE) return -1;
	INT16 walk = 0;
	if (pos != s.sGridNo)
	{
		walk = PlotPath(&s, pos, NO_COPYROUTE, FALSE, s.usUIMovementMode, s.bActionPoints);
		if (walk == 0) return -1; // (no way there)
	}
	return walk + (gTacticalStatus.uiFlags & INCOMBAT ? AP_ENTER_EXIT_VEHICLE : 0);
}


bool VehicleDrivesInTactical(VEHICLETYPE const& v)
{
	return IsHummerVehicleType(v.ubVehicleType) || v.ubVehicleType == ICE_CREAM_TRUCK || IsTankVehicleType(v.ubVehicleType) ||
		v.ubVehicleType == ELDORADO_CAR || v.ubVehicleType == JEEP_CAR || v.ubVehicleType == CHOPPER_CAR ||
		IsModelTruckType(v.ubVehicleType) || IsModelHelicopterType(v.ubVehicleType);
}


bool IsDrivingVehicleBody(SOLDIERTYPE const& vs)
{
	return IsHummerBody(vs.ubBodyType) || vs.ubBodyType == ICECREAMTRUCK || vs.ubBodyType == ELDORADO ||
		vs.ubBodyType == JEEP || vs.ubBodyType == CHOPPER_M || IsModelTruckBody(vs.ubBodyType) ||
		IsModelHelicopterBody(vs.ubBodyType) || IsPlayerTank(vs);
}


bool VehicleAPFromDriver(SOLDIERTYPE const& vs)
{
	return gamepolicy(vehicle_ap_from_driver) && vs.uiStatusFlags & SOLDIER_VEHICLE &&
		vs.bTeam == OUR_TEAM && IsDrivingVehicleBody(vs);
}


SOLDIERTYPE* VehicleDriver(VEHICLETYPE const& v)
{
	if (!v.fValid || v.ubVehicleType == HELICOPTER) return NULL;
	return IsTankVehicle(v) ? GetTankCrewMember(v, TANK_DRIVER) : v.pPassengers[0];
}


SOLDIERTYPE* VehicleSpeaker(VEHICLETYPE const& v)
{
	auto const able = [](SOLDIERTYPE const* const s) { return s && s->bLife >= OKLIFE && !IsMechanical(*s) && !AM_AN_EPC(s); };
	SOLDIERTYPE* const commander = v.fValid && IsTankVehicle(v) ? GetTankCrewMember(v, TANK_COMMANDER) : NULL;
	if (able(commander)) return commander;
	SOLDIERTYPE* const driver = VehicleDriver(v);
	return able(driver) ? driver : NULL;
}


SOLDIERTYPE* VehicleSpeakerInGroup(GROUP const& g)
{
	CFOR_EACH_PLAYER_IN_GROUP(i, &g)
	{
		SOLDIERTYPE& s = *i->pSoldier;
		if (s.bAssignment != VEHICLE || s.iVehicleId < 0 || s.iVehicleId >= static_cast<INT32>(pVehicleList.size())) continue;
		if (VehicleSpeaker(pVehicleList[s.iVehicleId]) == &s) return &s;
	}
	return NULL;
}


static SOLDIERTYPE* VehicleSoldierOrNull(VEHICLETYPE const& v)
{
	FOR_EACH_SOLDIER(s)
	{
		if (s->uiStatusFlags & SOLDIER_VEHICLE && s->bVehicleID == VEHICLE2ID(v)) return s;
	}
	return NULL;
}


void SyncVehicleAPFromDriver(SOLDIERTYPE& vs)
{
	if (!VehicleAPFromDriver(vs)) return;
	if (vs.bVehicleID < 0 || vs.bVehicleID >= static_cast<INT32>(pVehicleList.size())) return;
	SOLDIERTYPE const* const d = VehicleDriver(pVehicleList[vs.bVehicleID]);
	bool const able = d && d->bLife >= OKLIFE && !d->fMercAsleep && !d->bCollapsed;
	INT8 const ap = able ? d->bActionPoints : 0;
	if (vs.bActionPoints != ap) fInterfacePanelDirty = DIRTYLEVEL2;
	vs.bActionPoints        = ap;
	vs.bInitialActionPoints = able ? d->bInitialActionPoints : 0;
}


void SyncVehicleAPOfDriver(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & SOLDIER_DRIVER)) return;
	if (s.iVehicleId < 0 || s.iVehicleId >= static_cast<INT32>(pVehicleList.size())) return;
	VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
	if (VehicleDriver(v) != &s) return;
	if (SOLDIERTYPE* const vs = VehicleSoldierOrNull(v)) SyncVehicleAPFromDriver(*vs);
}


bool IsPlayerTank(SOLDIERTYPE const& s)
{
	return TANK(&s) && s.bTeam != ENEMY_TEAM;
}


void EquipPlayerTank(SOLDIERTYPE& s)
{
	// its own cannon (vehicles.json tank "cannon", the M109A6's howitzer), else TANK_CANNON
	TankLook const* const look = PlayerTankLook(s.ubBodyType);
	CreateItem(look && look->cannon != NOTHING ? look->cannon : UINT16(TANK_CANNON), 100, &s.inv[HANDPOS]);
	s.inv[HANDPOS].fFlags |= OBJECT_UNDROPPABLE;
	s.bWeaponMode = DefaultWeaponMode(s); // (a howitzer: its arc)
	CreateItem(MINIMI, 100, &s.inv[SECONDHANDPOS]);
	s.inv[SECONDHANDPOS].fFlags |= OBJECT_UNDROPPABLE;

#if TANK_IN_A9_FOR_TESTING
	// nothing sells shells yet (G6)
	UINT16 const shell = CannonShell(s.inv[HANDPOS].usItem);
	CreateItems(shell, 100, SoldierSlotLimit(s, shell, BIGPOCK1POS), &s.inv[BIGPOCK1POS]);
	UINT16 const magazine = s.inv[SECONDHANDPOS].usGunAmmoItem;
	CreateItems(magazine, 100, SoldierSlotLimit(s, magazine, BIGPOCK2POS), &s.inv[BIGPOCK2POS]);
#endif
}


bool IsTankVehicleType(UINT8 const vehicle_type)
{
	return GCM->getVehicle(vehicle_type)->isTank();
}


TankLook const* PlayerTankLook(UINT8 const body)
{
	for (UINT8 type = 0; type != NUMBER_OF_TYPES_OF_VEHICLES; ++type)
	{
		VehicleModel const* const m = GCM->getVehicle(type);
		if (m->tank_look && m->tank_look->body == body) return &*m->tank_look;
	}
	return NULL;
}


UINT8 PlayerTankVehicleType(UINT8 const body)
{
	for (UINT8 type = 0; type != NUMBER_OF_TYPES_OF_VEHICLES; ++type)
	{
		VehicleModel const* const m = GCM->getVehicle(type);
		if (m->tank_look && m->tank_look->body == body) return type;
	}
	return TANK_CAR;
}


// a tank, or a vehicle past the translated names (their arrays hold 6)
static bool VehicleNamedByProfile(UINT8 const vehicle_type)
{
	return vehicle_type >= pVehicleStrings.size() || IsTankVehicleType(vehicle_type);
}


ST::string const& VehicleLongName(UINT8 const vehicle_type)
{
	if (VehicleNamedByProfile(vehicle_type)) return GetProfile(GCM->getVehicle(vehicle_type)->profile).zName;
	return pVehicleStrings[vehicle_type];
}


ST::string const& VehicleShortName(UINT8 const vehicle_type)
{
	if (VehicleNamedByProfile(vehicle_type)) return GetProfile(GCM->getVehicle(vehicle_type)->profile).zNickname;
	return pShortVehicleStrings[vehicle_type];
}


ST::string const& VehicleSoldierName(UINT8 const vehicle_type)
{
	if (VehicleNamedByProfile(vehicle_type)) return GetProfile(GCM->getVehicle(vehicle_type)->profile).zNickname;
	return zVehicleName[vehicle_type];
}


bool PlayerTankInLayers(UINT8 const body)
{
	TankLook const* const l = PlayerTankLook(body);
	return l && l->layers;
}


bool IsTankVehicle(VEHICLETYPE const& v)
{
	return IsTankVehicleType(v.ubVehicleType);
}


bool IsTankCrewMember(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER))) return false;
	if (s.iVehicleId < 0 || s.iVehicleId >= static_cast<INT32>(pVehicleList.size())) return false;
	VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
	return v.fValid && IsTankVehicle(v);
}


SOLDIERTYPE* GetTankCrewMember(VEHICLETYPE const& v, TankRole const role)
{
	return v.pPassengers[role];
}


static bool IsCrewSeatAble(VEHICLETYPE const& v, INT32 const seat, bool const ignore_asleep)
{
	SOLDIERTYPE const* const s = v.pPassengers[seat];
	if (!s) return false;
	if (s->bLife < OKLIFE) return false;
	if (!ignore_asleep && (s->fMercAsleep || s->bCollapsed)) return false;
	if (s->bBreathMax <= BREATHMAX_ABSOLUTE_MINIMUM) return false;
	return !AM_AN_EPC(s) && !AM_A_ROBOT(s);
}


static bool IsTankSeatAble(VEHICLETYPE const& v, TankRole const role, bool const ignore_asleep)
{
	if (!IsCrewSeatAble(v, role, ignore_asleep)) return false;
	return role != TANK_GUNNER || GetTankCrewMember(v, role)->bMarksmanship > 0;
}


bool CarCanMove(VEHICLETYPE const& v)
{
	return IsCrewSeatAble(v, 0, false);
}


bool CarCanTravel(VEHICLETYPE const& v)
{
	return IsCrewSeatAble(v, 0, true) && WhyHelicopterCrewCantFly(v, true).empty();
}


bool IsTankRoleManned(VEHICLETYPE const& v, TankRole const role)
{
	return IsTankSeatAble(v, role, false);
}


bool IsModelCarType(UINT8 const vehicle_type)
{
	return vehicle_type == M1025_CAR || vehicle_type == TIGR_CAR;
}


bool IsModelTruckType(UINT8 const vehicle_type)
{
	return vehicle_type == M923_CAR || vehicle_type == URAL_CAR;
}


bool IsModelHelicopterType(UINT8 const vehicle_type)
{
	return vehicle_type == AH64_HELI || vehicle_type == MI24_HELI || vehicle_type == MH47_HELI ||
		vehicle_type == MI26_HELI || IsModelAeroplaneType(vehicle_type);
}


bool IsModelAeroplaneType(UINT8 const vehicle_type)
{
	return vehicle_type == SU24_PLANE;
}


bool IsModelVehicleType(UINT8 const vehicle_type)
{
	return IsModelCarType(vehicle_type) || IsModelTruckType(vehicle_type) || IsModelHelicopterType(vehicle_type);
}


bool IsHummerVehicleType(UINT8 const vehicle_type)
{
	return vehicle_type == HUMMER || IsModelCarType(vehicle_type);
}


bool IsTurretHummer(VEHICLETYPE const& v)
{
	if (!IsHummerVehicleType(v.ubVehicleType) || !v.fValid) return false;
	FOR_EACH_SOLDIER(vs)
	{
		if (vs->uiStatusFlags & SOLDIER_VEHICLE && vs->bVehicleID == VEHICLE2ID(v)) return HasVehicleTurret(*vs);
	}
	return false;
}


bool HasHummerRole(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER))) return false;
	if (s.iVehicleId < 0 || s.iVehicleId >= static_cast<INT32>(pVehicleList.size())) return false;
	VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
	if (!IsTurretHummer(v)) return false;
	return v.pPassengers[HUMMER_DRIVER] == &s || v.pPassengers[HUMMER_GUNNER] == &s;
}


bool IsModelHelicopter(VEHICLETYPE const& v)
{
	return v.fValid && IsModelHelicopterType(v.ubVehicleType);
}


bool HasHelicopterRole(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER))) return false;
	if (s.iVehicleId < 0 || s.iVehicleId >= static_cast<INT32>(pVehicleList.size())) return false;
	VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
	if (!IsModelHelicopter(v)) return false;
	INT32 const crew = std::min<INT32>(HelicopterCrewSeats(v), GetVehicleSeats(v));
	return std::find(v.pPassengers, v.pPassengers + crew, &s) != v.pPassengers + crew;
}


// "minCrew" of its type; 0: no helicopter
static INT32 HelicopterMinCrew(VEHICLETYPE const& v)
{
	if (!IsModelHelicopter(v)) return 0;
	auto const& look = GCM->getVehicle(v.ubVehicleType)->helicopter_look;
	return look ? std::min<INT32>(look->min_crew, GetVehicleSeats(v)) : 0;
}


// The first seats belong to its crew: those with a role, and all it needs to fly
INT32 HelicopterCrewSeats(VEHICLETYPE const& v)
{
	return std::max<INT32>(HelicopterMinCrew(v), NUM_HELICOPTER_ROLES);
}


std::vector<SOLDIERTYPE*> HelicopterSoldiersAboard(VEHICLETYPE const& v)
{
	std::vector<SOLDIERTYPE*> soldiers;
	if (!IsModelHelicopter(v)) return soldiers;
	INT32 const seats = GetVehicleSeats(v);
	for (INT32 seat = HelicopterCrewSeats(v); seat < seats; ++seat)
	{
		if (v.pPassengers[seat]) soldiers.push_back(v.pPassengers[seat]);
	}
	return soldiers;
}


INT32 VehicleCrewSeats(VEHICLETYPE const& v)
{
	INT32 const crew =
		v.ubVehicleType == HELICOPTER ? 0 :
		IsTankVehicle(v)              ? INT32(NUM_TANK_ROLES) :
		IsModelHelicopter(v)          ? HelicopterCrewSeats(v) :
		IsTurretHummer(v)             ? INT32(NUM_HUMMER_ROLES) : 1;
	return std::min<INT32>(crew, GetVehicleSeats(v));
}


// The people in seats beyond the first crew ones; without any, those in the first ones
static std::vector<SOLDIERTYPE*> PassengersElseCrew(SOLDIERTYPE* const* const seats, INT32 const crew, INT32 const all)
{
	std::vector<SOLDIERTYPE*> out;
	auto const add = [&](INT32 const from, INT32 const to) { std::copy_if(seats + from, seats + to, std::back_inserter(out), [](SOLDIERTYPE const* const s) { return s != NULL; }); };
	add(crew, all);
	if (out.empty()) add(0, crew);
	return out;
}


std::vector<SOLDIERTYPE*> WhoLeavesVehicleTogether(VEHICLETYPE const& v)
{
	return PassengersElseCrew(v.pPassengers, VehicleCrewSeats(v), GetVehicleSeats(v));
}


ST::string WhyHelicopterCrewCantFly(VEHICLETYPE const& v, bool const ignore_asleep)
{
	INT32 const crew = HelicopterMinCrew(v);
	for (INT32 seat = 0; seat != crew; ++seat)
	{
		if (IsCrewSeatAble(v, seat, ignore_asleep)) continue;
		std::vector<ST::string> const& roles = GCM->getVehicle(v.ubVehicleType)->helicopter_look->crew_roles;
		ST::string const place = size_t(seat) < roles.size() ? ST::format("the seat of the {}", roles[seat]) :
			seat == HELICOPTER_PILOT  ? ST::string("the Pilot's seat") :
			seat == HELICOPTER_GUNNER ? ST::string("the seat of the Co-Pilot (Gunner)") : ST::format("seat {}", seat + 1);
		return AircraftText(IsModelAeroplaneType(v.ubVehicleType),
			ST::format("The helicopter flies only with its crew of {}: it needs somebody fit in {}.", crew, place));
	}
	return {};
}


SOLDIERTYPE* GetHummerGunner(VEHICLETYPE const& v)
{
	if (!IsTurretHummer(v) || !IsCrewSeatAble(v, HUMMER_GUNNER, false)) return NULL;
	SOLDIERTYPE* const s = v.pPassengers[HUMMER_GUNNER];
	return s->bMarksmanship > 0 ? s : NULL;
}


SOLDIERTYPE* GetHelicopterGunner(VEHICLETYPE const& v, INT32 const seat)
{
	if (!IsModelHelicopter(v) || !IsCrewSeatAble(v, seat, false)) return NULL;
	SOLDIERTYPE* const s = v.pPassengers[seat];
	return s->bMarksmanship > 0 ? s : NULL;
}


SOLDIERTYPE* HelicopterOtherGunner(SOLDIERTYPE const& s)
{
	if (HelicopterArmedSideGuns(s) != 2) return NULL;
	VEHICLETYPE const& v = GetVehicle(s.bVehicleID);
	for (HelicopterSideGun const& gun : HelicopterLookOf(s)->side_guns)
	{
		if (gun.gunner != HelicopterGunSeat(s)) return v.pPassengers[gun.gunner];
	}
	return NULL;
}


bool TankCanMove(VEHICLETYPE const& v)
{
	return IsTankRoleManned(v, TANK_COMMANDER) && IsTankRoleManned(v, TANK_DRIVER);
}


bool TankCanTravel(VEHICLETYPE const& v)
{
	return IsTankSeatAble(v, TANK_COMMANDER, true) && IsTankSeatAble(v, TANK_DRIVER, true);
}


bool TankCanFire(VEHICLETYPE const& v)
{
	for (INT32 role = 0; role != NUM_TANK_ROLES; ++role)
	{
		if (!IsTankRoleManned(v, static_cast<TankRole>(role))) return false;
	}
	return true;
}


void UpdateTankCrewFlags(VEHICLETYPE const& v)
{
	INT32 const seats = GetVehicleSeats(v);
	for (INT32 seat = 0; seat != seats; ++seat)
	{
		SOLDIERTYPE* const s = v.pPassengers[seat];
		if (!s) continue;
		s->uiStatusFlags &= ~(SOLDIER_DRIVER | SOLDIER_PASSENGER);
		s->uiStatusFlags |= seat == TANK_DRIVER ? SOLDIER_DRIVER : SOLDIER_PASSENGER;
	}
	// the vehicle's AP follow its (new) driver (docs/vehicle-driver-ap-plan.md)
	if (SOLDIERTYPE* const vs = VehicleSoldierOrNull(v)) SyncVehicleAPFromDriver(*vs);
}


void CancelRouteWithoutDriver(VEHICLETYPE& v)
{
	bool crewed = IsTankVehicle(v) ?
		GetTankCrewMember(v, TANK_COMMANDER) && GetTankCrewMember(v, TANK_DRIVER) :
		v.pPassengers[0] != NULL;
	for (INT32 seat = HelicopterMinCrew(v); seat-- > 0;) crewed = crewed && v.pPassengers[seat];
	if (crewed) return;
	if (GetLengthOfMercPath(&GetSoldierStructureForVehicle(v)) > 0) CancelPathForVehicle(v, FALSE);
}


void UpdateCarDriverFlags(VEHICLETYPE const& v)
{
	INT32 const seats = GetVehicleSeats(v);
	for (INT32 seat = 0; seat != seats; ++seat)
	{
		SOLDIERTYPE* const s = v.pPassengers[seat];
		if (!s) continue;
		s->uiStatusFlags &= ~(SOLDIER_DRIVER | SOLDIER_PASSENGER);
		s->uiStatusFlags |= seat == 0 ? SOLDIER_DRIVER : SOLDIER_PASSENGER;
	}
	// the vehicle's AP follow its (new) driver (docs/vehicle-driver-ap-plan.md)
	if (SOLDIERTYPE* const vs = VehicleSoldierOrNull(v)) SyncVehicleAPFromDriver(*vs);
}


SOLDIERTYPE* GetTankGunner(SOLDIERTYPE const& tank)
{
	// the credit for a shot can come after the wreck's vehicle is gone
	if (tank.bVehicleID < 0 || tank.bVehicleID >= static_cast<INT32>(pVehicleList.size())) return NULL;
	VEHICLETYPE const& v = pVehicleList[tank.bVehicleID];
	if (!v.fValid) return NULL;

	// the one in the Gunner's seat, whatever the others' skill (crew plan)
	return IsTankRoleManned(v, TANK_GUNNER) ? GetTankCrewMember(v, TANK_GUNNER) : NULL;
}


bool PlayerTankCanFire(SOLDIERTYPE const& tank)
{
	// (the wreck's vehicle is gone)
	if (tank.bVehicleID < 0 || tank.bVehicleID >= static_cast<INT32>(pVehicleList.size())) return false;
	VEHICLETYPE const& v = pVehicleList[tank.bVehicleID];
	return v.fValid && TankCanFire(v);
}


bool SeesCurrently(SOLDIERTYPE const& s, SOLDIERTYPE const& target)
{
	if (!(s.uiStatusFlags & SOLDIER_VEHICLE)) return s.bOppList[target.ubID] == SEEN_CURRENTLY;

	if (s.bVehicleID < 0 || s.bVehicleID >= static_cast<INT32>(pVehicleList.size())) return false;
	VEHICLETYPE const& v = pVehicleList[s.bVehicleID];
	if (!v.fValid) return false;

	CFOR_EACH_PASSENGER(v, i)
	{
		if ((*i)->bOppList[target.ubID] == SEEN_CURRENTLY) return true;
	}
	return false;
}


bool IsPlayerTurretHummer(SOLDIERTYPE const& s)
{
	return IsHummerBody(s.ubBodyType) && s.uiStatusFlags & SOLDIER_VEHICLE && HasVehicleTurret(s);
}


void EquipPlayerHummer(SOLDIERTYPE& s)
{
	if (s.inv[HANDPOS].usItem != MINIMI)
	{
		CreateItem(MINIMI, 100, &s.inv[HANDPOS]);
	}
	s.inv[HANDPOS].fFlags |= OBJECT_UNDROPPABLE;
#if CARS_IN_A9_FOR_TESTING
	if (s.inv[BIGPOCK8POS].usItem == NOTHING)
	{
		UINT16 const magazine = s.inv[HANDPOS].usGunAmmoItem;
		CreateItems(magazine, 100, SoldierSlotLimit(s, magazine, BIGPOCK8POS), &s.inv[BIGPOCK8POS]);
	}
#endif
}


bool IsPlayerArmedHelicopter(SOLDIERTYPE const& s)
{
	return HasHelicopterGun(s) && HasVehicleTurret(s);
}


void EquipPlayerHelicopter(SOLDIERTYPE& s)
{
	HelicopterLook const& look = *HelicopterLookOf(s);
	HelicopterSideGun const* const side = HelicopterSideGunInHand(s);
	UINT16 const gun      = side ? side->item : look.gun_item;
	UINT16 const launcher = look.rockets.item;
	if (HelicopterArmedSideGuns(s) == 2)
	{
		// the gun of its other side (docs/mh-47e-chinook-pipeline-plan.md, G2)
		UINT16 const other = look.side_guns[side == &look.side_guns[0] ? 1 : 0].item;
		if (s.inv[SECONDHANDPOS].usItem != other) CreateItem(other, 100, &s.inv[SECONDHANDPOS]);
		s.inv[SECONDHANDPOS].fFlags |= OBJECT_UNDROPPABLE;
	}
	// (also again on boarding: either of them may be in either hand, and the launcher
	// stays as empty as it is)
	if (s.inv[HANDPOS].usItem != gun && (launcher == 0 || s.inv[HANDPOS].usItem != launcher))
	{
		CreateItem(gun, 100, &s.inv[HANDPOS]);
	}
	s.inv[HANDPOS].fFlags |= OBJECT_UNDROPPABLE;
	if (launcher != 0)
	{
		// its missiles (docs/ah-64d-apache-pipeline-plan.md, G6)
		OBJECTTYPE& other = s.inv[SECONDHANDPOS];
		if (s.inv[HANDPOS].usItem == launcher)
		{
			if (other.usItem != gun) CreateItem(gun, 100, &other);
		}
		else if (other.usItem != launcher)
		{
			CreateItem(launcher, 100, &other);
			UINT16 const missile = HelicopterMissileItem(launcher);
			if (missile != NOTHING)
			{
				UINT16 const most = LauncherDrumSize(launcher);
				for (UINT16 i = 0; i != most; ++i)
				{
					other.usAttachItem[i]  = missile;
					other.bAttachStatus[i] = 100;
				}
				other.ubGunShotsLeft = LaunchablesInLauncher(other);
			}
		}
		other.fFlags |= OBJECT_UNDROPPABLE;
	}
#if CARS_IN_A9_FOR_TESTING
	// a missile in each of the first four pockets, to hang up on the ground
	if (UINT16 const missile = launcher != 0 ? HelicopterMissileItem(launcher) : UINT16(NOTHING); missile != NOTHING)
	{
		for (INT8 i = BIGPOCK1POS; i <= BIGPOCK4POS; ++i)
		{
			if (s.inv[i].usItem == NOTHING) CreateItems(missile, 100, SoldierSlotLimit(s, missile, i), &s.inv[i]);
		}
	}
	// a magazine of its size of each kind for it, from the last pocket back
	INT8 pocket = BIGPOCK8POS;
	for (UINT16 i = 0; i != MAXITEMS && pocket >= BIGPOCK5POS; ++i)
	{
		ItemModel const* const item = GCM->getItem(i, ItemSystem::nothrow);
		if (!item || !item->asAmmo() || !GCM->getWeapon(gun)->matches(item->asAmmo())) continue;
		if (s.inv[pocket].usItem == NOTHING) CreateItems(i, 100, SoldierSlotLimit(s, i, pocket), &s.inv[pocket]);
		--pocket;
	}
#endif
}


bool HasTwoVehicleWeapons(SOLDIERTYPE const& s)
{
	return IsPlayerTank(s) || (IsPlayerArmedHelicopter(s) && (HelicopterRocketLauncher(s) != NULL || HelicopterArmedSideGuns(s) == 2));
}


bool IsPlayerArmedVehicle(SOLDIERTYPE const& s)
{
	return IsPlayerTank(s) || IsPlayerTurretHummer(s) || IsPlayerArmedHelicopter(s);
}


SOLDIERTYPE* GetVehicleGunner(SOLDIERTYPE const& vs)
{
	if (IsPlayerTank(vs)) return GetTankGunner(vs);
	bool const helicopter = IsPlayerArmedHelicopter(vs);
	if (!helicopter && !IsPlayerTurretHummer(vs)) return NULL;
	if (vs.bVehicleID < 0 || vs.bVehicleID >= static_cast<INT32>(pVehicleList.size())) return NULL;
	VEHICLETYPE const& v = pVehicleList[vs.bVehicleID];
	return helicopter ? GetHelicopterGunner(v, HelicopterGunSeat(vs)) : GetHummerGunner(v);
}


// the cannon's reload on the move (F5; G3: counted from the shot)
static UINT32 const TANK_MOVE_SHOT_RELOAD_MS = 3000;


bool TankFiresOnTheMove(SOLDIERTYPE const& s, UINT16 const item)
{
	if (!IsPlayerTank(s) || !IsTankCannon(item) || !s.bInSector ||
		gTacticalStatus.uiFlags & INCOMBAT) return false;
	// a howitzer must stand (docs/m109a6-paladin-pipeline-plan.md, H7)
	TankLook const* const look = PlayerTankLook(s.ubBodyType);
	return !look || look->fires_moving;
}


void DropTankShotOnTheMove(SOLDIERTYPE& s)
{
	s.fMoveShotPending = FALSE;
	s.move_shot_target = NULL;
}


bool TankCannonReloading(SOLDIERTYPE const& s)
{
	return TankFiresOnTheMove(s, s.inv[HANDPOS].usItem) && GetJA2Clock() < s.uiMoveShotReadyTime;
}


bool VehicleCantFireDriving(SOLDIERTYPE const& s)
{
	return IsPlayerArmedVehicle(s) && IsVehicleMoving(s) && !TankFiresOnTheMove(s, s.inv[HANDPOS].usItem);
}


bool OrderTankShotOnTheMove(SOLDIERTYPE& s, GridNo const target, INT8 const level)
{
	if (!TankFiresOnTheMove(s, s.inv[HANDPOS].usItem) || !PlayerVehicleCanFire(s)) return false;
	if (s.sGridNo == target) return false;
	if (GetJA2Clock() < s.uiMoveShotReadyTime)
	{
		ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, st_format_printf(pVehiclePassengerStrings[10], s.name));
		return false;
	}
	// a new order replaces a pending one (G1)
	s.fMoveShotPending   = TRUE;
	s.sMoveShotGridNo    = target;
	s.bMoveShotLevel     = level;
	s.bMoveShotCubeLevel = s.bTargetCubeLevel;
	s.move_shot_target   = WhoIsThere2(target, level);
	s.ubTurretDesiredDirection = TankTurretDirectionTo(s, target);
	return true;
}


void HandleTankShotOnTheMove(SOLDIERTYPE& s)
{
	if (!s.fMoveShotPending) return;

	// dropped when its reason is gone (G1)
	SOLDIERTYPE* const tgt = s.move_shot_target;
	if (!TankFiresOnTheMove(s, s.inv[HANDPOS].usItem) || s.bLife < OKLIFE || !PlayerVehicleCanFire(s) ||
		!EnoughAmmo(&s, FALSE, HANDPOS) ||
		(tgt && (!tgt->bActive || !tgt->bInSector || tgt->bLife <= 0 || tgt->bVisible == -1)))
	{
		DropTankShotOnTheMove(s);
		return;
	}

	// a soldier is followed; the turret aims from where the tank is now
	if (tgt)
	{
		s.sMoveShotGridNo = tgt->sGridNo;
		s.bMoveShotLevel  = tgt->bLevel;
	}
	GridNo const gridno = s.sMoveShotGridNo;
	if (gridno == s.sGridNo) { DropTankShotOnTheMove(s); return; }
	s.ubTurretDesiredDirection = TankTurretDirectionTo(s, gridno);
	if (!TankTurretOnTarget(s)) return; // the turret turns (G2)

	// the shot, without an animation: the drive goes on (stage 3)
	DropTankShotOnTheMove(s);
	s.sTargetGridNo     = gridno;
	s.bTargetLevel      = s.bMoveShotLevel;
	s.bTargetCubeLevel  = s.bMoveShotCubeLevel;
	s.target            = WhoIsThere2(gridno, s.bTargetLevel);
	s.usAttackingWeapon = s.inv[HANDPOS].usItem;
	s.ubAttackingHand   = HANDPOS;
	s.bDoBurst          = FALSE;
	s.fDoSpread         = FALSE;
	s.bAimTime          = 0;
	s.bBulletsLeft      = 1;
	s.fMoveShotUnderWay = TRUE;
	s.uiMoveShotReadyTime = GetJA2Clock() + TANK_MOVE_SHOT_RELOAD_MS;
	gTacticalStatus.ubAttackBusyCount++;
	SLOGD("Tank shot on the move, attack count now {}", gTacticalStatus.ubAttackBusyCount);
	StartTankTurretFlash(s);
	FireWeapon(&s, gridno);
}


bool PlayerVehicleCanFire(SOLDIERTYPE const& vs)
{
	if (IsPlayerTank(vs)) return PlayerTankCanFire(vs);
	return GetVehicleGunner(vs) != NULL;
}


bool IsVehicleGunReload(SOLDIERTYPE const& s, OBJECTTYPE const& ammo, INT8 const slot)
{
	if (IsPlayerTank(s)) return IsTankGunReload(s, ammo, slot);
	if (IsPlayerAeroplane(s)) return AeroplaneRackOf(s, s.inv[slot].usItem) != -1 && ValidLaunchable(ammo.usItem, s.inv[slot].usItem);
	bool const two = HasTwoVehicleWeapons(s);
	if ((!IsPlayerTurretHummer(s) && !IsPlayerArmedHelicopter(s)) || (slot != HANDPOS && (!two || slot != SECONDHANDPOS))) return false;
	UINT16 const gun = s.inv[slot].usItem;
	// (a missile, one a click takes as many as hang free)
	if (two && IsHelicopterRocketLauncher(s, gun)) return ValidLaunchable(ammo.usItem, gun);
	return GCM->getItem(gun)->getItemClass() == IC_GUN && GCM->getItem(ammo.usItem)->getItemClass() == IC_AMMO &&
		GCM->getWeapon(gun)->matches(GCM->getItem(ammo.usItem)->asAmmo()->calibre);
}


SOLDIERTYPE* ShooterFor(SOLDIERTYPE* const s)
{
	if (!s || !IsPlayerArmedVehicle(*s)) return s;
	SOLDIERTYPE* const gunner = GetVehicleGunner(*s);
	return gunner ? gunner : s;
}


void CreditVehicleCrew(SOLDIERTYPE* const attacker, UINT16 const gunner_exp, UINT16 const role_chances)
{
	UINT32 const share = gamepolicy(vehicle_crew_kill_share);
	if (!attacker || share == 0 || !IsPlayerArmedVehicle(*attacker)) return;
	if (attacker->bVehicleID < 0 || attacker->bVehicleID >= static_cast<INT32>(pVehicleList.size())) return;
	VEHICLETYPE const& v = pVehicleList[attacker->bVehicleID];
	UINT16 const exp = static_cast<UINT16>(gunner_exp * share / 100);
	if (exp == 0) return;

	// the Gunner has his own (D1); without one the vehicle got it, lost (D6)
	SOLDIERTYPE const* const gunner = GetVehicleGunner(*attacker);
	if (IsTankVehicle(v))
	{
		// the whole crew aboard: Commander, Driver, Loader
		CFOR_EACH_PASSENGER(v, i)
		{
			if (*i != gunner) StatChange(**i, EXPERAMT, exp, FROM_SUCCESS);
		}

		// the roles' own stats (D3): the Commander leads, the Loader carries
		// the shells; the Driver has none
		if (gamepolicy(vehicle_crew_role_stats) && role_chances > 0)
		{
			if (SOLDIERTYPE* const c = GetTankCrewMember(v, TANK_COMMANDER))
			{
				StatChange(*c, LDRAMT, role_chances, FROM_SUCCESS);
			}
			if (SOLDIERTYPE* const l = GetTankCrewMember(v, TANK_LOADER))
			{
				StatChange(*l, STRAMT, role_chances, FROM_SUCCESS);
			}
		}
	}
	else if (SOLDIERTYPE* const driver = VehicleDriver(v))
	{
		// a turret Hummer: its Driver, not the other passengers
		if (driver != gunner) StatChange(*driver, EXPERAMT, exp, FROM_SUCCESS);
	}
}


TankLeadershipBonus TankCommanderLeadership(SOLDIERTYPE const& s)
{
	TankLeadershipBonus bonus = { 0, 0, 0 };
	// the tank: the vehicle soldier itself or the vehicle of a crew member
	INT32 id;
	if (s.uiStatusFlags & SOLDIER_VEHICLE) id = s.bVehicleID;
	else if (s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER)) id = s.iVehicleId;
	else return bonus;
	if (id < 0 || id >= static_cast<INT32>(pVehicleList.size())) return bonus;
	VEHICLETYPE const& v = pVehicleList[id];
	if (!v.fValid || !IsTankVehicle(v)) return bonus;
	SOLDIERTYPE const* const vs = VehicleSoldierOrNull(v);
	if (!vs || vs->bTeam != OUR_TEAM) return bonus;

	// only an able Commander (L2), by his bare Leadership stat (L1)
	SOLDIERTYPE const* const c = GetTankCrewMember(v, TANK_COMMANDER);
	if (!c || c->bLife < OKLIFE || c->fMercAsleep || c->bCollapsed) return bonus;
	for (auto const& t : GCM->getGamePolicy()->tank_commander_leadership)
	{
		if (c->bLeadership < t.min) break;
		bonus = { t.sight, t.ap, t.hit };
	}
	return bonus;
}


// s's tank, if he sits in role in a player tank
static VEHICLETYPE const* TankOfRole(SOLDIERTYPE const& s, TankRole const role)
{
	if (!(s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER))) return NULL;
	if (s.iVehicleId < 0 || s.iVehicleId >= static_cast<INT32>(pVehicleList.size())) return NULL;
	VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
	if (!v.fValid || !IsTankVehicle(v) || GetTankCrewMember(v, role) != &s) return NULL;
	return &v;
}


UINT8 TankDriverLeadershipAP(SOLDIERTYPE const& s)
{
	if (!gamepolicy(vehicle_ap_from_driver) || !TankOfRole(s, TANK_DRIVER)) return 0;
	return TankCommanderLeadership(s).ap;
}


UINT8 TankCommanderLeadershipSight(SOLDIERTYPE const& s)
{
	return TankOfRole(s, TANK_COMMANDER) ? TankCommanderLeadership(s).sight : 0;
}


bool IsVehicleMoving(SOLDIERTYPE const& vs)
{
	if (!(vs.uiStatusFlags & SOLDIER_VEHICLE) || !vs.bInSector) return false;
	// (a helicopter flies to another place without a moving animation)
	if (HelicopterIsOnItsWay(vs)) return true;
	// only while it is in its moving animation: stopped short of its final
	// destination -- no APs left in combat (it keeps the rest of its path for
	// the next turn), blocked, out of fuel -- it isn't moving
	// (out of APs it stays in that animation, held by fNoAPToFinishMove)
	return !(gAnimControl[vs.usAnimState].uiFlags & ANIM_STATIONARY) && !vs.fNoAPToFinishMove;
}


INT8 VehicleTurnSide(UINT8 const from, UINT8 const to, INT8 const quickest, std::function<bool(UINT8)> const& has_room)
{
	if (from == to || quickest == 0) return quickest;
	auto const free = [&](INT8 const side)
	{
		for (UINT8 d = from; d != to;)
		{
			d = UINT8(d + MAXDIR + side) % MAXDIR;
			if (!has_room(d)) return false;
		}
		return true;
	};
	return !free(quickest) && free(INT8(-quickest)) ? INT8(-quickest) : quickest;
}


bool CanVehicleDriveInTactical(SOLDIERTYPE const& vs)
{
	if (!(vs.uiStatusFlags & SOLDIER_VEHICLE) || vs.bLife <= 0) return false;
	if (!IsDrivingVehicleBody(vs)) return false;
	// in combat: on our turn, for its own AP (stage 2a, D3)
	if (gTacticalStatus.uiFlags & INCOMBAT && gTacticalStatus.ubCurrentTeam != OUR_TEAM) return false;

	VEHICLETYPE const& v = pVehicleList[vs.bVehicleID];
	if (v.fDestroyed || !OKUseVehicle(GCM->getVehicle(v.ubVehicleType)->profile)) return false;
	if (vs.sBreathRed <= 0) return false; // (no fuel)

	// a helicopter only with its engines off and its rotors still, or it flies there
	if (HelicopterFlies(vs)) return HelicopterMayFly(vs);
	if (!AircraftMayDrive(vs)) return false; // (an aeroplane only with them running)

	return IsTankVehicle(v) ? TankCanMove(v) : CarCanMove(v);
}


bool SoldierMustDriveVehicle(SOLDIERTYPE const& s, bool const trying_to_travel)
{
	INT32       const  vehicle_id = s.iVehicleId;
	VEHICLETYPE const& v          = GetVehicle(vehicle_id);

	// If vehicle is not going anywhere, then nobody has to be driving it. Need
	// the path length check in case we're doing a test while actually in a sector
	// even though we're moving.
	if (!trying_to_travel && !v.fBetweenSectors && GetLengthOfPath(v.pMercPath) == 0) return false;

	// Can he drive it (don't care if he is currently asleep) and is he the only
	// one aboard who can do so? If there are multiple possible drivers, than the
	// assumption is that this guy isn't driving, so he can sleep.
	if (!CanSoldierDriveVehicle(s, vehicle_id, true))   return false;
	// the tank needs both its Commander and its Driver, a car the first seat's,
	// whoever else is aboard
	if (IsTankVehicle(v))
	{
		return &s == GetTankCrewMember(v, TANK_COMMANDER) || &s == GetTankCrewMember(v, TANK_DRIVER);
	}
	return &s == v.pPassengers[0];
}


BOOLEAN IsSoldierInThisVehicleSquad(const SOLDIERTYPE* const pSoldier, const INT8 bSquadNumber)
{
	Assert( pSoldier );
	Assert( ( bSquadNumber >= 0 ) && ( bSquadNumber < NUMBER_OF_SQUADS ) );

	// not in a vehicle?
	if( pSoldier->bAssignment != VEHICLE )
	{
		return( FALSE );
	}

	if (InHelicopter(*pSoldier)) return FALSE; // they don't get a squad #

	SOLDIERTYPE const& vs = GetSoldierStructureForVehicle(GetVehicle(pSoldier->iVehicleId));

	// check squad vehicle is on
	if (vs.bAssignment != bSquadNumber)
	{
		return( FALSE );
	}


	// yes, he's in a vehicle assigned to this squad
	return( TRUE );
}


SOLDIERTYPE* PickRandomPassengerFromVehicle(SOLDIERTYPE* const pSoldier)
{
	// If not a vehicle, ignore!
	if (!(pSoldier->uiStatusFlags & SOLDIER_VEHICLE)) return NULL;

	VEHICLETYPE const& v = pVehicleList[pSoldier->bVehicleID];

	INT32       n_mercs = 0;
	SOLDIERTYPE* mercs_in_vehicle[PLAYER_TEAM_SIZE];
	CFOR_EACH_PASSENGER(v, i) mercs_in_vehicle[n_mercs++] = *i;

	return n_mercs == 0 ? NULL : mercs_in_vehicle[Random(n_mercs)];
}


bool DoesVehicleGroupHaveAnyPassengers(GROUP const& g)
{
	return GetNumberInVehicle(GetVehicleFromMvtGroup(g)) != 0;
}


void HandleVehicleMovementSound(const SOLDIERTYPE* const s, const BOOLEAN fOn)
{
	VEHICLETYPE* const v = &pVehicleList[s->bVehicleID];
	if (fOn)
	{
		if (v->uiMovementSoundID == NO_SAMPLE)
		{
			// (the tank's tracks last as long as the drive; a high count, not endless,
			// as nothing but the drive's end stops them)
			UINT32 const loops = IsTankVehicleType(v->ubVehicleType) ? 100 : 1;
			v->uiMovementSoundID = PlayLocationJA2Sample(s->sGridNo, GCM->getVehicle(v->ubVehicleType)->move_sound, HIGHVOLUME, loops);
		}
	}
	else
	{
		if (v->uiMovementSoundID != NO_SAMPLE)
		{
			SoundStop(v->uiMovementSoundID);
			v->uiMovementSoundID = NO_SAMPLE;
		}
	}
}


UINT16 GetVehicleArmour(const UINT8 vehicle_id)
{
	return GCM->getVehicle(pVehicleList[vehicle_id].ubVehicleType)->armour_type;
}


UINT8 GetVehicleSeats(VEHICLETYPE const& v)
{
	return GCM->getVehicle(v.ubVehicleType)->seats;
}


bool IsHelicopterCargoSlot(INT8 const slot)
{
	return (BIGPOCK1POS   <= slot && slot <= BIGPOCK4POS) ||
		(SMALLPOCK1POS <= slot && slot <= SMALLPOCK4POS);
}


bool IsHummerCargoSlot(INT8 const slot)
{
	return (BIGPOCK1POS   <= slot && slot <= BIGPOCK8POS) ||
		(SMALLPOCK1POS <= slot && slot <= SMALLPOCK16POS) ||
		IsHummerFuelSlot(slot);
}


bool IsHummerFuelSlot(INT8 const slot)
{
	return SMALLPOCK17POS <= slot && slot <= SMALLPOCK19POS;
}


static bool RefuelVehicleFromGasCans(SOLDIERTYPE& vs);

bool RefuelVehicleFromGasCansIfEmpty(SOLDIERTYPE& vs)
{
	return vs.sBreathRed <= 0 && RefuelVehicleFromGasCans(vs);
}


bool TopUpVehicleFromGasCans(SOLDIERTYPE& vs)
{
	return RefuelVehicleFromGasCans(vs);
}


// fills the tank up from the fuel slots' gas cans
static bool RefuelVehicleFromGasCans(SOLDIERTYPE& vs)
{
	if (!HasVehicleCargoSlots(vs) || vs.sBreathRed >= VEHICLE_FULL_TANK) return false;

	INT16 added = 0;
	for (INT8 slot = SMALLPOCK17POS; slot <= SMALLPOCK19POS && vs.sBreathRed < VEHICLE_FULL_TANK; ++slot)
	{
		OBJECTTYPE& o = vs.inv[slot];
		while (o.usItem == GAS_CAN && o.ubNumberOfObjects > 0 && vs.sBreathRed < VEHICLE_FULL_TANK)
		{
			// as a merc pouring it in (AddFuelToVehicle()): 50 per status point
			UINT8 const last      = o.ubNumberOfObjects - 1;
			INT16 const available = o.bStatus[last] * 50;
			INT16 const fuel      = std::min<INT16>(VEHICLE_FULL_TANK - vs.sBreathRed, available);
			vs.sBreathRed      += fuel;
			added              += fuel;
			o.bStatus[last]     = static_cast<INT8>(o.bStatus[last] - fuel / 50);
			if (o.bStatus[last] <= 0) RemoveObjFrom(&o, last); // empty: it goes
			else break; // the tank is full
		}
	}
	if (added == 0) return false;

	vs.bBreath = (vs.sBreathRed + 99) / 100;
	VEHICLETYPE const& v = pVehicleList[vs.bVehicleID];
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, st_format_printf(pVehicleFuelStrings[0], VehicleLongName(v.ubVehicleType)));
	fInterfacePanelDirty     = DIRTYLEVEL2;
	fTeamPanelDirty          = TRUE;
	fCharacterInfoPanelDirty = TRUE;
	return true;
}


// the type of the vehicle a soldier is (-1: none)
static INT32 VehicleTypeOfSoldier(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & SOLDIER_VEHICLE)) return -1;
	if (s.bVehicleID < 0 || s.bVehicleID >= static_cast<INT32>(pVehicleList.size())) return -1;
	VEHICLETYPE const& v = pVehicleList[s.bVehicleID];
	return v.fValid ? v.ubVehicleType : -1;
}


bool HasTankPanel(UINT8 const vehicle_type)
{
	if (IsTankVehicleType(vehicle_type)) return true;
	auto const& look = GCM->getVehicle(vehicle_type)->helicopter_look;
	return look && (look->rockets.item != 0 || !look->panel.empty());
}


bool IsHummerSoldier(SOLDIERTYPE const& s)
{
	INT32 const type = VehicleTypeOfSoldier(s);
	return type != -1 && (IsHummerVehicleType(UINT8(type)) || IsModelTruckType(UINT8(type)) ||
		(IsModelHelicopterType(UINT8(type)) && !HasTankPanel(UINT8(type))));
}


bool IsIceTruckSoldier(SOLDIERTYPE const& s)
{
	return VehicleTypeOfSoldier(s) == ICE_CREAM_TRUCK;
}


bool IsEldoradoSoldier(SOLDIERTYPE const& s)
{
	return VehicleTypeOfSoldier(s) == ELDORADO_CAR;
}


bool IsJeepSoldier(SOLDIERTYPE const& s)
{
	return VehicleTypeOfSoldier(s) == JEEP_CAR;
}


bool IsTankSoldier(SOLDIERTYPE const& s)
{
	INT32 const type = VehicleTypeOfSoldier(s);
	return type >= 0 && HasTankPanel(UINT8(type));
}


bool HasVehicleCargoSlots(SOLDIERTYPE const& s)
{
	return IsHummerSoldier(s) || IsIceTruckSoldier(s) || IsEldoradoSoldier(s) || IsJeepSoldier(s) || IsTankSoldier(s);
}


bool IsVehicleCargoSlot(SOLDIERTYPE const& s, INT8 const slot)
{
	if (IsHummerSoldier(s))
	{
		// (16 cargo slots and 2 fuel slots)
		return (BIGPOCK1POS <= slot && slot <= BIGPOCK8POS) ||
			(SMALLPOCK1POS <= slot && slot <= SMALLPOCK8POS) ||
			slot == SMALLPOCK17POS || slot == SMALLPOCK18POS;
	}
	if (IsIceTruckSoldier(s))
	{
		// (12 cargo slots and 2 fuel slots)
		return (BIGPOCK1POS <= slot && slot <= BIGPOCK4POS) ||
			(SMALLPOCK1POS <= slot && slot <= SMALLPOCK8POS) ||
			slot == SMALLPOCK17POS || slot == SMALLPOCK18POS;
	}
	if (IsJeepSoldier(s))
	{
		// (6 cargo slots and 2 fuel slots)
		return slot == BIGPOCK1POS || slot == BIGPOCK2POS ||
			(SMALLPOCK1POS <= slot && slot <= SMALLPOCK4POS) ||
			slot == SMALLPOCK17POS || slot == SMALLPOCK18POS;
	}
	if (IsEldoradoSoldier(s))
	{
		// (8 cargo slots and 2 fuel slots)
		return IsHelicopterCargoSlot(slot) || slot == SMALLPOCK17POS || slot == SMALLPOCK18POS;
	}
	if (IsTankSoldier(s))
	{
		// (8 cargo slots and 2 fuel slots)
		return (BIGPOCK1POS <= slot && slot <= BIGPOCK8POS) ||
			slot == SMALLPOCK17POS || slot == SMALLPOCK18POS;
	}
	return IsHummerCargoSlot(slot);
}


bool IsSelectablePassenger(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & SOLDIER_PASSENGER) || s.uiStatusFlags & SOLDIER_DRIVER) return false;
	if (s.iVehicleId < 0 || s.iVehicleId >= static_cast<INT32>(pVehicleList.size())) return false;
	VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
	if (!v.fValid || v.fDestroyed) return false;
	// the tank's Gunner selects the tank, as its Driver does: the tank's weapons
	// are his
	if (IsTankVehicle(v) && GetTankCrewMember(v, TANK_GUNNER) == &s) return false;
	// the turret Hummer's Gunner too: he fires the turret only (H2 A)
	if (IsTurretHummer(v) && v.pPassengers[HUMMER_GUNNER] == &s) return false;
	// and a helicopter's (docs/ah-64d-apache-pipeline-plan.md, L12), as all of its crew
	if (HasHelicopterRole(s)) return false;
	return v.ubVehicleType != HELICOPTER;
}


bool SelectsTankAsGunner(SOLDIERTYPE const& s)
{
	return IsTankCrewMember(s) && GetTankCrewMember(pVehicleList[s.iVehicleId], TANK_GUNNER) == &s;
}


bool SelectsVehicleAsGunner(SOLDIERTYPE const& s)
{
	if (SelectsTankAsGunner(s)) return true;
	if (HasHelicopterRole(s)) return pVehicleList[s.iVehicleId].pPassengers[HELICOPTER_PILOT] != &s;
	if (!HasHummerRole(s)) return false;
	return pVehicleList[s.iVehicleId].pPassengers[HUMMER_GUNNER] == &s;
}


bool CanShootFromVehicle(SOLDIERTYPE const& s)
{
	return IsSelectablePassenger(s) && !IsTankVehicleType(pVehicleList[s.iVehicleId].ubVehicleType);
}


void CrouchShootingPassenger(SOLDIERTYPE& s)
{
	if (!IsSelectablePassenger(s) || guiCurrentScreen != GAME_SCREEN || !s.bInSector) return;
	if (gAnimControl[s.usAnimState].ubEndHeight == ANIM_CROUCH) return;
	EVENT_InitNewSoldierAnim(&s, CROUCHING, 0, TRUE);
}


bool IsHelicopterSoldier(SOLDIERTYPE const& s)
{
	// by the vehicle's type, so it holds for the crashed helicopter's soldier,
	// left on the team list until removed, too (iHelicopterVehicleId is -1 then)
	if (!(s.uiStatusFlags & SOLDIER_VEHICLE)) return false;
	if (s.bVehicleID < 0 || s.bVehicleID >= static_cast<INT32>(pVehicleList.size())) return false;
	VEHICLETYPE const& v = pVehicleList[s.bVehicleID];
	return v.fValid && v.ubVehicleType == HELICOPTER;
}


SOLDIERTYPE* GetHelicopterSoldier()
{
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (IsHelicopterSoldier(*s)) return s;
	}
	return nullptr;
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

// docs/mh-47e-chinook-pipeline-plan.md, "Everyone out"
TEST(Vehicles, PassengersLeaveBeforeTheCrew)
{
	SOLDIERTYPE people[6]{};
	using List = std::vector<SOLDIERTYPE*>;
	// a crew of two, four passengers' seats, one of them empty
	SOLDIERTYPE* seats[6] = { &people[0], &people[1], &people[2], NULL, &people[4], NULL };
	EXPECT_EQ(PassengersElseCrew(seats, 2, 6), (List{ &people[2], &people[4] }));
	// the crew once they are out
	seats[2] = seats[4] = NULL;
	EXPECT_EQ(PassengersElseCrew(seats, 2, 6), (List{ &people[0], &people[1] }));
	// somebody got in meanwhile: the passenger again
	seats[5] = &people[5];
	EXPECT_EQ(PassengersElseCrew(seats, 2, 6), (List{ &people[5] }));
	// a crew's seat is empty, and nobody at all
	seats[0] = seats[5] = NULL;
	EXPECT_EQ(PassengersElseCrew(seats, 2, 6), (List{ &people[1] }));
	seats[1] = NULL;
	EXPECT_TRUE(PassengersElseCrew(seats, 2, 6).empty());
	// all seats are the crew's, and none is
	seats[0] = &people[0];
	seats[3] = &people[3];
	EXPECT_EQ(PassengersElseCrew(seats, 6, 6), (List{ &people[0], &people[3] }));
	EXPECT_EQ(PassengersElseCrew(seats, 0, 6), (List{ &people[0], &people[3] }));
}

TEST(Vehicles, FreeVehicleSlot)
{
	auto const vehicle = [](UINT8 const type) {
		VEHICLETYPE v{};
		v.fValid        = TRUE;
		v.ubVehicleType = type;
		return v;
	};

	std::vector<VEHICLETYPE> list;
	EXPECT_EQ(FreeVehicleSlot(list, JEEP_CAR), 0);

	// the last place waits for the helicopter
	list.assign(MAX_VEHICLES - 1, vehicle(TANK_CAR));
	EXPECT_EQ(FreeVehicleSlot(list, JEEP_CAR), -1);
	EXPECT_EQ(FreeVehicleSlot(list, HELICOPTER), MAX_VEHICLES - 1);

	// a removed vehicle's entry is used again
	list[7].fValid = FALSE;
	list[9].fValid = FALSE;
	EXPECT_EQ(FreeVehicleSlot(list, JEEP_CAR), 7);

	// with the helicopter on the list every place may be taken, no more
	list.assign(MAX_VEHICLES - 1, vehicle(TANK_CAR));
	list[3] = vehicle(HELICOPTER);
	EXPECT_EQ(FreeVehicleSlot(list, JEEP_CAR), MAX_VEHICLES - 1);
	list.push_back(vehicle(JEEP_CAR));
	EXPECT_EQ(FreeVehicleSlot(list, JEEP_CAR), -1);
	EXPECT_EQ(FreeVehicleSlot(list, HELICOPTER), -1);
}

TEST(Vehicles, TurnsToTheSideWithRoom)
{
	auto const all_but = [](int const blocked) { return [blocked](UINT8 const d) { return d != blocked; }; };
	EXPECT_EQ(VehicleTurnSide(5, 3, -1, all_but(-1)), -1);
	EXPECT_EQ(VehicleTurnSide(5, 3, -1, all_but(4)), 1);  // over 6, 7, 0, 1 and 2
	EXPECT_EQ(VehicleTurnSide(5, 3, -1, all_but(7)), -1);
	EXPECT_EQ(VehicleTurnSide(7, 1, 1, all_but(0)), -1);
	EXPECT_EQ(VehicleTurnSide(5, 3, -1, all_but(3)), -1); // nowhere: as before
	EXPECT_EQ(VehicleTurnSide(2, 2, 1, all_but(-1)), 1);
	EXPECT_EQ(VehicleTurnSide(2, 4, 0, all_but(3)), 0);
}
#endif
