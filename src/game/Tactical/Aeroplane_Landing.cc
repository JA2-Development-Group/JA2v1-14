#include "Aeroplane_Landing.h"

#include "Animation_Data.h"
#include "ContentManager.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "Game_Clock.h"
#include "Handle_UI.h"
#include "Helicopter.h"
#include "Interface.h"
#include "Isometric_Utils.h"
#include "Fade_Screen.h"
#include "GameScreen.h"
#include "Map_Information.h"
#include "MessageBoxScreen.h"
#include "JAScreens.h"
#include "Map_Screen_Helicopter.h"
#include "Message.h"
#include "Overhead.h"
#include "Random.h"
#include "RenderWorld.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Sound_Control.h"
#include "StrategicMap.h"
#include "Timer_Control.h"
#include "UILayout.h"
#include "VehicleModel.h"
#include "Vehicle_Particles.h"
#include "Vehicles.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>


namespace {

// the course, seconds
constexpr double APPROACH_SECONDS = 4.2;  // from beyond the view to the touch-down
constexpr double GEAR_BEGINS      = 0.6;
constexpr double GEAR_SECONDS     = 1.25;
constexpr double NOSE_HELD        = 0.45; // on the main wheels alone
constexpr double NOSE_SECONDS     = 1.1;
constexpr double WINGS_WAIT       = 0.3;
constexpr double SWEEP_SECONDS    = 4;
constexpr double SINK             = 120;  // pixels a second, ...
constexpr double SINK_AT_TOUCH    = 14;   // ... slower and slower before the touch-down
constexpr double FLARE_SECONDS    = 1.2;
constexpr double ROLL_POWER       = 2.5;  // it brakes the less the slower it is
constexpr double FLAME_SECONDS    = TAKE_OFF_FLAME_STEPS * 0.04;
constexpr double TURN_SECONDS     = 0.14; // one of the 32 directions

constexpr UINT32 LONGEST_STEP_MS  = 100;
constexpr UINT32 SEEN_FOR_MINUTES = 15;   // that long after it came the player may still see it land
constexpr INT32  AXIS_STEPS       = 32;
constexpr INT32  FARTHER_IN       = 40;   // tiles from the runway's beginning it may turn round at the most

constexpr double CAMERA_EASES     = 2;    // seconds
constexpr double CAMERA_LEAD      = 10;   // tiles, at full speed
constexpr double CAMERA_BEFORE    = 9;    // it waits so many tiles before the touch-down
constexpr double CAMERA_SOFT      = 14;   // tiles, the softer it sets off


double Smooth(double const t)
{
	double const c = std::clamp(t, 0.0, 1.0);
	return c * c * (3 - 2 * c);
}

UINT16 Step(double const share, UINT16 const steps)
{
	return UINT16(std::clamp(INT32(share * steps), 0, steps - 1));
}

// ... from the last one to the first
UINT16 StepBack(double const share, UINT16 const steps)
{
	return UINT16(steps - 1 - Step(share, steps));
}

}


double AeroplaneLandingCourse::Touches() const    { return APPROACH_SECONDS; }
double AeroplaneLandingCourse::NoseIsDown() const { return Touches() + NOSE_HELD + NOSE_SECONDS; }
double AeroplaneLandingCourse::Stands() const     { return Touches() + ROLL_POWER * run / speed; }
double AeroplaneLandingCourse::Ends() const       { return Stands() + WINGS_WAIT + SWEEP_SECONDS; }
double AeroplaneLandingCourse::WayAtNoseDown() const { return At(NoseIsDown()).way; }


