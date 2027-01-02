#include "Aeroplane_TakeOff.h"

#include "Aeroplane.h"
#include "Aeroplane_Landing.h"
#include "AirfieldModel.h"
#include "Animation_Data.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "GameScreen.h"
#include "Game_Clock.h"
#include "Handle_UI.h"
#include "Helicopter.h"
#include "Helicopter_Travel.h"
#include "Interface.h"
#include "Isometric_Utils.h"
#include "JAScreens.h"
#include "Lighting.h"
#include "Logger.h"
#include "Map_Information.h"
#include "MapScreen.h"
#include "Map_Screen_Helicopter.h"
#include "Message.h"
#include "MessageBoxScreen.h"
#include "Overhead.h"
#include "Random.h"
#include "RenderWorld.h"
#include "Render_Dirty.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Sound_Control.h"
#include "Squads.h"
#include "StrategicMap.h"
#include "Structure.h"
#include "Structure_Internals.h"
#include "Timer_Control.h"
#include "UILayout.h"
#include "UI_Cursors.h"
#include "VehicleModel.h"
#include "Vehicle_Particles.h"
#include "Vehicles.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>


namespace {

// the course, seconds
constexpr double SWEEP_SECONDS  = 4;
constexpr double IGNITE_SECONDS = 1;
constexpr double RUN_BEGINS     = SWEEP_SECONDS + IGNITE_SECONDS;
constexpr double NOSE_BEFORE    = 0.7; // the lift-off
constexpr double NOSE_SECONDS   = 1.1;
constexpr double GEAR_SECONDS   = 1.25;
constexpr double FLAME_SECONDS  = TAKE_OFF_FLAME_STEPS * 0.04;
constexpr double CLIMB_GAIN     = 150; // pixels a second, each second
constexpr double CLIMB_MOST     = 190; // pixels a second
constexpr double LONGEST        = 20;  // on the classic map; a bigger one takes longer to leave

// the runway: tiles beside its middle its fuselage and its wheels need free, and those its nose
// reaches farther than the main wheels
constexpr INT32 LANE_HALF      = 3;
constexpr INT32 WHEELS_HALF    = 2;
constexpr INT32 NOSE_TILES     = 16;
constexpr INT32 HIGH_STRUCTURE = 4; // a storey

constexpr UINT32 LONGEST_STEP_MS = 100;
constexpr double SMOKE_SECONDS   = 0.08; // from cloud to cloud while it is slow, ...
constexpr double SMOKE_TILES     = 1.6;  // ... and when it is fast
constexpr double SMOKE_HEIGHT    = 90;   // pixels: higher up the jet does not reach the ground
constexpr double CAMERA_EASES    = 2; // seconds
constexpr double CAMERA_LEAD     = 4; // tiles, while it stands
constexpr double CAMERA_LEAD_RUN = 11;


double Smooth(double const t)
{
	double const c = std::clamp(t, 0.0, 1.0);
	return c * c * (3 - 2 * c);
}

UINT16 Step(double const share, UINT16 const steps)
{
	return UINT16(std::clamp(INT32(share * steps), 0, steps - 1));
}

}


double AeroplaneTakeOffCourse::LiftOff() const    { return RUN_BEGINS + 2 * run / speed; }
double AeroplaneTakeOffCourse::NoseBegins() const { return std::max(RUN_BEGINS, LiftOff() - NOSE_BEFORE); }
double AeroplaneTakeOffCourse::NoseWay() const    { return At(NoseBegins()).way; }


