#include "Vehicle_Particles.h"

#include "ContentManager.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "GamePolicy.h"
#include "Aeroplane_Landing.h"
#include "Animation_Control.h"
#include "Animation_Data.h"
#include "ExplosionAnimationModel.h"
#include "Helicopter.h"
#include "Helicopter_Rockets.h"
#include "Isometric_Utils.h"
#include "Lighting.h"
#include "LOS.h"
#include "Logger.h"
#include "Message.h"
#include "OppList.h"
#include "Overhead.h"
#include "Overhead_Types.h"
#include "Random.h"
#include "Soldier_Control.h"
#include "Sound_Control.h"
#include "Tile_Animation.h"
#include "TileDef.h"
#include "Tile_Cache.h"
#include "Timer_Control.h"
#include "VehicleModel.h"
#include "Vehicles.h"
#include "VObject.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <map>
#include <vector>


char const* VehicleParticleName(VehicleParticle const kind)
{
	switch (kind)
	{
		case VehicleParticle::DIESEL:       return "diesel";
		case VehicleParticle::TURBINE:      return "turbine";
		case VehicleParticle::DUST:         return "dust";
		case VehicleParticle::SHOT_DUST:    return "shot_dust";
		case VehicleParticle::MUZZLE_SMOKE: return "muzzle_smoke";
		case VehicleParticle::ROCKET_TRAIL: return "rocket_trail";
		case VehicleParticle::ROCKET_LAUNCH: return "rocket_launch";
		case VehicleParticle::WRECK_SMOKE:  return "wreck_smoke";
		case VehicleParticle::JET_BLAST:    return "jet_blast";
		default:                            return "";
	}
}


char const* VehicleParticleFile(VehicleParticle const kind)
{
	switch (kind)
	{
		case VehicleParticle::DIESEL:       return "tilecache/vp_diesel.png";
		case VehicleParticle::TURBINE:      return "tilecache/vp_turbine.png";
		case VehicleParticle::DUST:         return "tilecache/vp_dust.png";
		case VehicleParticle::SHOT_DUST:    return "tilecache/vp_shot_dust.png";
		case VehicleParticle::MUZZLE_SMOKE: return "tilecache/vp_muzzle_smoke.png";
		case VehicleParticle::ROCKET_TRAIL: return "tilecache/vp_rocket_trail.png";
		case VehicleParticle::ROCKET_LAUNCH: return "tilecache/vp_rocket_launch.png";
		case VehicleParticle::WRECK_SMOKE:  return "tilecache/vp_wreck_smoke.png";
		case VehicleParticle::JET_BLAST:    return "tilecache/vp_jet_blast.png";
		default:                            return NULL;
	}
}


UINT16 VehicleParticleSpeed(VehicleParticle const kind)
{
	auto const& speed = gamepolicy(vehicle_particles_speed);
	size_t const i = static_cast<size_t>(kind);
	return i < speed.size() ? speed[i] : 100;
}


UINT32 SpawnVehicleParticle(VehicleParticle const kind, INT16 const world_x, INT16 const world_y, INT16 const height,
	bool const over, ANITILE** const made)
{
	if (made) *made = NULL;
	char const* const file = VehicleParticleFile(kind);
	if (!file || world_x < 0 || world_y < 0) return 0;
	GridNo const grid = MAPROWCOLTOPOS(world_y / CELL_Y_SIZE, world_x / CELL_X_SIZE);
	if (grid == NOWHERE || !GridNoOnVisibleWorldTile(grid)) return 0;

	ANITILE_PARAMS p{};
	p.uiFlags     = ANITILE_FORWARD | ANITILE_LIT;
	p.ubLevelID   = over ? ANI_TOPMOST_LEVEL : ANI_STRUCT_LEVEL;
	p.sDelay      = 80; // frames without a duration in the PNG
	p.sGridNo     = grid;
	p.sX          = world_x;
	p.sY          = world_y;
	p.sZ          = height;
	p.zCachedFile = file;
	ANITILE* a;
	try
	{
		a = CreateAnimationTile(&p);
	}
	catch (std::exception const& e)
	{
		SLOGW("vehicle particle {}: {}", file, e.what());
		return 0;
	}
	// drawn every frame over the restored background, as a moving thing: not
	// into the static world (a full render would leave its frame there for
	// good, a trail of puffs after the vehicle stops)
	a->pLevelNode->uiFlags |= LEVELNODE_DYNAMIC;
	// its pace (game.json vehicle_particles "animation_speed")
	a->usSpeed = VehicleParticleSpeed(kind);
	// its life: the frames' durations
	UINT32 life = 0;
	SGPVObject const* const vo = a->sCachedTileID >= 0 ? gpTileCache[a->sCachedTileID].pImagery->vo : NULL;
	for (UINT16 i = 0; i != a->usNumFrames; ++i)
	{
		life += AniTileDelayAtSpeed(vo ? vo->FrameDurationOr(i, UINT32(p.sDelay)) : UINT32(p.sDelay), a->usSpeed);
	}
	if (made) *made = a;
	return std::max<UINT32>(life, 1);
}


void VehiclePointPlace(VehiclePoint const& pt, UINT8 const hires_direction, double const units_per_metre,
	double& dx, double& dy, INT16& height)
{
	// forward (sin a, -cos a): north is -y; right (cos a, sin a)
	double const a  = (hires_direction % 32) * (2 * 3.14159265358979323846 / 32);
	double const fx = std::sin(a);
	double const fy = -std::cos(a);
	dx = (pt.forward * fx - pt.right * fy) * units_per_metre;
	dy = (pt.forward * fy + pt.right * fx) * units_per_metre;
	// one metre up is 24.5 pixels at one tile a metre (the render camera's
	// 60 degrees: 40 / sqrt 2 x sin 60)
	height = INT16(std::lround(pt.up * units_per_metre / 10 * 24.4949));
}


bool CrewSightPoint(SOLDIERTYPE const& s, GridNo& grid_no, FLOAT& z)
{
	if (!(s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER))) return false;
	if (s.iVehicleId < 0 || s.iVehicleId >= static_cast<INT32>(pVehicleList.size())) return false;
	VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
	if (!v.fValid || v.ubVehicleType == HELICOPTER) return false;
	VehicleEffects const& fx = GCM->getVehicle(v.ubVehicleType)->effects;
	if (!fx.has_sight_point) return false;
	SOLDIERTYPE const& vs = GetSoldierStructureForVehicle(v);
	if (vs.sGridNo == NOWHERE || vs.bLevel != 0) return false;
	// a Hummer's point is its roof turret's: only for its Gunner
	// (docs/tank-sight-plan.md, section 6)
	if (IsHummerVehicleType(v.ubVehicleType) &&
		!(HasVehicleTurret(vs) && v.pPassengers[HUMMER_GUNNER] == &s)) return false;
	double dx, dy;
	INT16 height;
	VehiclePointPlace(fx.sight_point, VehicleHullDirection(vs), fx.units_per_metre, dx, dy, height);
	INT32 const x = INT32(std::lround(vs.dXPos + dx + fx.shift_x));
	INT32 const y = INT32(std::lround(vs.dYPos + dy + fx.shift_y));
	if (x < 0 || y < 0) return false;
	GridNo const grid = MAPROWCOLTOPOS(y / CELL_Y_SIZE, x / CELL_X_SIZE);
	if (grid == NOWHERE) return false;
	grid_no = GridNo(grid);
	// one metre = 100 height units (a standing man's eyes: 175)
	z = FLOAT(fx.sight_point.up * 100) + CONVERT_PIXELS_TO_HEIGHTUNITS(gpWorldLevelData[grid_no].sHeight) +
		HelicopterHeightUnits(vs);
	return true;
}


GridNo SightGridNo(SOLDIERTYPE const& s)
{
	GridNo grid_no;
	FLOAT  z;
	return CrewSightPoint(s, grid_no, z) ? grid_no : s.sGridNo;
}


INT8 CrewLookDirection(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER))) return -1;
	if (s.iVehicleId < 0 || s.iVehicleId >= static_cast<INT32>(pVehicleList.size())) return -1;
	VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
	if (!v.fValid) return -1;
	bool hull;
	if (IsTankVehicle(v))
	{
		if (&s == GetTankCrewMember(v, TANK_COMMANDER)) return DIRECTION_IRRELEVANT;
		hull = &s == GetTankCrewMember(v, TANK_DRIVER);
	}
	else if (IsHummerVehicleType(v.ubVehicleType))
	{
		// the Hummers (docs/tank-sight-plan.md, section 6): the Driver the
		// hull's way, the Gunner the roof turret's; the others their own
		if (v.pPassengers[HUMMER_DRIVER] == &s) hull = true;
		else if (v.pPassengers[HUMMER_GUNNER] == &s) hull = false;
		else return -1;
	}
	else if (IsModelHelicopter(v))
	{
		// the Pilot the hull's way, the Gunner the gun's (G5; without one the hull's too);
		// with a gun on each side their gunners each his own's
		if (!HasHelicopterRole(s)) return -1;
		SOLDIERTYPE const& heli = GetSoldierStructureForVehicle(v);
		INT32 const seat = INT32(std::find(v.pPassengers, v.pPassengers + HelicopterCrewSeats(v), &s) - v.pPassengers);
		INT32 const gun  = HasOwnTurretDirection(heli) ? HelicopterGunDirectionOf(heli, seat) : -1;
		return INT8(((gun >= 0 ? gun : VehicleHullDirection(heli)) + 2) / 4 % 8);
	}
	else
	{
		return -1;
	}
	SOLDIERTYPE const& vs = GetSoldierStructureForVehicle(v);
	if (!hull && !HasOwnTurretDirection(vs)) hull = true;
	UINT8 const d32 = hull ? VehicleHullDirection(vs) : vs.ubTurretDirection % 32;
	return INT8((d32 + 2) / 4 % 8);
}