AeroplaneTakeOffMoment AeroplaneLandingCourse::At(double const t) const
{
	using Film  = AeroplaneTakeOffMoment::Film;
	using Flame = AeroplaneTakeOffMoment::Flame;
	double const before = Touches() - t; // the touch-down
	double const gear   = GEAR_BEGINS + GEAR_SECONDS;
	double const nose   = Touches() + NOSE_HELD;

	AeroplaneTakeOffMoment m{};
	if (before > 0)
	{
		double const flare = std::min(before, FLARE_SECONDS);
		m.way    = -speed * before;
		m.height = SINK_AT_TOUCH * flare + (SINK - SINK_AT_TOUCH) * flare * flare / (2 * FLARE_SECONDS) + SINK * (before - flare);
	}
	else
	{
		double const left = std::clamp(1 - (t - Touches()) / (Stands() - Touches()), 0.0, 1.0);
		m.way   = run * (1 - std::pow(left, ROLL_POWER));
		m.rolls = left > 0;
	}

	if (t < gear)
	{
		m.film       = Film::GEAR;
		m.step       = StepBack((t - GEAR_BEGINS) / GEAR_SECONDS, TAKE_OFF_GEAR_STEPS);
		m.flame      = Flame::IDLE_CLIMB;
		m.flame_step = Step(std::fmod(std::max(0.0, t), FLAME_SECONDS) / FLAME_SECONDS, TAKE_OFF_FLAME_STEPS);
	}
	else if (t < NoseIsDown())
	{
		m.film  = Film::NOSE;
		m.step  = StepBack((t - nose) / NOSE_SECONDS, TAKE_OFF_NOSE_STEPS);
		// (while the nose stays up the flame goes on burning in the film of the level it stands at)
		m.flame = t < nose ? Flame::IDLE_CLIMB : Flame::IDLE_NOSE;
		m.flame_step = t < nose ?
			Step(std::fmod(t, FLAME_SECONDS) / FLAME_SECONDS, TAKE_OFF_FLAME_STEPS) : m.step;
	}
	else
	{
		m.film  = Film::SWEEP;
		m.step  = StepBack(Smooth((t - Stands() - WINGS_WAIT) / SWEEP_SECONDS), TAKE_OFF_SWEEP_STEPS);
		m.flame = Flame::IDLE;
	}
	return m;
}


double LandingWheelTurn(double const tiles_since, double const tiles_in_all, double const tiles_a_turn)
{
	if (tiles_in_all <= 0 || tiles_a_turn <= 0) return 0;
	double const turns = std::max(1.0, std::round(tiles_in_all / tiles_a_turn));
	double const at    = turns * std::clamp(tiles_since / tiles_in_all, 0.0, 1.0);
	return at - std::floor(at);
}


// ---- what goes on now; not saved: in a loaded game it stands there