AeroplaneTakeOffMoment AeroplaneTakeOffCourse::At(double const t) const
{
	double const lift_off  = LiftOff();
	double const nose      = NoseBegins();
	double const gear      = nose + NOSE_SECONDS;
	double const runs      = std::max(0.0, t - RUN_BEGINS);
	double const in_air    = std::max(0.0, t - lift_off);
	double const steepest  = CLIMB_MOST / CLIMB_GAIN;
	auto   const loop      = [t](double const since) { return Step(std::fmod(std::max(0.0, t - since), FLAME_SECONDS) / FLAME_SECONDS, TAKE_OFF_FLAME_STEPS); };

	AeroplaneTakeOffMoment m{};
	m.way    = speed / (lift_off - RUN_BEGINS) * runs * runs / 2;
	m.height = in_air <= steepest ? CLIMB_GAIN * in_air * in_air / 2 :
		CLIMB_GAIN * steepest * steepest / 2 + CLIMB_MOST * (in_air - steepest);
	m.shakes = SWEEP_SECONDS <= t && t < RUN_BEGINS;
	m.rolls  = RUN_BEGINS <= t && t < lift_off;

	using Film  = AeroplaneTakeOffMoment::Film;
	using Flame = AeroplaneTakeOffMoment::Flame;
	if (t < nose)
	{
		m.film = Film::SWEEP;
		m.step = Step(Smooth(t / SWEEP_SECONDS), TAKE_OFF_SWEEP_STEPS);
		if      (t < SWEEP_SECONDS) m.flame = Flame::IDLE;
		else if (t < RUN_BEGINS)
		{
			m.flame      = Flame::IGNITES;
			m.flame_step = Step((t - SWEEP_SECONDS) / IGNITE_SECONDS, TAKE_OFF_FLAME_STEPS);
		}
		else
		{
			m.flame      = Flame::BURNS;
			m.flame_step = loop(RUN_BEGINS);
		}
	}
	else if (t < gear)
	{
		m.film       = Film::NOSE;
		m.step       = Step((t - nose) / NOSE_SECONDS, TAKE_OFF_NOSE_STEPS);
		m.flame      = Flame::NOSE;
		m.flame_step = m.step;
	}
	else
	{
		m.film       = Film::GEAR;
		m.step       = Step((t - gear) / GEAR_SECONDS, TAKE_OFF_GEAR_STEPS);
		m.flame      = Flame::CLIMBS;
		m.flame_step = loop(gear);
	}
	return m;
}


double TakeOffWheelTurn(double const stood_at, double const tiles, double const nose_way, double const tiles_a_turn)
{
	if (nose_way <= 0 || tiles_a_turn <= 0) return stood_at;
	double const turns = std::max(1.0, std::round(nose_way / tiles_a_turn + stood_at)) - stood_at;
	double const at    = stood_at + turns * std::clamp(tiles / nose_way, 0.0, 1.0);
	return at - std::floor(at);
}


double AeroplaneRunLength(AeroplaneLook const& look, INT32 const free_tiles)
{
	return free_tiles < look.least_run ? 0 : std::min<double>(look.run, free_tiles);
}


INT32 AeroplaneAxis(UINT8 const hires_direction)
{
	INT32 const nearest = (hires_direction + 4) / 8 * 8;
	return std::abs(hires_direction - nearest) <= 1 ? nearest % 32 : -1;
}


using Heading = AeroplaneHeading;

Heading AeroplaneHeadingOf(INT32 const axis)
{
	switch (axis)
	{
		case  0: return {  0, -1 };
		case  8: return {  1,  0 };
		case 16: return {  0,  1 };
		default: return { -1,  0 };
	}
}


AeroplaneLook const& AeroplaneLookOf(SOLDIERTYPE const& s)
{
	return *HelicopterLookOf(s)->aeroplane;
}


static VehicleModel const& ModelOf(SOLDIERTYPE const& s)
{
	return *GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType);
}


INT32 AeroplaneWheelsBehind(SOLDIERTYPE const& s)
{
	auto const& e = ModelOf(s).effects;
	if (e.track_points.empty()) return 0;
	return INT32(std::lround(-e.track_points[0].forward * e.units_per_metre / CELL_X_SIZE));
}


namespace {

enum class Obstacle { NONE, ON_THE_WAY, HIGH_BESIDE };

// What stands on a tile it runs over, or passes with its wings
Obstacle ObstacleAt(SOLDIERTYPE const& s, INT32 const x, INT32 const y, bool const lane)
{
	if (x < 0 || WORLD_COLS <= x || y < 0 || WORLD_ROWS <= y) return Obstacle::NONE;
	GridNo const grid = GridNo(y * WORLD_COLS + x);
	UINT16 const own  = GetStructureID(&s);
	for (STRUCTURE const* p = gpWorldLevelData[grid].pStructureHead; p; p = p->pNext)
	{
		if (p->usStructureID == own || p->sCubeOffset != STRUCTURE_ON_GROUND) continue;
		if (p->fFlags & STRUCTURE_CORPSE && !(p->fFlags & STRUCTURE_VEHICLE)) continue;
		bool const high = StructureHeight(const_cast<STRUCTURE*>(p)) >= HIGH_STRUCTURE || p->fFlags & STRUCTURE_VEHICLE;
		if (lane && (high || !(p->fFlags & STRUCTURE_PASSABLE))) return Obstacle::ON_THE_WAY;
		if (high) return Obstacle::HIGH_BESIDE;
	}
	return Obstacle::NONE;
}


ST::string AirfieldNames()
{
	ST::string names;
	for (AirfieldModel const* const a : GCM->getAirfields())
	{
		if (!names.empty()) names += ", ";
		names += ST::format("{} ({})", a->name, SGPSector(a->sectorId).AsShortString());
	}
	return names;
}

}


