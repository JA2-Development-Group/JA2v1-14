#include "Aeroplane_StrikeFlight.h"

#include "Aeroplane.h"
#include "Animation_Control.h"
#include "Animation_Data.h"
#include "ContentManager.h"
#include "ExplosionAnimationModel.h"
#include "ExplosiveModel.h"
#include "GameInstance.h"
#include "Helicopter.h"
#include "Helicopter_Rockets.h"
#include "Isometric_Utils.h"
#include "Local.h"
#include "Logger.h"
#include "Overhead.h"
#include "Random.h"
#include "RenderWorld.h"
#include "Soldier_Control.h"
#include "Sound_Control.h"
#include "Tile_Cache.h"
#include "TileDef.h"
#include "Tile_Surface.h"
#include "UILayout.h"
#include "VehicleModel.h"
#include "Vehicle_Particles.h"
#include "Vehicles.h"
#include "Viewport_Layers.h"
#include "Viewport_Zoom.h"
#include "VObject.h"
#include "WeaponModels.h"
#include "WorldDef.h"

#include <algorithm>
#include <array>
#include <cmath>


namespace {

// a metre up is shorter on the screen than a metre across (the render camera, VehiclePointPlace())
constexpr double ACROSS_TO_UP = 28.2843 / 24.4949;
// more than half of any aeroplane with its flames, pixels
constexpr double HALF_AEROPLANE = 520;
// The view goes there where all of the strike is in it: the aeroplane this far under its upper edge,
// the target below; and that so far beyond the middle that the release is not left outside
constexpr double CAMERA_SECONDS = 1.1;
constexpr double ABOVE_AEROPLANE = 190;
constexpr double BELOW_TARGET    = 200;
constexpr double LEAST_BEYOND    = 100;
constexpr double MOST_BEYOND     = 0.3;  // of the view's width
constexpr double BESIDE_RELEASE  = 100;
// at the map's upper edge the view can't go further: the aeroplane flies lower then, not under this
constexpr double LEAST_HEIGHT    = 260;
// the smoke behind a missile: a puff each so many seconds, so far behind its middle
constexpr double PUFF_SECONDS   = 1 / 350.0;
constexpr double SMOKE_BEHIND   = 56;
constexpr double FLAME_PHASES_SECOND = 36;
constexpr char   SMOKE_PICTURE[] = "tilecache/vp_rocket_trail.png";

enum Film : size_t { PARTS, WEAPONS, PARTS_SHADOW, WEAPONS_SHADOW, LAMPS, FLAMES, WEAPON, WEAPON_SHADOW, WEAPON_FLAME, FILMS };

struct Pictures
{
	std::array<SGPVObject*, FILMS> films{};
	std::array<INT32, 2>           cached{ -1, -1 }; // of the tile cache: the explosion, the smoke
	size_t                         rack = SIZE_MAX;
	size_t                         next = 0;
};
Pictures g_pictures;

struct Flight
{
	bool                  on = false;
	AeroplaneStrikeCourse course{};
	SOLDIERTYPE const*    aeroplane = nullptr;
	size_t  rack        = 0;
	size_t  weapon      = 0; // of all the aeroplane's
	UINT8   shown       = 0; // the ones that stay
	GridNo  target      = NOWHERE;
	bool    to_left     = false;
	double  way_in      = 0; // from the edge of the view it comes over to the target, pixels
	double  aside       = 0; // the aeroplane on the ground from the target, pixels down the screen
	double  now         = 0;
	double  begins      = 0;
	double  ends        = 0;
	INT32   from_x      = 0; // the camera
	INT32   from_y      = 0;
	INT32   to_x        = 0;
	INT32   to_y        = 0;
	bool    camera      = false;
	bool    heard       = false;
	bool    motor_heard = false;
};
Flight g_flight;
AeroplaneStrikeScene g_scene;


AeroplaneLook const& LookOf(SOLDIERTYPE const& s)
{
	return *HelicopterLookOf(s)->aeroplane;
}


void FreeWeaponPictures()
{
	for (size_t i = WEAPON; i != FILMS; ++i)
	{
		if (g_pictures.films[i]) DeleteVideoObject(g_pictures.films[i]);
		g_pictures.films[i] = nullptr;
	}
	for (INT32& c : g_pictures.cached)
	{
		if (c >= 0) RemoveCachedTile(c);
		c = -1;
	}
}


// (it stays there as long as this holds it)
INT32 HoldInTileCache(ST::string const& file)
{
	// (a tile file that is missing ends the game)
	if (GCM->doesGameResExists(file)) return GetCachedTile(file);
	SLOGE("Air strike: {} is missing", file);
	return -1;
}


ST::string ExplosionOf(AeroplaneRack const& r)
{
	UINT16 const weapon = HelicopterMissileItem(r.item);
	ExplosiveModel const* const e = weapon != NOTHING ? GCM->getExplosive(weapon) : nullptr;
	return e && e->getAnimation() ? e->getAnimation()->getGraphics() : ST::string();
}


double Smooth(double const share)
{
	double const x = std::clamp(share, 0.0, 1.0);
	return x * x * (3 - 2 * x);
}


void MoveCamera(Flight& f)
{
	if (!f.camera) return;
	double const share = Smooth((f.now - f.begins) / CAMERA_SECONDS);
	f.camera = share < 1;
	gTacticalStatus.sSlideTarget = NOWHERE;
	gfIgnoreScrolling = FALSE;
	SetRenderCenter(INT16(std::lround(f.from_x + (f.to_x - f.from_x) * share)), INT16(std::lround(f.from_y + (f.to_y - f.from_y) * share)));
	gfIgnoreScrolling = f.camera; // (nothing else moves it)
}


// Where the view goes to, how far it is from its edge to the target, and how high the aeroplane then flies
double FrameTheStrike(Flight& f, double const height)
{
	if (ViewportZoomPercent() > 100) ViewportZoomReset();
	double const width  = WorldLayerRight();
	double const beyond = std::clamp(-(f.course.Aeroplane(f.course.Release()) + f.course.weapon_ahead) + BESIDE_RELEASE - width / 2, LEAST_BEYOND, width * MOST_BEYOND);
	double const above  = ABOVE_AEROPLANE + std::max(0.0, -f.aside); // (it flies beside the target, its weapon goes over that)
	double const raised = gpWorldLevelData[f.target].sHeight - gsRenderHeight; // (on a hill it is drawn higher)
	double const x      = width / 2 + (f.to_left ? -beyond : beyond) - g_ui.m_tacticalMapCenterX;
	double const y      = std::min(height + above, WorldLayerBottom() - BELOW_TARGET) + raised - g_ui.m_tacticalMapCenterY;
	INT16 cell_x, cell_y, dx, dy;
	ConvertGridNoToCenterCellXY(f.target, &cell_x, &cell_y);
	FromScreenToCellCoordinates(INT16(std::lround(x)), INT16(std::lround(y)), &dx, &dy);

	f.from_x = gsRenderCenterX;
	f.from_y = gsRenderCenterY;
	f.camera = true;
	gfIgnoreScrolling = FALSE;
	SetRenderCenter(cell_x - dx, cell_y - dy);
	f.to_x = gsRenderCenterX; // (as far as the map goes)
	f.to_y = gsRenderCenterY;
	SetRenderCenter(f.from_x, f.from_y);

	INT16 target_x, target_y;
	FromCellToScreenCoordinates(cell_x - f.to_x, cell_y - f.to_y, &target_x, &target_y);
	double const room = g_ui.m_tacticalMapCenterY + target_y - raised - above;

	// (in the view where it is now and in the one it goes to)
	INT16 now_x, now_y;
	FromCellToScreenCoordinates(cell_x - f.from_x, cell_y - f.from_y, &now_x, &now_y);
	auto const way = [&](INT16 const from_middle) { return width / 2 + (f.to_left ? -from_middle : from_middle); };
	f.way_in = std::max(way(now_x), way(target_x));
	return std::clamp(room, std::min(LEAST_HEIGHT, height), height);
}


void PlaySounds(Flight& f)
{
	AeroplaneStrikeLook const& look = LookOf(*f.aeroplane).strike;
	if (!f.heard && f.now >= -look.sound_peak)
	{
		f.heard = true;
		if (!look.sound.empty()) PlayLocationJA2Sample(f.target, look.sound, HIGHVOLUME, 1);
	}
	if (!f.motor_heard && f.course.motor >= 0 && f.now >= f.course.Release() + f.course.motor)
	{
		f.motor_heard = true;
		WeaponModel const* const launcher = GCM->getWeapon(LookOf(*f.aeroplane).racks[f.rack].item);
		if (launcher && !launcher->sound.empty()) PlayLocationJA2Sample(f.target, launcher->sound, HIGHVOLUME, 1);
	}
}


// the smoke's picture so long after it was left behind; -1: it is gone
INT32 SmokeFrame(SGPVObject const& vo, double const age)
{
	UINT32 end = 0;
	for (UINT16 i = 0; i != vo.SubregionCount(); ++i)
	{
		end += vo.FrameDurationOr(i, 60);
		if (age * 1000 < end) return i;
	}
	return -1;
}


void BuildScene(Flight const& f)
{
	using Kind = AeroplaneStrikeScene::Kind;
	g_scene.sprites.clear();
	g_scene.target    = f.target;
	g_scene.aeroplane = f.aeroplane;
	auto const add = [](SGPVObject* const vo, size_t const frame, Kind const kind, double const x, double const y, double const height)
	{
		if (vo && frame < vo->SubregionCount()) g_scene.sprites.push_back({ vo, UINT16(frame), kind, x, y, height });
	};
	auto const& films = g_pictures.films;
	double const sign      = f.to_left ? -1 : 1;
	size_t const direction = f.to_left ? 1 : 0;

	// the smoke
	double const lights = f.course.Release() + f.course.motor;
	TILE_IMAGERY const* const puff = g_pictures.cached[1] >= 0 ? gpTileCache[g_pictures.cached[1]].pImagery : NULL;
	if (f.course.motor >= 0 && puff)
	{
		SGPVObject* const smoke = puff->vo;
		INT32 const puffs = INT32((std::min(f.now, f.course.Hit()) - lights) / PUFF_SECONDS);
		for (INT32 i = 0; i < puffs; ++i)
		{
			double const left = lights + i * PUFF_SECONDS;
			INT32  const k    = SmokeFrame(*smoke, f.now - left);
			if (k < 0) continue;
			AeroplaneStrikeCourse::Weapon const w = f.course.WeaponAt(left);
			double const a = w.dive * PI / 180;
			add(smoke, k, Kind::SMOKE, sign * (w.along - SMOKE_BEHIND * std::cos(a)), 0, w.height + SMOKE_BEHIND / ACROSS_TO_UP * std::sin(a));
		}
	}

	// the weapon
	if (f.now >= f.course.Release() && f.now < f.course.Hit())
	{
		AeroplaneStrikeCourse::Weapon const w = f.course.WeaponAt(f.now);
		size_t const dive  = size_t(std::clamp<long>(std::lround(w.dive), 0, STRIKE_DIVE_STEPS - 1));
		size_t const frame = direction * STRIKE_DIVE_STEPS + dive;
		add(films[WEAPON_SHADOW], frame, Kind::WEAPON_SHADOW, sign * w.along, 0, w.height);
		add(films[WEAPON],        frame, Kind::PAINTED,       sign * w.along, 0, w.height);
		if (f.course.motor >= 0 && f.now >= lights)
		{
			size_t const phase = size_t((f.now - lights) * FLAME_PHASES_SECOND) % STRIKE_FLAME_PHASES;
			add(films[WEAPON_FLAME], (direction * STRIKE_FLAME_PHASES + phase) * STRIKE_DIVE_STEPS + dive, Kind::SHINES, sign * w.along, 0, w.height);
		}
	}

	// the aeroplane
	double const x     = sign * f.course.Aeroplane(f.now);
	size_t const frame = direction * STRIKE_STEPS + f.course.AeroplaneStep(f.now);
	UINT8  const shown = f.now < f.course.Release() ? UINT8(f.shown | 1 << f.weapon) : f.shown;
	auto const all = [&](Film const parts, Film const weapons, Kind const kind)
	{
		add(films[parts], frame, kind, x, f.aside, f.course.height);
		for (size_t i = 0; i != AEROPLANE_WEAPONS; ++i)
		{
			if (shown & 1 << i) add(films[weapons], frame * AEROPLANE_WEAPONS + i, kind, x, f.aside, f.course.height);
		}
	};
	all(PARTS_SHADOW, WEAPONS_SHADOW, Kind::AEROPLANE_SHADOW);
	all(PARTS,        WEAPONS,        Kind::PAINTED);
	add(films[FLAMES], frame, Kind::SHINES, x, f.aside, f.course.height);
	add(films[LAMPS],  frame, Kind::SHINES, x, f.aside, f.course.height);
}

}