namespace {

enum class Phase : UINT8
{
	NONE,
	COMES, // it has come to its sector, the player has not seen it yet
	LOADS, // its films, one a frame
	RUNS,
	TURNS  // round
};

struct Landing
{
	Phase                  phase = Phase::NONE;
	SOLDIERTYPE*           s     = NULL;
	SGPSector              sector;
	UINT32                 came  = 0; // the game's minute
	size_t                 film  = 0; // the next to load
	UINT32                 last  = 0;
	double                 seconds = 0;
	AeroplaneLandingCourse course{};
	AeroplaneTakeOffMoment now{};
	INT32                  axis = 0;  // which way it comes
	GridNo                 place = NOWHERE; // where it stands in the end, ...
	UINT8                  hull = 0;        // ... and the way it points then
	INT32                  x = 0;     // the touch-down, world cells
	INT32                  y = 0;
	double                 camera_x = 0; // when it began
	double                 camera_y = 0;
	double                 camera_seconds = 0;
	double                 tiles_a_turn = 1;
	UINT16                 wheel_step = 0;
	bool                   sounds = false;
	bool                   touched = false;
};

Landing g_landing;


bool Goes(Landing const& t)
{
	return t.phase == Phase::LOADS || t.phase == Phase::RUNS || t.phase == Phase::TURNS;
}


// The plane is in the loaded sector and the player gets to see it now, or as soon as the map is there
bool MayStillBeSeen(Landing const& t)
{
	SOLDIERTYPE const& s = *t.s;
	return t.phase == Phase::COMES && s.bActive && s.bLife > 0 && !s.fBetweenSectors && s.sSector == t.sector &&
		HelicopterLookOf(s) && GetWorldTotalMin() - t.came <= SEEN_FOR_MINUTES;
}


bool WaitsInLoadedSector(Landing const& t)
{
	return MayStillBeSeen(t) && gfWorldLoaded && gWorldSector == t.sector && !(gTacticalStatus.uiFlags & INCOMBAT) &&
		!(guiCurrentScreen == MAP_SCREEN && IsTimeBeingCompressed()); // (life there goes on without the player)
}


// Room for it to turn round there, half a circle clockwise
bool MayTurnAt(SOLDIERTYPE const& s, GridNo const place, UINT8 const from)
{
	UINT8 last = 255;
	for (INT32 i = 0; i <= AXIS_STEPS / 2; ++i)
	{
		UINT8 const direction = HelicopterGameDirection(UINT8((from + i) % AXIS_STEPS));
		if (direction == last) continue;
		last = direction;
		if (!HelicopterMayLandAt(s, place, direction)) return false;
	}
	return true;
}


// Where it touches down, rolls to and turns round, from the place it was given: the nearest one to
// the runway's beginning with room enough
bool FindsWay(Landing& t)
{
	SOLDIERTYPE&         s    = *t.s;
	AeroplaneLook const& look = AeroplaneLookOf(s);
	INT32 const hull = AeroplaneAxis(s.ubHiResDirection);
	if (hull < 0 || s.sGridNo == NOWHERE) return false;
	AeroplaneHeading const h = AeroplaneHeadingOf(hull);
	INT32 const axis = (hull + AXIS_STEPS / 2) % AXIS_STEPS;
	for (INT32 in = 0; in <= FARTHER_IN; ++in)
	{
		INT32 const x = s.sGridNo % WORLD_COLS + h.x * in;
		INT32 const y = s.sGridNo / WORLD_COLS + h.y * in;
		if (x < 0 || WORLD_COLS <= x || y < 0 || WORLD_ROWS <= y) return false;
		GridNo const place = GridNo(y * WORLD_COLS + x);
		// (it has to be able to take off again from there: that is most of what a landing needs, too)
		double free = 0;
		if (!WhyNoRunFrom(s, ST::string{}, place, hull, free).empty()) return false;
		if (!MayTurnAt(s, place, UINT8(axis))) continue;
		// as long a run as there is
		for (double run = look.landing_run; run >= look.least_landing_run; run -= 1)
		{
			INT32 const tx = x + h.x * INT32(run);
			INT32 const ty = y + h.y * INT32(run);
			if (tx < 0 || WORLD_COLS <= tx || ty < 0 || WORLD_ROWS <= ty) continue;
			if (run > free) continue; // (the runway ends before)
			if (!WhyLaneIsBlocked(s, GridNo(ty * WORLD_COLS + tx), axis, run).empty()) continue;
			t.course = { double(INT32(run)), look.landing_speed };
			t.axis   = axis;
			t.hull   = UINT8(hull);
			t.place  = place;
			t.x      = tx * CELL_X_SIZE + CELL_X_SIZE / 2;
			t.y      = ty * CELL_Y_SIZE + CELL_Y_SIZE / 2;
			return true;
		}
	}
	return false;
}


// It waits before the touch-down, then goes along ahead of the aeroplane, less and less
void MoveCamera(Landing& t)
{
	AeroplaneHeading const h = AeroplaneHeadingOf(t.axis);
	double const fast  = t.now.way <= 0 ? 1 : std::max(0.0, 1 - t.now.way / t.course.run);
	double const after = t.now.way + CAMERA_LEAD * Smooth(fast);
	double const wait  = -CAMERA_BEFORE;
	double const off   = after - wait;
	double const soft  = CAMERA_SOFT * Smooth(fast * 2); // (none of it where it stands)
	double const way   = (after + wait + std::sqrt(off * off + soft * soft)) / 2 * CELL_X_SIZE;
	double const share = Smooth(t.camera_seconds / CAMERA_EASES);
	SetAeroplaneCamera(INT32(std::lround(t.camera_x + (t.x + h.x * way - t.camera_x) * share)),
	                   INT32(std::lround(t.camera_y + (t.y + h.y * way - t.camera_y) * share)));
}


// The tyres' smoke where they touch the runway
void TouchesDown(Landing const& t, INT32 const x, INT32 const y)
{
	auto const& e = GCM->getVehicle(GetVehicle(t.s->bVehicleID).ubVehicleType)->effects;
	AeroplaneHeading const h = AeroplaneHeadingOf(t.axis);
	for (VehiclePoint const& p : e.track_points)
	{
		double dx, dy;
		INT16  height;
		VehiclePointPlace(p, UINT8(t.axis), e.units_per_metre, dx, dy, height);
		for (INT32 i = 0; i != 3; ++i)
		{
			INT32 const back = i * 9 + INT32(Random(5));
			SpawnVehicleParticle(VehicleParticle::JET_BLAST, INT16(x + dx - h.x * back), INT16(y + dy - h.y * back), 0);
		}
	}
}


void Ends(Landing& t)
{
	SOLDIERTYPE& s = *t.s;
	bool const in_time = s.bActive && s.bInSector;
	UnloadTakeOffFilms();
	Phase const phase = t.phase;
	GridNo const place = t.place;
	UINT8  const hull  = t.hull;
	t = Landing{};
	if (phase == Phase::COMES) return;
	if (in_time && gfWorldLoaded)
	{
		EVENT_SetSoldierPosition(&s, place, SSP_NONE);
		s.helicopter.height = 0;
		s.dHeightAdjustment = 0;
		s.sHeightAdjustment = 0;
		if (s.bLife > 0)
		{
			PointHelicopter(s, hull);
			s.helicopter.order = HELI_ENGINES_OFF; // (they run down)
		}
		UpdateMercStructureInfo(&s);
	}
	UnlockGameAfterAeroplane();
	bool others = false;
	CFOR_EACH_IN_TEAM(i, OUR_TEAM) others |= i->bInSector && i->bLife > 0 && !(i->uiStatusFlags & SOLDIER_VEHICLE);
	SightIsBackAfterTakeOff(others);
	fInterfacePanelDirty = DIRTYLEVEL2;
}


void Begins(Landing& t)
{
	SOLDIERTYPE& s = *t.s;
	if (!FindsWay(t))
	{
		// (no such place: it stands there as it was put)
		t = Landing{};
		SightIsBackAfterTakeOff(true);
		return;
	}
	auto const& e = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	t.phase        = Phase::LOADS;
	t.last         = GetJA2Clock();
	t.tiles_a_turn = e.track_link * e.units_per_metre / CELL_X_SIZE;
	t.camera_x     = gsRenderCenterX;
	t.camera_y     = gsRenderCenterY;
	t.now          = t.course.At(0);
	PointHelicopter(s, UINT8(t.axis));
	s.helicopter.order = HELI_ENGINES_ON;
	s.helicopter.spin  = 1;
	// (its tile, while it is beyond the map's edge: there on the runway)
	EVENT_SetSoldierPositionXY(&s, FLOAT(t.x), FLOAT(t.y), SSP_NONE);
	UpdateMercStructureInfo(&s);
	LockGameForAeroplane();
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, "The aeroplane comes in to land.");
}


