#include "Helicopter_Rockets.h"
#include "Aeroplane.h"

#include "Animation_Data.h"
#include "Bullets.h"
#include "ContentManager.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "GamePolicy.h"
#include "Helicopter.h"
#include "Isometric_Utils.h"
#include "Items.h"
#include "LOS.h"
#include "Logger.h"
#include "Message.h"
#include "Overhead.h"
#include "Overhead_Types.h"
#include "Random.h"
#include "Soldier_Control.h"
#include "Tile_Animation.h"
#include "TileDef.h"
#include "Tile_Cache.h"
#include "Tile_Surface.h"
#include "Timer_Control.h"
#include "VehicleModel.h"
#include "Vehicle_Particles.h"
#include "Vehicles.h"
#include "VObject.h"
#include "WeaponModels.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <algorithm>
#include <cmath>
#include <exception>
#include <iterator>
#include <map>
#include <stdexcept>
#include <vector>


namespace {

// the longest step of the clock that counts: no missile jumps after a pause
constexpr UINT32 ROCKET_LONGEST_STEP_MS = 100;
// one update moves the bullet at most so often (a tile or less each time)
constexpr INT32  ROCKET_MOST_MOVES = 24;
// a frame of its flame without a duration in the picture
constexpr UINT32 ROCKET_FLAME_MS = 30;
// from its middle to its tail, metres
constexpr double ROCKET_HALF_LENGTH = 0.8;
// its blast hurts so far behind its tail, metres
constexpr double ROCKET_BLAST_BEHIND = 1;
// one of the wing nearer to the viewer passes in front of the hull: so many tiles it is
// drawn over the helicopter in the air, and its trail
constexpr double ROCKET_OVER_TILES = 5.5;
// its trail: the first puff so many tiles from the rail, then one each PUFF_TILES,
// farther apart when so many of one missile's would show at once
constexpr double ROCKET_FIRST_PUFF_TILES = 0.4;
constexpr double ROCKET_PUFF_TILES       = 0.3;
constexpr double ROCKET_PUFFS_SHOWN      = 120;
constexpr double ROCKET_PUFF_SECONDS     = 1.26;
constexpr size_t ROCKET_MOST_PUFFS       = 300; // of all missiles

// the smoke where it left: after so many ms, blown so many cells back
struct LaunchPuff { UINT32 ms; double cells; };
constexpr LaunchPuff LAUNCH_PUFFS[] = { { 0, 7.4 }, { 40, 15.9 }, { 90, 26.5 }, { 140, 13.8 } };
// the rotor blows it down, pixels a second at its full speed
constexpr double LAUNCH_ROTOR_BLOWS = 16;
constexpr UINT32 LAUNCH_ENDS_MS     = 3000;


double PixelsUp(double const height_units)
{
	return height_units * MAX_STRUCTURE_HEIGHT / HEIGHT_UNITS;
}


// the hull's picture (frame 0 points up on the screen: north-west)
UINT8 HullFrame(SOLDIERTYPE const& s)
{
	return UINT8((s.ubHiResDirection + 4) % 32);
}


// ---- in flight
struct RocketFlight
{
	HelicopterRockets const* rockets;
	HelicopterRocketPath     path;
	double   seconds; // since it left
	UINT32   last;    // the clock of its last update
	double   puff;    // tiles from its start to the trail's next puff
	double   tail;    // its tail is so many tiles behind it
	bool     over;    // it passes in front of the helicopter in the air
	ANITILE* tile;    // its picture in the world
};
std::map<BULLET const*, RocketFlight> g_flights;
std::vector<UINT32>                   g_trail_ends; // the clock each puff's life ends


// ---- where it left; not saved
struct RocketLaunch
{
	UINT32 start = 0;
	UINT8  rail  = 0;
	UINT8  puffs = 0; // put into the world so far
	bool   on    = false;
};
RocketLaunch g_launches[TOTAL_SOLDIERS];


// ---- its picture: an entry of the tile cache with one use more than there are missiles
// in the air, so that it stays there from one shot to the next; -1: it can't be read
std::map<ST::string, INT32> g_pictures;


SGPVObject const* RocketPicture(HelicopterRockets const& r)
{
	if (r.picture.empty() || !gpTileCache) return NULL;
	auto const [entry, first] = g_pictures.try_emplace(r.picture, -1);
	INT32& index = entry->second;
	if (!first)
	{
		if (index < 0) return NULL;
		TILE_CACHE_ELEMENT const& e = gpTileCache[index];
		if (e.pImagery && e.zName == r.picture) return e.pImagery->vo;
		index = -1; // (the full cache threw it out)
	}
	try
	{
		INT32  const i = GetCachedTile(r.picture);
		SGPVObject const* const vo = gpTileCache[i].pImagery->vo;
		size_t const whole = 32 * r.angles.size();
		if (vo->SubregionCount() < whole || vo->SubregionCount() % whole != 0)
		{
			UINT32 const n = vo->SubregionCount();
			RemoveCachedTile(i);
			throw std::runtime_error(ST::format("{} frames, not 32 x {} angles x N", n, r.angles.size()).to_std_string());
		}
		index = i;
		return vo;
	}
	catch (std::exception const& e)
	{
		SLOGE("Helicopter: missile {} not loaded: {}", r.picture, e.what());
		return NULL;
	}
}


// A point behind a missile's middle on its rail, in the world: cells and pixels above
// the ground under the helicopter
void RocketRailPlace(SOLDIERTYPE const& s, HelicopterRockets const& r, UINT8 const rail, double const behind,
	double& x, double& y, double& height)
{
	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	VehiclePoint pt = r.points[rail];
	pt.forward -= behind;
	double dx, dy;
	INT16  up;
	VehiclePointPlace(pt, s.ubHiResDirection, fx.units_per_metre, dx, dy, up);
	x      = s.dXPos + dx + fx.shift_x;
	y      = s.dYPos + dy + fx.shift_y;
	height = s.sHeightAdjustment + up;
}


// a tile of the map there, and whether it is on the part that is played on
bool WorldTileAt(double const x, double const y, GridNo& grid)
{
	if (x < 0 || y < 0) return false;
	INT32 const col = INT32(x) / CELL_X_SIZE;
	INT32 const row = INT32(y) / CELL_Y_SIZE;
	if (col >= WORLD_COLS || row >= WORLD_ROWS) return false;
	grid = GridNo(row * WORLD_COLS + col);
	return GridNoOnVisibleWorldTile(grid);
}


// Its picture at this place. A new tile each time: what it is drawn behind and whether
// it is on the screen go by the tile it stands on.
void ShowRocket(RocketFlight& f, HelicopterRocketPath::Place const& p, bool const over)
{
	ANITILE* const before = f.tile;
	f.tile = NULL;
	GridNo grid;
	SGPVObject const* const vo = RocketPicture(*f.rockets);
	if (vo && WorldTileAt(p.x, p.y, grid))
	{
		ANITILE_PARAMS a{};
		a.uiFlags     = ANITILE_PAUSED | ANITILE_LIT | ANITILE_SHINES;
		a.ubLevelID   = over ? ANI_TOPMOST_LEVEL : ANI_STRUCT_LEVEL;
		a.sDelay      = ROCKET_FLAME_MS;
		a.sGridNo     = grid;
		a.sX          = INT16(p.x);
		a.sY          = INT16(p.y);
		a.sZ          = INT16(std::lround(PixelsUp(p.z)) - gpWorldLevelData[grid].sHeight);
		a.zCachedFile = f.rockets->picture.c_str();
		UINT16 const per_angle = UINT16(vo->SubregionCount() / (32 * f.rockets->angles.size()));
		a.sStartFrame = INT16(HelicopterRocketFrame(*f.rockets, p.direction, p.dive, UINT32(f.seconds * 1000), per_angle));
		try
		{
			f.tile = CreateAnimationTile(&a);
			// drawn every frame over the restored background, as a particle
			LEVELNODE& l = *f.tile->pLevelNode;
			l.uiFlags = (l.uiFlags & ~(LEVELNODE_LASTDYNAMIC | LEVELNODE_UPDATESAVEBUFFERONCE)) | LEVELNODE_DYNAMIC;
			l.sCurrentFrame = f.tile->sCurrentFrame;
		}
		catch (std::exception const& e)
		{
			SLOGW("Helicopter: missile {}: {}", f.rockets->picture, e.what());
		}
	}
	if (before) DeleteAniTile(before);
}


// Its trail up to its tail, when its middle is so many tiles from its start
void TrailRocket(RocketFlight& f, double const tiles, UINT32 const now)
{
	while (f.puff + f.tail <= tiles)
	{
		HelicopterRocketPath::Place const p = f.path.At(f.puff * CELL_X_SIZE);
		bool const over = f.over && f.puff <= ROCKET_OVER_TILES;
		f.puff += HelicopterRocketPuffStep(*f.rockets, f.puff);
		if (g_trail_ends.size() >= ROCKET_MOST_PUFFS) continue;
		GridNo grid;
		double const x = p.x + INT32(Random(3)) - 1;
		double const y = p.y + INT32(Random(3)) - 1;
		if (!WorldTileAt(x, y, grid)) continue;
		INT16  const height = INT16(std::lround(PixelsUp(p.z)) - gpWorldLevelData[grid].sHeight);
		UINT32 const life   = SpawnVehicleParticle(VehicleParticle::ROCKET_TRAIL, INT16(x), INT16(y), std::max<INT16>(height, 0), over);
		if (life != 0) g_trail_ends.push_back(now + life);
	}
}


// one puff of the smoke where it left
void PuffLaunch(SOLDIERTYPE const& s, HelicopterRockets const& r, RocketLaunch const& l, LaunchPuff const& puff)
{
	double x, y, height;
	RocketRailPlace(s, r, l.rail, ROCKET_HALF_LENGTH, x, y, height);
	GridNo grid;
	if (!WorldTileAt(x, y, grid)) return;
	bool const over = HelicopterDrawnInAir(s) && HelicopterWingInFront(HullFrame(s), r.points[l.rail].right > 0);
	ANITILE* made;
	if (SpawnVehicleParticle(VehicleParticle::ROCKET_LAUNCH, INT16(x), INT16(y), INT16(std::lround(height)), over, &made) == 0 || !made) return;
	double const a = (s.ubHiResDirection % 32) * (2 * 3.14159265358979323846 / 32);
	DriftAniTile(*made, FLOAT(-std::sin(a) * puff.cells), FLOAT(std::cos(a) * puff.cells),
		FLOAT(-LAUNCH_ROTOR_BLOWS * HelicopterRotorShareOf(s)));
}

}