double AeroplaneStrikeCourse::Release() const
{
	return -(release > 0 ? release : fall + weapon_ahead / speed);
}


UINT16 AeroplaneStrikeCourse::AeroplaneStep(double const t) const
{
	return UINT16(std::clamp<long>(std::lround((t - Release()) * STRIKE_STEPS_SECOND), 0, STRIKE_STEPS - 1));
}


AeroplaneStrikeCourse::Weapon AeroplaneStrikeCourse::WeaponAt(double const t) const
{
	double const from = Aeroplane(Release()) + weapon_ahead;
	auto const place = [&](double const s, double& along, double& high)
	{
		double const u = s / fall;
		// a missile's motor makes good what its first speed leaves of the way
		along = from + speed * s + (release > 0 ? (-from - speed * fall) * std::pow(u, 2.2) : 0);
		high  = weapon_height * (1 - std::pow(u, release > 0 ? 2.1 : 2.0));
	};
	Weapon w;
	double const s = std::clamp(t - Release(), 0.0, fall);
	place(s, w.along, w.height);
	double a0, h0, a1, h1;
	place(std::max(s - 0.005, 0.0),  a0, h0);
	place(std::min(s + 0.005, fall), a1, h1);
	w.dive = std::atan2((h0 - h1) * ACROSS_TO_UP, a1 - a0) * 180 / PI;
	return w;
}