// Its wheels stand at 0 when it does, and the picture of it standing goes on from there
// While it comes from beyond the map's edge it belongs to the first tile of its way inside: that one's
// light is on it from the beginning, and it is drawn there
void EntersMap(Landing& t)
{
	AeroplaneHeading const h = AeroplaneHeadingOf(t.axis);
	for (INT32 way = INT32(t.course.At(0).way); way < 0; ++way)
	{
		INT32 const x = t.x / CELL_X_SIZE + h.x * way;
		INT32 const y = t.y / CELL_Y_SIZE + h.y * way;
		if (x < 0 || WORLD_COLS <= x || y < 0 || WORLD_ROWS <= y) continue;
		GridNo const grid = GridNo(y * WORLD_COLS + x);
		if (!GridNoOnVisibleWorldTile(grid)) continue;
		EVENT_SetSoldierPosition(t.s, grid, SSP_NONE);
		MoveAeroplaneLight(*t.s);
		return;
	}
}


void Run(Landing& t)
{
	SOLDIERTYPE& s = *t.s;
	AeroplaneLook const&   look = AeroplaneLookOf(s);
	AeroplaneHeading const h    = AeroplaneHeadingOf(t.axis);
	t.now = t.course.At(t.seconds);
	INT32 const way = INT32(std::lround(t.now.way * CELL_X_SIZE));
	INT32 const x   = t.x + h.x * way;
	INT32 const y   = t.y + h.y * way;

	double const down = t.course.WayAtNoseDown();
	t.wheel_step = Step(LandingWheelTurn(t.now.way - down, t.course.run - down, t.tiles_a_turn), TAKE_OFF_WHEEL_STEPS);
	PutAeroplaneAt(s, x, y, t.now.height);

	if (!t.sounds && t.seconds >= t.course.Touches() - look.landing_sound_touch)
	{
		t.sounds = true;
		if (!look.landing_sound.empty()) PlayLocationJA2Sample(t.place, look.landing_sound, HIGHVOLUME, 1);
	}
	if (!t.touched && t.now.way >= 0)
	{
		t.touched = true;
		TouchesDown(t, t.x, t.y);
	}
	MoveCamera(t);
	if (t.seconds < t.course.Ends()) return;

	t.phase   = Phase::TURNS;
	t.seconds = 0;
	RestVehicleTrack(s);
}