ST::string WhyLaneIsBlocked(SOLDIERTYPE const& s, GridNo const place, INT32 const axis, double const run)
{
	INT32 const x      = place % WORLD_COLS;
	INT32 const y      = place / WORLD_COLS;
	Heading const h    = AeroplaneHeadingOf(axis);
	INT32 const behind = AeroplaneWheelsBehind(s);
	INT32 const wings  = INT32(std::ceil(AeroplaneLookOf(s).wing_span / 2 * ModelOf(s).effects.units_per_metre / CELL_X_SIZE));
	INT32 const end    = INT32(std::ceil(run)) - behind + NOSE_TILES;
	for (INT32 a = -behind; a <= end; ++a)
	{
		for (INT32 c = -wings; c <= wings; ++c)
		{
			// (its nose is up already where its wheels leave the ground: a low thing beyond the runway's end stays below it)
			bool const lane = std::abs(c) <= LANE_HALF && a <= run - behind;
			switch (ObstacleAt(s, x + h.x * a - h.y * c, y + h.y * a + h.x * c, lane))
			{
				case Obstacle::ON_THE_WAY:  return ST::format("Something stands on the runway in the aeroplane's way, {} tiles ahead.", std::max(0, a));
				case Obstacle::HIGH_BESIDE: return ST::format("Something high stands too near to the runway for the aeroplane's wings, {} tiles ahead.", std::max(0, a));
				case Obstacle::NONE:        break;
			}
		}
	}
	return {};
}


ST::string WhyNoRunFrom(SOLDIERTYPE const& s, ST::string const& field, GridNo const grid, INT32 const axis, double& run)
{
	AeroplaneLook const& look = AeroplaneLookOf(s);
	INT32 const x = grid % WORLD_COLS;
	INT32 const y = grid / WORLD_COLS;
	// (where it points along none of them: is it on one at all?)
	bool const on_runway = FindRunway(IsRunwaySurface, x, y, true,  WHEELS_HALF, look.runway_length, look.runway_width) ||
	                       FindRunway(IsRunwaySurface, x, y, false, WHEELS_HALF, look.runway_length, look.runway_width);
	Heading const h = AeroplaneHeadingOf(axis);
	INT32 const behind = AeroplaneWheelsBehind(s);
	INT32 const wx = x - h.x * behind;
	INT32 const wy = y - h.y * behind;
	std::optional<Runway> runway;
	if (axis >= 0) runway = FindRunway(IsRunwaySurface, wx, wy, h.x != 0, WHEELS_HALF, look.runway_length, look.runway_width);
	if (!runway)
	{
		if (on_runway) return axis >= 0 ?
			ST::string("The aeroplane has to stand along the runway, with its wheels on it.") :
			ST::string("The aeroplane has to point along the runway to take off.");
		return MapHasRunway(look.runway_length, look.runway_width) ?
			ST::format("The aeroplane has to stand on the runway of {} to take off.", field) :
			ST::format("{} has no runway long enough: the aeroplane needs {} x {} tiles of a straight road.",
				field, look.runway_length, look.runway_width);
	}

	INT32 const at   = h.x != 0 ? wx : wy;
	INT32 const free = h.x + h.y > 0 ? runway->to - at : at - runway->from;
	run = AeroplaneRunLength(look, free);
	if (run <= 0)
	{
		return ST::format("Too little runway ahead: {} tiles, the aeroplane needs {}. Taxi to its other end.",
			std::max(0, free), INT32(std::ceil(look.least_run)));
	}

	return WhyLaneIsBlocked(s, grid, axis, run);
}


std::vector<Runway> AeroplaneRunways(AeroplaneLook const& look)
{
	std::vector<Runway> all;
	for (bool const along_x : { true, false })
	{
		// (every runway crosses one of these lines)
		INT32 const step = std::max(1, look.runway_length - 1);
		for (INT32 a = step; a < (along_x ? WORLD_COLS : WORLD_ROWS); a += step)
		{
			for (INT32 c = 0; c < (along_x ? WORLD_ROWS : WORLD_COLS); ++c)
			{
				INT32 const x = along_x ? a : c;
				INT32 const y = along_x ? c : a;
				if (!IsRunwaySurface(x, y)) continue;
				auto const r = FindRunway(IsRunwaySurface, x, y, along_x, WHEELS_HALF, look.runway_length, look.runway_width);
				if (!r) continue;
				bool const known = std::any_of(all.begin(), all.end(), [&](Runway const& o)
				{
					return o.along_x == r->along_x && o.from == r->from && o.to == r->to && o.side_from == r->side_from && o.side_to == r->side_to;
				});
				if (!known) all.push_back(*r);
			}
		}
	}
	return all;
}