UINT8 CrewNightSight(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER))) return 0;
	if (IsTankCrewMember(s))
	{
		VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
		if (&s != GetTankCrewMember(v, TANK_COMMANDER) && &s != GetTankCrewMember(v, TANK_GUNNER)) return 0;
	}
	// (a helicopter's crew all have theirs)
	else if (!HasHelicopterRole(s)) return 0;
	return GCM->getVehicle(pVehicleList[s.iVehicleId].ubVehicleType)->effects.night_sight;
}


// the crew's last look directions, by the vehicle's soldier and the role
static INT8 g_crew_look[TOTAL_SOLDIERS][NUM_TANK_ROLES];
static bool g_crew_look_set[TOTAL_SOLDIERS][NUM_TANK_ROLES];


void UpdateCrewLookDirections(SOLDIERTYPE const& vs)
{
	if (!(vs.uiStatusFlags & SOLDIER_VEHICLE) || vs.bTeam != OUR_TEAM || vs.bLife <= 0 || vs.sGridNo == NOWHERE) return;
	if (gTacticalStatus.uiFlags & LOADING_SAVED_GAME) return;
	VEHICLETYPE const& v = GetVehicle(vs.bVehicleID);
	INT32 roles;
	if (IsTankVehicle(v)) roles = NUM_TANK_ROLES;
	else if (IsHummerVehicleType(v.ubVehicleType)) roles = NUM_HUMMER_ROLES;
	else if (IsModelHelicopter(v)) roles = std::min<INT32>(HelicopterCrewSeats(v), NUM_TANK_ROLES);
	else return;
	roles = std::min<INT32>(roles, GetVehicleSeats(v));
	for (INT32 role = 0; role != roles; ++role)
	{
		SOLDIERTYPE* const c = v.pPassengers[role];
		if (!c) continue;
		INT8 const d = CrewLookDirection(*c);
		if (g_crew_look_set[vs.ubID][role] && g_crew_look[vs.ubID][role] == d) continue;
		g_crew_look[vs.ubID][role]     = d;
		g_crew_look_set[vs.ubID][role] = true;
		if (c->bLife >= OKLIFE && c->bInSector) HandleSight(*c, SIGHT_LOOK | SIGHT_RADIO);
	}
}


UINT8 VehicleDustPercent(UINT8 const terrain)
{
	auto const& dust = gamepolicy(vehicle_particles_dust);
	return terrain < dust.size() ? dust[terrain] : 0;
}


bool VehicleMovesBackwards(UINT8 const hires_direction, double const dx, double const dy)
{
	double const a = (hires_direction % 32) * (2 * 3.14159265358979323846 / 32);
	return dx * std::sin(a) - dy * std::cos(a) < 0;
}


namespace {

// a cannon shot's light: on until its clock
struct ShotLight
{
	LIGHT_SPRITE* light;
	UINT32        end;
};
std::vector<ShotLight> g_shot_lights;
constexpr UINT32 SHOT_LIGHT_MS = 150;

struct VehicleParticleState
{
	float  x = 0, y = 0;
	UINT8  direction = 0;
	bool   seen = false;
	UINT32 last_move = 0;    // the clock when it last drove or turned
	UINT32 next_exhaust = 0; // the clock of the next exhaust puff
	UINT32 next_dust = 0;    // the clock of the next track dust
	std::vector<UINT32> ends; // the clocks its live particles end
};

std::map<UINT16, VehicleParticleState> g_vehicle_particles;
std::vector<UINT32> g_all_particle_ends;

// the exhaust's and the tracks' pace and puffs: game.json vehicle_particles
// "exhaust_puffs", "track_puffs" (a vehicle standing start_after_ms starts
// off with a burst of start_puffs)

// the next puff's clock: every_ms on average, +-20 %
UINT32 NextPuffClock(UINT32 const now, UINT32 const every_ms)
{
	return now + every_ms * 4 / 5 + Random(every_ms * 2 / 5 + 1);
}

// a point scattered by up to spread metres forward/back and to the sides
VehiclePoint Scattered(VehiclePoint const& pt, double const spread)
{
	if (spread <= 0) return pt;
	auto const off = [spread]() { return (double(Random(201)) - 100) / 100 * spread; };
	return VehiclePoint{ pt.forward + off(), pt.right + off(), pt.up };
}

void DropEnded(std::vector<UINT32>& ends, UINT32 const now)
{
	ends.erase(std::remove_if(ends.begin(), ends.end(), [now](UINT32 const e) { return INT32(e - now) <= 0; }), ends.end());
}

// one puff at a point of the vehicle, within the caps; dust only by the
// chance its terrain gives (game.json vehicle_particles "dust")
// (a shot's particles at the turret's direction and above the vehicle's cap)
void Puff(SOLDIERTYPE const& s, VehicleParticleState& st, VehicleParticle const kind, VehiclePoint const& pt,
	double const units_per_metre, UINT32 const now, UINT8 const direction, bool const shot = false)
{
	if (!shot && st.ends.size() >= gamepolicy(vehicle_particles_max_per_vehicle)) return;
	if (g_all_particle_ends.size() >= gamepolicy(vehicle_particles_max_total)) return;
	double dx, dy;
	INT16 height;
	VehiclePointPlace(pt, direction, units_per_metre, dx, dy, height);
	// (a helicopter's own in the air; dust is always the ground's)
	if (kind != VehicleParticle::DUST && kind != VehicleParticle::SHOT_DUST) height = INT16(height + s.sHeightAdjustment);
	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	dx += fx.shift_x;
	dy += fx.shift_y;
	INT16 const x = INT16(std::lround(s.dXPos + dx)) + INT16(Random(5)) - 2;
	INT16 const y = INT16(std::lround(s.dYPos + dy)) + INT16(Random(5)) - 2;
	if (kind == VehicleParticle::DUST || kind == VehicleParticle::SHOT_DUST)
	{
		if (x < 0 || y < 0) return;
		GridNo const grid = MAPROWCOLTOPOS(y / CELL_Y_SIZE, x / CELL_X_SIZE);
		if (grid == NOWHERE) return;
		if (Random(100) >= VehicleDustPercent(GetTerrainType(grid))) return;
	}
	UINT32 const life = SpawnVehicleParticle(kind, x, y, height);
	if (life == 0) return;
	st.ends.push_back(now + life);
	g_all_particle_ends.push_back(now + life);
}

// a helicopter's engines and rotor (docs/ah-64d-apache-pipeline-plan.md, G3): the
// haze from its exhausts as long as the engines run, standing or in the air; the
// main rotor blows the dust up in a ring round it, less the higher it is
void HelicopterParticles(SOLDIERTYPE const& s, VehicleParticleState& st, HelicopterLook const& look, UINT32 const now, UINT8 const hull)
{
	// not seen: no particles
	if (s.bVisible != 1 && !(gTacticalStatus.uiFlags & SHOW_ALL_MERCS)) return;
	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	GamePolicy::VehicleDrivePuffs const& p = gamepolicy(vehicle_particles_drive);

	if (s.helicopter.order != HELI_ENGINES_OFF && !HelicopterIsFalling(s) && fx.exhaust != VehicleExhaust::NONE &&
		gamepolicy(vehicle_particles_exhaust) && INT32(now - st.next_exhaust) >= 0)
	{
		VehicleParticle const kind = fx.exhaust == VehicleExhaust::TURBINE ? VehicleParticle::TURBINE : VehicleParticle::DIESEL;
		for (VehiclePoint const& pt : fx.exhaust_points)
		{
			Puff(s, st, kind, Scattered(pt, p.exhaust_spread), fx.units_per_metre, now, hull);
		}
		st.next_exhaust = NextPuffClock(now, kind == VehicleParticle::TURBINE ? p.turbine_every_ms : p.diesel_every_ms);
	}

	double const share = HelicopterRotorShareOf(s);
	if (look.rotor_radius <= 0 || share < 0.5 || !gamepolicy(vehicle_particles_track_dust) || INT32(now - st.next_dust) < 0) return;
	// all of it on the ground, less with the height, none from four storeys on
	double const low = 1 - s.helicopter.height / (4 * HelicopterClearHeight(look));
	if (Random(1000) < share * low * 1000)
	{
		double const angle    = Random(3600) * (2 * 3.14159265358979323846 / 3600);
		double const distance = look.rotor_radius * (0.6 + Random(61) / 100.0);
		// (of two rotors under either)
		VehiclePoint const& hub = look.has_rear_rotor && Random(2) ? look.rear_hub : look.hub;
		VehiclePoint const pt{ hub.forward + std::cos(angle) * distance, hub.right + std::sin(angle) * distance, 0 };
		Puff(s, st, VehicleParticle::DUST, pt, fx.units_per_metre, now, hull);
	}
	st.next_dust = NextPuffClock(now, std::max<UINT32>(p.dust_every_ms / 2, 1));
}

}