double HelicopterRocketDistance(HelicopterRockets const& r, double const seconds)
{
	double const t = std::max(seconds, 0.0);
	return (r.start_speed + r.acceleration / 2 * t) * t;
}


double HelicopterRocketSeconds(HelicopterRockets const& r, double const tiles)
{
	if (tiles <= 0) return 0;
	if (r.acceleration <= 0) return tiles / r.start_speed;
	return (std::sqrt(r.start_speed * r.start_speed + 2 * r.acceleration * tiles) - r.start_speed) / r.acceleration;
}


UINT8 HelicopterRocketRail(HelicopterRockets const& r, INT32 const left)
{
	INT32 const most = INT32(r.points.size());
	return UINT8(std::clamp(most - left, 0, std::max(most - 1, 0)));
}


UINT16 HelicopterRocketFrame(HelicopterRockets const& r, UINT8 const direction, double const dive, UINT32 const ms, UINT16 const per_angle)
{
	size_t nearest = 0;
	for (size_t i = 1; i < r.angles.size(); ++i)
	{
		if (std::abs(r.angles[i] - dive) < std::abs(r.angles[nearest] - dive)) nearest = i;
	}
	// (frame 0 points up on the screen: north-west)
	UINT32 const k     = (direction + 4) % 32;
	UINT32 const flame = ms / ROCKET_FLAME_MS % std::max<UINT16>(per_angle, 1);
	return UINT16((k * std::max<size_t>(r.angles.size(), 1) + nearest) * per_angle + flame);
}