ST::string WhyNoTakeOffFromHere(SOLDIERTYPE const& s, double& run, INT32& axis)
{
	AirfieldModel const* const field = gWorldSector.z == 0 ? GCM->findAirfieldBySector(gWorldSector.AsByte()) : NULL;
	if (!field) return ST::format("The aeroplane takes off only from an airfield: {}.", AirfieldNames());
	if (s.sFinalDestination != s.sGridNo) return "The aeroplane has to stand still to take off.";
	if (s.helicopter.spin < 1)            return "The aeroplane's engines are still running up.";

	axis = AeroplaneAxis(s.ubHiResDirection);
	return WhyNoRunFrom(s, field->name, s.sGridNo, axis, run);
}


GridNo AeroplanePlaceOnRunway(SOLDIERTYPE const& s, UINT8& hull)
{
	AeroplaneLook const& look   = AeroplaneLookOf(s);
	INT32         const  behind = AeroplaneWheelsBehind(s);
	GridNo best      = NOWHERE;
	GridNo any       = NOWHERE; // it has room there, but could not take off
	UINT8  any_hull  = hull;
	double best_run  = 0;
	for (Runway const& r : AeroplaneRunways(look))
	{
		INT32 const middle = (r.side_from + r.side_to) / 2;
		INT32 const width  = r.side_to - r.side_from + 1;
		// (its middle first, then the lanes beside it)
		for (INT32 i = 0; i != 2 * width; ++i)
		{
			bool  const forth = i % 2 == 0;
			INT32 const lane  = middle + (i / 2 % 2 == 0 ? 1 : -1) * ((i / 2 + 1) / 2);
			if (lane < r.side_from || r.side_to < lane) continue;
			UINT8   const axis = UINT8(r.along_x ? (forth ? 8 : 24) : (forth ? 16 : 0));
			Heading const h    = AeroplaneHeadingOf(axis);
			// from the runway's beginning on: the first place is the one with the longest run
			for (INT32 ahead = 0; ahead != r.Length(); ++ahead)
			{
				if (AeroplaneRunLength(look, r.Length() - 1 - ahead) <= best_run && any != NOWHERE) break;
				INT32 const at = forth ? r.from + ahead : r.to - ahead;
				INT32 const x  = (r.along_x ? at : lane) + h.x * behind;
				INT32 const y  = (r.along_x ? lane : at) + h.y * behind;
				if (x < 0 || WORLD_COLS <= x || y < 0 || WORLD_ROWS <= y) continue;
				GridNo const grid = GridNo(y * WORLD_COLS + x);
				if (!HelicopterMayLandAt(s, grid, HelicopterGameDirection(axis))) continue;
				if (any == NOWHERE)
				{
					any      = grid;
					any_hull = axis;
				}
				double run = 0;
				if (!WhyNoRunFrom(s, ST::string{}, grid, axis, run).empty() || run <= best_run) continue;
				best     = grid;
				best_run = run;
				hull     = axis;
				break;
			}
		}
	}
	if (best != NOWHERE) return best;
	if (any == NOWHERE)
	{
		// no runway, or it is full: the free place nearest to the map's middle
		INT32 best_away = INT32_MAX;
		for (INT32 g = 0; g != WORLD_MAX; ++g)
		{
			INT32 const dx   = g % WORLD_COLS - WORLD_COLS / 2;
			INT32 const dy   = g / WORLD_COLS - WORLD_ROWS / 2;
			INT32 const away = dx * dx + dy * dy;
			if (away >= best_away) continue;
			for (UINT8 const axis : { 0, 8, 16, 24 })
			{
				if (!HelicopterMayLandAt(s, GridNo(g), HelicopterGameDirection(axis))) continue;
				any       = GridNo(g);
				any_hull  = axis;
				best_away = away;
				break;
			}
		}
	}
	hull = any_hull;
	return any != NOWHERE ? any : GridNo(WORLD_ROWS / 2 * WORLD_COLS + WORLD_COLS / 2);
}


void SetAeroplaneCamera(INT32 const x, INT32 const y)
{
	auto const cell = [](INT32 const c) { return INT16(std::clamp(c, 0, INT32(WORLD_COLS * CELL_X_SIZE) - 1)); };
	gTacticalStatus.sSlideTarget = NOWHERE;
	gfIgnoreScrolling = FALSE;
	SetRenderCenter(cell(x), cell(y));
	gfIgnoreScrolling = TRUE; // (nothing else moves it)
}