UINT8 TwoAxisHullDirection(UINT8 const axis)
{
	// the hulls' fronts in the original pictures (docs/classic-tank-effects-plan.md
	// 1.2): TNK2_ROT north, TANK_ROT west
	return axis == TANK_HULL_EW ? 24 : 0;
}


UINT8 VehicleHullDirection(SOLDIERTYPE const& s)
{
	if (IsTwoAxisTank(s)) return TwoAxisHullDirection(s.ubHullAxis);
	return s.ubHiResDirection % 32;
}


void UpdateVehicleParticles(SOLDIERTYPE& s)
{
	if (!(s.uiStatusFlags & SOLDIER_VEHICLE) || s.bLife <= 0 || s.sGridNo == NOWHERE || s.bLevel != 0) return;
	if (AeroplaneIsNotThereYet(s)) return;
	UINT8 const hull = VehicleHullDirection(s); // the classic tank: not its turret
	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	// (a helicopter's exhaust is not its driving's: HelicopterParticles)
	HelicopterLook const* const helicopter = HelicopterLookOf(s);
	bool const exhaust = !helicopter && fx.exhaust != VehicleExhaust::NONE && !fx.exhaust_points.empty() && gamepolicy(vehicle_particles_exhaust);
	bool const dust    = !fx.track_points.empty() && gamepolicy(vehicle_particles_track_dust);
	if (!exhaust && !dust && !helicopter) return;

	UINT32 const now = GetJA2Clock();
	VehicleParticleState& st = g_vehicle_particles[UINT16(s.ubID)];
	DropEnded(st.ends, now);
	DropEnded(g_all_particle_ends, now);
	if (!st.seen || INT32(now - st.last_move) < 0) // new, or a clock from before a load
	{
		st = VehicleParticleState{};
		st.seen = true;
		st.x = s.dXPos;
		st.y = s.dYPos;
		st.direction = hull;
		st.last_move = now - gamepolicy(vehicle_particles_drive).start_after_ms;
	}
	double const move_x = s.dXPos - st.x;
	double const move_y = s.dYPos - st.y;
	bool const moved = std::fabs(move_x) > 0.01 || std::fabs(move_y) > 0.01 || hull != st.direction;
	st.x = s.dXPos;
	st.y = s.dYPos;
	st.direction = hull;
	if (helicopter) HelicopterParticles(s, st, *helicopter, now, hull);
	// (in the air its wheels blow up no dust)
	if (!moved || !HelicopterOnGround(s)) return;
	// not seen: no particles (they would show where the vehicle is)
	if (s.bVisible != 1 && !(gTacticalStatus.uiFlags & SHOW_ALL_MERCS)) { st.last_move = now; return; }

	GamePolicy::VehicleDrivePuffs const& p = gamepolicy(vehicle_particles_drive);
	bool const start_off = now - st.last_move >= p.start_after_ms;
	if (exhaust)
	{
		VehicleParticle const kind = fx.exhaust == VehicleExhaust::TURBINE ? VehicleParticle::TURBINE : VehicleParticle::DIESEL;
		UINT32 const every = kind == VehicleParticle::TURBINE ? p.turbine_every_ms : p.diesel_every_ms;
		if (start_off || INT32(now - st.next_exhaust) >= 0)
		{
			UINT8 const n = start_off ? p.start_puffs : p.exhaust_puffs;
			for (UINT8 i = 0; i != n; ++i)
			{
				for (VehiclePoint const& pt : fx.exhaust_points)
				{
					Puff(s, st, kind, Scattered(pt, p.exhaust_spread), fx.units_per_metre, now, hull);
				}
			}
			st.next_exhaust = start_off ? now + every : NextPuffClock(now, every);
		}
	}
	if (dust && (start_off || INT32(now - st.next_dust) >= 0))
	{
		// behind the tracks: their rear ends forward, their front ends backwards
		bool const back = VehicleMovesBackwards(hull, move_x, move_y) && !fx.track_front_points.empty();
		for (UINT8 i = 0; i != p.dust_puffs; ++i)
		{
			for (VehiclePoint const& pt : back ? fx.track_front_points : fx.track_points)
			{
				Puff(s, st, VehicleParticle::DUST, Scattered(pt, p.dust_spread), fx.units_per_metre, now, hull);
			}
		}
		st.next_dust = NextPuffClock(now, p.dust_every_ms);
	}
	st.last_move = now;
}


namespace {
// the running gear's place along one track link (metres, 0 ... the link)
struct VehicleTrackState
{
	float  x = 0, y = 0;
	UINT8  direction = 0;
	bool   seen = false;
	double along = 0;
};
std::map<UINT16, VehicleTrackState> g_vehicle_tracks;
}


double VehicleTrackAdvance(double const along, double const metres, double const link)
{
	double const a = std::fmod(along + metres, link);
	return a < 0 ? a + link : a;
}


UINT8 VehicleTrackPhaseOf(double const along, double const link, UINT16 const phases)
{
	if (phases == 0 || link <= 0) return 0;
	UINT32 const p = UINT32(along / link * phases);
	return UINT8(std::min<UINT32>(p, phases - 1u));
}


void UpdateVehicleTrack(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & SOLDIER_VEHICLE) || s.bLife <= 0 || s.sGridNo == NOWHERE) return;
	UINT8 const hull = VehicleHullDirection(s); // the classic tank: not its turret
	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	VehicleTrackState& t = g_vehicle_tracks[UINT16(s.ubID)];
	if (!t.seen)
	{
		t = VehicleTrackState{};
		t.seen = true;
		t.x = s.dXPos;
		t.y = s.dYPos;
		t.direction = hull;
		return;
	}
	double const dx = s.dXPos - t.x;
	double const dy = s.dYPos - t.y;
	UINT8 const turned = UINT8(std::abs(INT32(hull % 32) - INT32(t.direction % 32)));
	t.x = s.dXPos;
	t.y = s.dYPos;
	t.direction = hull;
	double const moved = std::hypot(dx, dy);
	if (moved > 50) return; // put elsewhere, not driven
	if (!HelicopterOnGround(s)) return; // (its wheels hang in the air)
	// driving: the distance, backwards against; turning in place: the
	// tracks' arc (half their distance apart x the angle)
	double metres = moved / fx.units_per_metre;
	if (VehicleMovesBackwards(hull, dx, dy)) metres = -metres;
	if (turned != 0)
	{
		double half = 1.3;
		for (VehiclePoint const& pt : fx.track_points) half = std::max(half, std::fabs(pt.right));
		metres += half * std::min<UINT8>(turned, UINT8(32 - turned)) * (2 * 3.14159265358979323846 / 32);
	}
	t.along = VehicleTrackAdvance(t.along, metres, fx.track_link);
}


void RestVehicleTrack(SOLDIERTYPE const& s)
{
	VehicleTrackState t;
	t.seen      = true;
	t.x         = s.dXPos;
	t.y         = s.dYPos;
	t.direction = VehicleHullDirection(s);
	g_vehicle_tracks[UINT16(s.ubID)] = t;
}


UINT8 VehicleTrackPhase(SOLDIERTYPE const& s, UINT16 const phases)
{
	auto const it = g_vehicle_tracks.find(UINT16(s.ubID));
	if (it == g_vehicle_tracks.end() || !(s.uiStatusFlags & SOLDIER_VEHICLE)) return 0;
	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	return VehicleTrackPhaseOf(it->second.along, fx.track_link, phases);
}


namespace {
struct VehicleSteerState
{
	UINT8  angle = 0;
	UINT32 last  = 0; // the clock of its last position
};
std::map<UINT16, VehicleSteerState> g_vehicle_steer;
}


INT8 VehicleSteerTurn(INT8 const hull_turn, UINT8 const* const path, UINT8 const index, UINT8 const size,
	UINT8 const ahead, bool const reverse)
{
	// in eighths of a circle; the turn being made counts whole until it is done
	INT32 sum = (std::abs(INT32(hull_turn)) + 3) / 4;
	if (hull_turn < 0) sum = -sum;
	for (INT32 i = index + 1; i <= index + ahead && i < size; ++i)
	{
		INT32 const d = (path[i] - path[i - 1] + 8) % 8;
		sum += d > 4 ? d - 8 : d;
	}
	if (reverse) sum = -sum;
	return INT8(sum > 0 ? 1 : sum < 0 ? -1 : 0);
}


UINT8 VehicleSteerStep(UINT8 const angle, INT8 const turn, UINT8 const angles)
{
	UINT8 const middle = angles / 2;
	UINT8 const target = UINT8(middle + turn * middle);
	return UINT8(angle < target ? angle + 1 : angle > target ? angle - 1 : angle);
}


bool VehicleSteerFrame(UINT16 const direction, UINT8 const angle, UINT8 const angles, UINT8 const phase,
	UINT16 const frames_per_dir, UINT32& frame)
{
	if (angles == 0 || angle >= angles || frames_per_dir == 0 || frames_per_dir % angles != 0) return false;
	UINT32 const phases = frames_per_dir / angles;
	if (phase >= phases) return false;
	frame = UINT32(direction) * frames_per_dir + angle * phases + phase;
	return true;
}