bool LoadAeroplaneStrikePictures(SOLDIERTYPE const& s, size_t const rack)
{
	static struct { char const* suffix; UINT32 frames; } const files[FILMS] =
	{
		{ "_stk_prt", 2 * STRIKE_STEPS }, { "_stk_wpn", 2 * STRIKE_STEPS * AEROPLANE_WEAPONS },
		{ "_stk_psh", 2 * STRIKE_STEPS }, { "_stk_wsh", 2 * STRIKE_STEPS * AEROPLANE_WEAPONS },
		{ "_stk_lgt", 2 * STRIKE_STEPS }, { "_stk_jet", 2 * STRIKE_STEPS },
		{ "_prt", 2 * STRIKE_DIVE_STEPS }, { "_psh", 2 * STRIKE_DIVE_STEPS },
		{ "_jet", 2 * STRIKE_DIVE_STEPS * STRIKE_FLAME_PHASES },
	};
	Pictures& p = g_pictures;
	if (p.rack != rack)
	{
		FreeWeaponPictures();
		p.rack = rack;
		p.next = p.films[PARTS] ? size_t(WEAPON) : 0;
	}
	AeroplaneRack const& r = LookOf(s).racks[rack];
	bool const flames = r.motor >= 0;
	if (p.next < FILMS)
	{
		size_t const i = p.next++;
		if (i == WEAPON_FLAME && !flames) return true;
		if (p.films[i]) return true;
		if (i < WEAPON)                 p.films[i] = LoadVehicleFilm(GetSoldierAnimationSurface(&s), files[i].suffix, files[i].frames);
		else if (!r.pictures.empty())   p.films[i] = LoadVehicleFilm(r.pictures + files[i].suffix + ".sti", files[i].frames);
		return true;
	}
	switch (p.next - FILMS)
	{
		case 0:
			if (ST::string const file = ExplosionOf(r); !file.empty()) p.cached[0] = HoldInTileCache(file);
			break;
		case 1:
			if (flames) p.cached[1] = HoldInTileCache(SMOKE_PICTURE);
			break;
		default: return false;
	}
	++p.next;
	return true;
}