void MoveAeroplaneLight(SOLDIERTYPE& s)
{
	PositionSoldierLight(&s);
	// (those inside would keep theirs where they got in)
	CFOR_EACH_PASSENGER(GetVehicle(s.bVehicleID), i) DeleteSoldierLight(*i);
}


void PutAeroplaneAt(SOLDIERTYPE& s, INT32 const x, INT32 const y, double const height)
{
	s.helicopter.height = FLOAT(height);
	s.dHeightAdjustment = FLOAT(height);
	s.sHeightAdjustment = INT16(std::lround(height));
	bool const on_map = 0 <= x && x < WORLD_COLS * CELL_X_SIZE && 0 <= y && y < WORLD_ROWS * CELL_Y_SIZE;
	if (on_map && GridNoOnVisibleWorldTile(GridNo(y / CELL_Y_SIZE * WORLD_COLS + x / CELL_X_SIZE)))
	{
		GridNo const was = s.sGridNo;
		if (x != INT32(s.dXPos) || y != INT32(s.dYPos)) EVENT_SetSoldierPositionXY(&s, FLOAT(x), FLOAT(y), SSP_NONE);
		if (s.sGridNo != was) MoveAeroplaneLight(s);
	}
	else
	{
		s.dXPos = FLOAT(x);
		s.dYPos = FLOAT(y);
		s.sX    = INT16(x);
		s.sY    = INT16(y);
	}
}


void LockGameForAeroplane()
{
	InterruptTime();
	PauseGame();
	LockPauseState(LOCK_PAUSE_START_HELI);
	guiPendingOverrideEvent = LU_BEGINUILOCK;
}


void UnlockGameAfterAeroplane()
{
	gfIgnoreScrolling = FALSE;
	SetRenderCenter(gsRenderCenterX, gsRenderCenterY); // (in the middle of a tile again: not before all is over)
	UnLockPauseState();
	UnPauseGame();
	guiPendingOverrideEvent = LU_ENDUILOCK;
}


// ---- what goes on now; not saved, for the game isn't while it does