void UpdateVehicleSteering(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & SOLDIER_VEHICLE) || s.bLife <= 0 || s.sGridNo == NOWHERE) return;
	VehicleSteer const& steer = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects.steer;
	if (steer.angles == 0) return;

	UINT32 const now = GetJA2Clock();
	auto const [it, fresh] = g_vehicle_steer.try_emplace(UINT16(s.ubID));
	VehicleSteerState& st = it->second;
	if (fresh)
	{
		st.angle = steer.angles / 2;
		st.last  = now;
	}

	// the turn being made (half a circle: the way it turns)
	INT32 turn = (s.bDesiredDirection * 4 - s.ubHiResDirection % 32 + 32) % 32;
	if (turn > 16 || (turn == 16 && s.bTurningIncrement < 0)) turn -= 32;
	// the path counts only while it drives
	bool const drives = gAnimControl[s.usAnimState].uiFlags & ANIM_MOVING && !s.fNoAPToFinishMove;
	UINT8 const size = drives ? std::min<UINT8>(s.ubPathDataSize, MAX_PATH_LIST_SIZE) : 0;
	INT8 const way = VehicleSteerTurn(INT8(turn), s.ubPathingData, s.ubPathIndex, size, steer.ahead, s.bReverse);

	// (turn-based the hull moves twice as fast)
	UINT32 const ms = std::max<UINT32>(1, gTacticalStatus.uiFlags & INCOMBAT ? steer.step_ms / 2 : steer.step_ms);
	while (now - st.last >= ms)
	{
		UINT8 const next = VehicleSteerStep(st.angle, way, steer.angles);
		if (next == st.angle)
		{
			// there: the next change starts a full step later at most
			st.last = now - ms;
			break;
		}
		st.angle = next;
		st.last += ms;
	}
}


UINT8 VehicleSteerAngle(SOLDIERTYPE const& s, UINT8& angles)
{
	angles = 0;
	if (!(s.uiStatusFlags & SOLDIER_VEHICLE)) return 0;
	angles = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects.steer.angles;
	auto const it = g_vehicle_steer.find(UINT16(s.ubID));
	return it != g_vehicle_steer.end() && it->second.angle < angles ? it->second.angle : UINT8(angles / 2);
}


namespace {
// a vehicle's headlights' cone burning in the dark (switched on: its
// VEHICLETYPE fHeadlights, saved)
struct VehicleLightState
{
	LIGHT_SPRITE* light = nullptr;
	UINT8         direction = 0; // the cone's, 16 steps
};
std::map<UINT16, VehicleLightState> g_vehicle_lights;

void PutOut(VehicleLightState& l)
{
	if (l.light) LightSpriteDestroy(l.light);
	l.light = nullptr;
}
}


bool VehicleHasHeadlights(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & SOLDIER_VEHICLE) || !IsOnOurTeam(s)) return false;
	return !GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects.lamp_points.empty();
}


bool VehicleHeadlightsOn(SOLDIERTYPE const& s)
{
	return VehicleHasHeadlights(s) && GetVehicle(s.bVehicleID).fHeadlights;
}


bool VehicleHeadlightsBurning(SOLDIERTYPE const& s)
{
	auto const it = g_vehicle_lights.find(UINT16(s.ubID));
	return it != g_vehicle_lights.end() && it->second.light != nullptr;
}


bool ToggleVehicleHeadlights(SOLDIERTYPE const& s)
{
	if (!VehicleHasHeadlights(s)) return false;
	VEHICLETYPE& v = GetVehicle(s.bVehicleID);
	v.fHeadlights = !v.fHeadlights;
	if (!v.fHeadlights)
	{
		auto const it = g_vehicle_lights.find(UINT16(s.ubID));
		if (it != g_vehicle_lights.end()) PutOut(it->second);
	}
	return v.fHeadlights;
}


UINT8 VehicleHeadlightDirection(UINT8 const hires_direction)
{
	return UINT8(((hires_direction % 32) + 1) / 2 % 16);
}


void UpdateVehicleHeadlights(SOLDIERTYPE const& s)
{
	bool const on = VehicleHeadlightsOn(s) && !AeroplaneIsNotThereYet(s);
	auto it = g_vehicle_lights.find(UINT16(s.ubID));
	if (it == g_vehicle_lights.end())
	{
		if (!on) return;
		it = g_vehicle_lights.emplace(UINT16(s.ubID), VehicleLightState{}).first;
	}
	VehicleLightState& l = it->second;
	bool const burning = on && gamepolicy(vehicle_headlights) &&
		s.bLife > 0 && s.sGridNo != NOWHERE && s.bLevel == 0 &&
		ubAmbientLightLevel >= MIN_AMB_LEVEL_FOR_MERC_LIGHTS;
	if (!burning) { PutOut(l); return; }

	UINT8 const hull = VehicleHullDirection(s); // the classic tank: not its turret
	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	// the cone's origin: the lamps' middle on the ground
	VehiclePoint mid{ 0, 0, 0 };
	for (VehiclePoint const& pt : fx.lamp_points)
	{
		mid.forward += pt.forward / fx.lamp_points.size();
		mid.right   += pt.right   / fx.lamp_points.size();
	}
	double dx, dy;
	INT16 height;
	VehiclePointPlace(mid, hull, fx.units_per_metre, dx, dy, height);
	dx += fx.shift_x;
	dy += fx.shift_y;
	INT32 const x = INT32(std::lround(s.dXPos + dx));
	INT32 const y = INT32(std::lround(s.dYPos + dy));
	if (x < 0 || y < 0) { PutOut(l); return; }

	UINT8 const direction = VehicleHeadlightDirection(hull);
	if (l.light && l.direction != direction) PutOut(l);
	if (!l.light)
	{
		l.light = LightSpriteCreateCone(direction, gamepolicy(vehicle_headlights_length),
			gamepolicy(vehicle_headlights_half_angle));
		if (!l.light) return;
		l.direction = direction;
		LightSpritePower(l.light, TRUE);
	}
	LightSpritePosition(l.light, INT16(x / CELL_X_SIZE), INT16(y / CELL_Y_SIZE));
}


// a random angle within +-max_degrees of the gun's line, in radians
static double ShotDustAngle(UINT8 const max_degrees)
{
	double const deg = double(Random(UINT32(max_degrees) * 2 + 1)) - max_degrees;
	return deg * 3.14159265358979323846 / 180;
}


VehiclePoint TurretOffsetPoint(INT16 const offset_x, INT16 const offset_y, UINT8 const hires_direction, double const units_per_metre)
{
	// screen x = 2 (x - y), screen y = x + y
	double const x = (offset_x / 2.0 + offset_y) / 2;
	double const y = (offset_y - offset_x / 2.0) / 2;
	// forward (sin a, -cos a), right (cos a, sin a), as VehiclePointPlace()
	double const a = (hires_direction % 32) * (2 * 3.14159265358979323846 / 32);
	return VehiclePoint{ (x * std::sin(a) - y * std::cos(a)) / units_per_metre,
		(x * std::cos(a) + y * std::sin(a)) / units_per_metre, 0 };
}


UINT8 ShotDustPuffs(UINT8 const n, double const elevation_degrees)
{
	double const c = std::cos(elevation_degrees * 3.14159265358979323846 / 180);
	return UINT8(std::lround(n * c * c));
}


void StartVehicleShotEffects(SOLDIERTYPE const& s)
{
	if (s.bLevel != 0 || s.sGridNo == NOWHERE || !(s.uiStatusFlags & SOLDIER_VEHICLE)) return;
	bool const dust  = gamepolicy(vehicle_particles_shot_dust);
	bool const light = gamepolicy(vehicle_particles_shot_light);
	if (!dust && !light) return;
	if (s.bVisible != 1 && !(gTacticalStatus.uiFlags & SHOW_ALL_MERCS)) return;
	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	double const upm = fx.units_per_metre;
	UINT8 const dir = s.ubTurretDirection % 32;
	// the muzzle: the turret's reach along its direction (world units)
	UINT16 const turret = VehicleTurretSurface(s, s.usAnimSurface);
	double reach     = GetTankMuzzleReach(turret) / upm;
	double muzzle_up = fx.muzzle_up;
	double elevation = 0;
	VehiclePoint axis{ 0, 0, 0 };
	// an elevating gun's at its elevation (docs/m109a6-paladin-pipeline-plan.md, E4)
	UINT16 const gun = ElevatingGunSurface(s);
	double gun_reach, gun_up;
	if (gun != INVALID_ANIMATION_SURFACE && GetTankGunMuzzle(gun, s.ubGunStep, gun_reach, gun_up))
	{
		reach     = gun_reach / upm;
		muzzle_up = gun_up / (upm / 10 * 24.4949); // (VehiclePointPlace()'s pixels a metre)
		elevation = GetTankGunElevation(gun, s.ubGunStep);
		INT16 ox, oy;
		GetTankTurretOffset(turret, s.usAniFrame, ox, oy);
		axis = TurretOffsetPoint(ox, oy, dir, upm);
	}
	double const slope = elevation * 3.14159265358979323846 / 180;
	UINT32 const now = GetJA2Clock();
	VehicleParticleState& st = g_vehicle_particles[UINT16(s.ubID)];
	DropEnded(st.ends, now);
	DropEnded(g_all_particle_ends, now);
	if (dust)
	{
		// the smoke out of the barrel, the blast's dust on the ground in front of it
		// (how many and how far: game.json vehicle_particles "shot")
		GamePolicy::VehicleShotParticles const& p = gamepolicy(vehicle_particles_shot);
		for (UINT8 i = 0; i != p.smoke_puffs; ++i)
		{
			Puff(s, st, VehicleParticle::MUZZLE_SMOKE,
				VehiclePoint{ axis.forward + reach + p.smoke_step * i * std::cos(slope), axis.right, muzzle_up + p.smoke_step * i * std::sin(slope) }, upm, now, dir, true);
		}
		for (UINT8 i = 0; i != ShotDustPuffs(p.big_dust_puffs, elevation); ++i)
		{
			// the first straight ahead, the others within the fan
			double const a = i == 0 ? 0 : ShotDustAngle(p.dust_angle);
			double const d = reach + p.big_dust_at;
			Puff(s, st, VehicleParticle::SHOT_DUST, VehiclePoint{ axis.forward + d * std::cos(a), axis.right + d * std::sin(a), 0 }, upm, now, dir, true);
		}
		for (UINT8 i = 0; i != ShotDustPuffs(p.dust_puffs, elevation); ++i)
		{
			double const a = ShotDustAngle(p.dust_angle);
			double const d = reach + p.dust_from + Random(UINT32(std::lround((p.dust_to - p.dust_from) * 100)) + 1) / 100.0;
			Puff(s, st, VehicleParticle::DUST, VehiclePoint{ axis.forward + d * std::cos(a), axis.right + d * std::sin(a), 0 }, upm, now, dir, true);
		}
	}
	if (light)
	{
		double dx, dy;
		INT16 height;
		VehiclePointPlace(VehiclePoint{ axis.forward + reach, axis.right, 0 }, dir, upm, dx, dy, height);
		StartVehicleShotLight(s.dXPos + dx + fx.shift_x, s.dYPos + dy + fx.shift_y);
	}
}


