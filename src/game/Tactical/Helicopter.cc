#include "Helicopter.h"

#include "Aeroplane.h"
#include "Aeroplane_TakeOff.h"
#include "Animation_Control.h"
#include "Animation_Data.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "ExplosiveModel.h"
#include "FileMan.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "GameSettings.h"
#include "Handle_UI.h"
#include "HImage.h"
#include "Helicopter_Rockets.h"
#include "Helicopter_Travel.h"
#include "Interface.h"
#include "Interface_Items.h"
#include "Interface_Panels.h"
#include "Isometric_Utils.h"
#include "LOS.h"
#include "Map_Screen_Helicopter.h"
#include "Merc_Entering.h"
#include "Message.h"
#include "OppList.h"
#include "Overhead.h"
#include "Points.h"
#include "Queen_Command.h"
#include "Random.h"
#include "Rotting_Corpses.h"
#include "Soldier_Ani.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Sound_Control.h"
#include "SoundMan.h"
#include "Structure.h"
#include "Structure_Internals.h"
#include "Tile_Cache.h"
#include "TeamTurns.h"
#include "TileDef.h"
#include "Timer_Control.h"
#include "VehicleModel.h"
#include "Vehicle_Particles.h"
#include "VObject.h"
#include "Vehicles.h"
#include "WeaponModels.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <algorithm>
#include <cmath>
#include <iterator>


namespace {

constexpr double HELI_TWO_PI = 2 * 3.14159265358979323846;
// the hover's sway: once up and down, and how long it takes to begin or to end
constexpr double HELI_SWAY_SECONDS      = 2.6;
constexpr double HELI_SWAY_FADE_SECONDS = 0.6;
// the longest step of the clock that counts: nothing jumps after a pause or a load
constexpr UINT32 HELI_LONGEST_STEP_MS   = 100;
// the tail rotor's smeared picture from this share of its full speed on
constexpr double HELI_TAIL_SMEAR_SHARE  = 0.25;

// ---- its flight to another place, in world cells (10 a tile)
// how fast it speeds up and brakes, cells a second in a second; the same when it is
// stopped on its way
constexpr double HELI_FLIGHT_GAIN = 80;
constexpr double HELI_BRAKE_GAIN  = 240;
// it brakes with this share of them, the rest keeps it on its course
constexpr double HELI_BRAKE_SHARE = 0.7;
// so near to its target it slides there, its hull keeps its direction
constexpr double HELI_SLIDE_CELLS = 15;
// one of the 32 steps of the hull's turn; it flies when its hull is so near to the course
constexpr double HELI_HULL_STEP_SECONDS = 0.07;
constexpr double HELI_COURSE_STEPS      = 2;
// how far it is heard on each tile, as a driving vehicle
constexpr UINT8  HELI_FLIGHT_NOISE = 25;
// out of combat its crew looks around that often on its way
constexpr UINT32 HELI_LOOK_MS = 150;
// the fuel is taken from the tank in such portions (each redraws the panel)
constexpr double HELI_FUEL_PORTION = 25;

// ---- its gun
// one tile's length in the picture's scale is so many pixels upwards on the screen
constexpr double HELI_TILE_HEIGHT = 24.4949;
// so long it points at its target after the last shot; a shot waits no longer for it
constexpr UINT32 HELI_GUN_AIMED_MS = 4000;
constexpr UINT32 HELI_GUN_WAIT_MS  = 6000;
// the flash of a shot is over by then
constexpr INT32  HELI_GUN_FLASH_MS = 400;

// ---- its missiles (Helicopter_Rockets.h): the hull points at their target
// from the air no nearer than so many tiles: they would have to dive too steeply
constexpr double HELI_ROCKET_NEAREST_TILES = 5;
// on the ground the hull knows 8 directions only: so many steps of the 32 to each side
constexpr INT32  HELI_ROCKET_ARC = 2;

// ---- its fall (stage G8)
// from 200 pixels it takes so long, from another height as anything that falls
constexpr double HELI_FALL_SECONDS  = 2.4;
// and turns so many of the 32 steps, at most so many from greater heights
constexpr double HELI_FALL_STEPS     = 48;
constexpr double HELI_FALL_MOST_STEPS = 60;
// it drifts on so many seconds of its flight, but no farther than so many cells
constexpr double HELI_DRIFT_SECONDS = 0.9;
constexpr double HELI_DRIFT_CELLS   = 60;
// its wreck lies no farther than so many tiles from where it was hit
constexpr INT32  HELI_CRASH_TILES = 8;
// but one with a larger footprint than this finds room less often: a tile farther for so many more
constexpr INT32  HELI_WRECK_TILES        = 91;
constexpr INT32  HELI_WRECK_TILES_A_TILE = 7;
// a puff of smoke so often
constexpr UINT32 HELI_FALL_PUFF_MS = 70;
// the first one so long after the explosion that starts the fall, not to hide its flash
constexpr double HELI_FALL_SMOKE_AFTER = 0.4;
// ---- soldiers go down a rope out of it (stage G3 of the Mi-24V)
// the rope in their animation (HELIDROP): its top above their spot, pixels, and how far
// it hangs left of the spot's middle on the screen
constexpr double HELI_ROPE_TOP        = 99;
constexpr double HELI_ROPE_TOP_FEMALE = 85;
constexpr double HELI_ROPE_LEFT       = 26;
// out of a helicopter with doors it hangs so much higher, from the winch; the game draws
// the rest of the rope
constexpr double HELI_ROPE_MORE       = 34;
// in the animation the rope is pulled up after the jump; so much of it is left at its end
constexpr double HELI_ROPE_REST       = 30;
constexpr double HELI_ROPE_UP_SPEED   = 130; // pixels a second
constexpr double HELI_DOOR_SECONDS    = 1.0;
constexpr double HELI_RAMP_SECONDS    = 2.4;
constexpr double HELI_CLAMSHELL_SECONDS = 2.0;
constexpr double HELI_EXTENSION_SECONDS = 1.2;
// ---- over the ramp (stage G4 of the MH-47E)
// the animation WALKING: so many cells a second; two in one file are so far apart
constexpr double HELI_RAMP_WALK_SPEED = 1.6 / 0.075;
constexpr double HELI_RAMP_WALK_GAP   = 14;
// one in each file for so many cells of the way
constexpr double HELI_RAMP_MAN_CELLS  = 18;
// those so near to the ramp's end on a roof are drawn over it, tiles
constexpr double HELI_RAMP_NEAR_TILES = 6;
// a place with room for one file only counts as so many tiles farther away
constexpr double HELI_RAMP_FILE_WORTH = 3;
static_assert(HELI_MOST_ROPES == HelicopterLook::MOST_ROPES);
// ---- the side guns that cover them: its bursts and the pauses between them
constexpr UINT32 HELI_COVER_BURST_MS  = 550;
constexpr UINT32 HELI_COVER_PAUSE_MS  = 700; // both as much again at most
constexpr UINT32 HELI_COVER_DELAY_MS  = 200; // the second gun begins so much after the first at most
// so many steps of the 32 it swings to each side of straight out, so many down
constexpr INT32  HELI_COVER_SWING     = 3;
constexpr INT32  HELI_COVER_DOWN      = 2;
// how far from the chosen spot the next ones may go down, tiles
constexpr INT32  HELI_DROP_TILES      = 6;
// the last frame in which he slides down from the winch; then he jumps
constexpr UINT16 HELI_ROPE_JUMP_FRAME = 54;
// over its place it moves so many cells a second until the rope is right over the spot
constexpr double HELI_DROP_TRIM_SPEED = 8;
// nearer than so many tiles it goes down for it; so near it slides, without a turn
constexpr double HELI_DROP_DOWN_TILES  = 10;
constexpr double HELI_DROP_SLIDE_TILES = 5;

// the engines run down to this share while it falls
constexpr double HELI_FALL_SPIN = 0.55;

// whether a blast of this radius reaches a tile so far away: as SpreadEffect()
// counts, a step aside costs one and a half
bool BlastReachesTile(INT32 const dx, INT32 const dy, INT32 const radius)
{
	INT32 const far = std::max(std::abs(dx), std::abs(dy)), aslant = std::min(std::abs(dx), std::abs(dy));
	return 2 * far + aslant <= 2 * radius;
}

// what only the picture and the sound need, by the soldier's id; not saved
struct HelicopterClock
{
	UINT32 last       = 0; // the clock of the last update
	double sway       = 0; // how much of the sway shows, 0-1
	double sway_time  = 0; // seconds into it
	INT32  storey     = 0; // the storey its crew last looked from
	UINT32 landing_next = 0; // the clock of its next try to land by itself
	bool   landing_said = false; // that it looks for a place to land
	double turn       = 0; // seconds into the hull's next step
	double fuel       = 0; // spent, but not taken from the tank yet
	GridNo resume     = NOWHERE; // where an interrupt stopped its flight to
	UINT32 looked     = 0; // the clock its crew last looked around on its way
	UINT32 footprint_try = 0; // the clock its place on the map was last put right
	UINT32 sound      = NO_SAMPLE;
	UINT32 sound_time = 0; // the clock its volume was last set
	// its gun
	GridNo gun_target = NOWHERE; // what it points at; NOWHERE: ahead
	INT8   gun_level  = 0; // the storey there
	UINT32 gun_order  = 0; // the clock it was aimed there, ...
	UINT32 gun_aimed  = 0; // ... and last had to be on it
	UINT32 gun_time   = 0; // the clock of its last step
	UINT8  gun_hull   = 0xff; // the hull's direction it last turned with
	bool   fires      = false; // the last update's HelicopterFires()
	// the side gun that waits: how far it is from straight out, clockwise, and its angle
	INT8   idle_gun_turn = 0;
	UINT8  idle_gun_step = 0;
	// soldiers go down a rope out of it
	bool   drops       = false;
	UINT8  drop_hull   = 0; // one of "dropDirections"
	double drop_height = 0;
	GridNo drop_grid   = NOWHERE; // over it at ...
	double drop_x      = 0;       // ... these cells
	double drop_y      = 0;
	bool   door_opens  = false;
	double door        = 0;       // 0 shut - 1 open
	struct Rope
	{
		double             out = 0;       // pixels of it out of the winch
		SOLDIERTYPE const* man = nullptr; // the last one who went down
	};
	Rope   ropes[HELI_MOST_ROPES];
	// ... or over its ramp
	bool   ramp        = false;
	double extensions  = 0;       // 0 folded - 1 on the ground
	double clamshell   = 0;       // the doors behind the ramp, 0 shut - 1 open
	std::vector<HelicopterDropView::Walker> walkers;
	// a side gun that covers them: how it points, as idle_gun_*, and the way it swings to
	struct Cover
	{
		bool   on      = false;
		INT8   turn    = 0;
		UINT8  step    = 0;
		INT8   to_turn = 0;
		UINT8  to_step = 0;
		UINT32 time    = 0;     // the clock of its last step
		bool   fires   = false;
		UINT32 since   = 0;     // the clock of its burst's or pause's beginning ...
		UINT32 ms      = 0;     // ... and how long that lasts
		UINT32 delay   = 0;     // how long after the first gun this one begins
	};
	Cover  cover[2];            // of each of "sideGuns"
	// its fall
	bool           falls     = false; // fall is set
	bool           holds     = false; // it is counted in ubAttackBusyCount
	bool           no_wreck  = false;
	INT8           level     = 0; // where it blows up: the ground or a roof
	double         fall_time = 0; // seconds since it was hit
	UINT32         puff      = 0; // the clock of its last smoke
	SOLDIERTYPE*   attacker  = nullptr;
	HelicopterFall fall{};
};
HelicopterClock g_helicopter_clocks[TOTAL_SOLDIERS];


void HelicopterSays(SOLDIERTYPE const& s, ST::string const& text)
{
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, AircraftText(s, text));
}


void StopRotorSound(HelicopterClock& c)
{
	if (c.sound == NO_SAMPLE) return;
	SoundStop(c.sound);
	c.sound = NO_SAMPLE;
}


// the rotor is heard as loud as it turns fast, and as near as it is
void UpdateRotorSound(SOLDIERTYPE const& s, HelicopterLook const& look, HelicopterClock& c, UINT32 const now)
{
	double const share = HelicopterRotorShare(s.helicopter.spin);
	if (share < 0.02 || look.rotor_sound.empty())
	{
		StopRotorSound(c);
		return;
	}
	if (now - c.sound_time < 100) return;
	bool const playing = c.sound != NO_SAMPLE && SoundIsPlaying(c.sound);
	if (!playing && now - c.sound_time < 1000 && c.sound_time != 0) return; // (no sound: tries again now and then)
	c.sound_time = now;
	INT8 const loud = INT8(LOWVOLUME + std::lround((HIGHVOLUME - LOWVOLUME) * share));
	if (playing)
	{
		SoundSetVolume(c.sound, CalculateSoundEffectsVolume(SoundVolume(loud, s.sGridNo)));
	}
	else
	{
		c.sound = PlayLocationJA2Sample(s.sGridNo, look.rotor_sound, loud, LOOPING);
	}
}


// what the crew sees changes with the height
void HelicopterCrewLooks(SOLDIERTYPE const& s)
{
	if (gTacticalStatus.uiFlags & LOADING_SAVED_GAME) return;
	VEHICLETYPE const& v = GetVehicle(s.bVehicleID);
	CFOR_EACH_PASSENGER(v, i)
	{
		SOLDIERTYPE& c = **i;
		if (c.bLife >= OKLIFE && c.bInSector) HandleSight(c, SIGHT_LOOK | SIGHT_RADIO);
	}
}


void ShowHelicopterHeight(SOLDIERTYPE& s, double const height)
{
	s.dHeightAdjustment = FLOAT(std::max(0.0, height));
	s.sHeightAdjustment = INT16(std::lround(s.dHeightAdjustment));
}


// Somebody able to fly it is in the Pilot's seat, and it is our turn
bool HelicopterObeys(SOLDIERTYPE const& s, bool const explain)
{
	if (s.bLife <= 0 || !s.bInSector || s.sGridNo == NOWHERE) return false;
	if (HelicopterFires(s)) return false; // (first the shot)
	if (gTacticalStatus.uiFlags & INCOMBAT &&
		(gTacticalStatus.ubCurrentTeam != OUR_TEAM || !OK_INTERRUPT_MERC(&s))) return false;
	if (CarCanMove(GetVehicle(s.bVehicleID))) return true;
	if (explain) HelicopterSays(s, "The helicopter needs somebody fit to fly in the Pilot's seat.");
	return false;
}


// The whole crew its type needs is in its seats: it may start and fly. (To land and to
// stop its engines the Pilot is enough.)
bool HelicopterCrewFlies(SOLDIERTYPE const& s, bool const explain)
{
	ST::string const why = WhyHelicopterCrewCantFly(GetVehicle(s.bVehicleID), false);
	if (!why.empty() && explain) HelicopterSays(s, why);
	return why.empty();
}


bool PayForHelicopter(SOLDIERTYPE& s, UINT8 const ap)
{
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) return true;
	if (!EnoughPoints(&s, ap, 0, TRUE)) return false;
	DeductPoints(&s, ap, 0);
	return true;
}


// (the list of the heights may be shorter than in the saved game)
void CheckHeightStep(HelicopterState& h, HelicopterLook const& look)
{
	h.height_step = UINT8(std::min<size_t>(h.height_step, look.flight_heights.size() - 1));
}


ST::string FlightHeightText(HelicopterLook const& look, UINT8 const step)
{
	if (look.flight_heights.size() == 1) return ST::format("flight height {} pixels", look.flight_heights[step]);
	return ST::format("flight height {} of {} ({} pixels)", step + 1, look.flight_heights.size(), look.flight_heights[step]);
}

}


// ---- the flight to another place, without the game around it

namespace {

double CellOfColumn(GridNo const g) { return g % WORLD_COLS * CELL_X_SIZE + CELL_X_SIZE / 2.0; }
double CellOfRow(GridNo const g)    { return g / WORLD_COLS * CELL_Y_SIZE + CELL_Y_SIZE / 2.0; }

// clockwise from the hull to the course, in steps of the 32 directions, -16 to 16
double StepsToCourse(double const dx, double const dy, UINT8 const hull)
{
	return std::remainder(std::atan2(dx, -dy) / HELI_TWO_PI * 32 - hull, 32.0);
}

// from tile to tile
double TilesBetween(GridNo const from, GridNo const to)
{
	return std::hypot(from % WORLD_COLS - to % WORLD_COLS, from / WORLD_COLS - to / WORLD_COLS);
}

}


UINT8 HelicopterCourse(double const dx, double const dy)
{
	return UINT8(INT32(std::lround(std::atan2(dx, -dy) / HELI_TWO_PI * 32) + 32) % 32);
}


UINT8 HelicopterGameDirection(UINT8 const hull)
{
	return (hull + 2) / 4 % NUM_WORLD_DIRECTIONS;
}


bool AdvanceHelicopterFlight(HelicopterState& h, HelicopterLook const& look, HelicopterPlace& p, double seconds)
{
	bool   const brakes = h.flags & HELI_BRAKES;
	double const gain   = brakes ? HELI_BRAKE_GAIN : HELI_FLIGHT_GAIN;
	double const top    = look.flight_speed * CELL_X_SIZE;
	double const x      = CellOfColumn(h.target);
	double const y      = CellOfRow(h.target);
	// always the same short steps: its course does not depend on the frame rate
	while (seconds > 1e-9)
	{
		double const dt = std::min(seconds, 0.005);
		seconds -= dt;

		double const dx   = x - p.x;
		double const dy   = y - p.y;
		double const left = std::hypot(dx, dy);
		if (left < 0.25 && std::hypot(h.vx, h.vy) < 10)
		{
			p.x  = x;
			p.y  = y;
			h.vx = 0;
			h.vy = 0;
			return true;
		}

		bool flies = true;
		if (!brakes && left > HELI_SLIDE_CELLS)
		{
			double const off = StepsToCourse(dx, dy, p.hull);
			if (std::fabs(off) > 0.6) // (not to and fro on the border of two)
			{
				p.turn += dt;
				if (p.turn >= HELI_HULL_STEP_SECONDS)
				{
					p.turn -= HELI_HULL_STEP_SECONDS;
					p.hull  = UINT8((p.hull + (off > 0 ? 1 : 31)) % 32);
				}
			}
			else
			{
				p.turn = 0;
			}
			flies = std::fabs(off) <= HELI_COURSE_STEPS;
		}

		// as fast as it can still stop there
		double const speed = flies && left > 1e-6 ? std::min(top, std::sqrt(2 * HELI_BRAKE_SHARE * gain * left)) : 0;
		double const wx = speed != 0 ? dx / left * speed : 0;
		double const wy = speed != 0 ? dy / left * speed : 0;
		// harder when it is too fast to stop there, its place changed on the way
		double const closing = left > 1e-6 ? (h.vx * dx + h.vy * dy) / left : 0;
		double const most    = closing > 0 ? std::clamp(1.1 * closing * closing / (2 * left), gain, HELI_BRAKE_GAIN) : gain;
		double const change  = std::hypot(wx - h.vx, wy - h.vy);
		double const share   = change > most * dt ? most * dt / change : 1;
		h.vx = FLOAT(h.vx + (wx - h.vx) * share);
		h.vy = FLOAT(h.vy + (wy - h.vy) * share);
		p.x += h.vx * dt;
		p.y += h.vy * dt;
	}
	return false;
}


GridNo HelicopterBrakingTile(HelicopterState const& h, HelicopterPlace const& p)
{
	double const speed = std::hypot(h.vx, h.vy);
	double const way   = speed * speed / (2 * HELI_BRAKE_SHARE * HELI_BRAKE_GAIN);
	if (h.flags & HELI_ON_ITS_WAY && way >= std::hypot(CellOfColumn(h.target) - p.x, CellOfRow(h.target) - p.y)) return h.target;
	double const x = speed > 1e-3 ? p.x + h.vx / speed * way : p.x;
	double const y = speed > 1e-3 ? p.y + h.vy / speed * way : p.y;
	INT32 const column = std::clamp(INT32(x / CELL_X_SIZE), 0, WORLD_COLS - 1);
	INT32 const row    = std::clamp(INT32(y / CELL_Y_SIZE), 0, WORLD_ROWS - 1);
	return GridNo(row * WORLD_COLS + column);
}


std::vector<GridNo> HelicopterLineTiles(GridNo const from, GridNo const to)
{
	std::vector<GridNo> tiles;
	INT32 const x0 = from % WORLD_COLS;
	INT32 const y0 = from / WORLD_COLS;
	INT32 const dx = to % WORLD_COLS - x0;
	INT32 const dy = to / WORLD_COLS - y0;
	INT32 const n  = std::max(std::abs(dx), std::abs(dy));
	for (INT32 i = 1; i <= n; ++i)
	{
		INT32 const x = x0 + INT32(std::lround(double(dx) * i / n));
		INT32 const y = y0 + INT32(std::lround(double(dy) * i / n));
		tiles.push_back(GridNo(y * WORLD_COLS + x));
	}
	return tiles;
}


INT16 HelicopterWayAP(HelicopterLook const& look, GridNo const from, GridNo const to)
{
	// (a hair over a whole number is not the next one)
	return INT16(std::ceil(std::max(0.0, TilesBetween(from, to) * look.flight_ap_per_tile - 0.01)));
}


double HelicopterRotorShare(double const spin)
{
	double const u = std::clamp(spin, 0.0, 1.0);
	return std::pow(u * u * (3 - 2 * u), 1.3);
}


double HelicopterWantedHeight(HelicopterState const& h, HelicopterLook const& look, double const rope_height)
{
	// (on the ground it waits for the full speed)
	if (h.order != HELI_FLYING || (h.spin < 1 && h.height <= 0)) return 0;
	if (rope_height > 0) return rope_height;
	size_t const step = std::min<size_t>(h.height_step, look.flight_heights.size() - 1);
	return look.flight_heights[step];
}


double HelicopterClearHeight(HelicopterLook const& look)
{
	return std::min<double>(WALL_HEIGHT, look.flight_heights.front() / 2.0);
}


HelicopterDropPlace HelicopterPlaceForDrop(VehiclePoint const& rope, double const units_per_metre, UINT8 const hull, GridNo const spot, double const rope_top)
{
	double dx, dy;
	INT16  up;
	VehiclePointPlace(rope, hull, units_per_metre, dx, dy, up);
	// (a cell to the east is 2 pixels right and 1 down, one to the south 2 left and 1 down)
	double const x = CellOfColumn(spot) - HELI_ROPE_LEFT / 4 - dx;
	double const y = CellOfRow(spot)    + HELI_ROPE_LEFT / 4 - dy;
	INT32 const column = INT32(std::floor(x / CELL_X_SIZE));
	INT32 const row    = INT32(std::floor(y / CELL_Y_SIZE));
	bool  const inside = 0 <= row && row < WORLD_ROWS && 0 <= column && column < WORLD_COLS;
	return HelicopterDropPlace{ inside ? GridNo(row * WORLD_COLS + column) : GridNo(NOWHERE), x, y, rope_top - up };
}


VehiclePoint HelicopterRopePoint(HelicopterLook const& look, size_t const rope, UINT8 const hull)
{
	VehiclePoint const& p = look.rope_points[rope];
	return VehiclePoint{ p.forward, hull == look.drop_directions[1] ? -p.right : p.right, p.up };
}


double HelicopterRampLength(HelicopterLook const& look, double const units_per_metre)
{
	return look.ramp_way.empty() ? 0 : (look.ramp_way.front().forward - look.ramp_way.back().forward) * units_per_metre;
}


VehiclePoint HelicopterRampPoint(HelicopterLook const& look, double const units_per_metre, size_t const file, double const cells)
{
	std::vector<VehiclePoint> const& way = look.ramp_way;
	double const forward = std::clamp(way.front().forward - cells / units_per_metre, way.back().forward, way.front().forward);
	size_t i = 1;
	while (i + 1 != way.size() && forward < way[i].forward) ++i;
	VehiclePoint const& a = way[i - 1];
	VehiclePoint const& b = way[i];
	double const share = (a.forward - forward) / (a.forward - b.forward);
	double const right = a.right + (b.right - a.right) * share;
	return VehiclePoint{ forward, file == 0 ? right : -right, a.up + (b.up - a.up) * share };
}


std::array<GridNo, 2> HelicopterRampTiles(HelicopterLook const& look, double const units_per_metre, UINT8 const hull, GridNo const base)
{
	std::array<GridNo, 2> tiles;
	for (size_t file = 0; file != 2; ++file)
	{
		double dx, dy;
		INT16  up;
		VehiclePointPlace(HelicopterRampPoint(look, units_per_metre, file, 1e9), hull, units_per_metre, dx, dy, up);
		INT32 const column = base % WORLD_COLS + INT32(std::lround(dx / CELL_X_SIZE));
		INT32 const row    = base / WORLD_COLS + INT32(std::lround(dy / CELL_Y_SIZE));
		bool  const inside = 0 <= row && row < WORLD_ROWS && 0 <= column && column < WORLD_COLS;
		tiles[file] = inside ? GridNo(row * WORLD_COLS + column) : GridNo(NOWHERE);
	}
	if (tiles[0] == tiles[1]) tiles[1] = NOWHERE; // (a ramp for one file)
	return tiles;
}