void Turn(Landing& t)
{
	INT32 const step = std::min(INT32(t.seconds / TURN_SECONDS), AXIS_STEPS / 2);
	UINT8 const hull = UINT8((t.axis + step) % AXIS_STEPS);
	if (t.s->ubHiResDirection != hull) PointHelicopter(*t.s, hull);
	MoveCamera(t);
	if (step == AXIS_STEPS / 2) Ends(t);
}

}


void AeroplaneHasLandedIn(SOLDIERTYPE const& s)
{
	if (Goes(g_landing)) return;
	g_landing        = Landing{};
	g_landing.phase  = Phase::COMES;
	g_landing.s      = const_cast<SOLDIERTYPE*>(&s);
	g_landing.sector = s.sSector;
	g_landing.came   = GetWorldTotalMin();
}


void ResetAeroplaneLanding()
{
	if (Goes(g_landing)) UnloadTakeOffFilms();
	g_landing = Landing{};
}


void HandleAeroplaneLanding()
{
	Landing& t = g_landing;
	if (t.phase == Phase::NONE) return;
	if (t.phase == Phase::COMES)
	{
		if (gTacticalStatus.uiFlags & INCOMBAT || !MayStillBeSeen(t))
		{
			bool const loaded = gfWorldLoaded && gWorldSector == t.sector;
			t = Landing{};
			if (loaded) SightIsBackAfterTakeOff(true);
			return;
		}
		if (!WaitsInLoadedSector(t) || !t.s->bInSector || t.s->sGridNo == NOWHERE) return;
		if (gfInMsgBox || gfEnteringMapScreen || ARE_IN_FADE_IN() || gfFadeOut || IsAeroplaneTakingOffNow()) return;
		Begins(t);
		return;
	}

	UINT32 const now    = GetJA2Clock();
	double const passed = std::min(now - t.last, LONGEST_STEP_MS) / 1000.0;
	t.last = now;
	SOLDIERTYPE& s = *t.s;
	if (!gfWorldLoaded || !s.bActive || !s.bInSector || s.bLife <= 0 || !HelicopterLookOf(s))
	{
		Ends(t);
		return;
	}
	if (gCurrentUIMode != LOCKUI_MODE) guiPendingOverrideEvent = LU_BEGINUILOCK;

	t.camera_seconds += passed;
	switch (t.phase)
	{
		case Phase::LOADS:
			if (t.film != size_t(TakeOffFilm::NUM))
			{
				// (not those of the afterburners)
				if (TakeOffFilm(t.film) < TakeOffFilm::FLAME_IGNITES || TakeOffFilm(t.film) >= TakeOffFilm::OF_TAKE_OFF)
				{
					LoadTakeOffFilm(GetSoldierAnimationSurface(&s), TakeOffFilm(t.film));
				}
				++t.film;
				MoveCamera(t);
				return;
			}
			t.phase = Phase::RUNS;
			EntersMap(t);
			Run(t);
			break;
		case Phase::RUNS:
			t.seconds += passed;
			Run(t);
			break;
		default:
			t.seconds += passed;
			Turn(t);
			break;
	}
}