namespace {

enum class Phase : UINT8
{
	NONE,
	LOADS,   // its films, one a frame
	RUNS,
	LEFT     // the sector: the player gets the game back, then a question or the map
};

struct TakeOff
{
	Phase                  phase = Phase::NONE;
	SOLDIERTYPE*           s     = NULL;
	size_t                 film  = 0; // the next to load
	UINT32                 last  = 0;
	double                 seconds = 0;
	AeroplaneTakeOffCourse course{};
	AeroplaneTakeOffMoment now{};
	INT32                  axis = 0;
	GridNo                 from = NOWHERE;
	INT32                  x = 0; // where it stood, world cells
	INT32                  y = 0;
	double                 camera_x = 0; // from it, when it began
	double                 camera_y = 0;
	double                 camera_seconds = 0;
	double                 wheels = 0;       // their place on their turn, where it stood
	double                 tiles_a_turn = 1;
	UINT16                 wheel_step = 0;
	bool                   burns = false;
	double                 smoke = 0; // seconds and tiles of the last cloud
	double                 smoke_way = 0;
	LIGHT_SPRITE*          light = NULL;
	GridNo                 light_at = NOWHERE;
	UINT32                 left_since = 0;
};

TakeOff g_take_off;


UINT16 HullSurface(SOLDIERTYPE const& s)
{
	return GetSoldierAnimationSurface(&s);
}


// The camera goes after it, ahead of it the more the faster it runs. Whole cells from its own, so
// that it does not tremble on the screen.
void MoveCamera(TakeOff& t, INT32 const x, INT32 const y)
{
	Heading const h     = AeroplaneHeadingOf(t.axis);
	double  const share = Smooth(t.camera_seconds / CAMERA_EASES);
	double  const fast  = Smooth(t.now.way / std::max(1.0, t.course.run));
	double  const lead  = (CAMERA_LEAD + (CAMERA_LEAD_RUN - CAMERA_LEAD) * fast) * CELL_X_SIZE;
	INT32   const cx    = x + INT32(std::lround(t.camera_x * (1 - share) + h.x * lead * share));
	INT32   const cy    = y + INT32(std::lround(t.camera_y * (1 - share) + h.y * lead * share));
	SetAeroplaneCamera(cx, cy);
}


void PutLight(TakeOff& t, double const x, double const y)
{
	GridNo const at = x < 0 || y < 0 || x >= WORLD_COLS * CELL_X_SIZE || y >= WORLD_ROWS * CELL_Y_SIZE ? GridNo(NOWHERE) :
		GridNo(INT32(y) / CELL_Y_SIZE * WORLD_COLS + INT32(x) / CELL_X_SIZE);
	if (at == t.light_at) return;
	t.light_at = at;
	if (at == NOWHERE || ubAmbientLightLevel < MIN_AMB_LEVEL_FOR_MERC_LIGHTS)
	{
		if (t.light) LightSpriteDestroy(t.light);
		t.light = NULL;
		return;
	}
	if (!t.light)
	{
		t.light = LightSpriteCreate("L-R04.LHT");
		if (!t.light) return;
		LightSpritePower(t.light, TRUE);
	}
	LightSpritePosition(t.light, INT16(INT32(x) / CELL_X_SIZE), INT16(INT32(y) / CELL_Y_SIZE));
}


// Behind its flames: the dust and haze its jet blows off the ground while it is low
void MakeSmoke(TakeOff& t, SOLDIERTYPE const& s, INT32 const x, INT32 const y)
{
	auto const& e = ModelOf(s).effects;
	if (e.exhaust_points.empty()) return;
	Heading const h = AeroplaneHeadingOf(t.axis);
	double dx, dy;
	INT16  height;
	VehiclePointPlace(e.exhaust_points[0], UINT8(t.axis), e.units_per_metre, dx, dy, height);
	PutLight(t, x + dx, y + dy);
	if (t.now.height > SMOKE_HEIGHT) return;
	if (t.seconds - t.smoke < SMOKE_SECONDS && t.now.way - t.smoke_way < SMOKE_TILES) return;
	t.smoke = t.seconds;
	// (a slow frame leaves no gap)
	INT32 const clouds = std::clamp(INT32((t.now.way - t.smoke_way) / SMOKE_TILES), 1, 4);
	double const step  = (t.now.way - t.smoke_way) * CELL_X_SIZE / clouds;
	t.smoke_way = t.now.way;
	for (INT32 i = 0; i != clouds; ++i)
	{
		INT32 const back = 70 + INT32(std::lround(i * step)) + INT32(Random(t.now.way < 12 ? 110 : 30));
		INT32 const side = INT32(Random(37)) - 18;
		SpawnVehicleParticle(VehicleParticle::JET_BLAST, INT16(x + dx - h.x * back - h.y * side), INT16(y + dy - h.y * back + h.x * side), 0);
	}
}


void FreePictures(TakeOff& t)
{
	if (t.light) LightSpriteDestroy(t.light);
	t.light = NULL;
	UnloadTakeOffFilms();
}


// Its whole picture is beyond the view's edge
bool OutOfView(SOLDIERTYPE const& s)
{
	double const dx = s.dXPos - gsRenderCenterX;
	double const dy = s.dYPos - gsRenderCenterY;
	double const sx = 2 * (dx - dy);
	double const sy = dx + dy - s.sHeightAdjustment;
	return std::abs(sx) > SCREEN_WIDTH / 2 + 520 || std::abs(sy) > SCREEN_HEIGHT / 2 + 420;
}


bool OthersAreHere()
{
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector && s->bLife > 0 && !IsMechanical(*s) && !AM_AN_EPC(s)) return true;
	}
	return false;
}


void AfterTakeOffCallback(MessageBoxReturnValue const answer)
{
	if (answer == MSG_BOX_RETURN_YES) gfEnteringMapScreen = TRUE;
}


void Leave(TakeOff& t)
{
	SOLDIERTYPE& s = *t.s;
	FreePictures(t);

	std::vector<SOLDIERTYPE*> crew;
	CFOR_EACH_PASSENGER(GetVehicle(s.bVehicleID), i) crew.push_back(*i);
	RemoveSoldierFromTacticalSector(s);
	for (SOLDIERTYPE* const c : crew) RemoveSoldierFromTacticalSector(*c);
	t.phase = Phase::LEFT;
	t.left_since = GetJA2Clock();
	AeroplaneWaitsAboveAirfield(s);
	UnlockGameAfterAeroplane();
	SightIsBackAfterTakeOff(OthersAreHere());
	fInterfacePanelDirty = DIRTYLEVEL2;
}


