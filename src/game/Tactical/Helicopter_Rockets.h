#pragma once
// The guided missiles of a 3D helicopter (vehicles.json "helicopter" "rockets";
// docs/ah-64d-apache-pipeline-plan.md, stage G6). Their launcher is a reloadable
// rocket launcher in one of the vehicle's hands, its gun is in the other; each
// missile is an attachment of the launcher, and as many hang on the wings as it
// holds. A shot is the rocket launchers' (Weapons.cc, LOS.cc), but its picture
// leaves its own rail, speeds up on its way and dives to the target in its own
// pictures, a trail of smoke behind it; where it left burn a flash and smoke.

#include "JA2Types.h"
#include "Types.h"

#include <functional>

struct BULLET;
struct HelicopterRockets;
struct OBJECTTYPE;
struct SOLDIERTYPE;


// ---- the flight in numbers, without the game around it

// How many tiles it has flown after so many seconds, and the other way round
double HelicopterRocketDistance(HelicopterRockets const&, double seconds);
double HelicopterRocketSeconds(HelicopterRockets const&, double tiles);
// The rail the next one leaves from when so many are left
UINT8 HelicopterRocketRail(HelicopterRockets const&, INT32 left);
// Its picture: the way it flies (32 steps clockwise, 0 north), the degrees it dives,
// the clock for its flame; per_angle: the pictures of the flame
UINT16 HelicopterRocketFrame(HelicopterRockets const&, UINT8 direction, double dive, UINT32 ms, UINT16 per_angle);
// Tiles from one puff of its trail to the next, where it is so many tiles from its rail
double HelicopterRocketPuffStep(HelicopterRockets const&, double tiles);
// Whether what is on its wing lies before the hull, seen from the viewer (the hull's
// picture, 0 points up on the screen, clockwise)
bool HelicopterWingInFront(UINT8 hull_frame, bool right_wing);

// Its flight's picture in the world. The missile's own flight (the bullet's) begins in
// the middle of the helicopter, as each shot's; the picture begins on the rail and
// comes nearer to it all the way to the target.
struct HelicopterRocketPath
{
	double x, y, z;    // the flight's start: world cells, height units
	double ix, iy, iz; // each cell of its way
	double ox, oy, oz; // the rail from there
	double cells;      // to the target

	struct Place
	{
		double x, y, z;
		UINT8  direction; // the way it flies, 32 steps
		double dive;      // degrees
	};
	// so many cells from the start
	Place At(double done) const;
};


// ---- the missiles in the game (nobody but a helicopter has any)

// vehicles.json's; NULL: it has none
HelicopterRockets const* HelicopterRocketsOf(SOLDIERTYPE const&);
// the launcher, in whichever hand; NULL: it has none
OBJECTTYPE const* HelicopterRocketLauncher(SOLDIERTYPE const&);
// how many are left on the wings
UINT8 HelicopterRocketsLeft(SOLDIERTYPE const&);
// it would fire them now: the launcher is in the main hand
bool HelicopterRocketsReady(SOLDIERTYPE const&);
// this item is its launcher
bool IsHelicopterRocketLauncher(SOLDIERTYPE const&, UINT16 item);
// the missile for a launcher; NOTHING: there is none
UINT16 HelicopterMissileItem(UINT16 launcher);
// They are hung on the ground with the engines off. False for a helicopter that isn't
// parked; explain: and says so.
bool HelicopterMayTakeRockets(SOLDIERTYPE const&, bool explain);

// A shot: the flash, the smoke and a light at night where the missile left; left: how
// many there were before it
void StartHelicopterLaunch(SOLDIERTYPE const&, UINT8 left);
// The tile behind that missile where its blast hurts; NOWHERE for one in the air
GridNo HelicopterLaunchBlastTile(SOLDIERTYPE const&, UINT8 left);
// The flash's place in time (ms) and its rail; -1: it doesn't burn
INT32 HelicopterLaunchTime(SOLDIERTYPE const&, UINT8& rail);
// Its smoke comes a little later: each tactical pass
void UpdateHelicopterLaunches();

// The missile's bullet (BULLET_FLAG_HELICOPTER_MISSILE) leaves: x, y (world cells) and
// z (height units) its flight's start, cells the distance to its target. Before its
// launcher is one missile lighter.
void StartHelicopterRocket(BULLET const&, SOLDIERTYPE const&, double x, double y, double z, double cells);
// each update of the bullets: as far as its clock says
void MoveHelicopterRocket(BULLET&);
// the bullet is over
void EndHelicopterRocket(BULLET const&);
// the tile each one that flies is drawn on, and its height above it in pixels
void ForEachHelicopterRocket(std::function<void(GridNo, INT32)> const&);
// A new world: none of them flies, nothing burns
void ResetHelicopterRockets();
// Its pictures are read when the helicopter is first drawn, not at its first shot
void LoadHelicopterRocketPictures(HelicopterRockets const&);