void FreeAeroplaneStrikePictures()
{
	EndAeroplaneStrikeFlight();
	FreeWeaponPictures();
	for (SGPVObject*& vo : g_pictures.films)
	{
		if (vo) DeleteVideoObject(vo);
	}
	g_pictures = Pictures{};
}


int StrikeTargetFromMiddle(GridNo const target)
{
	// (the map's middle on the screen, the line from its upper to its lower corner, InitRenderParams())
	return target % WORLD_COLS - target / WORLD_COLS;
}


void BeginAeroplaneStrikeFlight(SOLDIERTYPE const& s, size_t const rack, size_t const weapon, UINT8 const weapons_left, GridNo const target)
{
	AeroplaneLook const& look = LookOf(s);
	AeroplaneRack const& r    = look.racks[rack];
	VehicleEffects const& fx  = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	Flight& f  = g_flight;
	f          = Flight{};
	f.on       = true;
	f.aeroplane = &s;
	f.rack     = rack;
	f.weapon   = rack * 2 + weapon;
	f.shown    = weapons_left;
	f.target   = target;
	// from the edge farther from the target, so it is seen for longer; in the very middle by chance
	int const from_middle = StrikeTargetFromMiddle(target);
	f.to_left  = from_middle != 0 ? from_middle < 0 : Random(2) != 0;

	// across the screen: to the right is north-east on the map, to the left south-west
	double dx, dy;
	INT16  up;
	VehiclePointPlace(r.points[weapon], f.to_left ? 20 : 4, fx.units_per_metre, dx, dy, up);
	double const across = 2 * (dx - dy) * (f.to_left ? -1 : 1);
	f.course  = { look.strike.speed, look.strike.height, across, look.strike.height + up, r.fall, r.release, r.motor };
	f.aside   = -(dx + dy); // (its weapon goes over the target)
	f.course.height        = FrameTheStrike(f, look.strike.height);
	f.course.weapon_height = f.course.height + up;

	// it comes from outside the view and leaves it, also where the map's edge has kept the view back
	double const longest = (WorldLayerRight() * (0.5 + MOST_BEYOND) + HALF_AEROPLANE) / look.strike.speed;
	double const comes   = std::max(longest, (f.way_in + HALF_AEROPLANE) / look.strike.speed);
	f.begins  = -std::max(comes, look.strike.sound.empty() ? 0.0 : look.strike.sound_peak);
	f.ends    = longest;
	f.now     = f.begins;
	BuildScene(f);
}