std::vector<GridNo> HelicopterDropSpots(HelicopterLook const& look, double const units_per_metre, UINT8 const hull, GridNo const first, HelicopterFreeSpot const& free)
{
	std::vector<GridNo> spots{ first };
	double x0, y0;
	INT16  up;
	VehiclePointPlace(HelicopterRopePoint(look, 0, hull), hull, units_per_metre, x0, y0, up);
	for (size_t i = 1; i != look.rope_points.size(); ++i)
	{
		double x, y;
		VehiclePointPlace(HelicopterRopePoint(look, i, hull), hull, units_per_metre, x, y, up);
		x = (x - x0) / CELL_X_SIZE;
		y = (y - y0) / CELL_Y_SIZE;
		// (the ropes may be nearer to each other than two tiles: never the same one)
		INT32 const cx = INT32(std::lround(x)), cy = INT32(std::lround(y));
		GridNo best      = NOWHERE;
		double best_away = 0;
		for (INT32 dy = cy - 1; dy <= cy + 1; ++dy)
		{
			for (INT32 dx = cx - 1; dx <= cx + 1; ++dx)
			{
				INT32 const column = first % WORLD_COLS + dx, row = first / WORLD_COLS + dy;
				if (column < 0 || WORLD_COLS <= column || row < 0 || WORLD_ROWS <= row) continue;
				GridNo const g    = GridNo(row * WORLD_COLS + column);
				double const away = std::hypot(dx - x, dy - y);
				if (best != NOWHERE && away >= best_away) continue;
				if (std::find(spots.begin(), spots.end(), g) != spots.end() || !free(g)) continue;
				best      = g;
				best_away = away;
			}
		}
		spots.push_back(best);
	}
	return spots;
}


GridNo HelicopterDropCentre(HelicopterLook const& look, double const units_per_metre, UINT8 const hull, GridNo const wanted, HelicopterFreeSpot const& free)
{
	std::vector<GridNo> const straight = HelicopterDropSpots(look, units_per_metre, hull, wanted, [](GridNo) { return true; });
	GridNo best      = NOWHERE;
	double best_cost = 0;
	for (INT32 dy = -HELI_DROP_TILES; dy <= HELI_DROP_TILES; ++dy)
	{
		for (INT32 dx = -HELI_DROP_TILES; dx <= HELI_DROP_TILES; ++dx)
		{
			INT32 const column = wanted % WORLD_COLS + dx, row = wanted / WORLD_COLS + dy;
			if (column < 0 || WORLD_COLS <= column || row < 0 || WORLD_ROWS <= row) continue;
			double cost = std::hypot(dx, dy);
			if (best != NOWHERE && cost >= best_cost) continue;
			GridNo const g = GridNo(row * WORLD_COLS + column);
			if (!free(g)) continue;
			std::vector<GridNo> const spots = HelicopterDropSpots(look, units_per_metre, hull, g, free);
			for (size_t i = 1; i != spots.size(); ++i)
			{
				// a rope less costs more than one aslant
				if (spots[i] == NOWHERE) cost += 4;
				else if (straight[i] != NOWHERE && spots[i] - g != straight[i] - wanted) cost += 1.5;
			}
			if (best != NOWHERE && cost >= best_cost) continue;
			best      = g;
			best_cost = cost;
		}
	}
	return best;
}


INT32 HelicopterRopeRise(UINT16 const frame, INT32 const gap)
{
	if (gap <= 0 || frame >= HELI_ROPE_JUMP_FRAME) return 0;
	if (frame <= HELI_ROPE_FIRST_FRAME) return gap;
	double const left = double(HELI_ROPE_JUMP_FRAME - frame) / (HELI_ROPE_JUMP_FRAME - HELI_ROPE_FIRST_FRAME);
	return INT32(std::lround(gap * left));
}


double HelicopterFallSeconds(double const height)
{
	return HELI_FALL_SECONDS * std::sqrt(std::max(height, 10.0) / 200);
}


double HelicopterFallSteps(double const hull, UINT8 const direction, double const height)
{
	double const wanted = std::min(HELI_FALL_STEPS * height / 200, HELI_FALL_MOST_STEPS);
	double const first  = std::fmod(direction * 4 - hull + 64, 32.0);
	// (never against the clock: from just above the ground a little turn at most)
	return first + 32 * std::max(0.0, std::round((wanted - first) / 32));
}


HelicopterFallPoint HelicopterFallAt(HelicopterFall const& f, double const seconds)
{
	double const u  = std::clamp(seconds / f.seconds, 0.0, 1.0);
	double const dx = f.x1 - f.x0;
	double const dy = f.y1 - f.y0;
	// a curve from its flight's course to the crash place; the way it had there is
	// shorter than its speed, so it can't fly past it and come back
	double const start = std::hypot(f.vx, f.vy) * f.seconds;
	double const most  = 3 * std::hypot(dx, dy);
	double const share = start > most ? most / start * f.seconds : f.seconds;
	double const a = u * (1 - u) * (1 - u);
	double const b = u * u * (3 - 2 * u);
	double const c = u * u * (u - 1) * 0.5;
	HelicopterFallPoint p;
	p.x    = f.x0 + f.vx * share * a + dx * (b + c);
	p.y    = f.y0 + f.vy * share * a + dy * (b + c);
	p.z    = f.z0 + (f.z1 - f.z0) * u * u;
	p.hull = UINT8(INT32(std::floor(f.hull + f.steps * u * u + 0.5)) % 32);
	return p;
}


static void TurnRotors(HelicopterState& h, HelicopterLook const& look, double const seconds)
{
	double const share = HelicopterRotorShare(h.spin);
	// (the angle stays between two blades: 0 ... pitch, whichever way it turns)
	double const pitch = 360.0 / look.blades;
	double const turn  = share * look.rotor_speed * seconds;
	double const angle = std::fmod(h.rotor + (look.rotor_clockwise ? -turn : turn), pitch);
	h.rotor = FLOAT(angle < 0 ? angle + pitch : angle);
	h.tail  = FLOAT(std::fmod(h.tail  + share * look.tail_speed  * seconds, look.tail_repeat));
}


void AdvanceHelicopter(HelicopterState& h, HelicopterLook const& look, double seconds, double const rope_height)
{
	// to the lowest flight height in climbMs: half of the way it gets faster, half slower
	double const climb_seconds = look.climb_ms / 1000.0;
	double const gain  = 4 * look.flight_heights.front() / (climb_seconds * climb_seconds);
	double const top   = 2 * look.flight_heights.front() / climb_seconds;
	// always the same short steps: its course does not depend on the frame rate
	while (seconds > 1e-9)
	{
		double const dt = std::min(seconds, 0.005);
		seconds -= dt;

		// (off the ground the engines don't stop)
		if (h.order != HELI_ENGINES_OFF || h.height > 0)
		{
			h.spin = FLOAT(std::min(1.0, h.spin + dt * 1000 / look.spin_up_ms));
			if (h.spin > 0.9999f) h.spin = 1;
		}
		else
		{
			h.spin = FLOAT(std::max(0.0, h.spin - dt * 1000 / look.spin_down_ms));
			if (h.spin < 0.0001f) h.spin = 0;
		}

		double const wanted = HelicopterWantedHeight(h, look, rope_height);
		double const left   = wanted - h.height;
		// as fast as it can still stop there
		double const speed  = std::copysign(std::min(top, std::sqrt(2 * gain * std::fabs(left))), left);
		h.climb  = FLOAT(h.climb + std::clamp(speed - h.climb, -gain * dt, gain * dt));
		h.height = FLOAT(h.height + h.climb * dt);
		if (std::fabs(wanted - h.height) < 0.1 && std::fabs(h.climb) < 2 * gain * 0.1)
		{
			h.height = FLOAT(wanted);
			h.climb  = 0;
		}
		if (h.height <= 0)
		{
			h.height = 0;
			h.climb  = std::max(h.climb, 0.f);
		}

		TurnRotors(h, look, dt);
	}
}


void CheckHelicopterState(HelicopterState& h)
{
	auto const within = [](FLOAT& f, FLOAT const from, FLOAT const to)
	{
		if (!(f >= from && f <= to)) f = 0; // (also not a number)
	};
	if (h.order >= NUM_HELICOPTER_ORDERS) h.order = HELI_ENGINES_OFF;
	if (h.height_step >= 8) h.height_step = 0;
	within(h.spin,      0,    1);
	within(h.height,    0,  400);
	within(h.climb, -2000, 2000);
	within(h.rotor,     0,  360);
	within(h.tail,      0,  360);
	within(h.vx,    -1000, 1000);
	within(h.vy,    -1000, 1000);
	within(h.unpaid,    0,  100);
	bool   const holds   = h.flags & HELI_HOLDS_ABOVE;
	GridNo const airfield = holds && 0 < h.target && h.target < WORLD_MAX ? h.target : GridNo(0);
	UINT8 const above   = holds ? AEROPLANE_GOES_HOME | AEROPLANE_TURNED_BACK | AEROPLANE_MOVES | AEROPLANE_JUST_LEFT : 0;
	UINT8 const arrival = h.flags & (HELI_ARRIVAL_FLAGS | HELI_HOLDS_ABOVE | HELI_SHOT_AT | above);
	h.flags &= HELI_FLIGHT_FLAGS;
	if (h.target < 0 || WORLD_MAX <= h.target || h.order != HELI_FLYING) h.flags = 0;
	if (!(h.flags & HELI_ON_ITS_WAY))
	{
		h.flags  = 0;
		h.target = 0;
		h.vx     = 0;
		h.vy     = 0;
		h.unpaid = 0;
	}
	h.flags |= arrival;
	if (holds) h.target = airfield;
}


bool HelicopterWheelsUp(HelicopterState const& h)
{
	return h.height >= HELI_WHEELS_UP_HEIGHT || h.order == HELI_FALLING;
}


UINT16 MainRotorPhase(double const degrees, UINT8 const blades, UINT8 const hull_frame)
{
	// frame 0 is the hull turned by 45 degrees (docs, section 5), each next one 11.25
	// degrees clockwise; the pictures count anticlockwise from the world's x axis
	INT32 const own = INT32(std::lround(degrees * blades / 360 * HELI_ROTOR_PHASES));
	INT32 const eighth = HELI_ROTOR_PHASES / 8 * blades; // 45 degrees
	INT32 const p = (own + 3 * eighth - eighth / 4 * hull_frame) % HELI_ROTOR_PHASES;
	return UINT16(p < 0 ? p + HELI_ROTOR_PHASES : p);
}


RotorPicture MainRotorPicture(HelicopterState const& h, HelicopterLook const& look, UINT8 const hull_frame, UINT16 const smear_levels)
{
	UINT16 const phase = MainRotorPhase(h.rotor, look.blades, hull_frame);
	// the last level smears half the angle between two blades, each one before it
	// half as much
	double const arc = look.rotor_smear * HelicopterRotorShare(h.spin);
	double level_arc = 180.0 / look.blades;
	for (UINT16 level = smear_levels; level != 0; level_arc /= 2)
	{
		--level;
		if (arc * std::sqrt(2.0) < level_arc) continue;
		constexpr UINT16 PER_SMEAR = HELI_ROTOR_PHASES / HELI_SMEAR_PHASES;
		return { true, UINT16(level * HELI_SMEAR_PHASES + (phase + PER_SMEAR / 2) / PER_SMEAR % HELI_SMEAR_PHASES) };
	}
	return { false, phase };
}


RotorPicture RearRotorPicture(HelicopterState const& h, HelicopterLook const& look, UINT8 const hull_frame, UINT16 const smear_levels)
{
	HelicopterState rear = h;
	rear.rotor = -h.rotor;
	return MainRotorPicture(rear, look, hull_frame, smear_levels);
}


UINT8 HelicopterSideGunRest(UINT8 const hull_frame, bool const right)
{
	return (hull_frame + (right ? 8 : 24)) % 32;
}


bool HelicopterSideGunOverHull(UINT8 const hull_frame, bool const right)
{
	// (the windows are before the hull's middle: at 16 and 17, with the nose to the viewer,
	// the gun is still in front; measured in all directions, docs/mh-47e-chinook-pipeline-plan.md, B4)
	UINT8 const mirrored = right ? hull_frame % 32 : (32 - hull_frame % 32) % 32;
	return 1 <= mirrored && mirrored <= 17;
}


RotorPicture TailRotorPicture(HelicopterState const& h, HelicopterLook const& look, UINT8 const hull_frame, UINT16 const phases)
{
	INT32 const phase = INT32(std::lround(h.tail / look.tail_repeat * phases)) % std::max<INT32>(phases, 1);
	return { HelicopterRotorShare(h.spin) >= HELI_TAIL_SMEAR_SHARE, UINT16(hull_frame * phases + phase) };
}


HelicopterLook const* HelicopterLookOf(SOLDIERTYPE const& s)
{
	if (!IsModelHelicopterBody(s.ubBodyType) || !(s.uiStatusFlags & SOLDIER_VEHICLE)) return NULL;
	if (s.bVehicleID < 0 || s.bVehicleID >= INT32(pVehicleList.size())) return NULL;
	VEHICLETYPE const& v = pVehicleList[s.bVehicleID];
	if (!v.fValid) return NULL;
	auto const& look = GCM->getVehicle(v.ubVehicleType)->helicopter_look;
	return look ? &*look : NULL;
}


bool HelicopterIsParked(SOLDIERTYPE const& s)
{
	return !IsModelHelicopterBody(s.ubBodyType) ||
		(s.helicopter.order == HELI_ENGINES_OFF && s.helicopter.spin <= 0 && s.helicopter.height <= 0);
}


bool HelicopterOnGround(SOLDIERTYPE const& s)
{
	return !IsModelHelicopterBody(s.ubBodyType) || s.helicopter.height <= 0;
}


bool HelicopterDrawnInAir(SOLDIERTYPE const& s)
{
	// (from its beginning on: the runway before it is empty, its wings pass over what is beside it)
	if (AeroplaneIsOnRunwayFilm(s)) return true;
	if (s.helicopter.height <= 0) return false;
	HelicopterLook const* const look = HelicopterLookOf(s);
	return look && s.helicopter.height >= HelicopterClearHeight(*look);
}


bool HasGroundFootprint(SOLDIERTYPE const& s)
{
	if (AeroplaneIsOnRunwayFilm(s)) return false;
	if (s.helicopter.order == HELI_FALLING) return false;
	return s.helicopter.order != HELI_FLYING || !HelicopterDrawnInAir(s);
}


bool HelicopterMayTurn(SOLDIERTYPE const& s)
{
	return AircraftMayDrive(s) || !HasGroundFootprint(s);
}


FLOAT HelicopterHeightUnits(SOLDIERTYPE const& s)
{
	return IsModelHelicopterBody(s.ubBodyType) ? FLOAT(CONVERT_PIXELS_TO_HEIGHTUNITS(s.helicopter.height)) : 0.f;
}


double HelicopterRotorShareOf(SOLDIERTYPE const& s)
{
	return IsModelHelicopterBody(s.ubBodyType) ? HelicopterRotorShare(s.helicopter.spin) : 0;
}


// its footprint on the ground when it points there; null: it has none
static DB_STRUCTURE_REF const* HelicopterFootprint(SOLDIERTYPE const& s, UINT8 const direction)
{
	UINT16 const surface = GetSoldierAnimationSurface(&s);
	if (surface == INVALID_ANIMATION_SURFACE) return nullptr;
	STRUCTURE_FILE_REF const* const file = GetAnimationStructureRef(&s, surface, s.usAnimState);
	return file ? &file->pDBStructureRef[OneCDirection(direction)] : nullptr;
}


bool HelicopterMayLandAt(SOLDIERTYPE const& s, GridNo const grid, UINT8 const direction)
{
	if (grid < 0 || WORLD_MAX <= grid || !GridNoOnVisibleWorldTile(grid)) return false;
	if (GetSoldierAnimationSurface(&s) == INVALID_ANIMATION_SURFACE) return false;
	DB_STRUCTURE_REF const* const file = HelicopterFootprint(s, direction);
	if (!file) return !Water(grid);
	DB_STRUCTURE_REF const& footprint = *file;
	for (UINT8 i = 0; i != footprint.pDBStructure->ubNumberOfTiles; ++i)
	{
		INT32 const g = grid + footprint.ppTile[i]->sPosRelToBase;
		if (g < 0 || WORLD_MAX <= g || Water(GridNo(g))) return false;
	}
	// (nothing and nobody there, and all of it on one level)
	return OkayToAddStructureToWorld(grid, 0, &footprint, GetStructureID(&s));
}


bool HelicopterMayLandHere(SOLDIERTYPE const& s)
{
	return HelicopterMayLandAt(s, s.sGridNo, s.bDirection);
}


bool HelicopterFlies(SOLDIERTYPE const& s)
{
	return !HasGroundFootprint(s);
}


bool HelicopterIsOnItsWay(SOLDIERTYPE const& s)
{
	// (high above its sector this flag is AEROPLANE_MOVES)
	return IsModelHelicopterBody(s.ubBodyType) && (s.helicopter.flags & (HELI_ON_ITS_WAY | HELI_HOLDS_ABOVE)) == HELI_ON_ITS_WAY;
}


bool HelicopterMayFly(SOLDIERTYPE const& s)
{
	return HelicopterFlies(s) && s.sBreathRed > 0 && HelicopterObeys(s, false) && HelicopterCrewFlies(s, false);
}


bool HelicopterTooDamaged(SOLDIERTYPE const& s)
{
	return IsModelHelicopterBody(s.ubBodyType) && s.bLife < GetHelicopterFlightMinCondition();
}


INT8 TargetLevelOf(SOLDIERTYPE const& s)
{
	return HelicopterFlies(s) ? TARGET_LEVEL_AIR : s.bLevel;
}


SOLDIERTYPE* FlyingHelicopterOver(GridNo const grid)
{
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!(s->uiStatusFlags & SOLDIER_VEHICLE) || !HelicopterFlies(*s)) continue;
		if (s->sGridNo == grid) return s;
		DB_STRUCTURE_REF const* const footprint = HelicopterFootprint(*s, s->bDirection);
		if (!footprint) continue;
		for (UINT8 i = 0; i != footprint->pDBStructure->ubNumberOfTiles; ++i)
		{
			if (s->sGridNo + footprint->ppTile[i]->sPosRelToBase == grid) return s;
		}
	}
	return NULL;
}


// the bottom of its hull above the world's bottom, in height units
static INT32 HelicopterHullBottom(SOLDIERTYPE const& s)
{
	return INT32(HelicopterHeightUnits(s)) + CONVERT_PIXELS_TO_HEIGHTUNITS(gpWorldLevelData[s.sGridNo].sHeight);
}


// a cell of a footprint at a height above the hull's bottom, in height units
static bool FootprintHolds(DB_STRUCTURE_REF const& footprint, INT32 const offset, INT8 const x, INT8 const y, INT32 const height)
{
	if (height < 0) return false;
	INT32 const cube = CONVERT_HEIGHTUNITS_TO_INDEX(height);
	if (cube >= PROFILE_Z_SIZE) return false;
	for (UINT8 i = 0; i != footprint.pDBStructure->ubNumberOfTiles; ++i)
	{
		DB_STRUCTURE_TILE const& t = *footprint.ppTile[i];
		if (t.sPosRelToBase == offset && t.Shape[x][y] & 1 << cube) return true;
	}
	return false;
}


bool HelicopterHullAt(SOLDIERTYPE const& s, GridNo const grid, INT8 const los_x, INT8 const los_y, INT32 const height)
{
	DB_STRUCTURE_REF const* const footprint = HelicopterFootprint(s, s.bDirection);
	return footprint && FootprintHolds(*footprint, grid - s.sGridNo, los_x, los_y, height - HelicopterHullBottom(s));
}


INT32 HighestFlyingHelicopterTop()
{
	INT32 top = 0;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!(s->uiStatusFlags & SOLDIER_VEHICLE) || !HelicopterFlies(*s) || s->sGridNo == NOWHERE) continue;
		top = std::max(top, HelicopterHullBottom(*s) + WALL_HEIGHT_UNITS);
	}
	return top;
}


INT16 HelicopterBlastHeight(SOLDIERTYPE const& s)
{
	return HelicopterFlies(s) ? INT16(s.helicopter.height + WALL_HEIGHT / 2) : 0;
}


SOLDIERTYPE* FlyingHelicopterWith(SOLDIERTYPE const& s)
{
	if (!(s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER))) return NULL;
	if (s.iVehicleId < 0 || s.iVehicleId >= INT32(pVehicleList.size())) return NULL;
	VEHICLETYPE const& v = pVehicleList[s.iVehicleId];
	if (!v.fValid || !IsModelHelicopter(v)) return NULL;
	FOR_EACH_IN_TEAM(vs, OUR_TEAM)
	{
		if (vs->uiStatusFlags & SOLDIER_VEHICLE && vs->bVehicleID == s.iVehicleId) return HelicopterFlies(*vs) ? vs : NULL;
	}
	return NULL;
}


INT16 HelicopterFlightAP(SOLDIERTYPE const& s, GridNo const to)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	return look ? HelicopterWayAP(*look, s.sGridNo, to) : INT16(0);
}


bool HelicopterFlyTo(SOLDIERTYPE& s, GridNo const to)
{
	if (!HelicopterLookOf(s)) return false;
	if (!HelicopterFlies(s))
	{
		HelicopterSays(s, "The helicopter flies to another place when it is up in the air.");
		return false;
	}
	if (!HelicopterObeys(s, true) || !HelicopterCrewFlies(s, true)) return false;
	if (s.sBreathRed <= 0)
	{
		HelicopterSays(s, "The helicopter has no fuel.");
		return false;
	}
	bool const on_its_way = HelicopterIsOnItsWay(s);
	if (to < 0 || WORLD_MAX <= to || !GridNoOnVisibleWorldTile(to) || (to == s.sGridNo && !on_its_way)) return false;
	bool const combat = gTacticalStatus.uiFlags & INCOMBAT;
	if (combat && !EnoughPoints(&s, HelicopterFlightAP(s, to), 0, TRUE)) return false;

	HelicopterState& h = s.helicopter;
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	if (!on_its_way)
	{
		h.vx     = 0;
		h.vy     = 0;
		h.unpaid = 0;
		c.turn   = 0;
	}
	h.target = to;
	h.flags  = UINT8(combat ? HELI_ON_ITS_WAY | HELI_PAYS : HELI_ON_ITS_WAY);
	c.resume       = NOWHERE;
	c.landing_said = false;
	// (a turn on the spot goes over into the flight's own)
	s.bDesiredDirection = s.bDirection;
	fInterfacePanelDirty = DIRTYLEVEL2;
	SetUIBusy(&s);
	return true;
}


void StopHelicopterFlight(SOLDIERTYPE& s, bool const by_interrupt)
{
	if (!HelicopterIsOnItsWay(s)) return;
	HelicopterState& h = s.helicopter;
	if (h.flags & HELI_LANDS_ITSELF) return; // nobody there to stop it
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	if (h.flags & HELI_BRAKES)
	{
		// (an enemy came in sight: it doesn't fly on when the interrupt is over)
		if (!by_interrupt) c.resume = NOWHERE;
		return;
	}
	c.resume = by_interrupt ? h.target : GridNo(NOWHERE);
	GridNo const tile = HelicopterBrakingTile(h, HelicopterPlace{ s.dXPos, s.dYPos, s.ubHiResDirection, 0 });
	h.target = GridNoOnVisibleWorldTile(tile) ? tile : s.sGridNo;
	h.flags |= HELI_BRAKES;
}


bool ResumeHelicopterFlight(SOLDIERTYPE& soldier)
{
	// (the interrupted one may be somebody of its crew: he saw the enemy)
	SOLDIERTYPE* const aboard = FlyingHelicopterWith(soldier);
	SOLDIERTYPE&       s      = aboard ? *aboard : soldier;
	if (!HelicopterLookOf(s) || !HelicopterMayFly(s)) return false;
	HelicopterClock& c  = g_helicopter_clocks[s.ubID];
	GridNo const     to = c.resume;
	c.resume = NOWHERE;
	if (to == NOWHERE || (to == s.sGridNo && !HelicopterIsOnItsWay(s))) return false;
	if (!EnoughPoints(&s, HelicopterFlightAP(s, to), 0, FALSE)) return false;
	if (GetSelectedMan() != &s) SelectSoldier(&s, SELSOLDIER_NONE);
	return HelicopterFlyTo(s, to);
}


bool HelicopterMayDrop(SOLDIERTYPE const& s)
{
	if (!s.bActive || !s.bInSector || s.bLife <= 0 || s.sGridNo == NOWHERE || !HelicopterLookOf(s)) return false;
	// (for its ramp it lands)
	HelicopterClock const& c = g_helicopter_clocks[s.ubID];
	if (c.drops && c.ramp && s.helicopter.order == HELI_ENGINES_ON) return true;
	return s.helicopter.order == HELI_FLYING && HelicopterFlies(s);
}