void StartVehicleShotLight(double const world_x, double const world_y, UINT32 const ms)
{
	if (!gamepolicy(vehicle_particles_shot_light) || ubAmbientLightLevel < MIN_AMB_LEVEL_FOR_MERC_LIGHTS) return;
	INT32 const x = INT32(std::lround(world_x)) / CELL_X_SIZE;
	INT32 const y = INT32(std::lround(world_y)) / CELL_Y_SIZE;
	if (world_x < 0 || world_y < 0 || x >= WORLD_COLS || y >= WORLD_ROWS) return;
	LIGHT_SPRITE* const l = LightSpriteCreate("L-R04.LHT");
	if (!l) return;
	LightSpritePower(l, TRUE);
	LightSpritePosition(l, INT16(x), INT16(y));
	g_shot_lights.push_back(ShotLight{ l, GetJA2Clock() + (ms != 0 ? ms : SHOT_LIGHT_MS) });
}


void UpdateVehicleShotLights()
{
	if (g_shot_lights.empty()) return;
	UINT32 const now = GetJA2Clock();
	auto const out = std::remove_if(g_shot_lights.begin(), g_shot_lights.end(), [now](ShotLight const& l)
	{
		if (INT32(l.end - now) > 0) return false;
		LightSpriteDestroy(l.light);
		return true;
	});
	g_shot_lights.erase(out, g_shot_lights.end());
}


namespace {

// a wreck's smoke: where it rises (world units, pixels) and since when
struct WreckSmoke
{
	std::vector<VehiclePoint> places; // forward, right: the offset in the world; up: pixels
	INT16  x, y;
	UINT32 start;
	UINT32 next;
};
std::vector<WreckSmoke> g_wreck_smokes;

constexpr UINT32 WRECK_SMOKE_MS      = 60000;
constexpr UINT32 WRECK_SMOKE_FULL_MS = 35000; // then it gets thinner
constexpr UINT32 WRECK_SMOKE_FIRST   = 100;   // from puff to puff
constexpr UINT32 WRECK_SMOKE_LAST    = 600;

// the engines of a wreck on its belly are lower than on its wheels
constexpr double WRECK_ENGINES_LOWER = 0.65;

// explosion-animations.json BLAST_2 (ZGRAV_C): a helicopter shot down in the air
constexpr UINT8  AIR_BLAST          = 2;
constexpr UINT32 AIR_BLAST_LIGHT_MS = 1200;
// it stays with its helicopter: by the soldier's number, till the clock's end
struct AirBlast
{
	ANITILE* tile;
	UINT32   end;
};
std::map<UINT16, AirBlast> g_air_blasts;

// where its engines blow out, or its middle
std::vector<VehiclePoint> EnginePlaces(SOLDIERTYPE const& s, double const lower)
{
	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	std::vector<VehiclePoint> places;
	for (VehiclePoint const& pt : fx.exhaust_points)
	{
		double dx, dy;
		INT16 height;
		VehiclePointPlace(VehiclePoint{ pt.forward, pt.right, pt.up * lower }, VehicleHullDirection(s), fx.units_per_metre, dx, dy, height);
		places.push_back(VehiclePoint{ dx + fx.shift_x, dy + fx.shift_y, double(height) });
	}
	if (places.empty()) places.push_back(VehiclePoint{ 0, 0, 20 });
	return places;
}

// the middle of the places it smokes from: forward, right: in the world; up: pixels
VehiclePoint MiddleOfEngines(SOLDIERTYPE const& s)
{
	std::vector<VehiclePoint> const places = EnginePlaces(s, 1);
	VehiclePoint m{ s.dXPos, s.dYPos, double(s.sHeightAdjustment) };
	for (VehiclePoint const& p : places)
	{
		m.forward += p.forward / places.size();
		m.right   += p.right / places.size();
		m.up      += p.up / places.size();
	}
	return m;
}

void PuffWreckSmoke(double const x, double const y, double const height, bool const over)
{
	SpawnVehicleParticle(VehicleParticle::WRECK_SMOKE, INT16(std::lround(x)) + INT16(Random(5)) - 2,
		INT16(std::lround(y)) + INT16(Random(5)) - 2, INT16(std::lround(height)), over);
}

}


void PuffFallingHelicopter(SOLDIERTYPE const& s)
{
	if (!gamepolicy(vehicle_particles_exhaust)) return;
	for (VehiclePoint const& p : EnginePlaces(s, 1))
	{
		PuffWreckSmoke(s.dXPos + p.forward, s.dYPos + p.right, p.up + s.sHeightAdjustment, HelicopterDrawnInAir(s));
	}
}


void BlastFallingHelicopter(SOLDIERTYPE const& s)
{
	g_air_blasts.erase(s.ubID);
	VehiclePoint const at = MiddleOfEngines(s);
	if (at.forward < 0 || at.right < 0) return;
	GridNo const grid = MAPROWCOLTOPOS(INT32(at.right) / CELL_Y_SIZE, INT32(at.forward) / CELL_X_SIZE);
	if (!GridNoOnVisibleWorldTile(grid)) return;

	try
	{
		// not an ANITILE_EXPLOSION: that one hurts, counts as an attack and stops the sight
		ExplosionAnimationModel const* const blast = GCM->getExplosionAnimation(AIR_BLAST);
		ANITILE_PARAMS p{};
		p.uiFlags         = ANITILE_FORWARD;
		p.ubLevelID       = ANI_TOPMOST_LEVEL;
		p.sDelay          = blast->getBlastSpeed();
		p.sGridNo         = grid;
		p.sX              = INT16(std::lround(at.forward));
		p.sY              = INT16(std::lround(at.right));
		p.sZ              = INT16(std::lround(at.up));
		p.ubKeyFrame1     = blast->getTransparentKeyframe();
		p.uiKeyFrame1Code = ANI_KEYFRAME_BEGIN_TRANSLUCENCY;
		p.zCachedFile     = blast->getGraphics().c_str();
		ANITILE* const a = CreateAnimationTile(&p);
		// (each of its frames lasts at least its delay, so it surely exists till then)
		g_air_blasts[s.ubID] = AirBlast{ a, a->uiTimeLastUpdate + UINT32(a->usNumFrames) * UINT32(p.sDelay) };
		std::vector<ST::string> const& sounds = blast->getSounds();
		if (!sounds.empty()) PlayLocationJA2Sample(grid, sounds[Random(UINT32(sounds.size()))], HIGHVOLUME, 1);
	}
	catch (std::exception const& e)
	{
		SLOGW("the blast of a falling helicopter: {}", e.what());
	}
	StartVehicleShotLight(at.forward, at.right, AIR_BLAST_LIGHT_MS);
}


void MoveFallingHelicopterBlast(SOLDIERTYPE const& s)
{
	auto const i = g_air_blasts.find(s.ubID);
	if (i == g_air_blasts.end()) return;
	if (INT32(i->second.end - GetJA2Clock()) <= 0)
	{
		g_air_blasts.erase(i);
		return;
	}
	ANITILE& a = *i->second.tile;
	VehiclePoint const at = MiddleOfEngines(s);
	a.sRelativeX = INT16(std::lround(at.forward));
	a.sRelativeY = INT16(std::lround(at.right));
	a.pLevelNode->sRelativeZ = INT16(std::lround(at.up));
}


void StartHelicopterWreckSmoke(SOLDIERTYPE const& s)
{
	if (!gamepolicy(vehicle_particles_exhaust)) return;
	UINT32 const now = GetJA2Clock();
	g_wreck_smokes.push_back(WreckSmoke{ EnginePlaces(s, WRECK_ENGINES_LOWER), INT16(std::lround(s.dXPos)), INT16(std::lround(s.dYPos)), now, now });
}