double HelicopterRocketPuffStep(HelicopterRockets const& r, double const tiles)
{
	double const speed = std::sqrt(r.start_speed * r.start_speed + 2 * r.acceleration * std::max(tiles, 0.0));
	return std::max(ROCKET_PUFF_TILES, speed * ROCKET_PUFF_SECONDS / ROCKET_PUFFS_SHOWN);
}


bool HelicopterWingInFront(UINT8 const hull_frame, bool const right_wing)
{
	UINT8 const k = hull_frame % 32;
	return right_wing ? k >= 1 && k <= 16 : k >= 16;
}


HelicopterRocketPath::Place HelicopterRocketPath::At(double const done) const
{
	bool   const on_its_way = cells > 0 && done < cells;
	double const left = on_its_way ? 1 - std::max(done, 0.0) / cells : 0;
	double const closer = on_its_way ? 1 / cells : 0; // it joins the flight so much with each cell
	Place p;
	p.x = x + ix * done + ox * left;
	p.y = y + iy * done + oy * left;
	p.z = z + iz * done + oz * left;
	double const vx = ix - ox * closer;
	double const vy = iy - oy * closer;
	double const vz = iz - oz * closer;
	p.direction = HelicopterCourse(vx, vy);
	// (100 times each cell: HelicopterGunAngle() knows no target nearer than half a tile)
	p.dive = HelicopterGunAngle(-PixelsUp(vz) * 100, std::hypot(vx, vy) * 100 / CELL_X_SIZE);
	return p;
}