namespace {

bool HelicopterHasRamp(SOLDIERTYPE const& s)
{
	return GetHelicopterLayer(BodyHullSurface(s.ubBodyType), HelicopterLayer::RAMP) != NULL;
}


bool HelicopterHasDoors(SOLDIERTYPE const& s)
{
	return GetHelicopterLayer(BodyHullSurface(s.ubBodyType), HelicopterLayer::DOORS) != NULL || HelicopterHasRamp(s);
}


static bool HelicopterHasClamshell(SOLDIERTYPE const& s)
{
	return GetHelicopterLayer(BodyHullSurface(s.ubBodyType), HelicopterLayer::RAMP_DOOR_FAR) != NULL;
}


// who is in its doorway or on this rope now
SOLDIERTYPE const* HelicopterRopeMan(HelicopterClock const& c, size_t const rope = 0)
{
	SOLDIERTYPE const* const man = c.ropes[rope].man;
	return c.drops && man && man->bActive && man->bInSector && man->usAnimState == HELIDROP ? man : nullptr;
}


bool HelicopterRopesAreUp(HelicopterClock const& c)
{
	return std::all_of(std::begin(c.ropes), std::end(c.ropes), [](HelicopterClock::Rope const& r) { return r.out <= 0; });
}


void ForgetHelicopterRopes(HelicopterClock& c)
{
	for (HelicopterClock::Rope& r : c.ropes) r = HelicopterClock::Rope{};
}


// the ropes go with the men's animations and up after them, the door as it is ordered
void MoveHelicopterDoor(HelicopterClock& c, double const passed, double const door_seconds = HELI_DOOR_SECONDS, double const clamshell_seconds = 0)
{
	for (size_t i = 0; i != std::size(c.ropes); ++i)
	{
		double& out = c.ropes[i].out;
		if (SOLDIERTYPE const* const man = HelicopterRopeMan(c, i))
		{
			UINT16 const f = man->usAniFrame;
			out = f < HELI_ROPE_FIRST_FRAME ? HELI_ROPE_TOP * f / HELI_ROPE_FIRST_FRAME :
				HELI_ROPE_MORE + (f < HELI_ROPE_JUMP_FRAME ? HELI_ROPE_TOP : HELI_ROPE_REST);
		}
		else
		{
			out = std::max(0.0, out - HELI_ROPE_UP_SPEED * passed);
		}
	}
	bool const opens = c.drops && (c.door_opens || !HelicopterRopesAreUp(c));
	// (a ramp's extensions unfold when it is open and are folded before it shuts)
	// (clamshell doors are open before it and shut after it; without them that takes no time)
	if (opens || c.door <= 0)
	{
		double const step = clamshell_seconds > 0 ? passed / clamshell_seconds : 1;
		c.clamshell = std::clamp(c.clamshell + (opens ? step : -step), 0.0, 1.0);
	}
	if (opens ? c.clamshell >= 1 : c.extensions <= 0) c.door = std::clamp(c.door + (opens ? passed : -passed) / door_seconds, 0.0, 1.0);
	bool const unfold = opens && c.ramp && c.door >= 1;
	c.extensions = std::clamp(c.extensions + (unfold ? passed : -passed) / HELI_EXTENSION_SECONDS, 0.0, 1.0);
}


// those on the ramp walk on, each behind the one before him in his file
void MoveHelicopterWalkers(std::vector<HelicopterDropView::Walker>& walkers, double const length, double const passed)
{
	double limit[2] = { length, length };
	for (HelicopterDropView::Walker& w : walkers) // (in the order they came)
	{
		if (w.off) continue;
		w.cells = std::max(w.cells, std::min(w.cells + HELI_RAMP_WALK_SPEED * passed, limit[w.file]));
		limit[w.file] = w.cells - HELI_RAMP_WALK_GAP;
	}
}


// One of its side guns covers those who go down: short bursts, each a little elsewhere;
// when all are down it swings back. The hull hides what lies behind it. With a first gun
// it fires together with that one, a moment after it
void UpdateHelicopterCover(SOLDIERTYPE const& s, HelicopterSideGun const& gun, HelicopterClock::Cover& g, HelicopterClock::Cover const* const first, bool const covers, UINT32 const now)
{
	if (covers && !g.on)
	{
		g       = HelicopterClock::Cover{};
		g.on    = true;
		g.since = now;
	}
	if (!g.on) return;

	if (!covers)
	{
		g.fires   = false;
		g.to_turn = 0;
		g.to_step = 0;
		if (g.turn == 0 && g.step == 0) g.on = false;
	}
	else if (now - g.since >= g.ms && (g.fires || !first || (first->fires && now - first->since >= g.delay)))
	{
		g.fires = !g.fires;
		g.since = now;
		g.ms    = g.fires ? HELI_COVER_BURST_MS + Random(HELI_COVER_BURST_MS) : first ? HELI_COVER_PAUSE_MS / 2 : HELI_COVER_PAUSE_MS + Random(HELI_COVER_PAUSE_MS);
		g.delay = Random(HELI_COVER_DELAY_MS);
		if (g.fires)
		{
			// (its weapon's sound of the longest burst there is)
			ST::string const& sound = GCM->getWeapon(gun.item)->burstSound;
			for (INT32 shots = 10; shots != 0 && !sound.empty(); --shots)
			{
				ST::string const file = st_format_printf(sound, shots);
				if (!GCM->doesGameResExists(file)) continue;
				PlayLocationJA2SampleFromFile(s.sGridNo, file.c_str(), HIGHVOLUME, 1);
				break;
			}
		}
		else
		{
			UINT16 const surface = HelicopterSideGunSurface(BodyHullSurface(s.ubBodyType), gun.right);
			g.to_turn = INT8(INT32(Random(2 * HELI_COVER_SWING + 1)) - HELI_COVER_SWING);
			g.to_step = UINT8(std::min<INT32>(1 + Random(HELI_COVER_DOWN), std::max<INT32>(GetTankGunSteps(surface), 1) - 1));
		}
	}

	if (now - g.time < TankTurretStepMs(s)) return;
	g.time  = now;
	g.turn += g.turn < g.to_turn ? 1 : g.turn > g.to_turn ? -1 : 0;
	g.step  = NextGunStep(g.step, g.to_step);
}


void UpdateHelicopterCover(SOLDIERTYPE const& s, HelicopterLook const& look, HelicopterClock& c, UINT32 const now)
{
	bool const covers = c.drops && c.door_opens && c.door >= 1;
	HelicopterClock::Cover const* first = NULL;
	for (size_t i = 0; i != std::min(look.side_guns.size(), std::size(c.cover)); ++i)
	{
		if (look.side_guns[i].item == 0) continue;
		UpdateHelicopterCover(s, look.side_guns[i], c.cover[i], first, covers, now);
		if (!first) first = &c.cover[i];
	}
}

}


INT32 HelicopterCoverFlashTime(SOLDIERTYPE const& s, size_t const side_gun)
{
	HelicopterClock const& c = g_helicopter_clocks[s.ubID];
	if (side_gun >= std::size(c.cover) || !c.cover[side_gun].on || !c.cover[side_gun].fires) return -1;
	return INT32(GetJA2Clock() - c.cover[side_gun].since);
}


void HelicopterSendsDown(SOLDIERTYPE& s, SOLDIERTYPE const& man, size_t const rope)
{
	if (HelicopterHasDoors(s) && rope < HELI_MOST_ROPES) g_helicopter_clocks[s.ubID].ropes[rope].man = &man;
}


size_t HelicopterRopes(SOLDIERTYPE const& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	return look ? look->rope_points.size() : 0;
}


// how high it hovers for the ramp's end to lie on the roof there, pixels
static double HelicopterRampRoofHeight(GridNo const base, GridNo const tip)
{
	return WALL_HEIGHT + gpWorldLevelData[tip].sHeight - gpWorldLevelData[base].sHeight;
}


static double HelicopterUnitsPerMetre(SOLDIERTYPE const& s)
{
	return GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects.units_per_metre;
}


std::vector<GridNo> HelicopterDropSpots(SOLDIERTYPE const& s, GridNo const first, HelicopterFreeSpot const& free)
{
	return HelicopterDropSpots(*HelicopterLookOf(s), HelicopterUnitsPerMetre(s), g_helicopter_clocks[s.ubID].drop_hull, first, free);
}


GridNo HelicopterDropCentre(SOLDIERTYPE const& s, GridNo const wanted, HelicopterFreeSpot const& free)
{
	return HelicopterDropCentre(*HelicopterLookOf(s), HelicopterUnitsPerMetre(s), g_helicopter_clocks[s.ubID].drop_hull, wanted, free);
}


bool HelicopterShutsDoor(SOLDIERTYPE& s)
{
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	c.door_opens = false;
	return HelicopterRopesAreUp(c) && c.extensions <= 0 && c.door <= 0 && c.clamshell <= 0;
}


HelicopterDropView HelicopterDropShown(SOLDIERTYPE const& s)
{
	HelicopterClock const& c = g_helicopter_clocks[s.ubID];
	// (it starts and stops softly)
	auto const phase = [](double const share) { return UINT8(std::lround(share * share * (3 - 2 * share) * HELI_DOOR_PHASES)); };
	HelicopterDropView v{ phase(c.door), c.drops && !c.ramp && c.door >= 1, {},
		UINT8(std::lround(c.extensions * HELI_RAMP_EXTENSION_PHASES)), phase(c.clamshell), {} };
	if (c.drops && c.ramp) v.walkers = c.walkers;
	for (size_t i = 0; i != std::size(v.ropes); ++i) v.ropes[i] = { c.drops ? c.ropes[i].out : 0, HelicopterRopeMan(c, i) };
	return v;
}


// on a roof the helicopter is drawn over everything: he has to be drawn after its ramp
static bool HasJustLeftHelicopterRamp(SOLDIERTYPE const& man)
{
	if (man.bLevel == 0 || man.sGridNo == NOWHERE) return false;
	for (HelicopterClock const& c : g_helicopter_clocks)
	{
		if (!c.drops || !c.ramp) continue;
		for (HelicopterDropView::Walker const& w : c.walkers)
		{
			if (w.man == &man) return w.off;
		}
	}
	return false;
}


bool IsOnHelicopterRope(SOLDIERTYPE const& man)
{
	if (HasJustLeftHelicopterRamp(man)) return true;
	if (man.usAnimState != HELIDROP) return false;
	return std::any_of(std::begin(g_helicopter_clocks), std::end(g_helicopter_clocks),
		[&man](HelicopterClock const& c)
		{
			for (size_t i = 0; i != std::size(c.ropes); ++i)
			{
				if (HelicopterRopeMan(c, i) == &man) return true;
			}
			return false;
		});
}


// A drop begins: which way its hull points is up to the caller
static void BeginHelicopterDrop(HelicopterClock& c, bool const ramp)
{
	c.drops      = true;
	c.ramp       = ramp;
	c.walkers.clear();
	ForgetHelicopterRopes(c);
	c.door_opens = false;
	c.resume     = NOWHERE;
}


// It flies to its place (c.drop_*) and comes down to its height there. True: it hangs still.
static bool HelicopterComesToDropPlace(SOLDIERTYPE& s, HelicopterClock& c)
{
	HelicopterState& h = s.helicopter;
	bool const on_its_way = HelicopterIsOnItsWay(s);
	if (on_its_way ? h.target != c.drop_grid : s.sGridNo != c.drop_grid)
	{
		if (!on_its_way)
		{
			// first the ropes are in, for a longer way the door is shut too
			if (!HelicopterRopesAreUp(c)) return false;
			if (c.ramp || TilesBetween(s.sGridNo, c.drop_grid) > HELI_DROP_SLIDE_TILES) c.door_opens = false;
			if (!c.door_opens && (c.door > 0 || c.clamshell > 0)) return false;
			h.vx   = 0;
			h.vy   = 0;
			c.turn = 0;
		}
		h.unpaid = 0;
		h.target = c.drop_grid;
		h.flags  = UINT8(TilesBetween(s.sGridNo, c.drop_grid) <= HELI_DROP_SLIDE_TILES ? HELI_ON_ITS_WAY | HELI_BRAKES : HELI_ON_ITS_WAY);
		s.bDesiredDirection = s.bDirection;
		return false;
	}
	return !on_its_way && s.ubHiResDirection == c.drop_hull && h.climb == 0 && std::fabs(h.height - c.drop_height) < 1 &&
		std::hypot(s.dXPos - c.drop_x, s.dYPos - c.drop_y) <= 0.1;
}


bool HelicopterHoversForDrop(SOLDIERTYPE& s, SOLDIERTYPE const& next, GridNo const spot, INT8 const level)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || look->rope_points.empty() || spot < 0 || WORLD_MAX <= spot) return false;
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	double const upm = HelicopterUnitsPerMetre(s);
	auto const&  hulls = look->drop_directions;
	bool   const doors = HelicopterHasDoors(s);
	double const top = (next.ubBodyType == REGFEMALE ? HELI_ROPE_TOP_FEMALE : HELI_ROPE_TOP) +
		(doors ? HELI_ROPE_MORE : 0) + (level == SECOND_LEVEL ? WALL_HEIGHT : 0);

	if (!c.drops)
	{
		// (of the two the one with less to turn when it comes there)
		double const dx  = CellOfColumn(spot) - s.dXPos;
		double const dy  = CellOfRow(spot)    - s.dYPos;
		UINT8 const hull = std::hypot(dx, dy) > HELI_DROP_SLIDE_TILES * CELL_X_SIZE ? HelicopterCourse(dx, dy) : s.ubHiResDirection;
		auto const turn  = [hull](UINT8 const to) { return std::abs((to - hull + 48) % 32 - 16); };
		BeginHelicopterDrop(c, false);
		c.drop_hull = turn(hulls[0]) <= turn(hulls[1]) ? hulls[0] : hulls[1];
	}

	auto const visible = [](GridNo const g) { return g != NOWHERE && GridNoOnVisibleWorldTile(g); };
	HelicopterDropPlace p = HelicopterPlaceForDrop(HelicopterRopePoint(*look, 0, c.drop_hull), upm, c.drop_hull, spot, top);
	if (!visible(p.grid))
	{
		// at the map's edge there is room for it on the other side only
		UINT8 const other = c.drop_hull == hulls[0] ? hulls[1] : hulls[0];
		HelicopterDropPlace const q = HelicopterPlaceForDrop(HelicopterRopePoint(*look, 0, other), upm, other, spot, top);
		if (visible(q.grid))
		{
			c.drop_hull = other;
			p           = q;
		}
		else
		{
			p.grid = visible(spot) ? spot : s.sGridNo;
			p.x    = CellOfColumn(p.grid);
			p.y    = CellOfRow(p.grid);
		}
	}
	p.height += gpWorldLevelData[spot].sHeight - gpWorldLevelData[p.grid].sHeight;
	c.drop_height = std::clamp(p.height, HelicopterClearHeight(*look) + 5, 400.0); // (never in the way of those on the ground)

	c.drop_grid = p.grid;
	c.drop_x    = p.x;
	c.drop_y    = p.y;

	if (!HelicopterComesToDropPlace(s, c)) return false;
	if (!doors) return true;
	c.door_opens = true;
	return c.door >= 1 && HelicopterRopesAreUp(c);
}


void HelicopterEndsDrop(SOLDIERTYPE& s)
{
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	c.drops      = false;
	c.ramp       = false;
	c.walkers.clear();
	c.door_opens = false; // (still open: it shuts on the way up)
	ForgetHelicopterRopes(c);
}


bool HelicopterHasRampWay(SOLDIERTYPE const& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	return look && !look->ramp_way.empty() && HelicopterHasRamp(s) && s.sGridNo != NOWHERE;
}


// The game calls bushes and burnt stumps trees, too. At a roof it hangs one storey high: only
// those whose picture is higher than that are in its way
static bool HighTreeAt(GridNo const grid)
{
	FOR_EACH_STRUCTURE(s, grid, STRUCTURE_TREE)
	{
		STRUCTURE* const base = FindBaseStructure(s);
		if (!base) return true;
		LEVELNODE const* node = gpWorldLevelData[base->sGridNo].pStructHead;
		while (node && node->pStructureData != base) node = node->pNext;
		if (!node || node->usIndex >= NUMBEROFTILES) return true;
		TILE_ELEMENT const& tile = gTileDatabase[node->usIndex];
		if (-tile.hTileSurface->SubregionProperties(tile.usRegionIndex).sOffsetY > WALL_HEIGHT) return true;
	}
	return false;
}


// ... and slant roofs; all the flat ones are one storey high, it hangs over them
static bool SlantRoofAt(GridNo const grid)
{
	return TypeRangeExistsInRoofLayer(grid, FIRSTSLANTROOF, LASTSLANTROOF) != nullptr;
}


// something or somebody on the roof there
static bool RoofIsTakenAt(GridNo const grid)
{
	FOR_EACH_STRUCTURE(s, grid, STRUCTURE_BLOCKSMOVES)
	{
		if (s->sCubeOffset >= STRUCTURE_ON_ROOF) return true;
	}
	return false;
}


// nothing high stands where its clamshell doors open; over a roof only trees are higher
static bool HelicopterRampDoorsAreFree(HelicopterLook const& look, double const units_per_metre, HelicopterRampPlace const& p, INT8 const level)
{
	auto const& d = look.ramp_doors;
	if (d.side <= 0) return true;
	double const half = CELL_X_SIZE / 2.0 / units_per_metre; // (half a tile, no tile is left out)
	INT32  const n    = INT32(std::ceil((d.front - d.back) / half));
	INT32  const m    = INT32(std::ceil(2 * d.side / half));
	for (INT32 i = 0; i <= n; ++i)
	{
		for (INT32 k = 0; k <= m; ++k)
		{
			double dx, dy;
			INT16  up;
			VehiclePointPlace(VehiclePoint{ d.front + (d.back - d.front) * i / n, d.side * (2.0 * k / m - 1), 0 }, p.hull, units_per_metre, dx, dy, up);
			INT32 const column = p.grid % WORLD_COLS + INT32(std::lround(dx / CELL_X_SIZE));
			INT32 const row    = p.grid / WORLD_COLS + INT32(std::lround(dy / CELL_Y_SIZE));
			if (row < 0 || WORLD_ROWS <= row || column < 0 || WORLD_COLS <= column) return false;
			GridNo const g = GridNo(row * WORLD_COLS + column);
			if (level == FIRST_LEVEL ? FindStructure(g, STRUCTURE_ROOF | STRUCTURE_WALLSTUFF | STRUCTURE_TREE) != nullptr : HighTreeAt(g)) return false;
		}
	}
	return true;
}


bool HelicopterRampPlaceIsFree(SOLDIERTYPE const& s, HelicopterRampPlace& p, INT8 const level, HelicopterFreeSpot const& free)
{
	if (p.grid == NOWHERE || !GridNoOnVisibleWorldTile(p.grid)) return false;
	INT32 const back = DirectionInc(OppositeDirection(HelicopterGameDirection(p.hull)));
	bool leads_on = false; // (the first ones must get off its end)
	for (GridNo& g : p.files)
	{
		if (g == NOWHERE) continue;
		bool ok = GridNoOnVisibleWorldTile(g) && free(g);
		if (ok && level == FIRST_LEVEL)
		{
			ok = gpWorldLevelData[g].sHeight == gpWorldLevelData[p.grid].sHeight &&
				!FindStructure(g, STRUCTURE_ROOF | STRUCTURE_WALLSTUFF | STRUCTURE_ANYFENCE);
		}
		if (!ok)
		{
			g = NOWHERE;
			continue;
		}
		GridNo const next = GridNo(g + back);
		if (GridNoOnVisibleWorldTile(next) && free(next)) leads_on = true;
	}
	if (!leads_on || !HelicopterRampDoorsAreFree(*HelicopterLookOf(s), HelicopterUnitsPerMetre(s), p, level)) return false;

	UINT8 const direction = HelicopterGameDirection(p.hull);
	if (level == FIRST_LEVEL) return HelicopterMayLandAt(s, p.grid, direction);

	// its hull beside the house or over flat roofs, over anything not higher than those
	GridNo const tip = p.files[0] != NOWHERE ? p.files[0] : p.files[1];
	if (HelicopterRampRoofHeight(p.grid, tip) < HelicopterClearHeight(*HelicopterLookOf(s))) return false;
	// (behind the hinge of a ramp between clamshell doors there may be a slant roof, things and people)
	auto const& doors = HelicopterLookOf(s)->ramp_doors;
	double x, y;
	INT16  up;
	VehiclePointPlace(VehiclePoint{ 1, 0, 0 }, p.hull, 1, x, y, up);
	double const behind = doors.side > 0 ? doors.front * HelicopterUnitsPerMetre(s) / CELL_X_SIZE : -1e9;
	DB_STRUCTURE_REF const* const footprint = HelicopterFootprint(s, direction);
	for (UINT8 i = 0; footprint && i != footprint->pDBStructure->ubNumberOfTiles; ++i)
	{
		DB_STRUCTURE_TILE const& t = *footprint->ppTile[i];
		INT32 const g = p.grid + t.sPosRelToBase;
		bool  const above = t.bXPosRelToBase * x + t.bYPosRelToBase * y < behind;
		if (g < 0 || WORLD_MAX <= g || HighTreeAt(GridNo(g)) ||
			(!above && (SlantRoofAt(GridNo(g)) || RoofIsTakenAt(GridNo(g))))) return false;
	}
	return true;
}


HelicopterRampPlace HelicopterRampPlaceNear(SOLDIERTYPE const& s, GridNo const wanted, INT8 const level, HelicopterFreeSpot const& free, INT32 const most_tiles)
{
	HelicopterRampPlace best;
	if (!HelicopterHasRampWay(s) || wanted < 0 || WORLD_MAX <= wanted) return best;
	HelicopterLook const& look = *HelicopterLookOf(s);
	double const upm  = HelicopterUnitsPerMetre(s);
	double best_score = 1e9;
	for (UINT8 const hull : look.drop_directions)
	{
		// from the tile it stands on to the middle between the files' ends
		double dx, dy;
		INT16  up;
		VehiclePointPlace(VehiclePoint{ look.ramp_way.back().forward, 0, 0 }, hull, upm, dx, dy, up);
		INT32  const x    = wanted % WORLD_COLS - INT32(std::lround(dx / CELL_X_SIZE));
		INT32  const y    = wanted / WORLD_COLS - INT32(std::lround(dy / CELL_Y_SIZE));
		double const turn = 0.1 * std::abs((hull - s.ubHiResDirection + 48) % 32 - 16);
		for (INT32 row = std::max(0, y - most_tiles); row <= std::min(WORLD_ROWS - 1, y + most_tiles); ++row)
		{
			for (INT32 column = std::max(0, x - most_tiles); column <= std::min(WORLD_COLS - 1, x + most_tiles); ++column)
			{
				double score = std::hypot(column - x, row - y);
				if (score > most_tiles || score + turn >= best_score) continue;
				HelicopterRampPlace p;
				p.grid  = GridNo(row * WORLD_COLS + column);
				p.hull  = hull;
				p.files = HelicopterRampTiles(look, upm, hull, p.grid);
				if (!HelicopterRampPlaceIsFree(s, p, level, free)) continue;
				score += turn + (p.files[0] == NOWHERE || p.files[1] == NOWHERE ? HELI_RAMP_FILE_WORTH : 0);
				if (score >= best_score) continue;
				best       = p;
				best_score = score;
			}
		}
	}
	return best;
}


HelicopterRampPlace HelicopterRampPlaceAnywhere(SOLDIERTYPE const& s, GridNo const wanted, INT8 const level, HelicopterFreeSpot const& free)
{
	for (INT32 tiles = HELI_RAMP_TILES;; tiles *= 2)
	{
		HelicopterRampPlace const p = HelicopterRampPlaceNear(s, wanted, level, free, tiles);
		if (p.grid != NOWHERE || tiles >= 2 * std::max(WORLD_ROWS, WORLD_COLS)) return p;
	}
}


// so many have room behind each other on a way of so many cells
static size_t HelicopterRampRoom(double const length)
{
	return std::max<size_t>(1, size_t(length / HELI_RAMP_MAN_CELLS));
}


size_t HelicopterRampRoom(SOLDIERTYPE const& s)
{
	return HelicopterRampRoom(HelicopterRampLength(*HelicopterLookOf(s), HelicopterUnitsPerMetre(s)));
}


bool HelicopterOpensRamp(SOLDIERTYPE& s, HelicopterRampPlace const& p, INT8 const level)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || p.grid == NOWHERE) return false;
	HelicopterState& h = s.helicopter;
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	if (!c.drops || !c.ramp) BeginHelicopterDrop(c, true);

	if (h.order == HELI_FLYING)
	{
		bool const roof = level != FIRST_LEVEL;
		c.drop_hull   = p.hull;
		c.drop_grid   = p.grid;
		c.drop_x      = CellOfColumn(p.grid);
		c.drop_y      = CellOfRow(p.grid);
		c.drop_height = roof ? HelicopterRampRoofHeight(p.grid, p.files[0] != NOWHERE ? p.files[0] : p.files[1]) :
			HelicopterClearHeight(*look) + 5;
		if (!HelicopterComesToDropPlace(s, c)) return false;
		if (!roof)
		{
			if (!HelicopterMayLandHere(s)) return false;
			h.order = HELI_ENGINES_ON;
			UpdateMercStructureInfo(&s);
			fInterfacePanelDirty = DIRTYLEVEL2;
			return false;
		}
	}
	else if (h.height > 0)
	{
		return false; // (on its way down)
	}
	c.door_opens = true;
	return c.door >= 1 && c.extensions >= 1;
}


bool HelicopterRampIsDecided(SOLDIERTYPE const& s)
{
	HelicopterClock const& c = g_helicopter_clocks[s.ubID];
	return c.drops && c.ramp && (c.door_opens || s.helicopter.order != HELI_FLYING);
}


void HelicopterSendsOverRamp(SOLDIERTYPE& s, SOLDIERTYPE const& man, size_t const file)
{
	g_helicopter_clocks[s.ubID].walkers.push_back({ &man, file, 0, false });
}


SOLDIERTYPE const* HelicopterRampEnds(SOLDIERTYPE const& s, size_t const file)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look) return nullptr;
	double const length = HelicopterRampLength(*look, HelicopterUnitsPerMetre(s));
	for (HelicopterDropView::Walker const& w : g_helicopter_clocks[s.ubID].walkers)
	{
		if (w.file == file && !w.off && w.cells >= length - 0.01) return w.man;
	}
	return nullptr;
}


void HelicopterRampIsLeft(SOLDIERTYPE& s, SOLDIERTYPE const& man)
{
	for (HelicopterDropView::Walker& w : g_helicopter_clocks[s.ubID].walkers)
	{
		if (w.man == &man) w.off = true;
	}
}