UINT32 WreckSmokePause(UINT32 const passed_ms)
{
	if (passed_ms >= WRECK_SMOKE_MS)      return 0;
	if (passed_ms <= WRECK_SMOKE_FULL_MS) return WRECK_SMOKE_FIRST;
	return WRECK_SMOKE_FIRST + (WRECK_SMOKE_LAST - WRECK_SMOKE_FIRST) * (passed_ms - WRECK_SMOKE_FULL_MS) / (WRECK_SMOKE_MS - WRECK_SMOKE_FULL_MS);
}


void UpdateWreckSmoke()
{
	if (g_wreck_smokes.empty()) return;
	UINT32 const now = GetJA2Clock();
	auto const over = std::remove_if(g_wreck_smokes.begin(), g_wreck_smokes.end(), [now](WreckSmoke& w)
	{
		UINT32 const pause = WreckSmokePause(now - w.start);
		if (pause == 0) return true;
		if (INT32(now - w.next) < 0) return false;
		w.next = now + pause;
		VehiclePoint const& p = w.places[Random(UINT32(w.places.size()))];
		PuffWreckSmoke(w.x + p.forward, w.y + p.right, p.up, true);
		return false;
	});
	g_wreck_smokes.erase(over, g_wreck_smokes.end());
}


void ResetVehicleParticles()
{
	g_wreck_smokes.clear();
	g_air_blasts.clear();
	ResetHelicopterFalls();
	ResetHelicopterRockets();
	for (ShotLight const& l : g_shot_lights) LightSpriteDestroy(l.light);
	g_shot_lights.clear();
	g_vehicle_particles.clear();
	g_all_particle_ends.clear();
	g_vehicle_tracks.clear();
	g_vehicle_steer.clear();
	for (auto& v : g_vehicle_lights) PutOut(v.second);
	g_vehicle_lights.clear();
}


void SpawnTestVehicleParticle(GridNo const grid_no)
{
	static UINT8 next = 0;
	if (grid_no == NOWHERE) return;
	VehicleParticle const kind = VehicleParticle(next);
	next = UINT8((next + 1) % UINT8(VehicleParticle::COUNT));
	INT16 x, y;
	ConvertGridNoToCenterCellXY(grid_no, &x, &y);
	bool const ok = SpawnVehicleParticle(kind, x, y, 20) != 0;
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, ST::format("Vehicle particle {}{}", VehicleParticleName(kind), ok ? "" : ": failed"));
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"
#include "DefaultGamePolicy.h"
#include "TileDef.h"
#include <string>

TEST(VehicleParticles, files)
{
	for (UINT8 i = 0; i != UINT8(VehicleParticle::COUNT); ++i)
	{
		VehicleParticle const k = VehicleParticle(i);
		ST::string const name = VehicleParticleName(k);
		EXPECT_FALSE(name.empty());
		EXPECT_EQ(ST::string(VehicleParticleFile(k)), "tilecache/vp_" + name + ".png");
	}
	EXPECT_EQ(VehicleParticleFile(VehicleParticle::COUNT), nullptr);
}

TEST(VehicleParticles, offTheMap)
{
	EXPECT_EQ(SpawnVehicleParticle(VehicleParticle::DIESEL, -5, 10, 0), 0u);
	EXPECT_EQ(SpawnVehicleParticle(VehicleParticle::COUNT, 10, 10, 0), 0u);
}

TEST(VehicleParticles, pointPlace)
{
	// the M1A2's exhaust: 3.61 m behind the middle, 1.2 m up, 15 units a metre
	VehiclePoint const exhaust{ -3.61, 0, 1.2 };
	double dx, dy;
	INT16 h;
	VehiclePointPlace(exhaust, 0, 15, dx, dy, h);   // facing north (-y): behind is +y
	EXPECT_NEAR(dx, 0, 1e-9);
	EXPECT_NEAR(dy, 54.15, 1e-9);
	EXPECT_EQ(h, 44);                                 // 1.2 x 1.5 x 24.49
	VehiclePointPlace(exhaust, 8, 15, dx, dy, h);   // facing east (+x): behind is -x
	EXPECT_NEAR(dx, -54.15, 1e-9);
	EXPECT_NEAR(dy, 0, 1e-9);
	// the right track's end, facing north: right is east (+x)
	VehiclePoint const track{ -2.43, 1.29, 0 };
	VehiclePointPlace(track, 0, 15, dx, dy, h);
	EXPECT_NEAR(dx, 19.35, 1e-9);
	EXPECT_NEAR(dy, 36.45, 1e-9);
	EXPECT_EQ(h, 0);
	VehiclePointPlace(track, 16, 15, dx, dy, h);  // facing south: right is west
	EXPECT_NEAR(dx, -19.35, 1e-9);
	EXPECT_NEAR(dy, -36.45, 1e-9);
}

TEST(VehicleParticles, elevatedGun)
{
	// docs/m109a6-paladin-pipeline-plan.md, E4: the Paladin's ring is 0.7 m behind
	// the hull's middle: 26 pixels left on the screen with the hull facing right
	double const back = 26 / std::sqrt(8.0) / 13;
	VehiclePoint const ahead = TurretOffsetPoint(-26, 0, 4, 13); // the turret facing right too
	EXPECT_NEAR(ahead.forward, -back, 1e-9);
	EXPECT_NEAR(ahead.right, 0, 1e-9);
	VehiclePoint const left = TurretOffsetPoint(-26, 0, 20, 13);
	EXPECT_NEAR(left.forward, back, 1e-9);
	EXPECT_NEAR(left.right, 0, 1e-9);
	EXPECT_NEAR(TurretOffsetPoint(-26, 0, 12, 13).right, back, 1e-9); // facing down: left is its right

	EXPECT_EQ(ShotDustPuffs(6, 0), 6);
	EXPECT_EQ(ShotDustPuffs(6, 45), 3);
	EXPECT_EQ(ShotDustPuffs(6, 72), 1);
	EXPECT_EQ(ShotDustPuffs(0, 0), 0);
}

TEST(VehicleParticles, dustByTerrain)
{
	// game.json vehicle_particles "dust": the defaults, a table, wrong names and values
	auto const dust = [](std::string const& extra)
	{
		std::string const json = "{\"ai\": {}, \"imp\": {}, \"progress\": {}, \"campaign\": {}" + extra + "}";
		return DefaultGamePolicy(JsonValue::deserialize(json.c_str())).vehicle_particles_dust;
	};
	auto const d = dust("");
	EXPECT_EQ(d[FLAT_GROUND], 100);
	EXPECT_EQ(d[DIRT_ROAD], 100);
	EXPECT_EQ(d[LOW_GRASS], 35);
	EXPECT_EQ(d[TRAIN_TRACKS], 40);
	EXPECT_EQ(d[PAVED_ROAD], 0);
	EXPECT_EQ(d[DEEP_WATER], 0);
	EXPECT_EQ(d[NO_TERRAIN], 0);
	auto const t = dust(R"(, "vehicle_particles": {"dust": {"paved_road": 20, "flat_ground": 50}})");
	EXPECT_EQ(t[PAVED_ROAD], 20);
	EXPECT_EQ(t[FLAT_GROUND], 50);
	EXPECT_EQ(t[DIRT_ROAD], 100); // not named: its default
	EXPECT_ANY_THROW(dust(R"(, "vehicle_particles": {"dust": {"mud": 10}})"));
	EXPECT_ANY_THROW(dust(R"(, "vehicle_particles": {"dust": {"low_grass": 101}})"));
	EXPECT_EQ(std::size(GamePolicy::TERRAIN_NAMES), size_t(NUM_TERRAIN_TYPES));
}

TEST(VehicleParticles, shotParticles)
{
	// game.json vehicle_particles "shot": the defaults (as before), values, wrong values
	auto const shot = [](std::string const& extra)
	{
		std::string const json = "{\"ai\": {}, \"imp\": {}, \"progress\": {}, \"campaign\": {}" + extra + "}";
		return DefaultGamePolicy(JsonValue::deserialize(json.c_str())).vehicle_particles_shot;
	};
	auto const d = shot("");
	EXPECT_EQ(d.smoke_puffs, 3);
	EXPECT_DOUBLE_EQ(d.smoke_step, 0.3);
	EXPECT_EQ(d.big_dust_puffs, 1);
	EXPECT_DOUBLE_EQ(d.big_dust_at, 1.0);
	EXPECT_EQ(d.dust_puffs, 5);
	EXPECT_EQ(d.dust_angle, 60);
	EXPECT_DOUBLE_EQ(d.dust_from, 0.5);
	EXPECT_DOUBLE_EQ(d.dust_to, 2.0);
	auto const t = shot(R"(, "vehicle_particles": {"shot": {"dust_puffs": 12, "dust_angle": 90, "dust_to": 4.5, "big_dust_puffs": 3}})");
	EXPECT_EQ(t.dust_puffs, 12);
	EXPECT_EQ(t.dust_angle, 90);
	EXPECT_DOUBLE_EQ(t.dust_to, 4.5);
	EXPECT_EQ(t.big_dust_puffs, 3);
	EXPECT_EQ(t.smoke_puffs, 3); // not named: its default
	EXPECT_ANY_THROW(shot(R"(, "vehicle_particles": {"shot": {"dust_puffs": 21}})"));
	EXPECT_ANY_THROW(shot(R"(, "vehicle_particles": {"shot": {"dust_angle": 181}})"));
	EXPECT_ANY_THROW(shot(R"(, "vehicle_particles": {"shot": {"dust_to": 11}})"));
	EXPECT_ANY_THROW(shot(R"(, "vehicle_particles": {"shot": {"dust_from": 3, "dust_to": 2}})"));
	for (int i = 0; i != 50; ++i)
	{
		double const a = ShotDustAngle(60);
		EXPECT_LE(std::abs(a), 60 * 3.14159265358979323846 / 180 + 1e-9);
	}
	EXPECT_DOUBLE_EQ(ShotDustAngle(0), 0);
}