HelicopterRockets const* HelicopterRocketsOf(SOLDIERTYPE const& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	return look && look->rockets.item != 0 ? &look->rockets : NULL;
}


OBJECTTYPE const* HelicopterRocketLauncher(SOLDIERTYPE const& s)
{
	HelicopterRockets const* const r = HelicopterRocketsOf(s);
	if (!r) return NULL;
	for (INT32 const hand : { HANDPOS, SECONDHANDPOS })
	{
		if (s.inv[hand].usItem == r->item) return &s.inv[hand];
	}
	return NULL;
}


UINT8 HelicopterRocketsLeft(SOLDIERTYPE const& s)
{
	OBJECTTYPE const* const launcher = HelicopterRocketLauncher(s);
	return launcher ? UINT8(LaunchablesInLauncher(*launcher)) : 0;
}


bool HelicopterRocketsReady(SOLDIERTYPE const& s)
{
	HelicopterRockets const* const r = HelicopterRocketsOf(s);
	return r && r->item == s.inv[HANDPOS].usItem;
}


bool IsHelicopterRocketLauncher(SOLDIERTYPE const& s, UINT16 const item)
{
	HelicopterRockets const* const r = HelicopterRocketsOf(s);
	return (r && r->item == item) || AeroplaneRackOf(s, item) != -1;
}


UINT16 HelicopterMissileItem(UINT16 const launcher)
{
	for (UINT16 i = 1; i != MAXITEMS; ++i)
	{
		if (ValidLaunchable(i, launcher)) return i;
	}
	return NOTHING;
}


bool HelicopterMayTakeRockets(SOLDIERTYPE const& s, bool const explain)
{
	if (HelicopterIsParked(s)) return true;
	if (explain) ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, IsPlayerAeroplane(s) ?
		"The aeroplane's weapons are loaded on the ground with the engines off." :
		"The missiles are loaded on the ground with the engines off.");
	return false;
}