bool HelicopterCanGoUp(SOLDIERTYPE const& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || !HelicopterObeys(s, false) || !HelicopterCrewFlies(s, false)) return false;
	return s.helicopter.order != HELI_FLYING || s.helicopter.height_step + 1u < look->flight_heights.size();
}


bool HelicopterCanGoDown(SOLDIERTYPE const& s)
{
	return HelicopterLookOf(s) && HelicopterObeys(s, false) &&
		(s.helicopter.order == HELI_FLYING || (s.helicopter.order == HELI_ENGINES_ON && s.helicopter.height <= 0));
}


void HelicopterUp(SOLDIERTYPE& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || !HelicopterObeys(s, true) || !HelicopterCrewFlies(s, true)) return;
	HelicopterState& h = s.helicopter;
	CheckHeightStep(h, *look);
	if (h.order == HELI_FLYING && h.height_step + 1u >= look->flight_heights.size())
	{
		HelicopterSays(s, "The helicopter flies at its greatest height.");
		return;
	}
	if (s.sBreathRed <= 0)
	{
		HelicopterSays(s, "The helicopter has no fuel.");
		return;
	}
	bool const aeroplane = IsModelAeroplaneBody(s.ubBodyType);
	if (aeroplane && h.order != HELI_ENGINES_OFF)
	{
		AeroplaneTakesOff(s);
		return;
	}
	// (an aeroplane may taxy as it is)
	if (!aeroplane && h.order != HELI_FLYING && h.height <= 0 && HelicopterTooDamaged(s))
	{
		HelicopterSays(s, ST::format("The helicopter is too damaged to take off: condition {}, it needs {}.",
			s.bLife, GetHelicopterFlightMinCondition()));
		return;
	}
	switch (h.order)
	{
		case HELI_ENGINES_OFF:
			if (IsVehicleMoving(s))
			{
				HelicopterSays(s, "The helicopter must stand still before its engines start.");
				return;
			}
			if (!PayForHelicopter(s, look->engine_ap)) return;
			// the rest of a way it had no AP for is given up: it doesn't drive any more
			if (s.fNoAPToFinishMove) SoldierGotoStationaryStance(&s);
			h.order = HELI_ENGINES_ON;
			HelicopterSays(s, "Helicopter: engines on.");
			break;

		case HELI_ENGINES_ON:
			// (it rises when the rotors are at full speed; again, if it was landing)
			if (!PayForHelicopter(s, look->take_off_ap)) return;
			h.order       = HELI_FLYING;
			h.height_step = 0;
			WaldoStopsWorkOn(s);
			UpdateMercStructureInfo(&s);
			HelicopterSays(s, ST::format("Helicopter: take-off, {}.", FlightHeightText(*look, 0)));
			break;

		default:
			if (!PayForHelicopter(s, look->take_off_ap)) return;
			++h.height_step;
			HelicopterSays(s, ST::format("Helicopter: {}.", FlightHeightText(*look, h.height_step)));
			break;
	}
	fInterfacePanelDirty = DIRTYLEVEL2;
}


void HelicopterDown(SOLDIERTYPE& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || !HelicopterObeys(s, true)) return;
	HelicopterState& h = s.helicopter;
	CheckHeightStep(h, *look);
	switch (h.order)
	{
		case HELI_FLYING:
			if (h.height <= 0) // not off the ground yet
			{
				h.order = HELI_ENGINES_ON;
				HelicopterSays(s, "Helicopter: stays on the ground.");
			}
			else if (h.height_step != 0)
			{
				if (!PayForHelicopter(s, look->landing_ap)) return;
				--h.height_step;
				HelicopterSays(s, ST::format("Helicopter: {}.", FlightHeightText(*look, h.height_step)));
			}
			else
			{
				if (HelicopterIsOnItsWay(s))
				{
					HelicopterSays(s, "The helicopter lands when it hovers over its place.");
					return;
				}
				if (!HasGroundFootprint(s) && !HelicopterMayLandHere(s))
				{
					HelicopterSays(s, "The helicopter can't land here: the ground must be free, level and dry.");
					return;
				}
				if (!PayForHelicopter(s, look->landing_ap)) return;
				h.order = HELI_ENGINES_ON;
				UpdateMercStructureInfo(&s); // nobody walks under it any more
				HelicopterSays(s, "Helicopter: landing.");
			}
			break;

		case HELI_ENGINES_ON:
			if (h.height > 0) return; // it lands already
			if (IsVehicleMoving(s)) // (an aeroplane taxies with them)
			{
				HelicopterSays(s, "The helicopter must stand still before its engines stop.");
				return;
			}
			if (!PayForHelicopter(s, look->engine_ap)) return;
			h.order = HELI_ENGINES_OFF;
			HelicopterSays(s, "Helicopter: engines off.");
			break;

		default:
			return;
	}
	fInterfacePanelDirty = DIRTYLEVEL2;
}


INT32 HelicopterGunSide(UINT8 const direction, UINT8 const hull)
{
	return (direction % 32 - hull % 32 + 48) % 32 - 16;
}


double HelicopterGunAngle(double const height, double const tiles)
{
	return std::atan2(std::max(height, 0.0) / HELI_TILE_HEIGHT, std::max(tiles, 0.5)) * 360 / HELI_TWO_PI;
}


UINT8 NextHelicopterGunDirection(UINT8 const gun, UINT8 const wanted, UINT8 const hull)
{
	INT32 const from = HelicopterGunSide(gun, hull);
	INT32 const to   = HelicopterGunSide(wanted, hull);
	return UINT8((gun % 32 + (to > from ? 1 : to < from ? 31 : 0)) % 32);
}


bool HasHelicopterGun(SOLDIERTYPE const& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	return look && (look->gun_item != 0 || HelicopterSideGunInHand(s));
}


size_t HelicopterArmedSideGuns(SOLDIERTYPE const& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	// (all of them have an item, or none)
	return look && !look->side_guns.empty() && look->side_guns.front().item != 0 ? look->side_guns.size() : 0;
}


// (a number out of a file may be anything)
static size_t SideGunInHandIndex(SOLDIERTYPE const& s)
{
	return s.ubHandSideGun < HelicopterArmedSideGuns(s) ? s.ubHandSideGun : 0;
}


HelicopterSideGun const* HelicopterSideGunInHand(SOLDIERTYPE const& s)
{
	return HelicopterArmedSideGuns(s) != 0 ? &HelicopterLookOf(s)->side_guns[SideGunInHandIndex(s)] : NULL;
}


namespace {

INT32 GunArcSteps(double const degrees)
{
	return std::min(INT32(degrees * 32 / 360 + 0.01), 16);
}


// Where a gun hangs on the hull
struct HelicopterGunMount
{
	UINT8 rest; // its direction at rest, the middle of its arc: the nose's, or straight out
	INT32 arc;  // so many steps of the 32 directions to each side of it
};


HelicopterGunMount SideGunMount(HelicopterSideGun const& gun, UINT8 const hull)
{
	return { HelicopterSideGunRest(hull % 32, gun.right), GunArcSteps(gun.arc) };
}


// the mount of the gun that fires
HelicopterGunMount GunMount(SOLDIERTYPE const& s, HelicopterLook const& look)
{
	HelicopterSideGun const* const side = HelicopterSideGunInHand(s);
	return side ? SideGunMount(*side, s.ubHiResDirection) : HelicopterGunMount{ UINT8(s.ubHiResDirection % 32), GunArcSteps(look.gun_arc) };
}


// the direction, or the nearest to it within the mount's arc
UINT8 WithinGunArc(UINT8 const direction, HelicopterGunMount const& m)
{
	return UINT8((m.rest + std::clamp(HelicopterGunSide(direction, m.rest), -m.arc, m.arc) + 32) % 32);
}


// the way the hull turns to a target beyond the arc, one of the game's 8 directions:
// its nose to it, or the side with the gun
UINT8 HullForGun(SOLDIERTYPE const& s, GridNo const target)
{
	UINT8 const to = UINT8(GetDirectionFromGridNo(target, &s));
	HelicopterSideGun const* const side = HelicopterSideGunInHand(s);
	return side ? UINT8((to + (side->right ? 6 : 2)) % 8) : to;
}


// it stands on the ground or hovers at its height: neither on its way, nor climbing
// or landing
bool HelicopterIsSteady(SOLDIERTYPE const& s, HelicopterLook const& look)
{
	HelicopterState const& h = s.helicopter;
	if (h.climb != 0 || h.flags & HELI_ON_ITS_WAY) return false;
	return h.order == HELI_FLYING ? h.height > 0 && h.height == FLOAT(HelicopterWantedHeight(h, look)) : h.height <= 0;
}


// what the gun should do now: point at its target, or ahead and level
void PointHelicopterGun(SOLDIERTYPE& s, HelicopterLook const& look, HelicopterClock const& c)
{
	HelicopterGunMount const mount = GunMount(s, look);
	if (c.gun_target == NOWHERE || HelicopterRocketsReady(s))
	{
		s.ubTurretDesiredDirection = mount.rest;
		s.ubGunDesiredStep         = 0;
		return;
	}
	s.ubTurretDesiredDirection = WithinGunArc(TankTurretDirectionTo(s, c.gun_target), mount);
	double const height = s.helicopter.height - (c.gun_level > 0 ? WALL_HEIGHT : 0);
	s.ubGunDesiredStep = GetTankGunStepAt(HelicopterGunSurface(s),
		HelicopterGunAngle(height, TilesBetween(s.sGridNo, c.gun_target)));
}


void UpdateHelicopterGun(SOLDIERTYPE& s, HelicopterLook const& look, HelicopterClock& c, UINT32 const now)
{
	if (!HasHelicopterGun(s)) return;
	// it hangs on the hull and turns with it
	UINT8 const hull = s.ubHiResDirection % 32;
	if (c.gun_hull < 32) s.ubTurretDirection = UINT8((s.ubTurretDirection + hull - c.gun_hull + 32) % 32);
	c.gun_hull = hull;
	HelicopterGunMount const mount = GunMount(s, look);
	s.ubTurretDirection = WithinGunArc(s.ubTurretDirection, mount);

	bool const fires = HelicopterFires(s);
	if (fires != c.fires) fInterfacePanelDirty = DIRTYLEVEL2; // (the buttons of the flight)
	c.fires = fires;
	if (fires) c.gun_aimed = now;
	else if (now - c.gun_aimed > HELI_GUN_AIMED_MS || !HelicopterIsSteady(s, look) || IsVehicleMoving(s)) c.gun_target = NOWHERE;
	// a target too far to the side or behind it: the hull turns there first
	// (in the air with its missiles MoveHelicopter() turns it)
	if (s.fTurningToShoot && c.gun_target != NOWHERE && s.bDirection == s.bDesiredDirection &&
		!HelicopterGunReaches(s, c.gun_target) && HelicopterMayTurn(s) && !HelicopterIsOnItsWay(s) &&
		!(HelicopterRocketsReady(s) && HelicopterDrawnInAir(s)))
	{
		EVENT_SetSoldierDesiredDirection(&s, HullForGun(s, c.gun_target));
	}
	PointHelicopterGun(s, look, c);

	if (now - c.gun_time < TankTurretStepMs(s)) return;
	c.gun_time = now;
	s.ubTurretDirection = NextHelicopterGunDirection(s.ubTurretDirection, s.ubTurretDesiredDirection, mount.rest);
	s.ubGunStep         = NextGunStep(s.ubGunStep, s.ubGunDesiredStep);
	// the other gun swings back
	c.idle_gun_turn += c.idle_gun_turn > 0 ? -1 : c.idle_gun_turn < 0 ? 1 : 0;
	c.idle_gun_step  = NextGunStep(c.idle_gun_step, 0);
}

}


bool HelicopterGunReaches(SOLDIERTYPE const& s, GridNo const target)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look) return false;
	UINT8 const to = TankTurretDirectionTo(s, target);
	if (!HelicopterRocketsReady(s))
	{
		HelicopterGunMount const mount = GunMount(s, *look);
		return std::abs(HelicopterGunSide(to, mount.rest)) <= mount.arc;
	}
	INT32 const side = std::abs(HelicopterGunSide(to, s.ubHiResDirection));
	// its missiles leave the way the hull points: the nearest of its directions
	return side <= HELI_ROCKET_ARC ||
		(s.ubHiResDirection % 32 == s.bDirection * 4 && s.bDirection == GetDirectionFromGridNo(target, &s));
}


// whether its own missile's blast there would reach it on the ground, once its
// nose points at the target
static bool HelicopterHurtsItself(SOLDIERTYPE const& s, GridNo const target)
{
	UINT16 const missile = HelicopterMissileItem(s.inv[HANDPOS].usItem);
	ExplosiveModel const* const explosive = missile != NOTHING ? GCM->getItem(missile)->asExplosive() : nullptr;
	ExplosiveBlastEffect const* const blast = explosive ? explosive->getBlastEffect() : nullptr;
	if (!blast || target < 0 || WORLD_MAX <= target) return false;
	UINT8 const direction = HelicopterMayTurn(s) && !HelicopterGunReaches(s, target) ? UINT8(GetDirectionFromGridNo(target, &s)) : s.bDirection;
	DB_STRUCTURE_REF const* const footprint = HelicopterFootprint(s, direction);
	if (!footprint) return false;
	for (UINT8 i = 0; i != footprint->pDBStructure->ubNumberOfTiles; ++i)
	{
		INT32 const g = s.sGridNo + footprint->ppTile[i]->sPosRelToBase;
		if (g < 0 || WORLD_MAX <= g) continue;
		if (BlastReachesTile(target % WORLD_COLS - g % WORLD_COLS, target / WORLD_COLS - g / WORLD_COLS, blast->radius)) return true;
	}
	return false;
}


ST::string HelicopterCannotFire(SOLDIERTYPE const& s, GridNo const target)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look) return ST::string();
	if (!HelicopterIsSteady(s, *look)) return "The helicopter fires when it hovers or stands on the ground.";
	bool const rockets = HelicopterRocketsReady(s);
	if (rockets && !HelicopterOnGround(s) && 0 <= target && target < WORLD_MAX &&
		TilesBetween(s.sGridNo, target) < HELI_ROCKET_NEAREST_TILES)
	{
		return ST::format("The target is too near: from the air the missiles need at least {} tiles.", INT32(HELI_ROCKET_NEAREST_TILES));
	}
	if (rockets && HelicopterOnGround(s) && HelicopterHurtsItself(s, target))
	{
		return "The target is too near: on the ground the missile's blast would reach the helicopter.";
	}
	if (HelicopterGunReaches(s, target) || HelicopterMayTurn(s)) return ST::string();
	if (rockets) return "The missiles need the target ahead, and on the ground with its engines on the helicopter can't turn.";
	if (HelicopterSideGun const* const side = HelicopterSideGunInHand(s))
	{
		// (the player chooses the gun)
		for (HelicopterSideGun const& other : look->side_guns)
		{
			if (other.right == side->right || HelicopterArmedSideGuns(s) < 2) continue;
			HelicopterGunMount const mount = SideGunMount(other, s.ubHiResDirection);
			if (std::abs(HelicopterGunSide(TankTurretDirectionTo(s, target), mount.rest)) > mount.arc) continue;
			return ST::format("The target is on the {} gun's side: change the gun (Ctrl+Q). On the ground with its engines on the helicopter can't turn.",
				other.right ? "right" : "left");
		}
		return ST::format("The helicopter's side guns turn {} degrees forward and back, and on the ground with its engines on the helicopter can't turn.",
			INT32(std::lround(side->arc)));
	}
	return ST::format("The helicopter's gun turns {} degrees to each side, and on the ground with its engines on the helicopter can't turn.",
		INT32(std::lround(look->gun_arc)));
}


void AimHelicopterGun(SOLDIERTYPE& s, GridNo const target)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || !HasHelicopterGun(s) || target < 0 || WORLD_MAX <= target) return;
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	c.gun_target = target;
	c.gun_level  = s.bTargetLevel;
	c.gun_order  = GetJA2Clock();
	c.gun_aimed  = c.gun_order;
	PointHelicopterGun(s, *look, c);
}


bool HelicopterGunOnTarget(SOLDIERTYPE const& s)
{
	HelicopterClock const& c = g_helicopter_clocks[s.ubID];
	if (c.gun_target == NOWHERE || GetJA2Clock() - c.gun_order > HELI_GUN_WAIT_MS) return true;
	if (s.bDirection != s.bDesiredDirection) return false;
	if (HelicopterRocketsReady(s))
	{
		// (in the air its nose comes round all the way)
		return HelicopterDrawnInAir(s) ? TankTurretDirectionTo(s, c.gun_target) == s.ubHiResDirection % 32 :
			HelicopterGunReaches(s, c.gun_target);
	}
	return HelicopterGunReaches(s, c.gun_target) &&
		s.ubTurretDirection == s.ubTurretDesiredDirection && s.ubGunStep == s.ubGunDesiredStep;
}


void TakeOtherHelicopterSideGun(SOLDIERTYPE& s)
{
	if (HelicopterArmedSideGuns(s) < 2) return;
	// (not in the middle of its fire, nor while the flash of the last shot shows)
	bool machine_gun;
	if (HelicopterFires(s) || gTacticalStatus.ubAttackBusyCount > 0 || InItemDescriptionBox()) return;
	if (INT32 const ms = TankTurretFlashTime(s, machine_gun); 0 <= ms && ms < HELI_GUN_FLASH_MS) return;

	HelicopterLook const& look = *HelicopterLookOf(s);
	size_t const old = SideGunInHandIndex(s);
	size_t const gun = 1 - old;

	// each of them stays as it points
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	UINT8 direction, step;
	HelicopterSideGunAim(s, gun, direction, step);
	INT32 const old_turn = HelicopterGunSide(s.ubTurretDirection, SideGunMount(look.side_guns[old], s.ubHiResDirection).rest);
	c.idle_gun_turn     = INT8(old_turn);
	c.idle_gun_step     = s.ubGunStep;
	c.gun_target        = NOWHERE;
	s.ubHandSideGun     = UINT8(gun);
	s.ubTurretDirection = direction;
	s.ubGunStep         = step;
	PointHelicopterGun(s, look, c);
	SwapVehicleWeapons(s);
}


void HelicopterSideGunAim(SOLDIERTYPE const& s, size_t const gun, UINT8& direction, UINT8& step)
{
	HelicopterLook const& look = *HelicopterLookOf(s);
	HelicopterGunMount const mount = SideGunMount(look.side_guns[gun], s.ubHiResDirection);
	size_t const armed = HelicopterArmedSideGuns(s);
	HelicopterClock const& c = g_helicopter_clocks[s.ubID];
	if (gun < std::size(c.cover) && c.cover[gun].on)
	{
		direction = UINT8((mount.rest + c.cover[gun].turn + 32) % 32);
		step      = c.cover[gun].step;
		return;
	}
	if (armed != 0 && gun == SideGunInHandIndex(s))
	{
		direction = WithinGunArc(s.ubTurretDirection, mount);
		step      = s.ubGunStep;
		return;
	}
	direction = UINT8((mount.rest + (armed != 0 ? c.idle_gun_turn : 0) + 32) % 32);
	step      = armed != 0 ? c.idle_gun_step : 0;
}


UINT8 HelicopterGunRest(SOLDIERTYPE const& s)
{
	return GunMount(s, *HelicopterLookOf(s)).rest;
}


INT32 HelicopterGunSeat(SOLDIERTYPE const& s)
{
	HelicopterSideGun const* const side = HelicopterSideGunInHand(s);
	return side ? INT32(side->gunner) : INT32(HELICOPTER_GUNNER);
}


INT32 HelicopterGunDirectionOf(SOLDIERTYPE const& s, INT32 const seat)
{
	for (size_t i = 0; i != HelicopterArmedSideGuns(s); ++i)
	{
		if (HelicopterLookOf(s)->side_guns[i].gunner != seat) continue;
		UINT8 direction, step;
		HelicopterSideGunAim(s, i, direction, step);
		return direction;
	}
	return HelicopterArmedSideGuns(s) == 0 && HasHelicopterGun(s) && seat == HELICOPTER_GUNNER ? s.ubTurretDirection % 32 : -1;
}


UINT16 HelicopterGunSurface(SOLDIERTYPE const& s)
{
	HelicopterSideGun const* const side = HelicopterSideGunInHand(s);
	return side ? HelicopterSideGunSurface(BodyHullSurface(s.ubBodyType), side->right) : BodyTurretSurface(s.ubBodyType);
}


bool HelicopterFires(SOLDIERTYPE const& s)
{
	return IsModelHelicopterBody(s.ubBodyType) &&
		(s.fTurningToShoot || s.usAnimState == TANK_SHOOT || s.usAnimState == TANK_BURST);
}