void UpdateAeroplaneStrikeFlight(double const seconds)
{
	Flight& f = g_flight;
	if (!f.on) return;
	f.now += seconds;
	MoveCamera(f);
	PlaySounds(f);
	BuildScene(f);
	if (f.now >= f.ends) EndAeroplaneStrikeFlight();
}


void EndAeroplaneStrikeFlight()
{
	if (g_flight.camera) gfIgnoreScrolling = FALSE;
	g_flight = Flight{};
	g_scene  = AeroplaneStrikeScene{};
}


bool AeroplaneStrikeWeaponHits()
{
	return !g_flight.on || g_flight.now >= g_flight.course.Hit();
}


bool AeroplaneStrikeFlightIsOver()
{
	return !g_flight.on;
}


bool AeroplaneStrikeMovesCamera()
{
	return g_flight.on && g_flight.camera;
}


AeroplaneStrikeScene const* AeroplaneStrikeSceneNow()
{
	return g_flight.on ? &g_scene : NULL;
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(AeroplaneStrikeFlight, Course)
{
	AeroplaneStrikeCourse const bomb   { 900, 500,  -74, 561, 1.0,  0,    -1 };
	AeroplaneStrikeCourse const missile{ 900, 500, -137, 563, 0.95, 1.45, 0.2 };
	for (AeroplaneStrikeCourse const& c : { bomb, missile })
	{
		// it leaves from where it hangs, as fast as the aeroplane, and hits the very place
		AeroplaneStrikeCourse::Weapon const a = c.WeaponAt(c.Release());
		EXPECT_NEAR(a.along, c.Aeroplane(c.Release()) + c.weapon_ahead, 1e-6);
		EXPECT_NEAR(a.height, c.weapon_height, 1e-6);
		EXPECT_LT(a.dive, 3);
		EXPECT_NEAR(c.WeaponAt(c.Release() + 0.01).along - a.along, 9, 0.3);
		AeroplaneStrikeCourse::Weapon const b = c.WeaponAt(c.Hit());
		EXPECT_NEAR(b.along, 0, 1e-6);
		EXPECT_NEAR(b.height, 0, 1e-6);

		// never back, never up, and its nose only down, within its pictures
		AeroplaneStrikeCourse::Weapon before = a;
		for (double t = c.Release(); t <= c.Hit() - 0.01; t += 0.01)
		{
			AeroplaneStrikeCourse::Weapon const w = c.WeaponAt(t);
			EXPECT_GE(w.along, before.along);
			EXPECT_LE(w.height, before.height);
			EXPECT_GE(w.dive, before.dive - 0.01);
			EXPECT_LT(w.dive, STRIKE_DIVE_STEPS);
			before = w;
		}
		EXPECT_EQ(c.AeroplaneStep(-9), 0);
		EXPECT_EQ(c.AeroplaneStep(c.Release()), 0);
		EXPECT_EQ(c.AeroplaneStep(c.Release() + 1), 60);
		EXPECT_EQ(c.AeroplaneStep(9), STRIKE_STEPS - 1);
	}
	EXPECT_NEAR(bomb.WeaponAt(bomb.Release() + 0.5).along, -450, 1e-6);
}


TEST(AeroplaneStrikeFlight, SideOfTheMap)
{
	auto const at = [](int const x, int const y) { return StrikeTargetFromMiddle(GridNo(y * WORLD_COLS + x)); };
	EXPECT_EQ(at(80, 80), 0);
	EXPECT_EQ(at(40, 40), 0); // the upper and the lower part of the map make no difference
	EXPECT_EQ(at(120, 120), 0);
	EXPECT_GT(at(81, 80), 0);
	EXPECT_LT(at(80, 81), 0);
	EXPECT_EQ(at(150, 80), 70);  // near the right edge
	EXPECT_EQ(at(10, 80), -70);  // near the left one
}

#endif