void StartHelicopterLaunch(SOLDIERTYPE const& s, UINT8 const left)
{
	HelicopterRockets const* const r = HelicopterRocketsOf(s);
	if (!r || left == 0) return;
	RocketLaunch& l = g_launches[s.ubID];
	l       = RocketLaunch{};
	l.start = GetJA2Clock();
	l.rail  = HelicopterRocketRail(*r, left);
	l.on    = true;
	double x, y, height;
	RocketRailPlace(s, *r, l.rail, ROCKET_HALF_LENGTH, x, y, height);
	StartVehicleShotLight(x, y);
}


GridNo HelicopterLaunchBlastTile(SOLDIERTYPE const& s, UINT8 const left)
{
	HelicopterRockets const* const r = HelicopterRocketsOf(s);
	if (!r || left == 0 || !HelicopterOnGround(s)) return NOWHERE;
	double x, y, height;
	GridNo grid;
	RocketRailPlace(s, *r, HelicopterRocketRail(*r, left), ROCKET_HALF_LENGTH + ROCKET_BLAST_BEHIND, x, y, height);
	return WorldTileAt(x, y, grid) ? grid : GridNo(NOWHERE);
}


INT32 HelicopterLaunchTime(SOLDIERTYPE const& s, UINT8& rail)
{
	RocketLaunch const& l = g_launches[s.ubID];
	if (!l.on) return -1;
	rail = l.rail;
	return INT32(GetJA2Clock() - l.start);
}


void UpdateHelicopterLaunches()
{
	UINT32 const now = GetJA2Clock();
	for (size_t i = 0; i != std::size(g_launches); ++i)
	{
		RocketLaunch& l = g_launches[i];
		if (!l.on) continue;
		SOLDIERTYPE const& s = GetMan(UINT(i));
		HelicopterRockets const* const r = s.bActive ? HelicopterRocketsOf(s) : NULL;
		if (!r || now - l.start > LAUNCH_ENDS_MS)
		{
			l.on = false;
			continue;
		}
		if (!gamepolicy(vehicle_particles_shot_dust)) continue;
		for (; l.puffs != std::size(LAUNCH_PUFFS) && now - l.start >= LAUNCH_PUFFS[l.puffs].ms; ++l.puffs)
		{
			PuffLaunch(s, *r, l, LAUNCH_PUFFS[l.puffs]);
		}
	}
}


void StartHelicopterRocket(BULLET const& b, SOLDIERTYPE const& s, double const x, double const y, double const z, double const cells)
{
	HelicopterRockets const* const r = HelicopterRocketsOf(s);
	if (!r) return;
	RocketFlight f{};
	f.rockets = r;
	f.last    = GetJA2Clock();
	f.puff    = ROCKET_FIRST_PUFF_TILES;
	f.path    = { x, y, z,
		double(b.qIncrX) / FIXEDPT_FRACTIONAL_RESOLUTION,
		double(b.qIncrY) / FIXEDPT_FRACTIONAL_RESOLUTION,
		double(b.qIncrZ) / FIXEDPT_FRACTIONAL_RESOLUTION,
		0, 0, 0, cells };
	UINT8 const rail = HelicopterRocketRail(*r, HelicopterRocketsLeft(s));
	double rx, ry, height;
	RocketRailPlace(s, *r, rail, 0, rx, ry, height);
	INT32 const ground = s.sGridNo != NOWHERE ? gpWorldLevelData[s.sGridNo].sHeight : 0;
	f.path.ox = rx - x;
	f.path.oy = ry - y;
	f.path.oz = (height + ground) * HEIGHT_UNITS / MAX_STRUCTURE_HEIGHT - z;
	f.tail    = ROCKET_HALF_LENGTH * GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects.units_per_metre / CELL_X_SIZE;
	f.over    = HelicopterDrawnInAir(s) && HelicopterWingInFront(HullFrame(s), r->points[rail].right > 0);
	EndHelicopterRocket(b); // (none is there)
	g_flights[&b] = f;
}