void Run(TakeOff& t)
{
	SOLDIERTYPE& s = *t.s;
	double const nose_way = t.course.NoseWay();
	t.now = t.course.At(t.seconds);
	Heading const h = AeroplaneHeadingOf(t.axis);
	INT32 const way = INT32(std::lround(t.now.way * CELL_X_SIZE));
	INT32 const x   = t.x + h.x * way;
	INT32 const y   = t.y + h.y * way;
	// (the camera stays still)
	INT32 const tremble = t.now.shakes ? INT32(t.seconds * 25) % 2 : 0;

	t.wheel_step = Step(TakeOffWheelTurn(t.wheels, t.now.way, nose_way, t.tiles_a_turn), TAKE_OFF_WHEEL_STEPS);

	PutAeroplaneAt(s, x + h.x * tremble, y + h.y * tremble, t.now.height);

	if (!t.burns && t.now.flame != AeroplaneTakeOffMoment::Flame::IDLE)
	{
		t.burns = true;
		ST::string const& sound = AeroplaneLookOf(s).afterburner_sound;
		if (!sound.empty()) PlayLocationJA2Sample(s.sGridNo, sound, HIGHVOLUME, 1);
	}
	if (t.burns) MakeSmoke(t, s, x, y);
	MoveCamera(t, x, y);
	if ((t.now.height > 0 && OutOfView(s)) || t.seconds > LONGEST * WORLD_ROWS / CLASSIC_WORLD_SIDE) Leave(t);
}

}


void BeginAeroplaneTakeOff(SOLDIERTYPE& s, double const run, INT32 const axis)
{
	if (g_take_off.phase != Phase::NONE || AeroplaneLandingGoesOn()) return;
	auto const& e = ModelOf(s).effects;
	WaldoStopsWorkOn(s);
	PointHelicopter(s, UINT8(axis));

	TakeOff& t = g_take_off;
	t = TakeOff{};
	t.phase  = Phase::LOADS;
	t.s      = &s;
	t.last   = GetJA2Clock();
	t.course = { run, AeroplaneLookOf(s).lift_off_speed };
	t.axis   = axis;
	t.from   = s.sGridNo;
	t.x      = INT32(s.dXPos);
	t.y      = INT32(s.dYPos);
	t.camera_x     = gsRenderCenterX - t.x;
	t.camera_y     = gsRenderCenterY - t.y;
	t.tiles_a_turn = e.track_link * e.units_per_metre / CELL_X_SIZE;
	t.wheels       = double(VehicleTrackPhase(s, TAKE_OFF_WHEEL_STEPS)) / TAKE_OFF_WHEEL_STEPS;
	UpdateMercStructureInfo(&s); // (nothing of it is in anybody's way now)
	LockGameForAeroplane();
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, "The aeroplane takes off.");
}


void HandleAeroplaneTakeOff()
{
	TakeOff& t = g_take_off;
	if (t.phase == Phase::NONE) return;
	UINT32 const now    = GetJA2Clock();
	double const passed = std::min(now - t.last, LONGEST_STEP_MS) / 1000.0;
	t.last = now;

	if (t.phase == Phase::LEFT)
	{
		// (the lock ends with an event of its own)
		if (gCurrentUIMode == LOCKUI_MODE && now - t.left_since < 2000) return;
		t = TakeOff{};
		if (!OthersAreHere())
		{
			// (where the world stays loaded, as in the first sector of a game, to the map all the same)
			if (!CheckAndHandleUnloadingOfCurrentWorld()) gfEnteringMapScreen = TRUE;
			return;
		}
		if (gTacticalStatus.uiFlags & INCOMBAT) return; // (a fight has begun: they are needed here)
		gzUserDefinedButton1 = "Map";
		gzUserDefinedButton2 = "Stay";
		DoScreenIndependantMessageBox("The aeroplane has left the sector and awaits its orders on the strategic map. Go to the map, or stay with the mercenaries here?",
			MSG_BOX_FLAG_GENERIC, AfterTakeOffCallback);
		return;
	}

	SOLDIERTYPE& s = *t.s;
	if (!gfWorldLoaded || !s.bActive || !s.bInSector || s.bLife <= 0 || !HelicopterLookOf(s))
	{
		FreePictures(t);
		t = TakeOff{};
		UnlockGameAfterAeroplane();
		return;
	}
	if (gCurrentUIMode != LOCKUI_MODE) guiPendingOverrideEvent = LU_BEGINUILOCK;

	t.camera_seconds += passed;
	if (t.phase == Phase::LOADS)
	{
		if (t.film != size_t(TakeOffFilm::OF_TAKE_OFF))
		{
			LoadTakeOffFilm(HullSurface(s), TakeOffFilm(t.film));
			++t.film;
			MoveCamera(t, t.x, t.y);
			return;
		}
		t.phase = Phase::RUNS;
		t.now   = t.course.At(0);
	}
	else
	{
		t.seconds += passed;
	}
	Run(t);
}