namespace {

// its hull points another way in the air: its picture, and the game's direction with it
void TurnHelicopterHull(SOLDIERTYPE& s, UINT8 const hull)
{
	UINT8 const direction = HelicopterGameDirection(hull);
	if (s.ubHiResDirection == hull && s.bDirection == direction) return;
	if (s.bDirection != direction) EVENT_SetSoldierDirection(&s, direction);
	s.bDesiredDirection = direction;
	s.ubHiResDirection  = hull;
	ConvertAniCodeToAniFrame(&s, 0);
}


// each tile of its way: it is heard, its crew looks around, an enemy's interrupt
// stops it, as a driving vehicle (HandleAtNewGridNo()); what lies on the ground --
// mines, water, smoke, fences -- doesn't reach it
void HelicopterFliesOverTile(SOLDIERTYPE& s, HelicopterClock& c, UINT32 const now, bool const last)
{
	if (gTacticalStatus.uiFlags & LOADING_SAVED_GAME) return;
	bool const combat = gTacticalStatus.uiFlags & INCOMBAT;
	if (combat)
	{
		if (gGameSettings.fOptions[TOPTION_TRACKING_MODE]) LocateSoldier(&s, FALSE);
		if (s.bTilesMoved < 100) ++s.bTilesMoved; // (harder to hit)
	}
	else if (gGameSettings.fOptions[TOPTION_ALWAYS_SHOW_MOVEMENT_PATH])
	{
		gfPlotNewMovement = TRUE;
	}

	MakeNoise(&s, s.sGridNo, s.bLevel, HELI_FLIGHT_NOISE, NOISE_MOVEMENT);
	if (!combat && !last && now - c.looked < HELI_LOOK_MS) return;
	c.looked = now;

	// it brakes already, or nobody flies it: nothing more to stop
	bool const goes_on = !(s.helicopter.flags & (HELI_BRAKES | HELI_LANDS_ITSELF));
	SightFlags const looks = combat && goes_on ? SIGHT_LOOK | SIGHT_RADIO | SIGHT_INTERRUPT : SIGHT_LOOK | SIGHT_RADIO;
	gTacticalStatus.fInterruptOccurred = FALSE;
	VEHICLETYPE const& v = GetVehicle(s.bVehicleID);
	CFOR_EACH_PASSENGER(v, i)
	{
		SOLDIERTYPE& p = **i;
		if (p.bLife < OKLIFE || !p.bInSector) continue;
		p.bDirection        = s.bDirection;
		p.bDesiredDirection = s.bDirection;
		HandleSight(p, looks);
	}
	if (!gTacticalStatus.fInterruptOccurred) HandleSight(s, looks);
	if (goes_on && gTacticalStatus.fInterruptOccurred)
	{
		StopHelicopterFlight(s, true);
		if (gTacticalStatus.fEnemySightingOnTheirTurn && gTacticalStatus.enemy_sighting_on_their_turn_enemy == &s)
		{
			s.fPauseAllAnimation = FALSE;
			gTacticalStatus.fEnemySightingOnTheirTurn = FALSE;
		}
	}
	// this flag is only for the one that moves now
	gTacticalStatus.fInterruptOccurred = FALSE;
	HandleSystemNewAISituation(&s);
}


void EndHelicopterFlight(SOLDIERTYPE& s, HelicopterClock& c)
{
	HelicopterState& h = s.helicopter;
	UINT8 const flags = h.flags;
	if (flags & HELI_PAYS && h.unpaid > 0.01f && gTacticalStatus.uiFlags & INCOMBAT) DeductPoints(&s, 1, 0); // (the rest of one)
	h.flags  = 0;
	h.vx     = 0;
	h.vy     = 0;
	h.unpaid = 0;
	c.turn   = 0;
	if (flags & HELI_LANDS_ITSELF) c.landing_next = 0; // now
	gfPlotNewMovement    = TRUE;
	fInterfacePanelDirty = DIRTYLEVEL2;
	// ordered in combat it locked the interface (an interrupt may have selected
	// somebody of its crew since)
	SOLDIERTYPE const* const sel = GetSelectedMan();
	UnSetUIBusy(flags & HELI_PAYS && sel ? sel : &s);
}


void MoveHelicopter(SOLDIERTYPE& s, HelicopterLook const& look, HelicopterClock& c, double const passed, UINT32 const now)
{
	HelicopterState& h = s.helicopter;
	if (!(h.flags & HELI_ON_ITS_WAY))
	{
		// the rope comes right over the spot; after that it goes back to its tile's middle
		bool   const over = c.drops && c.drop_grid == s.sGridNo;
		double const dx   = (over ? c.drop_x : CellOfColumn(s.sGridNo)) - s.dXPos;
		double const dy   = (over ? c.drop_y : CellOfRow(s.sGridNo))    - s.dYPos;
		double const away = std::hypot(dx, dy);
		if (h.order == HELI_FLYING && h.height > 0 && away > 0.05)
		{
			double const share = std::min(1.0, HELI_DROP_TRIM_SPEED * passed / away);
			EVENT_SetSoldierPositionXY(&s, FLOAT(s.dXPos + dx * share), FLOAT(s.dYPos + dy * share), SSP_NONE);
		}
		// on its way down its hull comes round to one of the 8 directions its place on
		// the ground is known in; in the air to the target of its missiles
		bool  const aims = h.order == HELI_FLYING && s.fTurningToShoot && c.gun_target != NOWHERE &&
			HelicopterRocketsReady(s) && HelicopterDrawnInAir(s);
		UINT8 const hull = c.drops ? c.drop_hull : aims ? TankTurretDirectionTo(s, c.gun_target) : UINT8(s.bDirection * 4);
		if ((h.order == HELI_FLYING && !aims && !c.drops) || h.height <= 0 || s.bDirection != s.bDesiredDirection || s.ubHiResDirection == hull)
		{
			c.turn = 0;
			return;
		}
		c.turn += passed;
		if (c.turn < HELI_HULL_STEP_SECONDS) return;
		c.turn = 0;
		TurnHelicopterHull(s, UINT8((s.ubHiResDirection + ((hull - s.ubHiResDirection + 32) % 32 <= 16 ? 1 : 31)) % 32));
		return;
	}

	// not our turn any more: it hovers
	if (!c.drops && gTacticalStatus.uiFlags & INCOMBAT && gTacticalStatus.ubCurrentTeam != OUR_TEAM) StopHelicopterFlight(s, true);

	HelicopterPlace p{ s.dXPos, s.dYPos, s.ubHiResDirection, c.turn };
	bool const there = AdvanceHelicopterFlight(h, look, p, passed);
	c.turn = p.turn;
	double const tiles = std::hypot(p.x - s.dXPos, p.y - s.dYPos) / CELL_X_SIZE;
	TurnHelicopterHull(s, p.hull);

	GridNo const from = s.sGridNo;
	GridNo const tile = GETWORLDINDEXFROMWORLDCOORDS(p.y, p.x);
	if (tile != from && !GridNoOnVisibleWorldTile(tile))
	{
		// (never out of the map: it stays where it is and goes back to its tile)
		h.vx     = 0;
		h.vy     = 0;
		h.target = from;
		return;
	}
	EVENT_SetSoldierPositionXY(&s, FLOAT(p.x), FLOAT(p.y), SSP_NONE);

	c.fuel += tiles * look.flight_fuel_per_100_tiles / 100;
	if (h.flags & HELI_PAYS && gTacticalStatus.uiFlags & INCOMBAT)
	{
		h.unpaid = FLOAT(h.unpaid + tiles * look.flight_ap_per_tile);
		INT16 const whole = INT16(h.unpaid);
		if (whole > 0)
		{
			h.unpaid -= whole;
			DeductPoints(&s, whole, 0);
		}
	}

	if (tile != from)
	{
		// the ground is higher or lower there: it isn't thrown up or down with it,
		// but comes to its height again softly
		INT32 const rise = gpWorldLevelData[tile].sHeight - gpWorldLevelData[from].sHeight;
		if (rise != 0) h.height = FLOAT(std::clamp<double>(h.height - rise, HelicopterClearHeight(look), 400));
		if (!c.drops) HelicopterFliesOverTile(s, c, now, there);
	}
	if (there && h.flags & HELI_ON_ITS_WAY) EndHelicopterFlight(s, c);
}


// The nearest tile it can land on, its hull turned the way it would come there
GridNo HelicopterLandingPlace(SOLDIERTYPE const& s)
{
	INT32 const x0 = s.sGridNo % WORLD_COLS;
	INT32 const y0 = s.sGridNo / WORLD_COLS;
	GridNo best      = NOWHERE;
	double best_away = 1e9;
	for (INT32 r = 1; r < WORLD_COLS && r < best_away; ++r) // the squares around it, one after another
	{
		for (INT32 i = 0; i != 8 * r; ++i)
		{
			INT32 const along = i % (2 * r) - r;
			INT32 const side  = i / (2 * r);
			INT32 const dx = side == 0 ? along : side == 1 ? r : side == 2 ? -along : -r;
			INT32 const dy = side == 0 ? -r : side == 1 ? along : side == 2 ? r : -along;
			if (x0 + dx < 0 || WORLD_COLS <= x0 + dx || y0 + dy < 0 || WORLD_ROWS <= y0 + dy) continue;
			double const away = std::hypot(dx, dy);
			if (away >= best_away) continue;
			GridNo const g = GridNo((y0 + dy) * WORLD_COLS + x0 + dx);
			// (the last tile and a half it slides without turning)
			UINT8 const direction = away * CELL_X_SIZE <= HELI_SLIDE_CELLS ? s.bDirection : HelicopterGameDirection(HelicopterCourse(dx, dy));
			if (!HelicopterMayLandAt(s, g, direction)) continue;
			best      = g;
			best_away = away;
		}
	}
	return best;
}


// Nobody able to fly it any more, or no fuel: it goes down where it is; over a house,
// water or people it looks for the nearest free place first
void HelicopterLandsByItself(SOLDIERTYPE& s, HelicopterClock& c, UINT32 const now, ST::string const& why)
{
	c.landing_next = now + 1000;
	HelicopterState& h = s.helicopter;
	if (HasGroundFootprint(s) || (!HelicopterIsOnItsWay(s) && HelicopterMayLandHere(s)))
	{
		h.order = HELI_ENGINES_ON;
		c.landing_said = false;
		UpdateMercStructureInfo(&s);
		HelicopterSays(s, ST::format("{}: it lands.", why));
		fInterfacePanelDirty = DIRTYLEVEL2;
		return;
	}
	if (HelicopterIsOnItsWay(s))
	{
		StopHelicopterFlight(s); // (first it stops, unless it looks for its place already)
		return;
	}
	GridNo const place = HelicopterLandingPlace(s);
	if (place == NOWHERE)
	{
		c.landing_next = now + 5000;
		return;
	}
	h.target = place;
	h.flags  = HELI_ON_ITS_WAY | HELI_LANDS_ITSELF;
	c.turn   = 0;
	s.bDesiredDirection = s.bDirection;
	if (!c.landing_said) HelicopterSays(s, ST::format("{}: it looks for a place to land.", why));
	c.landing_said = true;
}


// The fuel of its engines in the air, taken from the tank in whole portions
void SpendHelicopterFuel(SOLDIERTYPE& s, HelicopterLook const& look, HelicopterClock& c, double const passed)
{
	if (s.helicopter.height <= 0) return;
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) c.fuel += passed * look.hover_fuel_per_minute / 60;
	if (c.fuel < HELI_FUEL_PORTION) return;
	INT16 const whole = INT16(std::min(c.fuel, 10000.0));
	c.fuel -= whole;
	if (s.sBreathRed > 0) SpendVehicleFuelInTactical(s, whole);
}


// Down on the ground: the vehicle and its crew stand on what is there
void HelicopterTouchesDown(SOLDIERTYPE& s)
{
	s.bOverTerrainType = GetTerrainType(s.sGridNo);
	VEHICLETYPE const& v = GetVehicle(s.bVehicleID);
	CFOR_EACH_PASSENGER(v, i) (*i)->bOverTerrainType = s.bOverTerrainType;
	HelicopterTakesFuelFromCans(s);

	// among enemies it may be damaged, as Skyrider's
	if (NumEnemiesInSector(s.sSector) == 0 || PreRandom(100) >= HELI_ENEMY_LANDING_DAMAGE_CHANCE || s.bLife <= 1) return;
	s.bLife = INT8(std::max(1, s.bLife - HELI_ENEMY_LANDING_DAMAGE));
	HelicopterSays(s, ST::format("The landing among enemies has damaged the helicopter: condition {}.", s.bLife));
	fInterfacePanelDirty = DIRTYLEVEL2;
}


// somebody to fight in the sector it is in on the strategic map
bool EnemiesAwaitHelicopter(SOLDIERTYPE const& s)
{
	return NumHostilesInSector(s.sSector) > 0 ||
		(s.sSector.z == 0 && SectorInfo[s.sSector.AsByte()].bBloodCats > 0);
}

}


namespace {

// Its wreck has room there: free, level and dry, no roof over it. Only people may
// be there: they lie under it then.
bool HelicopterMayCrashAt(SOLDIERTYPE const& s, DB_STRUCTURE_REF const& footprint, GridNo const grid)
{
	// (the quick questions first: hundreds of places are asked for)
	for (UINT8 i = 0; i != footprint.pDBStructure->ubNumberOfTiles; ++i)
	{
		INT32 const g = grid + footprint.ppTile[i]->sPosRelToBase;
		if (g < 0 || WORLD_MAX <= g || Water(GridNo(g)) || FlatRoofAboveGridNo(g)) return false;
	}
	if (!InternalOkayToAddStructureToWorld(grid, 0, &footprint, GetStructureID(&s), TRUE)) return false;
	for (UINT8 i = 0; i != footprint.pDBStructure->ubNumberOfTiles; ++i)
	{
		SOLDIERTYPE const* const there = WhoIsThere2(GridNo(grid + footprint.ppTile[i]->sPosRelToBase), 0);
		if (there && there != &s && there->uiStatusFlags & SOLDIER_VEHICLE) return false;
	}
	return true;
}


// the wreck's footprint in a direction (8); null: none
DB_STRUCTURE_REF const* HelicopterWreckFootprint(SOLDIERTYPE const& s, UINT8 const direction)
{
	UINT8 const corpse = UINT8(gubAnimSurfaceCorpseID[s.ubBodyType][STANDING]);
	if (corpse == NO_CORPSE) return nullptr;
	STRUCTURE_FILE_REF const* const file = GetCachedTileStructureRefFromFilename(HelicopterWreckFootprintName(corpse));
	return file ? &file->pDBStructureRef[OneCDirection(direction)] : HelicopterFootprint(s, direction);
}


INT32 HelicopterCrashTiles(INT32 const wreck_tiles)
{
	return HELI_CRASH_TILES + std::max(0, wreck_tiles - HELI_WRECK_TILES) / HELI_WRECK_TILES_A_TILE;
}


// Where its wreck comes to lie: the free place nearest to where it drifts, not far
// from where it was hit. False: there is none.
bool FindCrashPlace(SOLDIERTYPE const& s, double const drift_x, double const drift_y, UINT8 const wanted, GridNo& place, UINT8& direction)
{
	struct Tile { double away; GridNo grid; };
	std::vector<Tile> tiles;
	INT32 const x0 = s.sGridNo % WORLD_COLS;
	INT32 const y0 = s.sGridNo / WORLD_COLS;
	DB_STRUCTURE_REF const* const wreck = HelicopterWreckFootprint(s, wanted);
	INT32 const most = HelicopterCrashTiles(wreck ? wreck->pDBStructure->ubNumberOfTiles : 0);
	for (INT32 y = std::max(0, y0 - most); y <= std::min(WORLD_ROWS - 1, y0 + most); ++y)
	{
		for (INT32 x = std::max(0, x0 - most); x <= std::min(WORLD_COLS - 1, x0 + most); ++x)
		{
			GridNo const g = GridNo(y * WORLD_COLS + x);
			if (std::hypot(x - x0, y - y0) > most || !GridNoOnVisibleWorldTile(g)) continue;
			tiles.push_back(Tile{ std::hypot(CellOfColumn(g) - drift_x, CellOfRow(g) - drift_y), g });
		}
	}
	std::stable_sort(tiles.begin(), tiles.end(), [](Tile const& a, Tile const& b) { return a.away < b.away; });
	for (Tile const& t : tiles)
	{
		for (INT32 i = 0; i != NUM_WORLD_DIRECTIONS; ++i) // the wanted one, then those beside it
		{
			UINT8 const d = UINT8((wanted + (i % 2 != 0 ? (i + 1) / 2 : NUM_WORLD_DIRECTIONS - i / 2)) % NUM_WORLD_DIRECTIONS);
			DB_STRUCTURE_REF const* const footprint = HelicopterWreckFootprint(s, d);
			if (footprint ? !HelicopterMayCrashAt(s, *footprint, t.grid) : Water(t.grid)) continue;
			place     = t.grid;
			direction = d;
			return true;
		}
	}
	return false;
}


// from where it is now, on the way it flew
void PlanHelicopterFall(SOLDIERTYPE const& s, HelicopterClock& c, double const vx, double const vy)
{
	double const height = std::max<double>(s.helicopter.height, 1);
	double const speed  = std::hypot(vx, vy);
	double const drift  = speed > 1 ? std::min(HELI_DRIFT_SECONDS, HELI_DRIFT_CELLS / speed) : 0;
	double const x      = s.dXPos + vx * drift;
	double const y      = s.dYPos + vy * drift;

	HelicopterFall& f = c.fall;
	f.x0 = s.dXPos;
	f.y0 = s.dYPos;
	f.z0 = height + gpWorldLevelData[s.sGridNo].sHeight;
	f.vx = vx;
	f.vy = vy;
	f.hull = s.ubHiResDirection % 32;

	double const turn = std::min(HELI_FALL_STEPS * height / 200, HELI_FALL_MOST_STEPS);
	UINT8  const wanted = HelicopterGameDirection(UINT8(INT32(f.hull + turn) % 32));
	GridNo place;
	UINT8  direction = wanted;
	c.no_wreck = !FindCrashPlace(s, x, y, wanted, place, direction);
	c.level    = 0;
	if (c.no_wreck)
	{
		INT32 const column = std::clamp(INT32(x / CELL_X_SIZE), 0, WORLD_COLS - 1);
		INT32 const row    = std::clamp(INT32(y / CELL_Y_SIZE), 0, WORLD_ROWS - 1);
		place = GridNo(row * WORLD_COLS + column);
		if (!GridNoOnVisibleWorldTile(place)) place = s.sGridNo;
		if (FlatRoofAboveGridNo(place)) c.level = 1;
	}
	f.x1 = CellOfColumn(place);
	f.y1 = CellOfRow(place);
	f.z1 = gpWorldLevelData[place].sHeight + (c.level != 0 ? WALL_HEIGHT : 0);
	f.steps   = HelicopterFallSteps(f.hull, direction, height);
	f.seconds = HelicopterFallSeconds(f.z0 - f.z1);
	c.fall_time = 0;
	c.falls     = true;
}


// Whoever is where it crashes dies
void CrushPeopleUnderHelicopter(SOLDIERTYPE const& s, SOLDIERTYPE* const attacker)
{
	DB_STRUCTURE_REF const* const footprint = HelicopterWreckFootprint(s, s.bDirection);
	if (!footprint) return;
	for (UINT8 i = 0; i != footprint->pDBStructure->ubNumberOfTiles; ++i)
	{
		INT32 const g = s.sGridNo + footprint->ppTile[i]->sPosRelToBase;
		if (g < 0 || WORLD_MAX <= g) continue;
		SOLDIERTYPE* const p = WhoIsThere2(GridNo(g), 0);
		if (!p || p == &s || p->uiStatusFlags & SOLDIER_VEHICLE || p->bLife <= 0) continue;
		p->attacker = attacker;
		p->bLife    = 0;
		BOOLEAN made_corpse = FALSE;
		CheckForAndHandleSoldierDeath(p, &made_corpse);
	}
}


// the free tile nearest to someone, outside of the wreck
GridNo TileBesideWreck(SOLDIERTYPE const& p, GridNo const base, DB_STRUCTURE_REF const& footprint)
{
	GridNo best    = NOWHERE;
	double nearest = 0;
	INT32 const x0 = p.sGridNo % WORLD_COLS;
	INT32 const y0 = p.sGridNo / WORLD_COLS;
	for (INT32 y = std::max(0, y0 - HELI_CRASH_TILES); y <= std::min(WORLD_ROWS - 1, y0 + HELI_CRASH_TILES); ++y)
	{
		for (INT32 x = std::max(0, x0 - HELI_CRASH_TILES); x <= std::min(WORLD_COLS - 1, x0 + HELI_CRASH_TILES); ++x)
		{
			GridNo const g    = GridNo(y * WORLD_COLS + x);
			double const away = std::hypot(x - x0, y - y0);
			if (best != NOWHERE && away >= nearest) continue;
			if (!GridNoOnVisibleWorldTile(g) || FlatRoofAboveGridNo(g) || Water(g)) continue;
			bool under = false;
			for (UINT8 i = 0; i != footprint.pDBStructure->ubNumberOfTiles && !under; ++i)
			{
				under = base + footprint.ppTile[i]->sPosRelToBase == g;
			}
			// (nor where another one is walking to)
			if (under || !HeliDropSpotIsFree(p, g, 0)) continue;
			best    = g;
			nearest = away;
		}
	}
	return best;
}


// It blows up on the ground. The wreck covers more tiles than the helicopter, and
// with a single one taken it would get no footprint at all: everybody could walk
// through it. So it lies where all of it has room, and the living are pushed aside.
void MakeRoomForHelicopterWreck(SOLDIERTYPE& s)
{
	GridNo place;
	UINT8  direction;
	if (!FindCrashPlace(s, s.dXPos, s.dYPos, s.bDirection, place, direction)) return;
	if (place != s.sGridNo) EVENT_SetSoldierPosition(&s, place, SSP_NONE);
	s.bDirection = direction;

	DB_STRUCTURE_REF const* const footprint = HelicopterWreckFootprint(s, direction);
	if (!footprint) return;
	for (UINT8 i = 0; i != footprint->pDBStructure->ubNumberOfTiles; ++i)
	{
		INT32 const g = place + footprint->ppTile[i]->sPosRelToBase;
		if (g < 0 || WORLD_MAX <= g) continue;
		SOLDIERTYPE* const p = WhoIsThere2(GridNo(g), 0);
		if (!p || p == &s || p->uiStatusFlags & SOLDIER_VEHICLE || p->bLife <= 0) continue;
		GridNo const beside = TileBesideWreck(*p, place, *footprint);
		if (beside == NOWHERE) continue;
		EVENT_StopMerc(p);
		EVENT_SetSoldierPosition(p, beside, SSP_FORCE_DELETE);
	}
}


void HelicopterCrashes(SOLDIERTYPE& s, HelicopterClock& c)
{
	SOLDIERTYPE* const attacker = c.attacker && c.attacker->bActive ? c.attacker : nullptr;
	s.helicopter.height = c.level != 0 ? FLOAT(WALL_HEIGHT) : 0.f;
	ShowHelicopterHeight(s, s.helicopter.height);
	if (!c.no_wreck) CrushPeopleUnderHelicopter(s, attacker);
	// (its wreck is the one of a helicopter that stands)
	if (s.usAnimState != STANDING) EVENT_InitNewSoldierAnim(&s, STANDING, 0, TRUE);
	DestroyVehicle(GetVehicle(s.bVehicleID), s.sGridNo, c.level, attacker);
	// the explosion is counted by itself till it is over
	if (c.holds && gTacticalStatus.ubAttackBusyCount > 0) --gTacticalStatus.ubAttackBusyCount;
	s.helicopter = HelicopterState{};
	ShowHelicopterHeight(s, 0);
	c = HelicopterClock{};
}


void UpdateHelicopterFall(SOLDIERTYPE& s, HelicopterLook const& look, HelicopterClock& c, double const passed, UINT32 const now)
{
	HelicopterState& h = s.helicopter;
	if (!c.falls)
	{
		// (loaded in the middle of it: it falls from there; what it held is in the count)
		PlanHelicopterFall(s, c, 0, 0);
		c.holds = true;
		if (gTacticalStatus.ubAttackBusyCount == 0) ++gTacticalStatus.ubAttackBusyCount;
	}
	c.fall_time += passed;
	HelicopterFallPoint const p = HelicopterFallAt(c.fall, c.fall_time);
	TurnHelicopterHull(s, p.hull);
	if (GridNoOnVisibleWorldTile(GETWORLDINDEXFROMWORLDCOORDS(p.y, p.x)))
	{
		EVENT_SetSoldierPositionXY(&s, FLOAT(p.x), FLOAT(p.y), SSP_NONE);
	}
	h.height = FLOAT(std::max(0.0, p.z - gpWorldLevelData[s.sGridNo].sHeight));
	ShowHelicopterHeight(s, h.height);
	MoveFallingHelicopterBlast(s);
	if (c.fall_time >= c.fall.seconds)
	{
		HelicopterCrashes(s, c);
		return;
	}
	h.spin = FLOAT(std::max<double>(std::min<double>(h.spin, HELI_FALL_SPIN), h.spin - passed * 0.25));
	TurnRotors(h, look, passed);
	if (c.fall_time >= HELI_FALL_SMOKE_AFTER && now - c.puff >= HELI_FALL_PUFF_MS)
	{
		c.puff = now;
		PuffFallingHelicopter(s);
	}
	UpdateRotorSound(s, look, c, now);
}

}


bool StartHelicopterFall(SOLDIERTYPE& s, SOLDIERTYPE* const att)
{
	if (HelicopterIsFalling(s)) return true;
	if (!HelicopterLookOf(s) || s.helicopter.height <= 0 || s.sGridNo == NOWHERE || !s.bInSector) return false;
	HelicopterState& h = s.helicopter;
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	c.drops = false;
	double const vx = h.vx;
	double const vy = h.vy;
	h.unpaid = 0;
	if (HelicopterIsOnItsWay(s)) EndHelicopterFlight(s, c);
	c.resume   = NOWHERE;
	c.attacker = att;
	c.holds    = true;
	++gTacticalStatus.ubAttackBusyCount;

	bool const in_the_way = HasGroundFootprint(s);
	h.order = HELI_FALLING;
	h.climb = 0;
	if (in_the_way) UpdateMercStructureInfo(&s);
	PlanHelicopterFall(s, c, vx, vy);
	BlastFallingHelicopter(s);
	HelicopterSays(s, "The helicopter is shot down!");
	LocateSoldier(&s, FALSE);
	fInterfacePanelDirty = DIRTYLEVEL2;
	return true;
}


bool HelicopterIsFalling(SOLDIERTYPE const& s)
{
	return IsModelHelicopterBody(s.ubBodyType) && s.helicopter.order == HELI_FALLING;
}


bool HelicopterLeavesNoWreck(SOLDIERTYPE const& s)
{
	return HelicopterIsFalling(s) && g_helicopter_clocks[s.ubID].no_wreck;
}


void ResetHelicopterFalls()
{
	for (HelicopterClock& c : g_helicopter_clocks)
	{
		c.falls    = false;
		c.holds    = false;
		c.no_wreck = false;
		c.attacker = nullptr;
	}
}


ST::string HelicopterWreckFootprintName(UINT8 const corpse_type)
{
	return FileMan::getFileNameWithoutExt(CorpseFileName(corpse_type));
}


void HelicopterBlowsUp(SOLDIERTYPE& s)
{
	if (!IsModelHelicopterBody(s.ubBodyType)) return;
	// (after a fall it lies where there was room, and whoever was there is dead)
	if (s.bInSector && s.sGridNo != NOWHERE && !HelicopterIsFalling(s)) MakeRoomForHelicopterWreck(s);
	StopRotorSound(g_helicopter_clocks[s.ubID]);
	if (s.sGridNo != NOWHERE && !HelicopterLeavesNoWreck(s)) StartHelicopterWreckSmoke(s);
}