TEST(VehicleParticles, framesKeepToTheClock)
{
	// 4 frames of 80 ms: a slow game loop (an update every 50 ms) does not
	// make them longer, a long pause skips frames, the end after 320 ms
	ANITILE a{};
	a.sCachedTileID    = -1;
	a.sDelay           = 80;
	a.usNumFrames      = 4;
	a.sCurrentFrame    = 0;
	a.uiTimeLastUpdate = 1000;
	EXPECT_TRUE(AdvanceAniTileByClock(a, 1050));
	EXPECT_EQ(a.sCurrentFrame, 0);
	EXPECT_TRUE(AdvanceAniTileByClock(a, 1100));
	EXPECT_EQ(a.sCurrentFrame, 1);
	EXPECT_EQ(a.uiTimeLastUpdate, 1080u); // the 20 ms over carried on
	EXPECT_TRUE(AdvanceAniTileByClock(a, 1250));
	EXPECT_EQ(a.sCurrentFrame, 3);
	EXPECT_TRUE(AdvanceAniTileByClock(a, 1319));
	EXPECT_FALSE(AdvanceAniTileByClock(a, 1320));
}

TEST(VehicleParticles, WreckSmokeGetsThinnerAndEnds)
{
	EXPECT_EQ(WreckSmokePause(0), 100u);
	EXPECT_EQ(WreckSmokePause(35000), 100u);
	EXPECT_GT(WreckSmokePause(50000), 300u);
	EXPECT_LE(WreckSmokePause(59999), 600u);
	EXPECT_EQ(WreckSmokePause(60000), 0u);
}

TEST(VehicleParticles, animationSpeed)
{
	// game.json vehicle_particles "animation_speed": 100 the pictures' own pace
	auto const speed = [](std::string const& extra)
	{
		std::string const json = "{\"ai\": {}, \"imp\": {}, \"progress\": {}, \"campaign\": {}" + extra + "}";
		return DefaultGamePolicy(JsonValue::deserialize(json.c_str())).vehicle_particles_speed;
	};
	auto const d = speed("");
	for (uint16_t const v : d) EXPECT_EQ(v, 100);
	auto const t = speed(R"(, "vehicle_particles": {"animation_speed": {"dust": 200, "diesel": 50}})");
	EXPECT_EQ(t[size_t(VehicleParticle::DIESEL)], 50);
	EXPECT_EQ(t[size_t(VehicleParticle::DUST)], 200);
	EXPECT_EQ(t[size_t(VehicleParticle::TURBINE)], 100);
	EXPECT_ANY_THROW(speed(R"(, "vehicle_particles": {"animation_speed": {"dust": 5}})"));
	EXPECT_ANY_THROW(speed(R"(, "vehicle_particles": {"animation_speed": {"dust": 1001}})"));
	// the frames twice as fast at 200, half as fast at 50
	EXPECT_EQ(AniTileDelayAtSpeed(80, 100), 80u);
	EXPECT_EQ(AniTileDelayAtSpeed(80, 0), 80u);
	EXPECT_EQ(AniTileDelayAtSpeed(80, 200), 40u);
	// the smoke of a launch is blown away and slows down: most of its way in half a second
	EXPECT_DOUBLE_EQ(AniTileDriftShare(0), 0);
	EXPECT_GT(AniTileDriftShare(0.1), 0.3);
	EXPECT_GT(AniTileDriftShare(0.5), 0.9);
	EXPECT_LE(AniTileDriftShare(10), 1);
	EXPECT_EQ(AniTileDelayAtSpeed(80, 50), 160u);
	EXPECT_EQ(AniTileDelayAtSpeed(1, 1000), 1u);
	ANITILE a{};
	a.sCachedTileID = -1;
	a.sDelay        = 80;
	a.usSpeed       = 200;
	EXPECT_EQ(GetAniTileFrameDelay(a), 40u);
}

TEST(VehicleParticles, drivePuffs)
{
	// game.json vehicle_particles "exhaust_puffs", "track_puffs": the defaults (as before), values, wrong values
	auto const drive = [](std::string const& extra)
	{
		std::string const json = "{\"ai\": {}, \"imp\": {}, \"progress\": {}, \"campaign\": {}" + extra + "}";
		return DefaultGamePolicy(JsonValue::deserialize(json.c_str())).vehicle_particles_drive;
	};
	auto const d = drive("");
	EXPECT_EQ(d.diesel_every_ms, 150);
	EXPECT_EQ(d.turbine_every_ms, 200);
	EXPECT_EQ(d.exhaust_puffs, 1);
	EXPECT_DOUBLE_EQ(d.exhaust_spread, 0);
	EXPECT_EQ(d.start_puffs, 3);
	EXPECT_EQ(d.start_after_ms, 1500);
	EXPECT_EQ(d.dust_every_ms, 240);
	EXPECT_EQ(d.dust_puffs, 1);
	EXPECT_DOUBLE_EQ(d.dust_spread, 0);
	auto const t = drive(R"(, "vehicle_particles": {"exhaust_puffs": {"diesel_every_ms": 90, "puffs": 2, "spread": 0.4},)"
		R"( "track_puffs": {"every_ms": 120, "puffs": 3, "spread": 1.5}})");
	EXPECT_EQ(t.diesel_every_ms, 90);
	EXPECT_EQ(t.turbine_every_ms, 200); // not named: its default
	EXPECT_EQ(t.exhaust_puffs, 2);
	EXPECT_DOUBLE_EQ(t.exhaust_spread, 0.4);
	EXPECT_EQ(t.dust_every_ms, 120);
	EXPECT_EQ(t.dust_puffs, 3);
	EXPECT_DOUBLE_EQ(t.dust_spread, 1.5);
	EXPECT_ANY_THROW(drive(R"(, "vehicle_particles": {"track_puffs": {"every_ms": 10}})"));
	EXPECT_ANY_THROW(drive(R"(, "vehicle_particles": {"track_puffs": {"puffs": 11}})"));
	EXPECT_ANY_THROW(drive(R"(, "vehicle_particles": {"exhaust_puffs": {"spread": 6}})"));
	EXPECT_ANY_THROW(drive(R"(, "vehicle_particles": {"exhaust_puffs": {"start_after_ms": 70000}})"));

	// the pace +-20 %, the scatter within the spread
	for (int i = 0; i != 50; ++i)
	{
		UINT32 const c = NextPuffClock(1000, 240);
		EXPECT_GE(c, 1000u + 192u);
		EXPECT_LE(c, 1000u + 288u);
		VehiclePoint const q = Scattered(VehiclePoint{ 1.0, -0.5, 0.2 }, 0.3);
		EXPECT_LE(std::abs(q.forward - 1.0), 0.3 + 1e-9);
		EXPECT_LE(std::abs(q.right + 0.5), 0.3 + 1e-9);
		EXPECT_DOUBLE_EQ(q.up, 0.2);
	}
	VehiclePoint const same = Scattered(VehiclePoint{ 1.0, -0.5, 0.2 }, 0);
	EXPECT_DOUBLE_EQ(same.forward, 1.0);
}

TEST(VehicleParticles, trackPhase)
{
	// one link of 0.15 m in 8 phases; forward on, backwards back, around
	EXPECT_DOUBLE_EQ(VehicleTrackAdvance(0, 0.05, 0.15), 0.05);
	EXPECT_NEAR(VehicleTrackAdvance(0.1, 0.1, 0.15), 0.05, 1e-9);
	EXPECT_NEAR(VehicleTrackAdvance(0.02, -0.05, 0.15), 0.12, 1e-9);
	EXPECT_EQ(VehicleTrackPhaseOf(0, 0.15, 8), 0);
	EXPECT_EQ(VehicleTrackPhaseOf(0.075, 0.15, 8), 4);
	EXPECT_EQ(VehicleTrackPhaseOf(0.1499, 0.15, 8), 7);
	EXPECT_EQ(VehicleTrackPhaseOf(0.15, 0.15, 8), 7);
	EXPECT_EQ(VehicleTrackPhaseOf(0.1, 0.15, 0), 0);
}

TEST(VehicleParticles, headlightDirection)
{
	// 32 hull directions to the cone's 16, rounded
	EXPECT_EQ(VehicleHeadlightDirection(0), 0);
	EXPECT_EQ(VehicleHeadlightDirection(1), 1);
	EXPECT_EQ(VehicleHeadlightDirection(2), 1);
	EXPECT_EQ(VehicleHeadlightDirection(16), 8);
	EXPECT_EQ(VehicleHeadlightDirection(31), 0);
	EXPECT_EQ(VehicleHeadlightDirection(30), 15);
}