void MoveHelicopterRocket(BULLET& b)
{
	UINT32 const now = GetJA2Clock();
	auto it = g_flights.find(&b);
	if (it == g_flights.end())
	{
		// a loaded game: it goes on from where it is
		HelicopterRockets const* const r = b.pFirer ? HelicopterRocketsOf(*b.pFirer) : NULL;
		if (!r)
		{
			MoveBullet(&b);
			return;
		}
		RocketFlight f{};
		f.rockets = r;
		f.last    = now;
		f.path.ix = double(b.qIncrX) / FIXEDPT_FRACTIONAL_RESOLUTION;
		f.path.iy = double(b.qIncrY) / FIXEDPT_FRACTIONAL_RESOLUTION;
		f.path.iz = double(b.qIncrZ) / FIXEDPT_FRACTIONAL_RESOLUTION;
		f.path.x  = double(b.qCurrX) / FIXEDPT_FRACTIONAL_RESOLUTION - f.path.ix * b.iLoop;
		f.path.y  = double(b.qCurrY) / FIXEDPT_FRACTIONAL_RESOLUTION - f.path.iy * b.iLoop;
		f.path.z  = double(b.qCurrZ) / FIXEDPT_FRACTIONAL_RESOLUTION - f.path.iz * b.iLoop;
		f.puff    = double(b.iLoop) / CELL_X_SIZE;
		f.tail    = 1;
		f.seconds = HelicopterRocketSeconds(*r, double(b.iLoop) / CELL_X_SIZE);
		it = g_flights.emplace(&b, f).first;
	}

	double tiles;
	{
		RocketFlight& f = it->second;
		f.seconds += std::min(now - f.last, ROCKET_LONGEST_STEP_MS) / 1000.0;
		f.last     = now;
		tiles      = HelicopterRocketDistance(*f.rockets, f.seconds);
	}
	// what it hits it hits there: its bullet goes at most a tile before its picture
	for (INT32 i = 0; i != ROCKET_MOST_MOVES && b.iLoop < tiles * CELL_X_SIZE; ++i)
	{
		MoveBullet(&b);
		if (b.fToDelete || b.usFlags & BULLET_STOPPED) return;
	}
	it = g_flights.find(&b);
	if (it == g_flights.end()) return;
	RocketFlight& f = it->second;
	tiles = std::min(tiles, double(b.iLoop) / CELL_X_SIZE);
	g_trail_ends.erase(std::remove_if(g_trail_ends.begin(), g_trail_ends.end(),
		[now](UINT32 const end) { return INT32(end - now) <= 0; }), g_trail_ends.end());
	TrailRocket(f, tiles, now);
	ShowRocket(f, f.path.At(tiles * CELL_X_SIZE), f.over && tiles <= ROCKET_OVER_TILES);
}


void EndHelicopterRocket(BULLET const& b)
{
	auto const it = g_flights.find(&b);
	if (it == g_flights.end()) return;
	ANITILE* const tile = it->second.tile;
	g_flights.erase(it);
	if (tile) DeleteAniTile(tile);
}


void ForEachHelicopterRocket(std::function<void(GridNo, INT32)> const& f)
{
	for (auto const& flight : g_flights)
	{
		if (ANITILE const* const a = flight.second.tile) f(a->sGridNo, a->sRelativeZ);
	}
}


void ResetHelicopterRockets()
{
	for (auto const& f : g_flights)
	{
		if (f.second.tile) DeleteAniTile(f.second.tile); // (nothing, when they are gone with the world)
	}
	g_flights.clear();
	g_trail_ends.clear();
	std::fill(std::begin(g_launches), std::end(g_launches), RocketLaunch{});
}