void UpdateHelicopter(SOLDIERTYPE& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || s.sGridNo == NOWHERE) return;
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	UINT32 const now    = GetJA2Clock();
	double const passed = std::min(now - c.last, HELI_LONGEST_STEP_MS) / 1000.0;
	c.last = now;

	HelicopterState& h = s.helicopter;
	h.flags &= HELI_FLIGHT_FLAGS; // (it is there now)
	if (AeroplaneIsOnRunwayFilm(s))
	{
		// (HandleAeroplaneTakeOff() or HandleAeroplaneLanding() moves it)
		UpdateRotorSound(s, *look, c, now);
		return;
	}
	if (s.bLife <= 0)
	{
		if (h.order == HELI_FALLING && !GetVehicle(s.bVehicleID).fDestroyed)
		{
			UpdateHelicopterFall(s, *look, c, passed, now);
			return;
		}
		h = HelicopterState{};
		ShowHelicopterHeight(s, 0);
		StopRotorSound(c);
		return;
	}

	if (h.order == HELI_FALLING) h.order = HELI_FLYING; // (only a damaged saved game)

	// the interrupt that stopped it is over and it was not sent on (EndInterrupt())
	if (c.resume != NOWHERE && !gfHiddenInterrupt &&
		(!(gTacticalStatus.uiFlags & INCOMBAT) || gTacticalStatus.ubCurrentTeam == OUR_TEAM)) c.resume = NOWHERE;

	SpendHelicopterFuel(s, *look, c, passed);
	if (h.order == HELI_FLYING && now >= c.landing_next && !c.drops)
	{
		if (!CarCanMove(GetVehicle(s.bVehicleID)))
		{
			HelicopterLandsByItself(s, c, now, "Nobody flies the helicopter");
		}
		else if (!HelicopterCrewFlies(s, false))
		{
			HelicopterLandsByItself(s, c, now, "The helicopter's crew is not complete");
		}
		else if (s.sBreathRed <= 0)
		{
			HelicopterLandsByItself(s, c, now, "The helicopter has no fuel");
		}
	}
	else if (h.order == HELI_ENGINES_ON && h.height <= 0 && s.sBreathRed <= 0)
	{
		h.order = HELI_ENGINES_OFF;
		HelicopterSays(s, "The helicopter has no fuel: its engines stop.");
		fInterfacePanelDirty = DIRTYLEVEL2;
	}
	MoveHelicopter(s, *look, c, passed, now);
	MoveHelicopterDoor(c, passed, HelicopterHasRamp(s) ? HELI_RAMP_SECONDS : HELI_DOOR_SECONDS, HelicopterHasClamshell(s) ? HELI_CLAMSHELL_SECONDS : 0);
	if (c.drops && c.ramp)
	{
		MoveHelicopterWalkers(c.walkers, HelicopterRampLength(*look, HelicopterUnitsPerMetre(s)), passed);
		// (those who have gone away are drawn as everybody)
		c.walkers.erase(std::remove_if(c.walkers.begin(), c.walkers.end(), [&](HelicopterDropView::Walker const& w)
		{
			if (!w.off) return false;
			GridNo const end = HelicopterRampTiles(*look, HelicopterUnitsPerMetre(s), c.drop_hull, c.drop_grid)[w.file];
			return !w.man->bInSector || w.man->sGridNo == NOWHERE || end == NOWHERE || TilesBetween(end, w.man->sGridNo) > HELI_RAMP_NEAR_TILES;
		}), c.walkers.end());
	}

	bool const in_the_way = HasGroundFootprint(s);
	bool const on_ground  = HelicopterOnGround(s);
	bool const parked     = HelicopterIsParked(s);
	bool const may_drive  = AircraftMayDrive(s);
	bool const goes_down_for_rope = c.drops &&
		(!(h.flags & HELI_ON_ITS_WAY) || TilesBetween(s.sGridNo, h.target) <= HELI_DROP_DOWN_TILES);
	AdvanceHelicopter(h, *look, passed, goes_down_for_rope ? c.drop_height : 0);
	// its place on the map comes and goes with the height; now and then also when it is
	// not as it should be: after a load, or somebody stood in the way
	bool const footprint = HasGroundFootprint(s);
	if (footprint != in_the_way || (s.pLevelNode && footprint != (s.pLevelNode->pStructureData != NULL) && now - c.footprint_try >= 1000))
	{
		c.footprint_try = now;
		UpdateMercStructureInfo(&s);
	}
	if (HelicopterOnGround(s) != on_ground || HelicopterIsParked(s) != parked || AircraftMayDrive(s) != may_drive) fInterfacePanelDirty = DIRTYLEVEL2;
	if (HelicopterOnGround(s) && !on_ground) HelicopterTouchesDown(s);

	// at rest in the air it sways a little
	bool const hovers = h.height > 0 && h.climb == 0 && !(h.flags & HELI_ON_ITS_WAY) &&
		!(c.drops && c.ramp); // (its ramp lies on the roof)
	double const fade = passed / HELI_SWAY_FADE_SECONDS;
	c.sway      = std::clamp(c.sway + (hovers ? fade : -fade), 0.0, 1.0);
	c.sway_time = c.sway > 0 ? std::fmod(c.sway_time + passed, HELI_SWAY_SECONDS) : 0;
	ShowHelicopterHeight(s, h.height + look->hover_sway * c.sway * std::sin(c.sway_time * HELI_TWO_PI / HELI_SWAY_SECONDS));

	INT32 const storey = INT32(HelicopterHeightUnits(s) / WALL_HEIGHT_UNITS);
	if (storey != c.storey)
	{
		c.storey = storey;
		HelicopterCrewLooks(s);
	}
	UpdateHelicopterGun(s, *look, c, now);
	UpdateHelicopterCover(s, *look, c, now);
	UpdateRotorSound(s, *look, c, now);
}


bool HelicopterKnowsDropPlace(SOLDIERTYPE const& s)
{
	return g_helicopter_clocks[s.ubID].drops;
}


void HelicopterIsThereAtOnce(SOLDIERTYPE& s, INT8 const level)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || !HelicopterMayDrop(s) || !HelicopterKnowsDropPlace(s)) return;
	HelicopterState& h = s.helicopter;
	HelicopterClock& c = g_helicopter_clocks[s.ubID];

	// the way it doesn't fly any more takes its fuel too
	double const tiles = TilesBetween(s.sGridNo, c.drop_grid);
	c.fuel += tiles * look->flight_fuel_per_100_tiles / 100;
	if (look->flight_speed > 0) c.fuel += tiles / look->flight_speed * look->hover_fuel_per_minute / 60;
	if (HelicopterIsOnItsWay(s)) EndHelicopterFlight(s, c);

	EVENT_SetSoldierPosition(&s, c.drop_grid, SSP_NONE);
	TurnHelicopterHull(s, c.drop_hull);
	bool const was_up = !HelicopterOnGround(s);
	if (h.order == HELI_FLYING && c.ramp && level == FIRST_LEVEL && HelicopterMayLandHere(s)) h.order = HELI_ENGINES_ON;
	h.height     = FLOAT(HelicopterWantedHeight(h, *look, 0));
	h.climb      = 0;
	c.turn       = 0;
	c.sway       = 0;
	c.door       = 0;
	c.extensions = 0;
	c.clamshell  = 0;
	ShowHelicopterHeight(s, h.height);
	UpdateMercStructureInfo(&s);
	if (was_up && HelicopterOnGround(s)) HelicopterTouchesDown(s);
	c.storey = INT32(HelicopterHeightUnits(s) / WALL_HEIGHT_UNITS);
	HelicopterCrewLooks(s);
	fInterfacePanelDirty = DIRTYLEVEL2;
}


void ResetHelicopter(SOLDIERTYPE& s)
{
	if (!IsModelHelicopterBody(s.ubBodyType)) return;
	bool const in_the_way = HasGroundFootprint(s);
	// (one that was falling is on the ground now and blows up there)
	bool const falling = HelicopterIsFalling(s) && s.bLife <= 0;
	// (the flags stay until its first pass there: it may be placed twice)
	UINT8 const arrival = s.helicopter.flags & HELI_ARRIVAL_FLAGS;
	bool  const in_air  = s.bLife > 0 &&
		(arrival & HELI_COMES_FLYING || (arrival & HELI_COMES_TO_BATTLE && EnemiesAwaitHelicopter(s)));
	HelicopterLook const* const look = HelicopterLookOf(s);
	s.helicopter = HelicopterState{};
	if (falling) s.helicopter.order = HELI_FALLING;
	if (in_air && look)
	{
		s.helicopter.order  = HELI_FLYING;
		s.helicopter.spin   = 1;
		s.helicopter.height = FLOAT(look->flight_heights.front());
		s.helicopter.flags  = arrival;
	}
	ShowHelicopterHeight(s, s.helicopter.height);
	StopRotorSound(g_helicopter_clocks[s.ubID]);
	g_helicopter_clocks[s.ubID] = HelicopterClock{};
	if (!in_the_way || !HasGroundFootprint(s)) UpdateMercStructureInfo(&s);
}


void HelicopterArrives(SOLDIERTYPE& s, bool const loaded)
{
	if (!IsModelHelicopterBody(s.ubBodyType)) return;
	s.helicopter = HelicopterState{};
	if (IsModelAeroplaneBody(s.ubBodyType)) return; // (it never hovers)
	if (loaded)                    s.helicopter.flags |= HELI_COMES_FLYING;
	if (EnemiesAwaitHelicopter(s)) s.helicopter.flags |= HELI_COMES_TO_BATTLE;
}


void PointHelicopter(SOLDIERTYPE& s, UINT8 const hull)
{
	TurnHelicopterHull(s, hull);
}


void HelicopterLeavesSector(SOLDIERTYPE& s)
{
	if (!IsModelHelicopterBody(s.ubBodyType)) return;
	WaldoStopsWorkOn(s);
	s.helicopter = HelicopterState{};
	ShowHelicopterHeight(s, 0);
	StopRotorSound(g_helicopter_clocks[s.ubID]);
	g_helicopter_clocks[s.ubID] = HelicopterClock{};
}


void HelicopterForgetsBattle(SOLDIERTYPE& s)
{
	if (IsModelAeroplaneBody(s.ubBodyType)) return; // (for it this flag is AEROPLANE_STRIKES)
	if (s.helicopter.flags & HELI_COMES_TO_BATTLE && !s.bInSector && !EnemiesAwaitHelicopter(s))
	{
		s.helicopter.flags &= ~HELI_COMES_TO_BATTLE;
	}
}