// docs/m923a2-pipeline-plan.md, section 3.2
TEST(VehicleParticles, steering)
{
	// N N N NE NE E E E: straight, then right twice
	UINT8 const right[] = { 0, 0, 0, 1, 1, 2, 2, 2 };
	EXPECT_EQ(VehicleSteerTurn(0, right, 0, 8, 2, false), 0);
	EXPECT_EQ(VehicleSteerTurn(0, right, 1, 8, 2, false), 1); // two steps ahead
	EXPECT_EQ(VehicleSteerTurn(0, right, 1, 8, 1, false), 0);
	EXPECT_EQ(VehicleSteerTurn(0, right, 2, 8, 2, false), 1);
	EXPECT_EQ(VehicleSteerTurn(0, right, 5, 8, 2, false), 0); // done: back to straight
	// held to the last 1/32 of the hull's turn, also without a path
	EXPECT_EQ(VehicleSteerTurn(1, right, 5, 8, 2, false), 1);
	EXPECT_EQ(VehicleSteerTurn(-3, NULL, 0, 0, 2, false), -1);
	// left, over north
	UINT8 const left[] = { 1, 0, 7, 7 };
	EXPECT_EQ(VehicleSteerTurn(0, left, 0, 4, 2, false), -1);
	EXPECT_EQ(VehicleSteerTurn(0, left, 1, 4, 2, false), -1);
	// 90 degrees at once
	UINT8 const square[] = { 0, 2 };
	EXPECT_EQ(VehicleSteerTurn(0, square, 0, 2, 2, false), 1);
	// a zigzag cancels out, also in the middle of its turn
	UINT8 const zigzag[] = { 0, 1, 0, 1, 0 };
	EXPECT_EQ(VehicleSteerTurn(0, zigzag, 0, 5, 2, false), 0);
	EXPECT_EQ(VehicleSteerTurn(2, zigzag, 1, 5, 1, false), 0);
	// backwards the other way
	EXPECT_EQ(VehicleSteerTurn(0, right, 1, 8, 2, true), -1);
	EXPECT_EQ(VehicleSteerTurn(-2, NULL, 0, 0, 2, true), 1);
	// the path's end and after it
	EXPECT_EQ(VehicleSteerTurn(0, right, 7, 8, 2, false), 0);
	EXPECT_EQ(VehicleSteerTurn(0, right, 8, 8, 2, false), 0);

	// straight to full right in three steps, held, and back
	UINT8 a = 3;
	for (UINT8 const want : { 4, 5, 6, 6 }) EXPECT_EQ(a = VehicleSteerStep(a, 1, 7), want);
	for (UINT8 const want : { 5, 4, 3, 3 }) EXPECT_EQ(a = VehicleSteerStep(a, 0, 7), want);
	for (UINT8 const want : { 2, 1, 0, 0 }) EXPECT_EQ(a = VehicleSteerStep(a, -1, 7), want);

	UINT32 f = 0;
	EXPECT_TRUE(VehicleSteerFrame(0, 3, 7, 0, 112, f));
	EXPECT_EQ(f, 48u);
	EXPECT_TRUE(VehicleSteerFrame(31, 6, 7, 15, 112, f));
	EXPECT_EQ(f, 3583u);
	EXPECT_FALSE(VehicleSteerFrame(0, 0, 7, 0, 0, f));   // no picture
	EXPECT_FALSE(VehicleSteerFrame(0, 0, 0, 0, 112, f)); // no steering
	EXPECT_FALSE(VehicleSteerFrame(0, 0, 5, 0, 112, f)); // another picture

	VehicleSteer const none = ParseVehicleEffects(JsonObject()).steer;
	EXPECT_EQ(none.angles, 0);
	VehicleSteer const set = ParseVehicleEffects(JsonValue::deserialize(R"({"steer": {"angles": 5, "stepMs": 40, "ahead": 0}})").toObject()).steer;
	EXPECT_EQ(set.angles, 5);
	EXPECT_EQ(set.step_ms, 40);
	EXPECT_EQ(set.ahead, 0);
	EXPECT_EQ(ParseVehicleEffects(JsonValue::deserialize(R"({"steer": {}})").toObject()).steer.angles, 7);
	for (char const* const bad : { R"({"steer": {"angles": 6}})", R"({"steer": {"stepMs": 0}})", R"({"steer": {"ahead": 6}})" })
	{
		EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(bad).toObject()));
	}
}

TEST(VehicleParticles, backwards)
{
	// facing north (-y): moving -y is forward, +y backwards
	EXPECT_FALSE(VehicleMovesBackwards(0, 0, -1));
	EXPECT_TRUE(VehicleMovesBackwards(0, 0, 1));
	// facing east (+x)
	EXPECT_FALSE(VehicleMovesBackwards(8, 1, 0));
	EXPECT_TRUE(VehicleMovesBackwards(8, -1, 0));
	// sideways (turning in place moves nothing): not backwards
	EXPECT_FALSE(VehicleMovesBackwards(0, 1, 0));
}

TEST(VehicleParticles, twoAxisHullDirection)
{
	// the classic tank's hull: TNK2_ROT's front north, TANK_ROT's west
	EXPECT_EQ(TwoAxisHullDirection(TANK_HULL_NS), 0);
	EXPECT_EQ(TwoAxisHullDirection(TANK_HULL_EW), 24);
	// its rear exhaust, facing west: behind is east (+x)
	double dx, dy;
	INT16 h;
	VehiclePointPlace(VehiclePoint{ -2.5, 1.1, 1.0 }, TwoAxisHullDirection(TANK_HULL_EW), 10, dx, dy, h);
	EXPECT_NEAR(dx, 25, 1e-9);
	EXPECT_NEAR(dy, -11, 1e-9); // its right is north (-y)
	EXPECT_EQ(h, 24);
}

TEST(VehicleParticles, effectsParsing)
{
	JsonObject o = JsonValue::deserialize(R"({"exhaust": "turbine", "unitsPerMetre": 15,
		"exhaustPoints": [[-3.61, 0, 1.2]], "trackPoints": [[-2.43, -1.29, 0], [-2.43, 1.29, 0]]})").toObject();
	VehicleEffects const e = ParseVehicleEffects(o);
	EXPECT_EQ(e.exhaust, VehicleExhaust::TURBINE);
	EXPECT_DOUBLE_EQ(e.units_per_metre, 15);
	ASSERT_EQ(e.exhaust_points.size(), 1u);
	EXPECT_DOUBLE_EQ(e.exhaust_points[0].forward, -3.61);
	EXPECT_EQ(e.track_points.size(), 2u);
	EXPECT_TRUE(e.track_front_points.empty());
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"exhaust": "steam"})").toObject()));
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"exhaust": "diesel"})").toObject()));
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"exhaustPoints": [[1, 2]]})").toObject()));
	EXPECT_EQ(ParseVehicleEffects(JsonObject()).exhaust, VehicleExhaust::NONE);
	// the muzzle's height (shot smoke)
	EXPECT_DOUBLE_EQ(e.muzzle_up, 1.5);
	EXPECT_DOUBLE_EQ(ParseVehicleEffects(JsonValue::deserialize(R"({"muzzleUp": 1.83})").toObject()).muzzle_up, 1.83);
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"muzzleUp": 11})").toObject()));
	EXPECT_DOUBLE_EQ(e.track_link, 0.15);
	EXPECT_DOUBLE_EQ(ParseVehicleEffects(JsonValue::deserialize(R"({"trackLink": 0.153})").toObject()).track_link, 0.153);
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"trackLink": 0})").toObject()));
	// a truck wheel's whole circumference (docs/wheel-marks-standard.md)
	EXPECT_DOUBLE_EQ(ParseVehicleEffects(JsonValue::deserialize(R"({"trackLink": 3.7})").toObject()).track_link, 3.7);
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"trackLink": 6.1})").toObject()));
	// the picture's shift (docs/m1025-separate-vehicle-plan.md M-3): 8 px right = 2 units east
	// and 2 north; 10 px down = 5 east and 5 south
	EXPECT_DOUBLE_EQ(e.shift_x, 0);
	VehicleEffects const r = ParseVehicleEffects(JsonValue::deserialize(R"({"pictureShift": [8, 0]})").toObject());
	EXPECT_DOUBLE_EQ(r.shift_x, 2);
	EXPECT_DOUBLE_EQ(r.shift_y, -2);
	VehicleEffects const d = ParseVehicleEffects(JsonValue::deserialize(R"({"pictureShift": [0, 10]})").toObject());
	EXPECT_DOUBLE_EQ(d.shift_x, 5);
	EXPECT_DOUBLE_EQ(d.shift_y, 5);
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"pictureShift": [1]})").toObject()));
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"pictureShift": [0, 200]})").toObject()));
	// where the crew looks from (docs/tank-sight-plan.md, S4)
	EXPECT_FALSE(e.has_sight_point);
	VehicleEffects const s = ParseVehicleEffects(JsonValue::deserialize(R"({"sightPoint": [0.9, 0, 2.2]})").toObject());
	EXPECT_TRUE(s.has_sight_point);
	EXPECT_DOUBLE_EQ(s.sight_point.forward, 0.9);
	EXPECT_DOUBLE_EQ(s.sight_point.up, 2.2);
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"sightPoint": [0.9, 0]})").toObject()));
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"sightPoint": [0.9, 0, 3]})").toObject()));
	// night sights (S7)
	EXPECT_EQ(e.night_sight, 0);
	EXPECT_EQ(ParseVehicleEffects(JsonValue::deserialize(R"({"nightSight": 8})").toObject()).night_sight, 8);
	EXPECT_ANY_THROW(ParseVehicleEffects(JsonValue::deserialize(R"({"nightSight": 21})").toObject()));
}
#endif