void LoadHelicopterRocketPictures(HelicopterRockets const& r)
{
	if (r.item != 0) RocketPicture(r);
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

namespace {

HelicopterRockets TestRockets()
{
	HelicopterRockets r;
	r.item         = 1;
	r.points       = { { 2, -2, 1 }, { 2, 2, 1 }, { 2, -1, 1 }, { 2, 1, 1 } };
	r.angles       = { 0, 20, 40, 60 };
	r.start_speed  = 8;
	r.acceleration = 32;
	return r;
}

}


TEST(HelicopterRockets, SpeedsUp)
{
	HelicopterRockets r = TestRockets();
	EXPECT_EQ(HelicopterRocketDistance(r, -1), 0);
	EXPECT_EQ(HelicopterRocketDistance(r, 0), 0);
	EXPECT_DOUBLE_EQ(HelicopterRocketDistance(r, 0.5), 8);
	EXPECT_NEAR(HelicopterRocketSeconds(r, 12), 0.65, 0.01);
	for (double const tiles : { 0.5, 5.0, 12.0, 100.0 })
	{
		EXPECT_NEAR(HelicopterRocketDistance(r, HelicopterRocketSeconds(r, tiles)), tiles, 1e-9);
	}
	// the second half of the way takes less than the first
	EXPECT_LT(HelicopterRocketSeconds(r, 20) - HelicopterRocketSeconds(r, 10), HelicopterRocketSeconds(r, 10) * 0.6);
	r.acceleration = 0;
	EXPECT_DOUBLE_EQ(HelicopterRocketSeconds(r, 12), 1.5);
	EXPECT_DOUBLE_EQ(HelicopterRocketDistance(r, 1.5), 12);
}


TEST(HelicopterRockets, OneRailAfterTheOther)
{
	HelicopterRockets const r = TestRockets();
	EXPECT_EQ(HelicopterRocketRail(r, 4), 0);
	EXPECT_EQ(HelicopterRocketRail(r, 3), 1);
	EXPECT_EQ(HelicopterRocketRail(r, 1), 3);
	EXPECT_EQ(HelicopterRocketRail(r, 0), 3); // (never beyond them)
	EXPECT_EQ(HelicopterRocketRail(r, 9), 0);
}


TEST(HelicopterRockets, ItsPicture)
{
	HelicopterRockets const r = TestRockets();
	// 4 angles x 3 pictures of the flame; frame 0 points to the north-west
	EXPECT_EQ(HelicopterRocketFrame(r, 28, 0, 0, 3), 0);
	EXPECT_EQ(HelicopterRocketFrame(r, 28, 0, 30, 3), 1);
	EXPECT_EQ(HelicopterRocketFrame(r, 28, 0, 90, 3), 0);
	EXPECT_EQ(HelicopterRocketFrame(r, 28, 9, 0, 3), 0);
	EXPECT_EQ(HelicopterRocketFrame(r, 28, 11, 0, 3), 3);
	EXPECT_EQ(HelicopterRocketFrame(r, 28, 89, 60, 3), 11);
	EXPECT_EQ(HelicopterRocketFrame(r, 29, 0, 0, 3), 12);
	EXPECT_EQ(HelicopterRocketFrame(r, 0, 0, 0, 3), 48);
	EXPECT_EQ(HelicopterRocketFrame(r, 27, 60, 60, 3), 383); // the last one
}


TEST(HelicopterRockets, TrailIsContinuous)
{
	HelicopterRockets const r = TestRockets();
	EXPECT_DOUBLE_EQ(HelicopterRocketPuffStep(r, 0), 0.3);
	EXPECT_DOUBLE_EQ(HelicopterRocketPuffStep(r, 10), 0.3);
	EXPECT_LT(HelicopterRocketPuffStep(r, 100), 1); // (a puff is a tile and a half wide)
	// no more than so many of one missile show at once
	double tiles = 0;
	INT32  shown = 0;
	double const begin = HelicopterRocketSeconds(r, 100) - 1.26;
	while (tiles < 100)
	{
		if (HelicopterRocketSeconds(r, tiles) >= begin) ++shown;
		tiles += HelicopterRocketPuffStep(r, tiles);
	}
	EXPECT_LE(shown, 200);
}


TEST(HelicopterRockets, WingInFrontOfTheHull)
{
	// frame 8 points to the right: the right wing is below the hull on the screen
	EXPECT_TRUE(HelicopterWingInFront(8, true));
	EXPECT_FALSE(HelicopterWingInFront(8, false));
	EXPECT_TRUE(HelicopterWingInFront(24, false));
	EXPECT_FALSE(HelicopterWingInFront(24, true));
	EXPECT_TRUE(HelicopterWingInFront(16, true));  // towards the viewer: both
	EXPECT_TRUE(HelicopterWingInFront(16, false));
	EXPECT_FALSE(HelicopterWingInFront(0, true));  // away: none
	EXPECT_FALSE(HelicopterWingInFront(0, false));
}


TEST(HelicopterRockets, FromTheRailToTheTarget)
{
	// 200 pixels up, the target 12 tiles to the east on the ground; the rail 3 tiles
	// ahead, 3 to the south and 16 pixels lower than the shot's start
	double const up = 200.0 * HEIGHT_UNITS / MAX_STRUCTURE_HEIGHT;
	HelicopterRocketPath const f{ 500, 500, up, 1, 0, -up / 120, 30, 30, -16.0 * HEIGHT_UNITS / MAX_STRUCTURE_HEIGHT, 120 };
	auto const at_rail = f.At(0);
	EXPECT_NEAR(at_rail.x, 530, 1e-9);
	EXPECT_NEAR(at_rail.y, 530, 1e-9);
	EXPECT_NEAR(PixelsUp(at_rail.z), 184, 1e-9);
	auto const at_target = f.At(120);
	EXPECT_NEAR(at_target.x, 620, 1e-9);
	EXPECT_NEAR(at_target.y, 500, 1e-9);
	EXPECT_NEAR(at_target.z, 0, 1e-9);
	// straight all the way: half way is half way
	auto const half = f.At(60);
	EXPECT_NEAR(half.x, 575, 1e-9);
	EXPECT_NEAR(half.y, 515, 1e-9);
	EXPECT_NEAR(PixelsUp(half.z), 92, 1e-9);
	EXPECT_EQ(half.direction, at_rail.direction);
	EXPECT_NEAR(half.dive, at_rail.dive, 1e-9);
	// 9 tiles to the east and 3 to the north: 18 degrees off the east
	EXPECT_EQ(at_rail.direction, 6);
	EXPECT_NEAR(at_rail.dive, std::atan2(184 / 24.4949, std::hypot(9, 3)) * 180 / 3.14159265, 0.01);
	// past it, a miss: on along the bullet's own way
	auto const past = f.At(140);
	EXPECT_NEAR(past.x, 640, 1e-9);
	EXPECT_NEAR(past.y, 500, 1e-9);
	EXPECT_EQ(past.direction, 8);
	// level, and one that climbs is drawn level
	EXPECT_EQ((HelicopterRocketPath{ 0, 0, 100, 0, 1, 0, 0, 0, 0, 50 }.At(10).dive), 0);
	EXPECT_EQ((HelicopterRocketPath{ 0, 0, 100, 0, 1, 5, 0, 0, 0, 50 }.At(10).dive), 0);
}


TEST(HelicopterRockets, NobodyElseHasThem)
{
	SOLDIERTYPE s{};
	s.ubBodyType = REGMALE;
	EXPECT_EQ(HelicopterRocketsOf(s), nullptr);
	EXPECT_EQ(HelicopterRocketLauncher(s), nullptr);
	EXPECT_EQ(HelicopterRocketsLeft(s), 0);
	EXPECT_FALSE(HelicopterRocketsReady(s));
	EXPECT_FALSE(IsHelicopterRocketLauncher(s, NOTHING));
	EXPECT_TRUE(HelicopterMayTakeRockets(s, false));
	UINT8 rail = 0;
	EXPECT_EQ(HelicopterLaunchTime(s, rail), -1);
	StartHelicopterLaunch(s, 8);
	EXPECT_EQ(HelicopterLaunchTime(s, rail), -1);
	EXPECT_EQ(HelicopterLaunchBlastTile(s, 8), NOWHERE);
}

#endif