void StopHelicopterSounds()
{
	for (HelicopterClock& c : g_helicopter_clocks) StopRotorSound(c);
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

namespace {

HelicopterLook TestHelicopter()
{
	HelicopterLook look;
	look.flight_heights = { 100, 130, 160, 200 };
	return look;
}

// seconds later, asked at a frame rate
void FlyFor(HelicopterState& h, HelicopterLook const& look, double const seconds, double const per_second = 40)
{
	for (INT32 i = 0; i != INT32(std::lround(seconds * per_second)); ++i) AdvanceHelicopter(h, look, 1 / per_second);
}

}


TEST(Helicopter, EnginesAndHeight)
{
	HelicopterLook const look = TestHelicopter();
	HelicopterState h;
	FlyFor(h, look, 3);
	EXPECT_EQ(h.spin, 0);
	EXPECT_EQ(h.rotor, 0);
	EXPECT_EQ(h.height, 0);

	// the engines run up in their time; ordered to fly it waits for them on the ground
	h.order = HELI_FLYING;
	FlyFor(h, look, 4.4);
	EXPECT_LT(h.spin, 1);
	EXPECT_EQ(h.height, 0);
	EXPECT_EQ(HelicopterWantedHeight(h, look), 0);
	FlyFor(h, look, 0.2);
	EXPECT_EQ(h.spin, 1);

	// up softly: in its time, never past the height, at rest there
	double highest = 0, fastest = 0;
	for (INT32 i = 0; i != 100; ++i)
	{
		double const before = h.height;
		AdvanceHelicopter(h, look, 0.025);
		highest = std::max<double>(highest, h.height);
		fastest = std::max<double>(fastest, h.height - before);
		EXPECT_GE(h.height, before);
	}
	EXPECT_GT(h.height, 95);
	FlyFor(h, look, 0.5);
	EXPECT_EQ(h.height, 100);
	EXPECT_EQ(h.climb, 0);
	EXPECT_LE(highest, 100.001);
	EXPECT_LT(fastest, 2.1); // (pixels in 25 ms: it doesn't jump)

	// each next height
	for (UINT8 step = 1; step != 4; ++step)
	{
		h.height_step = step;
		FlyFor(h, look, 4);
		EXPECT_EQ(h.height, look.flight_heights[step]);
	}

	// off the ground the engines don't stop
	h.order = HELI_ENGINES_OFF;
	FlyFor(h, look, 1);
	EXPECT_EQ(h.spin, 1);
	EXPECT_GT(h.height, 0);
	FlyFor(h, look, 6);
	EXPECT_EQ(h.height, 0);
	FlyFor(h, look, 5);
	EXPECT_EQ(h.spin, 0);
	FLOAT const rest = h.rotor;
	FlyFor(h, look, 1);
	EXPECT_EQ(h.rotor, rest);
}


TEST(Helicopter, OneFlightHeight)
{
	HelicopterLook look = TestHelicopter();
	EXPECT_EQ(HelicopterClearHeight(look), 50);

	// chosen in the game: the highest one alone, at the speed the four were climbed at
	look.flight_heights = { 200 };
	look.climb_ms       = 5200;
	EXPECT_EQ(HelicopterClearHeight(look), 50); // still a storey: over the roofs from there on
	HelicopterState h;
	h.order       = HELI_FLYING;
	h.height_step = 3; // (saved when there were four)
	h.spin        = 1;
	EXPECT_EQ(HelicopterWantedHeight(h, look), 200);
	double fastest = 0;
	for (INT32 i = 0; i != 200; ++i)
	{
		AdvanceHelicopter(h, look, 0.025);
		fastest = std::max<double>(fastest, h.climb);
	}
	EXPECT_GT(h.height, 190);
	EXPECT_LT(h.height, 200);
	EXPECT_NEAR(fastest, 2 * 100 / 2.6, 2);
	FlyFor(h, look, 1);
	EXPECT_EQ(h.height, 200);
	EXPECT_EQ(h.climb, 0);

	look.flight_heights = { 60 };
	EXPECT_EQ(HelicopterClearHeight(look), 30);
}


TEST(Helicopter, GoesDownForTheRope)
{
	HelicopterLook const look = TestHelicopter();
	HelicopterState h;
	h.order       = HELI_FLYING;
	h.spin        = 1;
	h.height_step = 3;
	h.height      = 200;
	for (INT32 i = 0; i != 400; ++i) AdvanceHelicopter(h, look, 0.025, 78);
	EXPECT_FLOAT_EQ(h.height, 78);
	EXPECT_FLOAT_EQ(h.climb, 0);
	FlyFor(h, look, 10); // all are down
	EXPECT_FLOAT_EQ(h.height, 200);
	// one that lands does so, rope or not
	h.order = HELI_ENGINES_ON;
	EXPECT_DOUBLE_EQ(HelicopterWantedHeight(h, look, 78), 0);
}


TEST(Helicopter, RopeHangsOverTheSpot)
{
	VehiclePoint const rope{ 3.2, 0, 0.7 };
	for (UINT8 const hull : HelicopterLook{}.drop_directions)
	{
		for (GridNo const spot : { GridNo(80 * WORLD_COLS + 80), GridNo(81 * WORLD_COLS + 80), GridNo(60 * WORLD_COLS + 95) })
		{
			HelicopterDropPlace const p = HelicopterPlaceForDrop(rope, 13, hull, spot, 99);
			ASSERT_NE(p.grid, NOWHERE);
			double dx, dy;
			INT16  up;
			VehiclePointPlace(rope, hull, 13, dx, dy, up);
			dx += p.x - CellOfColumn(spot);
			dy += p.y - CellOfRow(spot);
			// the rope hangs 26 pixels left of the spot's middle, from 99 above it
			EXPECT_NEAR(2 * (dx - dy), -26, 0.01);
			EXPECT_NEAR(dx + dy - up - p.height, -99, 0.01);
			// that is in its tile
			EXPECT_EQ(p.grid, GETWORLDINDEXFROMWORLDCOORDS(p.y, p.x));
			EXPECT_GT(p.height, 55);
			// broadside: to the side of the spot on the screen, not before or behind it
			EXPECT_GT(std::fabs(2 * (dx - dy) - 2 * (p.grid % WORLD_COLS - spot % WORLD_COLS - (p.grid / WORLD_COLS - spot / WORLD_COLS)) * CELL_X_SIZE), 100);
		}
	}
	// at the world's corner there is no room on one side
	EXPECT_EQ(HelicopterPlaceForDrop(rope, 13, 4, 0, 99).grid, NOWHERE);
}


// docs/mi-24v-sliding-doors-plan.md
TEST(Helicopter, DoorAndWinch)
{
	// the winch is over the door on the viewer's side: at the same height on the screen,
	// the same way from the middle to the left and to the right
	HelicopterLook look;
	look.rope_points = { { 2, 1.2, 1.5 } };
	auto const& hulls = look.drop_directions;
	double dx[2], dy[2];
	INT16  up[2];
	for (INT32 i = 0; i != 2; ++i)
	{
		VehiclePointPlace(HelicopterRopePoint(look, 0, hulls[i]), hulls[i], 13, dx[i], dy[i], up[i]);
	}
	EXPECT_NEAR(dx[0] - dy[0], -(dx[1] - dy[1]), 0.01);
	EXPECT_NEAR(dx[0] + dy[0], dx[1] + dy[1], 0.01);
	EXPECT_GT(dx[0] + dy[0], 10); // nearer to the viewer than the hull's middle
	EXPECT_EQ(up[0], up[1]);

	// he begins at the winch, only ever goes down, and jumps from his animation's place
	EXPECT_EQ(HelicopterRopeRise(HELI_ROPE_FIRST_FRAME, 34), 34);
	for (UINT16 f = HELI_ROPE_FIRST_FRAME; f != 69; ++f)
	{
		EXPECT_GE(HelicopterRopeRise(f, 34), HelicopterRopeRise(f + 1, 34));
		EXPECT_LE(HelicopterRopeRise(f, 34) - HelicopterRopeRise(f + 1, 34), 1);
	}
	EXPECT_EQ(HelicopterRopeRise(HELI_ROPE_JUMP_FRAME, 34), 0);
	EXPECT_EQ(HelicopterRopeRise(30, -5), 0);
}


TEST(Helicopter, DoorOpensAndShuts)
{
	HelicopterClock c;
	auto const pass = [&c](double const seconds) { for (INT32 i = 0; i != INT32(std::lround(seconds * 50)); ++i) MoveHelicopterDoor(c, 0.02); };
	pass(1);
	EXPECT_EQ(c.door, 0);
	c.drops = c.door_opens = true;
	pass(HELI_DOOR_SECONDS / 2);
	EXPECT_NEAR(c.door, 0.5, 0.02);
	pass(HELI_DOOR_SECONDS);
	EXPECT_EQ(c.door, 1);
	// it waits for the rope
	SOLDIERTYPE man{};
	man.bActive     = TRUE;
	man.bInSector   = TRUE;
	man.usAnimState = HELIDROP;
	man.usAniFrame  = 60;
	c.ropes[0].man  = &man;
	pass(0.1);
	EXPECT_EQ(HelicopterRopeMan(c), &man);
	EXPECT_GT(c.ropes[0].out, HELI_ROPE_MORE);
	man.usAnimState = STANDING;
	c.door_opens    = false;
	pass(0.2);
	EXPECT_EQ(HelicopterRopeMan(c), nullptr);
	EXPECT_GT(c.ropes[0].out, 0);
	EXPECT_EQ(c.door, 1);
	pass(3);
	EXPECT_EQ(c.ropes[0].out, 0);
	EXPECT_EQ(c.door, 0);

	// three ropes at once: the door waits for the last of them
	SOLDIERTYPE other = man;
	other.usAnimState = man.usAnimState = HELIDROP;
	other.usAniFrame  = 10;
	c.door_opens   = true;
	pass(2);
	c.ropes[0].man = &man;
	c.ropes[2].man = &other;
	pass(0.1);
	EXPECT_EQ(HelicopterRopeMan(c, 0), &man);
	EXPECT_EQ(HelicopterRopeMan(c, 1), nullptr);
	EXPECT_EQ(HelicopterRopeMan(c, 2), &other);
	EXPECT_LT(c.ropes[2].out, c.ropes[0].out);
	EXPECT_EQ(c.ropes[1].out, 0);
	man.usAnimState = STANDING;
	c.door_opens    = false;
	pass(2);
	EXPECT_EQ(c.ropes[0].out, 0);
	EXPECT_FALSE(HelicopterRopesAreUp(c));
	EXPECT_EQ(c.door, 1);
	other.usAnimState = STANDING;
	pass(3);
	EXPECT_TRUE(HelicopterRopesAreUp(c));
	EXPECT_EQ(c.door, 0);
}


// docs/mh-47e-chinook-pipeline-plan.md, G3
TEST(Helicopter, SpotsOfThreeRopes)
{
	HelicopterLook look;
	look.rope_points     = { { -7.07, 0, 2.04 }, { -7.07, -0.66, 2.04 }, { -7.07, 0.66, 2.04 } };
	look.drop_directions = { { 0, 24 } };
	GridNo const spot = 80 * WORLD_COLS + 80;
	auto const all = [](GridNo) { return true; };
	// the nose up to the right: the tiles beside it in its row, up to the left: in its column
	EXPECT_EQ(HelicopterDropSpots(look, 13, 0, spot, all), (std::vector<GridNo>{ spot, GridNo(spot - 1), GridNo(spot + 1) }));
	std::vector<GridNo> const other = HelicopterDropSpots(look, 13, 24, spot, all);
	EXPECT_EQ(std::abs(other[1] - spot), WORLD_COLS);
	EXPECT_EQ(other[1] - spot, spot - other[2]);
	EXPECT_EQ(HelicopterDropCentre(look, 13, 0, spot, all), spot);

	// one of them is not free: another one beside it, never twice the same
	std::vector<GridNo> const aslant = HelicopterDropSpots(look, 13, 0, spot, [&](GridNo const g) { return g != spot + 1; });
	EXPECT_EQ(aslant[1], spot - 1);
	EXPECT_NE(aslant[2], spot + 1);
	EXPECT_NE(aslant[2], NOWHERE);
	EXPECT_NE(aslant[2], spot);
	// ... but a step away all three have room
	GridNo const centre = HelicopterDropCentre(look, 13, 0, spot, [&](GridNo const g) { return g != spot + 1; });
	std::vector<GridNo> const straight = HelicopterDropSpots(look, 13, 0, centre, [&](GridNo const g) { return g != spot + 1; });
	EXPECT_LE(TilesBetween(centre, spot), 1.0);
	EXPECT_EQ(straight[2], centre + 1);

	// room for one only, for none
	auto const one = [&](GridNo const g) { return g == spot + 2; };
	EXPECT_EQ(HelicopterDropCentre(look, 13, 0, spot, one), spot + 2);
	EXPECT_EQ(HelicopterDropSpots(look, 13, 0, spot + 2, one), (std::vector<GridNo>{ GridNo(spot + 2), NOWHERE, NOWHERE }));
	EXPECT_EQ(HelicopterDropCentre(look, 13, 0, spot, [](GridNo) { return false; }), NOWHERE);
	// at the world's corner
	EXPECT_EQ(HelicopterDropSpots(look, 13, 0, 0, all)[2], 1);

	// one rope: only its own spot
	look.rope_points.resize(1);
	EXPECT_EQ(HelicopterDropSpots(look, 13, 0, spot, all).size(), 1u);
}


// docs/mh-47e-chinook-pipeline-plan.md, G4
TEST(Helicopter, WayOverTheRamp)
{
	HelicopterLook look;
	look.ramp_way = { { -3.2, 0.7, 1.06 }, { -4.75, 0.7, 1.06 }, { -6.85, 0.75, 0.45 }, { -7.69, 0.77, 0 } };
	double const length = HelicopterRampLength(look, 13);
	EXPECT_NEAR(length, 58.4, 0.1);
	EXPECT_DOUBLE_EQ(HelicopterRampPoint(look, 13, 0, 0).forward, -3.2);
	EXPECT_DOUBLE_EQ(HelicopterRampPoint(look, 13, 0, 0).right, 0.7);
	EXPECT_DOUBLE_EQ(HelicopterRampPoint(look, 13, 1, 0).right, -0.7);
	EXPECT_NEAR(HelicopterRampPoint(look, 13, 0, (6.85 - 3.2) * 13).up, 0.45, 1e-9);
	EXPECT_NEAR(HelicopterRampPoint(look, 13, 0, length + 5).up, 0, 1e-9);
	EXPECT_NEAR(HelicopterRampPoint(look, 13, 0, length + 5).forward, -7.69, 1e-9);
	double before = 2;
	for (double c = 0; c < length; c += 1)
	{
		double const up = HelicopterRampPoint(look, 13, 0, c).up;
		EXPECT_LE(up, before);
		before = up;
	}

	// the nose to the north, to the west: ten tiles behind it, one to each side
	GridNo const base = 80 * WORLD_COLS + 80;
	EXPECT_EQ(HelicopterRampTiles(look, 13, 0, base),  (std::array<GridNo, 2>{ { GridNo(base + 10 * WORLD_COLS + 1), GridNo(base + 10 * WORLD_COLS - 1) } }));
	EXPECT_EQ(HelicopterRampTiles(look, 13, 24, base), (std::array<GridNo, 2>{ { GridNo(base + 10 - WORLD_COLS), GridNo(base + 10 + WORLD_COLS) } }));
	EXPECT_EQ(HelicopterRampTiles(look, 13, 0, 155 * WORLD_COLS + 80)[0], NOWHERE); // out of the world
}


TEST(Helicopter, WalkersOnTheRamp)
{
	// one after another in each file, never nearer, the first one waits at the end
	std::vector<HelicopterDropView::Walker> w;
	w.push_back({ nullptr, 0, 0, false });
	MoveHelicopterWalkers(w, 58, 0.5);
	w.push_back({ nullptr, 1, 0, false });
	w.push_back({ nullptr, 0, 0, false });
	EXPECT_NEAR(w[0].cells, 10.7, 0.1);
	MoveHelicopterWalkers(w, 58, 0.1);
	EXPECT_EQ(w[2].cells, 0); // (too near still)
	EXPECT_GT(w[1].cells, 0);
	for (INT32 i = 0; i != 100; ++i) MoveHelicopterWalkers(w, 58, 0.05);
	EXPECT_EQ(w[0].cells, 58);
	EXPECT_EQ(w[1].cells, 58);
	EXPECT_EQ(w[2].cells, 58 - HELI_RAMP_WALK_GAP);
	w[0].off = true;
	MoveHelicopterWalkers(w, 58, 5);
	EXPECT_EQ(w[2].cells, 58);
}


TEST(Helicopter, ExtensionsOfTheRamp)
{
	HelicopterClock c;
	c.drops = c.ramp = c.door_opens = true;
	auto const pass = [&](double const seconds) { for (INT32 i = 0; i != INT32(std::lround(seconds * 40)); ++i) MoveHelicopterDoor(c, 0.025, HELI_RAMP_SECONDS); };
	pass(2.3);
	EXPECT_LT(c.door, 1);
	EXPECT_EQ(c.extensions, 0);
	pass(1.5);
	EXPECT_EQ(c.door, 1);
	EXPECT_EQ(c.extensions, 1);
	// back in the other order
	c.door_opens = false;
	pass(1.1);
	EXPECT_EQ(c.door, 1);
	EXPECT_LT(c.extensions, 0.2);
	pass(2.7);
	EXPECT_EQ(c.door, 0);
	EXPECT_EQ(c.extensions, 0);
	EXPECT_EQ(c.clamshell, 0);
	// for ropes they stay folded
	c.door_opens = true;
	c.ramp       = false;
	pass(5);
	EXPECT_EQ(c.door, 1);
	EXPECT_EQ(c.extensions, 0);
}


TEST(Helicopter, ClamshellDoorsBehindTheRamp)
{
	HelicopterClock c;
	c.drops = c.ramp = c.door_opens = true;
	auto const pass = [&](double const seconds)
	{
		for (INT32 i = 0; i != INT32(std::lround(seconds * 40)); ++i) MoveHelicopterDoor(c, 0.025, HELI_RAMP_SECONDS, HELI_CLAMSHELL_SECONDS);
	};
	pass(1.9);
	EXPECT_GT(c.clamshell, 0.9);
	EXPECT_LT(c.clamshell, 1);
	EXPECT_EQ(c.door, 0);
	pass(2.3);
	EXPECT_EQ(c.clamshell, 1);
	EXPECT_GT(c.door, 0.8);
	EXPECT_LT(c.door, 1);
	EXPECT_EQ(c.extensions, 0);
	pass(1.6);
	EXPECT_EQ(c.extensions, 1);
	// all of it back in the other order
	c.door_opens = false;
	pass(3.4);
	EXPECT_EQ(c.extensions, 0);
	EXPECT_GT(c.door, 0);
	EXPECT_EQ(c.clamshell, 1);
	pass(0.8);
	EXPECT_EQ(c.door, 0);
	EXPECT_GT(c.clamshell, 0.5);
	pass(2);
	EXPECT_EQ(c.clamshell, 0);
}


TEST(Helicopter, RoomOnTheRamp)
{
	EXPECT_EQ(HelicopterRampRoom(0), 1u);
	EXPECT_EQ(HelicopterRampRoom(4.49 * 13), 3u); // the Chinook
	EXPECT_EQ(HelicopterRampRoom(8.3 * 13), 5u);  // the Mi-26
}


TEST(Helicopter, CourseDoesNotDependOnFrameRate)
{
	HelicopterLook const look = TestHelicopter();
	HelicopterState a, b;
	a.order = b.order = HELI_FLYING;
	FlyFor(a, look, 6, 20);
	FlyFor(b, look, 6, 100);
	EXPECT_NEAR(a.height, b.height, 0.5);
	EXPECT_NEAR(a.spin, b.spin, 0.001);

	// turned back on its way down it doesn't touch the ground
	FlyFor(a, look, 3, 40);
	a.order = HELI_ENGINES_ON;
	FlyFor(a, look, 1.2, 40);
	EXPECT_LT(a.height, 80);
	EXPECT_LT(a.climb, 0);
	a.order = HELI_FLYING;
	double lowest = a.height;
	for (INT32 i = 0; i != 160; ++i) { AdvanceHelicopter(a, look, 0.025); lowest = std::min<double>(lowest, a.height); }
	EXPECT_GT(lowest, 0);
	EXPECT_EQ(a.height, 100);
}


// ---- its flight to another place

namespace {

HelicopterState FlyingState(GridNo const target, UINT8 const flags = HELI_ON_ITS_WAY)
{
	HelicopterState h;
	h.order  = HELI_FLYING;
	h.spin   = 1;
	h.height = 200;
	h.target = target;
	h.flags  = flags;
	return h;
}

HelicopterPlace OverTile(GridNo const g, UINT8 const hull) { return HelicopterPlace{ CellOfColumn(g), CellOfRow(g), hull, 0 }; }

inline GridNo TileAt(INT32 const x, INT32 const y) { return GridNo(y * WORLD_COLS + x); }

// until it is there; the seconds, -1: not in a minute
double FlyThere(HelicopterState& h, HelicopterLook const& look, HelicopterPlace& p, double const per_second = 40)
{
	for (INT32 i = 1; i <= INT32(60 * per_second); ++i)
	{
		if (AdvanceHelicopterFlight(h, look, p, 1 / per_second)) return i / per_second;
	}
	return -1;
}

}


TEST(Helicopter, FliesStraightToItsTarget)
{
	HelicopterLook const look = TestHelicopter();
	GridNo const from = TileAt(50, 50);
	GridNo const to   = TileAt(80, 50);
	HelicopterState h = FlyingState(to);
	HelicopterPlace p = OverTile(from, 0);
	double fastest = 0, hardest = 0, last = 0, seconds = 0;
	for (; seconds < 30; seconds += 0.025)
	{
		bool const there = AdvanceHelicopterFlight(h, look, p, 0.025);
		// first its hull turns to the course, then it flies
		if (p.hull < 6) { EXPECT_EQ(h.vx, 0); }
		EXPECT_NEAR(p.y, 505, 1e-3);
		EXPECT_LE(p.x, 805.3);
		double const speed = std::hypot(h.vx, h.vy);
		fastest = std::max(fastest, speed);
		if (!there) hardest = std::max(hardest, std::fabs(speed - last));
		last = speed;
		if (there) break;
	}
	EXPECT_NEAR(fastest, 100, 0.5);   // 10 tiles a second
	EXPECT_LT(hardest, 80 * 0.025 * 1.6); // it speeds up and brakes softly
	EXPECT_GT(seconds, 4);
	EXPECT_LT(seconds, 7);
	EXPECT_EQ(p.hull, 8);
	EXPECT_EQ(p.x, 805);
	EXPECT_EQ(p.y, 505);
	EXPECT_EQ(h.vx, 0);
	EXPECT_EQ(h.vy, 0);

	// the same at another frame rate
	HelicopterState a = FlyingState(TileAt(20, 90)), b = a;
	HelicopterPlace pa = OverTile(from, 20), pb = pa;
	AdvanceHelicopterFlight(a, look, pa, 0); // (nothing)
	EXPECT_EQ(pa.x, pb.x);
	for (INT32 i = 0; i != 40; ++i)  AdvanceHelicopterFlight(a, look, pa, 0.05);
	for (INT32 i = 0; i != 200; ++i) AdvanceHelicopterFlight(b, look, pb, 0.01);
	EXPECT_NEAR(pa.x, pb.x, 0.05);
	EXPECT_NEAR(pa.y, pb.y, 0.05);
	EXPECT_EQ(pa.hull, pb.hull);
	EXPECT_NEAR(FlyThere(a, look, pa, 20), FlyThere(b, look, pb, 100), 0.11);
	EXPECT_EQ(pa.x, 205);
	EXPECT_EQ(pb.y, 905);
}


TEST(Helicopter, SlidesToTheNextTile)
{
	// the last tile and a half: its hull keeps its direction, also between two of the 8
	HelicopterLook const look = TestHelicopter();
	HelicopterState h = FlyingState(TileAt(51, 51));
	HelicopterPlace p = OverTile(TileAt(50, 50), 19);
	double const seconds = FlyThere(h, look, p);
	EXPECT_GT(seconds, 0.3);
	EXPECT_LT(seconds, 2.5);
	EXPECT_EQ(p.hull, 19);
	EXPECT_EQ(p.x, 515);
	EXPECT_EQ(p.y, 515);
}


TEST(Helicopter, SentElsewhereOnItsWay)
{
	HelicopterLook const look = TestHelicopter();
	for (double const at : { 1.0, 2.0, 2.9, 3.4 })
	{
		HelicopterState h = FlyingState(TileAt(80, 50));
		HelicopterPlace p = OverTile(TileAt(50, 50), 8);
		for (double t = 0; t < at; t += 0.025) AdvanceHelicopterFlight(h, look, p, 0.025);
		EXPECT_GT(std::hypot(h.vx, h.vy), 40);
		h.target = TileAt(50, 40);
		double farthest = p.x;
		double seconds  = -1;
		for (double t = 0; t < 30; t += 0.025)
		{
			bool const there = AdvanceHelicopterFlight(h, look, p, 0.025);
			farthest = std::max(farthest, p.x);
			if (there) { seconds = t; break; }
		}
		EXPECT_LE(farthest, 806); // never past the place it was sent to first
		EXPECT_GT(seconds, 0);
		EXPECT_EQ(p.x, 505);
		EXPECT_EQ(p.y, 405);
	}
}


TEST(Helicopter, BrakesNearby)
{
	HelicopterLook const look = TestHelicopter();
	for (double const at : { 0.1, 1.0, 2.0, 3.0, 3.8 })
	{
		HelicopterState h = FlyingState(TileAt(80, 65));
		HelicopterPlace p = OverTile(TileAt(50, 50), 10);
		for (double t = 0; t < at; t += 0.025) AdvanceHelicopterFlight(h, look, p, 0.025);
		double const x = p.x, y = p.y;
		h.target = HelicopterBrakingTile(h, p);
		h.flags |= HELI_BRAKES;
		EXPECT_LE(std::hypot(CellOfColumn(h.target) - x, CellOfRow(h.target) - y), 40) << at; // 4 tiles at most
		EXPECT_LE(CellOfColumn(h.target), 805);
		UINT8  const hull    = p.hull;
		double const seconds = FlyThere(h, look, p);
		EXPECT_GT(seconds, 0);
		EXPECT_LT(seconds, 2) << at;
		EXPECT_EQ(p.hull, hull);
	}
	// hardly before its target it goes on to it; at rest it stays
	HelicopterState h = FlyingState(TileAt(52, 50));
	h.vx = 90;
	EXPECT_EQ(HelicopterBrakingTile(h, OverTile(TileAt(50, 50), 8)), TileAt(52, 50));
	h.vx = 0;
	EXPECT_EQ(HelicopterBrakingTile(h, OverTile(TileAt(50, 50), 8)), TileAt(50, 50));
}


TEST(Helicopter, WayAndDirections)
{
	EXPECT_EQ(HelicopterCourse( 0, -1),  0);
	EXPECT_EQ(HelicopterCourse( 1, -1),  4);
	EXPECT_EQ(HelicopterCourse( 1,  0),  8);
	EXPECT_EQ(HelicopterCourse( 0,  1), 16);
	EXPECT_EQ(HelicopterCourse(-1,  0), 24);
	EXPECT_EQ(HelicopterCourse(-0.01, -1), 0);
	EXPECT_EQ(HelicopterGameDirection(0),  NORTH);
	EXPECT_EQ(HelicopterGameDirection(1),  NORTH);
	EXPECT_EQ(HelicopterGameDirection(2),  NORTHEAST);
	EXPECT_EQ(HelicopterGameDirection(5),  NORTHEAST);
	EXPECT_EQ(HelicopterGameDirection(8),  EAST);
	EXPECT_EQ(HelicopterGameDirection(29), NORTHWEST);
	EXPECT_EQ(HelicopterGameDirection(30), NORTH);

	EXPECT_TRUE(HelicopterLineTiles(TileAt(5, 5), TileAt(5, 5)).empty());
	GridNo const from = TileAt(70, 80);
	for (GridNo const to : { TileAt(71, 80), TileAt(40, 95), TileAt(90, 81), TileAt(70, 20), TileAt(60, 70), TileAt(155, 3) })
	{
		std::vector<GridNo> const way = HelicopterLineTiles(from, to);
		ASSERT_EQ(INT32(way.size()), std::max(std::abs(to % WORLD_COLS - 70), std::abs(to / WORLD_COLS - 80)));
		EXPECT_EQ(way.back(), to);
		GridNo last = from;
		for (GridNo const g : way) // each one beside the one before
		{
			EXPECT_LE(std::abs(g % WORLD_COLS - last % WORLD_COLS), 1);
			EXPECT_LE(std::abs(g / WORLD_COLS - last / WORLD_COLS), 1);
			EXPECT_NE(g, last);
			last = g;
		}
	}

	HelicopterLook look = TestHelicopter();
	EXPECT_EQ(HelicopterWayAP(look, from, from), 0);
	EXPECT_EQ(HelicopterWayAP(look, from, TileAt(71, 80)), 1);  // 0.5, a whole one
	EXPECT_EQ(HelicopterWayAP(look, from, TileAt(90, 80)), 10);
	EXPECT_EQ(HelicopterWayAP(look, from, TileAt(80, 90)), 8);  // 14.1 tiles
	look.flight_ap_per_tile = 0;
	EXPECT_EQ(HelicopterWayAP(look, from, TileAt(90, 80)), 0);
	look.flight_ap_per_tile = 20;
	EXPECT_EQ(HelicopterWayAP(look, TileAt(0, 0), TileAt(159, 159)), 4498);
}


TEST(Helicopter, RotorPictures)
{
	HelicopterLook look = TestHelicopter();
	// one step of the hull (11.25 degrees clockwise) takes the standing blades along
	EXPECT_EQ(MainRotorPhase(0, 4, 0), 32);
	EXPECT_EQ(MainRotorPhase(0, 4, 1), 24);
	EXPECT_EQ(MainRotorPhase(0, 4, 4), 0);
	EXPECT_EQ(MainRotorPhase(0, 4, 5), 56);
	EXPECT_EQ(MainRotorPhase(0, 4, 8), 32); // (a quarter of a circle: the next blade)
	EXPECT_EQ(MainRotorPhase(45, 4, 4), 32);
	EXPECT_EQ(MainRotorPhase(89.9, 4, 4), 0);
	EXPECT_EQ(MainRotorPhase(0, 2, 16), MainRotorPhase(0, 2, 0));
	for (UINT8 blades = 2; blades <= 8; ++blades)
	{
		for (UINT8 k = 0; k != 32; ++k) EXPECT_LT(MainRotorPhase(359.0 / blades, blades, k), HELI_ROTOR_PHASES);
	}

	// sharp while it stands or turns slowly, 22 and 45 degrees at full speed
	HelicopterState h;
	EXPECT_FALSE(MainRotorPicture(h, look, 0, 4).smeared);
	h.spin = 0.2f;
	EXPECT_FALSE(MainRotorPicture(h, look, 0, 4).smeared);
	h.spin = 1;
	RotorPicture p = MainRotorPicture(h, look, 4, 4);
	EXPECT_TRUE(p.smeared);
	EXPECT_EQ(p.frame, 2 * HELI_SMEAR_PHASES);
	look.rotor_smear = 45;
	EXPECT_EQ(MainRotorPicture(h, look, 4, 4).frame, 3 * HELI_SMEAR_PHASES);
	look.rotor_smear = 0;
	EXPECT_FALSE(MainRotorPicture(h, look, 4, 4).smeared);
	look.rotor_smear = 22;
	EXPECT_FALSE(MainRotorPicture(h, look, 4, 0).smeared); // (no such file)
	// the smear grows with the speed, one level after the other
	INT32 last = -1;
	for (INT32 i = 0; i <= 100; ++i)
	{
		h.spin = FLOAT(i / 100.0);
		p = MainRotorPicture(h, look, 4, 4);
		INT32 const level = p.smeared ? p.frame / HELI_SMEAR_PHASES : -1;
		EXPECT_GE(level, last);
		EXPECT_LE(level, last + 1);
		last = level;
	}
	EXPECT_EQ(last, 2);

	h.tail = 90;
	h.spin = 1;
	EXPECT_TRUE(TailRotorPicture(h, look, 3, 16).smeared);
	EXPECT_EQ(TailRotorPicture(h, look, 3, 16).frame, 3 * 16 + 8);
	h.tail = 179.9f;
	EXPECT_EQ(TailRotorPicture(h, look, 3, 16).frame, 3 * 16);
	h.spin = 0.1f;
	EXPECT_FALSE(TailRotorPicture(h, look, 3, 16).smeared);
}


// docs/mi-24v-hind-e-pipeline-plan.md, G1: seen from above
TEST(Helicopter, RotorTurnsEitherWay)
{
	HelicopterLook look = TestHelicopter();
	look.blades = 5;
	HelicopterState a;
	a.order = HELI_ENGINES_ON;
	a.spin  = 1;
	a.rotor = 10;
	HelicopterState c = a;
	double const seconds = 5 / look.rotor_speed; // (5 degrees at full speed)
	AdvanceHelicopter(a, look, seconds);
	look.rotor_clockwise = true;
	AdvanceHelicopter(c, look, seconds);
	EXPECT_NEAR(a.rotor, 15, 0.01);
	EXPECT_NEAR(c.rotor, 5, 0.01);
	EXPECT_FLOAT_EQ(a.tail, c.tail);
	for (INT32 i = 0; i != 200; ++i)
	{
		AdvanceHelicopter(c, look, 0.0137);
		ASSERT_GE(c.rotor, 0);
		ASSERT_LE(c.rotor, 72);
		ASSERT_LT(MainRotorPhase(c.rotor, 5, i % 32), HELI_ROTOR_PHASES);
	}
}


// docs/mh-47e-chinook-pipeline-plan.md, G1: two main rotors, geared to each other
TEST(Helicopter, RearRotorTurnsTheOtherWay)
{
	HelicopterLook look = TestHelicopter();
	look.blades = 3;
	look.rotor_smear = 60;
	HelicopterState h;
	h.order = HELI_ENGINES_ON;
	for (UINT8 hull = 0; hull != 32; ++hull)
	{
		// (at 0 both stand alike)
		h.rotor = 0;
		h.spin  = 0;
		EXPECT_EQ(RearRotorPicture(h, look, hull, 4).frame, MainRotorPicture(h, look, hull, 4).frame);
		INT32 const start = MainRotorPhase(0, 3, hull);
		h.spin = 1;
		for (INT32 i = 0; i != 100; ++i)
		{
			AdvanceHelicopter(h, look, 0.0137);
			RotorPicture const front = MainRotorPicture(h, look, hull, 0);
			RotorPicture const rear  = RearRotorPicture(h, look, hull, 0);
			ASSERT_LT(rear.frame, HELI_ROTOR_PHASES);
			// as far from there, each its way
			EXPECT_EQ((front.frame + rear.frame - 2 * start + 4 * HELI_ROTOR_PHASES) % HELI_ROTOR_PHASES, 0);
			EXPECT_TRUE(RearRotorPicture(h, look, hull, 4).smeared);
			EXPECT_LT(RearRotorPicture(h, look, hull, 4).frame, 4 * HELI_SMEAR_PHASES);
		}
	}
}


TEST(Helicopter, SideGuns)
{
	EXPECT_EQ(HelicopterSideGunRest(0, true), 8);
	EXPECT_EQ(HelicopterSideGunRest(0, false), 24);
	EXPECT_EQ(HelicopterSideGunRest(30, true), 6);
	// (its nose up on the screen and to the right, down and to the left)
	EXPECT_TRUE(HelicopterSideGunOverHull(8, true));
	EXPECT_FALSE(HelicopterSideGunOverHull(8, false));
	EXPECT_TRUE(HelicopterSideGunOverHull(24, false));
	EXPECT_FALSE(HelicopterSideGunOverHull(24, true));
	EXPECT_TRUE(HelicopterSideGunOverHull(16, true));
	EXPECT_TRUE(HelicopterSideGunOverHull(16, false));
	EXPECT_FALSE(HelicopterSideGunOverHull(0, true));
	EXPECT_FALSE(HelicopterSideGunOverHull(0, false));
	for (UINT8 f = 0; f != 32; ++f) EXPECT_EQ(HelicopterSideGunOverHull(f, true), HelicopterSideGunOverHull((32 - f) % 32, false));
}


// The wheels fold and come out near the ground; one that falls keeps them folded
TEST(Helicopter, WheelsFold)
{
	HelicopterState h;
	EXPECT_FALSE(HelicopterWheelsUp(h));
	h.order  = HELI_FLYING;
	h.height = HELI_WHEELS_UP_HEIGHT - 1;
	EXPECT_FALSE(HelicopterWheelsUp(h));
	h.height = HELI_WHEELS_UP_HEIGHT;
	EXPECT_TRUE(HelicopterWheelsUp(h));
	h.height = 5;
	h.order  = HELI_FALLING;
	EXPECT_TRUE(HelicopterWheelsUp(h));
}


TEST(Helicopter, DataIsChecked)
{
	auto const parse = [](ST::string const& rest, ST::string const& rotor = R"("blades": 4, "hub": [2, 0, 3.7])")
	{
		return ParseHelicopterLook(JsonValue::deserialize("{\"rotor\": {" + rotor + "}, " + rest + "}").toObject());
	};
	ST::string const least = R"("tailRotor": {}, "flightHeights": [100])";
	HelicopterLook const h = parse(least);
	EXPECT_EQ(h.blades, 4);
	EXPECT_DOUBLE_EQ(h.hub.up, 3.7);
	EXPECT_DOUBLE_EQ(h.rotor_radius, 0); // no dust
	EXPECT_DOUBLE_EQ(h.rotor_speed, 760);
	EXPECT_DOUBLE_EQ(h.rotor_smear, 22);
	EXPECT_FALSE(h.rotor_clockwise);
	EXPECT_TRUE(parse(least, R"("blades": 5, "hub": [2, 0, 3.7], "clockwise": true)").rotor_clockwise);
	EXPECT_DOUBLE_EQ(h.tail_repeat, 180);
	EXPECT_EQ(h.climb_ms, 2600);
	EXPECT_EQ(h.engine_ap, 10);
	EXPECT_TRUE(h.rotor_sound.empty());
	EXPECT_TRUE(h.panel.empty()); // the tank's or the Hummer's
	EXPECT_EQ(h.landing_cost_map_edges, 0u);
	EXPECT_EQ(h.landing_cost_anywhere, 0u);
	HelicopterLook const p = parse(least + R"(, "panel": "a.png", "landingCostMapEdges": 1000, "landingCostAnywhere": 5000)");
	EXPECT_EQ(p.panel, "a.png");
	EXPECT_EQ(p.landing_cost_map_edges, 1000u);
	EXPECT_EQ(p.landing_cost_anywhere, 5000u);
	EXPECT_FALSE(h.drops_soldiers); // it only enters and hovers
	EXPECT_EQ(h.min_crew, 2); // the Pilot and the Co-Pilot (Gunner)
	EXPECT_EQ(parse(least + R"(, "minCrew": 1)").min_crew, 1);
	EXPECT_EQ(parse(least + R"(, "minCrew": 3)").min_crew, 3);
	EXPECT_ANY_THROW(parse(least + R"(, "minCrew": 0)"));
	// (docs/mh-47e-chinook-pipeline-plan.md, G1)
	EXPECT_TRUE(h.crew_roles.empty());
	EXPECT_EQ(parse(least + R"(, "minCrew": 3, "crewRoles": ["Pilot", "Co-Pilot", "Crew Chief"])").crew_roles[2], "Crew Chief");
	EXPECT_ANY_THROW(parse(least + R"(, "minCrew": 3, "crewRoles": ["Pilot", "Co-Pilot"])"));
	EXPECT_ANY_THROW(parse(least + R"(, "crewRoles": ["Pilot", ""])"));
	EXPECT_FALSE(h.has_rear_rotor);
	HelicopterLook const two = parse(R"("rearRotor": { "hub": [-5.5, 0, 5.3] }, "flightHeights": [100])");
	EXPECT_TRUE(two.has_rear_rotor);
	EXPECT_DOUBLE_EQ(two.rear_hub.forward, -5.5);
	EXPECT_ANY_THROW(parse(least + R"(, "rearRotor": { "hub": [-5.5, 0, 5.3] })")); // one or the other
	EXPECT_ANY_THROW(parse(R"("rearRotor": { "hub": [-25, 0, 5.3] }, "flightHeights": [100])"));
	EXPECT_TRUE(h.side_guns.empty());
	HelicopterLook const guns = parse(least + R"(, "sideGuns": [{ "side": "left", "picture": "a.sti" }, { "side": "right", "picture": "b.sti" }])");
	ASSERT_EQ(guns.side_guns.size(), 2u);
	EXPECT_FALSE(guns.side_guns[0].right);
	EXPECT_TRUE(guns.side_guns[1].right);
	EXPECT_EQ(guns.side_guns[1].picture, "b.sti");
	EXPECT_ANY_THROW(parse(least + R"(, "sideGuns": [{ "side": "left", "picture": "a.sti" }, { "side": "left", "picture": "b.sti" }])"));
	EXPECT_ANY_THROW(parse(least + R"(, "sideGuns": [{ "side": "front", "picture": "a.sti" }])"));
	// (G2) their arcs and gunners; the items are looked up with the vehicle
	EXPECT_DOUBLE_EQ(guns.side_guns[0].arc, 60);
	EXPECT_EQ(guns.side_guns[0].gunner, HELICOPTER_GUNNER);
	HelicopterLook const armed = parse(least + R"(, "minCrew": 4, "sideGuns": [{ "side": "left", "picture": "a.sti", "item": "X", "arc": 45, "gunner": 3 }, { "side": "right", "picture": "b.sti", "item": "X", "gunner": 4 }])");
	EXPECT_DOUBLE_EQ(armed.side_guns[0].arc, 45);
	EXPECT_EQ(armed.side_guns[0].gunner, 2);
	EXPECT_EQ(armed.side_guns[1].gunner, 3);
	EXPECT_ANY_THROW(parse(least + R"(, "sideGuns": [{ "side": "left", "picture": "a.sti", "item": "X", "gunner": 3 }])")); // a crew of two
	EXPECT_ANY_THROW(parse(least + R"(, "sideGuns": [{ "side": "left", "picture": "a.sti", "item": "X", "gunner": 1 }])")); // the Pilot
	EXPECT_ANY_THROW(parse(least + R"(, "sideGuns": [{ "side": "left", "picture": "a.sti", "item": "X", "arc": 90 }])"));
	EXPECT_ANY_THROW(parse(least + R"(, "sideGuns": [{ "side": "left", "picture": "a.sti", "item": "X" }, { "side": "right", "picture": "b.sti" }])"));
	EXPECT_ANY_THROW(parse(least + R"(, "gunItem": "Y", "sideGuns": [{ "side": "left", "picture": "a.sti", "item": "X" }])"));
	EXPECT_ANY_THROW(parse(least + R"(, "sideGuns": [{ "side": "left", "picture": "" }])"));
	EXPECT_ANY_THROW(parse(least + R"(, "minCrew": 256)"));
	ASSERT_EQ(h.rope_points.size(), 1u);
	EXPECT_DOUBLE_EQ(h.rope_points[0].up, 1);
	EXPECT_DOUBLE_EQ(parse(least + R"(, "ropePoint": [3.2, 0, 0.7])").rope_points[0].forward, 3.2);
	HelicopterLook const ropes = parse(least + R"(, "ropePoints": [[-7, 0, 2], [-7, -0.6, 2], [-7, 0.6, 2]], "dropDirections": [0, 24])");
	ASSERT_EQ(ropes.rope_points.size(), 3u);
	EXPECT_DOUBLE_EQ(ropes.rope_points[1].right, -0.6);
	EXPECT_EQ(ropes.drop_directions[1], 24);
	EXPECT_EQ(h.drop_directions[0], 4); // broadside
	EXPECT_ANY_THROW(parse(least + R"(, "ropePoints": [])"));
	EXPECT_ANY_THROW(parse(least + R"(, "ropePoints": [[0, 0, 1], [1, 0, 1], [2, 0, 1], [3, 0, 1]])"));
	EXPECT_ANY_THROW(parse(least + R"(, "ropePoint": [0, 0, 1], "ropePoints": [[0, 0, 1]])"));
	EXPECT_ANY_THROW(parse(least + R"(, "dropDirections": [4, 4])"));
	EXPECT_ANY_THROW(parse(least + R"(, "dropDirections": [2, 24])"));
	EXPECT_ANY_THROW(parse(least + R"(, "dropDirections": [4])"));
	EXPECT_TRUE(h.ramp_way.empty());
	EXPECT_EQ(parse(least + R"(, "rampWay": [[-3, 0.7, 1], [-7, 0.8, 0]])").ramp_way.size(), 2u);
	// a ramp alone: no ropes
	EXPECT_EQ(h.rope_points.size(), 1u);
	EXPECT_TRUE(parse(least + R"(, "rampWay": [[-3, 0.7, 1], [-7, 0.8, 0]])").rope_points.empty());
	EXPECT_EQ(parse(least + R"(, "ropePoint": [0, 0, 1], "rampWay": [[-3, 0.7, 1], [-7, 0.8, 0]])").rope_points.size(), 1u);
	EXPECT_EQ(h.ramp_doors.side, 0);
	EXPECT_DOUBLE_EQ(parse(least + R"(, "rampWay": [[-3, 0.7, 1], [-7, 0.8, 0]], "rampDoors": [-3, -8, 2.5])").ramp_doors.side, 2.5);
	EXPECT_ANY_THROW(parse(least + R"(, "rampDoors": [-3, -8, 2.5])"));
	EXPECT_ANY_THROW(parse(least + R"(, "rampWay": [[-3, 0.7, 1], [-7, 0.8, 0]], "rampDoors": [-8, -3, 2.5])"));
	EXPECT_ANY_THROW(parse(least + R"(, "rampWay": [[-3, 0.7, 1], [-7, 0.8, 0]], "rampDoors": [-3, -8])"));
	EXPECT_ANY_THROW(parse(least + R"(, "rampWay": [[-3, 0.7, 0]])"));
	EXPECT_ANY_THROW(parse(least + R"(, "rampWay": [[-3, 0.7, 1], [-2, 0.7, 0]])"));
	EXPECT_ANY_THROW(parse(least + R"(, "rampWay": [[-3, 0.7, 1], [-7, 0.7, 0.4]])"));
	EXPECT_ANY_THROW(parse(least + R"(, "rampWay": [[-3, -0.7, 1], [-7, 0.7, 0]])"));
	EXPECT_ANY_THROW(parse(least + R"(, "ropePoint": [3.2, 0])"));
	EXPECT_DOUBLE_EQ(parse(least + R"(, "doorway": [0.1, 0.8, 0.5, 0.6])").doorway.front, 0.8);
	EXPECT_ANY_THROW(parse(least + R"(, "doorway": [0.1, 0.8, 0.5])"));
	EXPECT_ANY_THROW(parse(least + R"(, "doorway": [0.1, 0.8, 0.5, 11])"));
	EXPECT_ANY_THROW(parse(least + R"(, "ropePoint": [3.2, 0, -1])"));
	EXPECT_TRUE(parse(least + R"(, "dropsSoldiers": true)").drops_soldiers);
	EXPECT_ANY_THROW(parse(least + R"(, "landingCostAnywhere": -1)"));
	EXPECT_ANY_THROW(parse(least + R"(, "landingCostMapEdges": 1000001)"));
	ASSERT_EQ(h.flight_heights.size(), 1u);
	EXPECT_EQ(h.flight_heights[0], 100);

	// the speed and the blur of the picture
	HelicopterLook const r = parse(least, R"("blades": 4, "hub": [2, 0, 3.7], "degreesPerSecond": 420.5, "smear": 45, "radius": 6.6)");
	EXPECT_DOUBLE_EQ(r.rotor_speed, 420.5);
	EXPECT_DOUBLE_EQ(r.rotor_smear, 45);
	EXPECT_DOUBLE_EQ(r.rotor_radius, 6.6);
	EXPECT_ANY_THROW(parse(least, R"("blades": 4, "hub": [2, 0, 3.7], "smear": 46)")); // half of the pitch at most
	EXPECT_NO_THROW(parse(least, R"("blades": 2, "hub": [2, 0, 3.7], "smear": 90)"));
	EXPECT_ANY_THROW(parse(least, R"("blades": 4, "hub": [2, 0, 3.7], "degreesPerSecond": 0)"));
	EXPECT_ANY_THROW(parse(least, R"("blades": 1, "hub": [2, 0, 3.7])"));
	EXPECT_ANY_THROW(parse(least, R"("blades": 4, "hub": [2, 0])"));
	EXPECT_ANY_THROW(parse(least, R"("blades": 4, "hub": [2, 0, -1])"));
	EXPECT_ANY_THROW(parse(least, R"("hub": [2, 0, 3.7])"));

	// one to eight rising heights over a storey
	EXPECT_EQ(parse(R"("tailRotor": {}, "flightHeights": [100, 130, 160, 200])").flight_heights.size(), 4u);
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [100, 100])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [130, 100])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [59])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [401])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [100, 110, 120, 130, 140, 150, 160, 170, 180])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {})"));
	EXPECT_ANY_THROW(parse(R"("flightHeights": [100])"));

	EXPECT_ANY_THROW(parse(least + R"(, "spinUpMs": 99)"));
	EXPECT_ANY_THROW(parse(least + R"(, "climbMs": 60001)"));
	EXPECT_ANY_THROW(parse(least + R"(, "engineAp": 101)"));
	EXPECT_ANY_THROW(parse(least + R"(, "hoverSway": 11)"));
	EXPECT_EQ(parse(least + R"(, "takeOffAp": 0)").take_off_ap, 0);

	// the flight to another place
	EXPECT_DOUBLE_EQ(h.flight_speed, 10);
	EXPECT_DOUBLE_EQ(h.flight_ap_per_tile, 0.5);
	EXPECT_EQ(h.flight_fuel_per_100_tiles, 600);
	EXPECT_EQ(h.hover_fuel_per_minute, 60);
	EXPECT_EQ(h.minutes_per_sector, 10);
	EXPECT_EQ(h.fuel_per_sector, 600);
	HelicopterLook const t = parse(least + R"(, "minutesPerSector": 6, "fuelPerSector": 0)");
	EXPECT_EQ(t.minutes_per_sector, 6);
	EXPECT_EQ(t.fuel_per_sector, 0);
	EXPECT_ANY_THROW(parse(least + R"(, "minutesPerSector": 5)"));
	EXPECT_ANY_THROW(parse(least + R"(, "minutesPerSector": 251)"));
	EXPECT_ANY_THROW(parse(least + R"(, "fuelPerSector": 10001)"));
	HelicopterLook const f = parse(least + R"(, "flightSpeed": 12.5, "flightApPerTile": 1, "flightFuelPer100Tiles": 0, "hoverFuelPerMinute": 10000)");
	EXPECT_DOUBLE_EQ(f.flight_speed, 12.5);
	EXPECT_DOUBLE_EQ(f.flight_ap_per_tile, 1);
	EXPECT_EQ(f.flight_fuel_per_100_tiles, 0);
	EXPECT_EQ(f.hover_fuel_per_minute, 10000);
	EXPECT_ANY_THROW(parse(least + R"(, "flightSpeed": 0.5)"));
	EXPECT_ANY_THROW(parse(least + R"(, "flightSpeed": 31)"));
	EXPECT_ANY_THROW(parse(least + R"(, "flightApPerTile": -1)"));
	EXPECT_ANY_THROW(parse(least + R"(, "flightFuelPer100Tiles": 10001)"));
	EXPECT_ANY_THROW(parse(least + R"(, "hoverFuelPerMinute": 10001)"));

	// its missiles: none without them, else a place for each and the pictures' angles from 0
	EXPECT_TRUE(h.rockets.points.empty());
	auto const rockets = [&](ST::string const& points, ST::string const& angles, ST::string const& rest = "")
	{
		return parse(least + R"(, "rockets": { "item": "X", "picture": "p.sti", "points": )" + points + R"(, "angles": )" + angles + rest + " }").rockets;
	};
	HelicopterRockets const m = rockets("[[2, -2.4, 0.8], [2, 2.4, 0.8]]", "[0, 11, 22.5]");
	ASSERT_EQ(m.points.size(), 2u);
	EXPECT_DOUBLE_EQ(m.points[0].right, -2.4);
	EXPECT_EQ(m.picture, "p.sti");
	EXPECT_TRUE(m.flash.empty());
	EXPECT_EQ(m.angles, (std::vector<double>{ 0, 11, 22.5 }));
	EXPECT_DOUBLE_EQ(m.start_speed, 8);
	EXPECT_DOUBLE_EQ(m.acceleration, 32);
	EXPECT_DOUBLE_EQ(rockets("[[2, 0, 1]]", "[0]", R"(, "startSpeed": 12, "acceleration": 0)").acceleration, 0);
	EXPECT_ANY_THROW(rockets("[]", "[0]"));
	EXPECT_ANY_THROW(rockets("[[2, 0, 1]]", "[]"));
	EXPECT_ANY_THROW(rockets("[[2, 0, 1]]", "[5, 10]"));
	EXPECT_ANY_THROW(rockets("[[2, 0, 1]]", "[0, 10, 10]"));
	EXPECT_ANY_THROW(rockets("[[2, 0, 1]]", "[0, 91]"));
	EXPECT_ANY_THROW(rockets("[[2, 0, 1]]", "[0]", R"(, "startSpeed": 0)"));
}