bool AeroplaneLandingGoesOn()
{
	return Goes(g_landing) || WaitsInLoadedSector(g_landing);
}


bool AeroplaneIsLanding(SOLDIERTYPE const& s)
{
	return Goes(g_landing) && g_landing.s == &s;
}


bool AeroplaneIsNotThereYet(SOLDIERTYPE const& s)
{
	return g_landing.s == &s && (g_landing.phase == Phase::LOADS || WaitsInLoadedSector(g_landing));
}


AeroplaneTakeOffMoment const* AeroplaneLandingView(SOLDIERTYPE const& s)
{
	return g_landing.phase == Phase::RUNS && g_landing.s == &s ? &g_landing.now : NULL;
}


UINT16 AeroplaneLandingWheelStep()
{
	return g_landing.wheel_step;
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(AeroplaneLanding, Course)
{
	using Film  = AeroplaneTakeOffMoment::Film;
	using Flame = AeroplaneTakeOffMoment::Flame;
	for (double const run : { 60.0, 45.0 })
	{
		AeroplaneLandingCourse const c{ run, 30 };
		EXPECT_EQ(c.At(0).step, TAKE_OFF_GEAR_STEPS - 1);
		EXPECT_GT(c.At(0).height, 350);
		EXPECT_NEAR(c.At(c.Touches()).way, 0, 1e-6);
		EXPECT_NEAR(c.At(c.Touches()).height, 0, 1e-6);
		EXPECT_LT(c.NoseIsDown(), c.Stands());
		EXPECT_NEAR(c.At(c.Stands()).way, run, 1e-6);
		EXPECT_EQ(c.At(c.Ends()).step, 0);

		// nothing jumps: each film begins where the one before ends, and nothing goes back
		AeroplaneTakeOffMoment before = c.At(0);
		for (double t = 0.005; t < c.Ends() + 1; t += 0.005)
		{
			AeroplaneTakeOffMoment const m = c.At(t);
			EXPECT_GE(m.way, before.way);
			EXPECT_LT(m.way - before.way, 0.16);
			EXPECT_LE(m.height, before.height);
			EXPECT_LE(before.height - m.height, 0.7);
			if (m.film == before.film)
			{
				EXPECT_LE(m.step, before.step);
				EXPECT_LE(before.step - m.step, 1);
			}
			else
			{
				EXPECT_LT(int(m.film), int(before.film));
				EXPECT_EQ(before.step, 0);
				EXPECT_EQ(m.step, m.film == Film::NOSE ? TAKE_OFF_NOSE_STEPS - 1 : TAKE_OFF_SWEEP_STEPS - 1);
			}
			EXPECT_LT(m.flame_step, m.flame == Flame::IDLE_NOSE ? TAKE_OFF_NOSE_STEPS : TAKE_OFF_FLAME_STEPS);
			before = m;
		}
		EXPECT_EQ(before.film, Film::SWEEP);
		EXPECT_FALSE(before.rolls);
	}
}


TEST(AeroplaneLanding, WheelsStandAtZeroInTheEnd)
{
	EXPECT_NEAR(LandingWheelTurn(0, 30, 3.85), 0, 1e-9);
	EXPECT_NEAR(LandingWheelTurn(-5, 30, 3.85), 0, 1e-9);
	double const end = LandingWheelTurn(30, 30, 3.85);
	EXPECT_NEAR(std::min(end, 1 - end), 0, 1e-9);
	EXPECT_EQ(LandingWheelTurn(1, 0, 3.85), 0);
}

#endif