static bool TakeOffGoesOn()
{
	return g_take_off.phase == Phase::LOADS || g_take_off.phase == Phase::RUNS;
}


bool IsAeroplaneTakingOffNow()
{
	return g_take_off.phase != Phase::NONE;
}


bool AeroplaneOnRunwayGoesOn()
{
	return TakeOffGoesOn() || AeroplaneLandingGoesOn();
}


bool AeroplaneIsOnRunwayFilm(SOLDIERTYPE const& s)
{
	return (TakeOffGoesOn() && g_take_off.s == &s) || AeroplaneIsLanding(s);
}


AeroplaneTakeOffMoment const* AeroplaneRunwayView(SOLDIERTYPE const& s)
{
	return g_take_off.phase == Phase::RUNS && g_take_off.s == &s ? &g_take_off.now : AeroplaneLandingView(s);
}


UINT16 AeroplaneRunwayWheelStep()
{
	return g_take_off.phase == Phase::RUNS ? g_take_off.wheel_step : AeroplaneLandingWheelStep();
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(AeroplaneTakeOff, Course)
{
	using Film  = AeroplaneTakeOffMoment::Film;
	using Flame = AeroplaneTakeOffMoment::Flame;
	AeroplaneTakeOffCourse const c{ 70, 36 };
	EXPECT_EQ(c.At(0).step, 0);
	EXPECT_EQ(c.At(4).step, TAKE_OFF_SWEEP_STEPS - 1);
	EXPECT_EQ(c.At(3.9).flame, Flame::IDLE);
	EXPECT_EQ(c.At(4.5).flame, Flame::IGNITES);
	EXPECT_EQ(c.At(5).way, 0);
	EXPECT_NEAR(c.At(c.LiftOff()).way, 70, 1e-6);
	EXPECT_EQ(c.At(c.LiftOff()).height, 0);

	// nothing jumps: each film begins where the one before ends, and nothing goes back
	AeroplaneTakeOffMoment before = c.At(0);
	for (double t = 0.005; t < 14; t += 0.005)
	{
		AeroplaneTakeOffMoment const m = c.At(t);
		EXPECT_GE(m.way, before.way);
		EXPECT_LT(m.way - before.way, 0.6);
		EXPECT_GE(m.height, before.height);
		EXPECT_LE(m.height - before.height, 1);
		if (m.film == before.film)
		{
			EXPECT_GE(m.step, before.step);
			EXPECT_LE(m.step - before.step, 1);
		}
		else
		{
			EXPECT_GT(int(m.film), int(before.film));
			EXPECT_EQ(m.step, 0);
			EXPECT_EQ(before.step, before.film == Film::SWEEP ? TAKE_OFF_SWEEP_STEPS - 1 : TAKE_OFF_NOSE_STEPS - 1);
		}
		EXPECT_LT(m.flame_step, m.flame == Flame::NOSE ? TAKE_OFF_NOSE_STEPS : TAKE_OFF_FLAME_STEPS);
		before = m;
	}
	EXPECT_EQ(before.film, Film::GEAR);
	EXPECT_EQ(before.step, TAKE_OFF_GEAR_STEPS - 1);
}


TEST(AeroplaneTakeOff, WheelsStandAtZeroWhereTheNoseComesUp)
{
	for (double const from : { 0.0, 0.25, 0.9 })
	{
		EXPECT_NEAR(TakeOffWheelTurn(from, 0, 47, 3.85), from, 1e-9);
		double const end = TakeOffWheelTurn(from, 47, 47, 3.85);
		EXPECT_NEAR(std::min(end, 1 - end), 0, 1e-9);
	}
}


TEST(AeroplaneTakeOff, RunAndAxis)
{
	AeroplaneLook look;
	EXPECT_EQ(AeroplaneRunLength(look, 100), 70);
	EXPECT_EQ(AeroplaneRunLength(look, 52), 52);
	EXPECT_EQ(AeroplaneRunLength(look, 44), 0);
	EXPECT_EQ(AeroplaneAxis(0), 0);
	EXPECT_EQ(AeroplaneAxis(31), 0);
	EXPECT_EQ(AeroplaneAxis(9), 8);
	EXPECT_EQ(AeroplaneAxis(15), 16);
	EXPECT_EQ(AeroplaneAxis(24), 24);
	EXPECT_EQ(AeroplaneAxis(4), -1);
	EXPECT_EQ(AeroplaneAxis(30), -1);
}

#endif