TEST(Helicopter, SavedStateIsChecked)
{
	HelicopterState h;
	h.order       = 77;
	h.height_step = 200;
	h.spin        = std::nanf("");
	h.height      = -5;
	h.climb       = 1e9f;
	h.rotor       = 400;
	CheckHelicopterState(h);
	EXPECT_EQ(h.order, HELI_ENGINES_OFF);
	EXPECT_EQ(h.height_step, 0);
	EXPECT_EQ(h.spin, 0);
	EXPECT_EQ(h.height, 0);
	EXPECT_EQ(h.climb, 0);
	EXPECT_EQ(h.rotor, 0);
	h.order  = HELI_FLYING;
	h.height = 130;
	h.climb  = -30;
	CheckHelicopterState(h);
	EXPECT_EQ(h.height, 130);
	EXPECT_EQ(h.climb, -30);
	// how it came by the strategic map stays until it is put into the sector
	HelicopterState a;
	a.flags = HELI_COMES_TO_BATTLE | HELI_PAYS;
	CheckHelicopterState(a);
	EXPECT_EQ(a.flags, HELI_COMES_TO_BATTLE);
	// so does its waiting above one
	a.flags = HELI_SHOT_AT | HELI_HOLDS_ABOVE;
	CheckHelicopterState(a);
	EXPECT_EQ(a.flags, HELI_SHOT_AT | HELI_HOLDS_ABOVE);
	// and what the player was asked and has answered then
	a.flags = HELI_HOLDS_ABOVE | HELI_HAS_ASKED | HELI_ENTERS;
	CheckHelicopterState(a);
	EXPECT_EQ(a.flags, HELI_HOLDS_ABOVE | HELI_HAS_ASKED | HELI_ENTERS);
	// and where an aeroplane goes
	a.flags = HELI_HOLDS_ABOVE | AEROPLANE_GOES_HOME | AEROPLANE_TURNED_BACK;
	CheckHelicopterState(a);
	EXPECT_EQ(a.flags, HELI_HOLDS_ABOVE | AEROPLANE_GOES_HOME | AEROPLANE_TURNED_BACK);
	// and the airfield it took off from
	a.flags  = HELI_HOLDS_ABOVE | AEROPLANE_MOVES | AEROPLANE_JUST_LEFT;
	a.target = 49;
	CheckHelicopterState(a);
	EXPECT_EQ(a.flags, HELI_HOLDS_ABOVE | AEROPLANE_MOVES | AEROPLANE_JUST_LEFT);
	EXPECT_EQ(a.target, 49);
	a.target = -5;
	CheckHelicopterState(a);
	EXPECT_EQ(a.target, 0);
	EXPECT_EQ(a.order, HELI_ENGINES_OFF);

	// on its way it goes on; a wrong target, or on the ground: no flight
	auto const on_its_way = []
	{
		HelicopterState f = FlyingState(TileAt(80, 50), HELI_ON_ITS_WAY | HELI_PAYS);
		f.vx     = 55;
		f.vy     = -20;
		f.unpaid = 0.5f;
		return f;
	};
	h = on_its_way();
	h.flags |= HELI_SHOT_AT; // (kept: it says nothing about this flight)
	CheckHelicopterState(h);
	EXPECT_EQ(h.target, TileAt(80, 50));
	EXPECT_EQ(h.flags, HELI_ON_ITS_WAY | HELI_PAYS | HELI_SHOT_AT);
	EXPECT_EQ(h.vx, 55);
	EXPECT_EQ(h.vy, -20);
	EXPECT_EQ(h.unpaid, 0.5f);
	for (INT32 i = 0; i != 3; ++i)
	{
		h = on_its_way();
		if (i == 0) h.target = -1;
		if (i == 1) h.order  = HELI_ENGINES_ON;
		if (i == 2) h.flags  = HELI_PAYS;
		CheckHelicopterState(h);
		EXPECT_EQ(h.flags, 0);
		EXPECT_EQ(h.target, 0);
		EXPECT_EQ(h.vx, 0);
		EXPECT_EQ(h.vy, 0);
		EXPECT_EQ(h.unpaid, 0);
	}
}


// the tile cache knows its files by their names, without folder and ending
TEST(Helicopter, WreckFootprintName)
{
	EXPECT_EQ(HelicopterWreckFootprintName(AH64_DEAD), "ah64_wreck");
	EXPECT_EQ(HelicopterWreckFootprintName(MI24_DEAD), "mi24_wreck");
	EXPECT_EQ(HelicopterWreckFootprintName(MH47_DEAD), "mh47_wreck");
	EXPECT_EQ(HelicopterWreckFootprintName(MI26_DEAD), "mi26_wreck");
	EXPECT_EQ(HelicopterWreckFootprintName(SU24_DEAD), "su24_wreck");
}


// docs/ah-64d-apache-pipeline-plan.md, G8
TEST(Helicopter, FallsToItsCrashPlace)
{
	HelicopterFall const f{ 805, 505, 200, 855, 515, 0, 100, 0, 5, HelicopterFallSteps(5, 6, 200), HelicopterFallSeconds(200) };
	EXPECT_NEAR(f.seconds, 2.4, 0.01);
	HelicopterFallPoint p = HelicopterFallAt(f, 0);
	EXPECT_DOUBLE_EQ(p.x, 805);
	EXPECT_DOUBLE_EQ(p.y, 505);
	EXPECT_DOUBLE_EQ(p.z, 200);
	EXPECT_EQ(p.hull, 5);
	// on the way it flew, lower and lower, faster and faster, never back
	double fell = 0;
	for (double t = 0.1; t < f.seconds; t += 0.1)
	{
		HelicopterFallPoint const n = HelicopterFallAt(f, t);
		EXPECT_GE(n.x, p.x);
		EXPECT_LE(n.x, 855.01);
		EXPECT_GT(p.z - n.z, fell);
		fell = p.z - n.z;
		p = n;
	}
	for (double const t : { f.seconds, f.seconds + 1 })
	{
		p = HelicopterFallAt(f, t);
		EXPECT_NEAR(p.x, 855, 1e-6);
		EXPECT_NEAR(p.y, 515, 1e-6);
		EXPECT_NEAR(p.z, 0, 1e-6);
		EXPECT_EQ(p.hull, 6 * 4);
	}
}


// how far its wreck may lie: the Mi-24V's 91 tiles as far as the Apache's, the MH-47E's 147 farther
TEST(Helicopter, LargeWreckMayLieFarther)
{
	EXPECT_EQ(HelicopterCrashTiles(0), 8);
	EXPECT_EQ(HelicopterCrashTiles(91), 8);
	EXPECT_EQ(HelicopterCrashTiles(147), 16);
}


TEST(Helicopter, FallTurnsToItsDirection)
{
	for (UINT8 hull = 0; hull != 32; ++hull)
	{
		for (UINT8 d = 0; d != 8; ++d)
		{
			for (double const height : { 5., 60., 200., 300. })
			{
				double const steps = HelicopterFallSteps(hull, d, height);
				EXPECT_GE(steps, 0);
				EXPECT_LE(steps, HELI_FALL_MOST_STEPS + 16);
				EXPECT_EQ((hull + INT32(steps)) % 32, d * 4);
				if (height >= 200) EXPECT_GE(steps, 32);
			}
		}
	}
	EXPECT_GT(HelicopterFallSeconds(300), 2.8);
	EXPECT_LT(HelicopterFallSeconds(50), 1.3);
}


TEST(Helicopter, SavedFallGoesOn)
{
	HelicopterState h;
	h.order  = HELI_FALLING;
	h.height = 120;
	h.flags  = HELI_ON_ITS_WAY;
	CheckHelicopterState(h);
	EXPECT_EQ(h.order, HELI_FALLING);
	EXPECT_EQ(h.height, 120);
	EXPECT_EQ(h.flags, 0);

	SOLDIERTYPE s{};
	s.ubBodyType = AH64D;
	s.helicopter = h;
	EXPECT_TRUE(HelicopterIsFalling(s));
	EXPECT_FALSE(HasGroundFootprint(s));
	s.ubBodyType = REGMALE;
	EXPECT_FALSE(HelicopterIsFalling(s));
}


// docs/ah-64d-apache-pipeline-plan.md, G5
TEST(Helicopter, GunTurnsPastTheNose)
{
	EXPECT_EQ(HelicopterGunSide(8, 0), 8);
	EXPECT_EQ(HelicopterGunSide(24, 0), -8);
	EXPECT_EQ(HelicopterGunSide(2, 30), 4);
	EXPECT_EQ(HelicopterGunSide(30, 2), -4);
	EXPECT_EQ(HelicopterGunSide(16, 0), -16);
	EXPECT_EQ(HelicopterGunSide(15, 0), 15);
	// from one side to the other past the nose, never through the tail
	UINT8 const hull = 29;
	UINT8 gun = (hull + 8) % 32;
	UINT8 const wanted = hull - 7;
	bool ahead = false;
	for (INT32 i = 0; i != 15; ++i)
	{
		EXPECT_NE(gun, wanted);
		gun = NextHelicopterGunDirection(gun, wanted, hull);
		EXPECT_LE(std::abs(HelicopterGunSide(gun, hull)), 8);
		if (gun == hull) ahead = true;
	}
	EXPECT_TRUE(ahead);
	EXPECT_EQ(gun, wanted);
	EXPECT_EQ(NextHelicopterGunDirection(gun, wanted, hull), wanted);
}


TEST(Helicopter, GunLooksDownAtItsTarget)
{
	// on the ground, or at a roof as high as it is: level
	EXPECT_EQ(HelicopterGunAngle(0, 10), 0);
	EXPECT_EQ(HelicopterGunAngle(-50, 10), 0);
	// 200 pixels are 8.2 tiles
	EXPECT_NEAR(HelicopterGunAngle(200, 5), 58.5, 0.1);
	EXPECT_NEAR(HelicopterGunAngle(200, 10), 39.2, 0.1);
	EXPECT_NEAR(HelicopterGunAngle(200, 40), 11.5, 0.1);
	EXPECT_GT(HelicopterGunAngle(200, 0), 80);
	EXPECT_LT(HelicopterGunAngle(150, 10), HelicopterGunAngle(200, 10));
}


TEST(Helicopter, BlastReachesAsItSpreads)
{
	EXPECT_TRUE(BlastReachesTile(0, 8, 8));
	EXPECT_TRUE(BlastReachesTile(-8, 0, 8));
	EXPECT_FALSE(BlastReachesTile(0, 9, 8));
	// aslant each step counts one and a half
	EXPECT_TRUE(BlastReachesTile(5, -5, 8));
	EXPECT_FALSE(BlastReachesTile(6, 6, 8));
	EXPECT_FALSE(BlastReachesTile(8, 1, 8));
	EXPECT_TRUE(BlastReachesTile(7, 2, 8));
	EXPECT_FALSE(BlastReachesTile(1, 0, 0));
}


TEST(Helicopter, ShotsStartWhereTheirNumbersReach)
{
	SOLDIERTYPE s{};
	s.ubBodyType  = AH64D;
	s.usAnimState = STANDING;
	s.sGridNo     = 1000;
	FLOAT ground = 0, air = 0;
	ASSERT_TRUE(CalculateSoldierZPos(&s, FIRING_POS, &ground));
	s.helicopter.height = 200;
	ASSERT_TRUE(CalculateSoldierZPos(&s, FIRING_POS, &air));
	EXPECT_EQ(air, ground + HelicopterHeightUnits(s));

	// as high as vehicles.json lets it fly, above raised ground too
	s.helicopter.height = 400;
	MAP_ELEMENT& tile = gpWorldLevelData[s.sGridNo];
	auto const   was  = tile.sHeight;
	for (INT32 const raised : { 0, 50, 100 })
	{
		tile.sHeight = raised;
		ASSERT_TRUE(CalculateSoldierZPos(&s, FIRING_POS, &air));
		EXPECT_GT(air, 1900);
		EXPECT_LT(air, INT32_MAX / FIXEDPT_FRACTIONAL_RESOLUTION);
	}
	tile.sHeight = was;
}


TEST(Helicopter, TargetLevelOfOthersIsTheirOwn)
{
	SOLDIERTYPE s{};
	EXPECT_EQ(TargetLevelOf(s), 0);
	s.bLevel = 1;
	EXPECT_EQ(TargetLevelOf(s), 1);
	s.bLevel = 0;
	s.ubBodyType = AH64D; // (standing on the ground)
	EXPECT_EQ(TargetLevelOf(s), 0);
}


TEST(Helicopter, HullIsHitOnlyWhereItIs)
{
	DB_STRUCTURE body{};
	body.ubNumberOfTiles = 2;
	DB_STRUCTURE_TILE a{ 0, 0, 0, { {}, {}, { 0, 0, 1 | 2 | 4 } } };
	DB_STRUCTURE_TILE b{ INT16(-WORLD_COLS), 0, 0, { { 0, 0, 0, 0, 8 } } };
	DB_STRUCTURE_TILE* tiles[] = { &a, &b };
	DB_STRUCTURE_REF ref{};
	ref.pDBStructure = &body;
	ref.ppTile       = tiles;
	EXPECT_FALSE(FootprintHolds(ref, 0, 2, 2, -1)); // beneath it
	EXPECT_TRUE( FootprintHolds(ref, 0, 2, 2, 0));
	EXPECT_TRUE( FootprintHolds(ref, 0, 2, 2, 191));
	EXPECT_FALSE(FootprintHolds(ref, 0, 2, 2, 192)); // over it
	EXPECT_FALSE(FootprintHolds(ref, 0, 0, 4, 200)); // beside it
	EXPECT_TRUE( FootprintHolds(ref, -WORLD_COLS, 0, 4, 200));
	EXPECT_FALSE(FootprintHolds(ref, -WORLD_COLS, 0, 4, 256));
	EXPECT_FALSE(FootprintHolds(ref, 1, 2, 2, 0)); // no such tile
}


TEST(Helicopter, OthersAreOnTheGround)
{
	SOLDIERTYPE s{};
	s.ubBodyType = REGMALE;
	EXPECT_FALSE(HasHelicopterGun(s));
	EXPECT_FALSE(HelicopterFires(s));
	EXPECT_TRUE(HelicopterCannotFire(s, 1000).empty());
	s.fTurningToShoot = TRUE;
	EXPECT_FALSE(HelicopterFires(s));
	s.fTurningToShoot = FALSE;
	EXPECT_TRUE(HelicopterIsParked(s));
	EXPECT_TRUE(HelicopterOnGround(s));
	EXPECT_TRUE(HasGroundFootprint(s));
	EXPECT_TRUE(HelicopterMayTurn(s));
	EXPECT_FALSE(HelicopterDrawnInAir(s));
	EXPECT_FALSE(HelicopterFlies(s));
	EXPECT_FALSE(HelicopterIsOnItsWay(s));
	EXPECT_FALSE(HelicopterMayFly(s));
	EXPECT_EQ(FlyingHelicopterWith(s), nullptr);
	EXPECT_FALSE(HelicopterFlyTo(s, 1000));
	EXPECT_FALSE(ResumeHelicopterFlight(s));
	EXPECT_EQ(HelicopterHeightUnits(s), 0);
	s.ubBodyType = AH64D;
	EXPECT_TRUE(HelicopterIsParked(s));
	s.helicopter.order = HELI_ENGINES_ON;
	EXPECT_FALSE(HelicopterIsParked(s));
	EXPECT_TRUE(HelicopterOnGround(s));
	s.helicopter.height = 100;
	EXPECT_FALSE(HelicopterOnGround(s));
	EXPECT_NEAR(HelicopterHeightUnits(s), 512, 1); // 50 pixels a storey of 256 units
}

#endif
