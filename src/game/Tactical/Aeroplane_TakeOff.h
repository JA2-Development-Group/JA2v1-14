#pragma once
// An aeroplane takes off (docs/su-24m-fencer-pipeline-plan.md, section 6): from its place on a
// runway its wings spread, the afterburners light, it runs, lifts its nose, climbs, folds its
// wheels and leaves over the map's edge. All that while the player only watches. Its course is a
// function of the time alone; its pictures are films loaded only for it (TakeOffFilm).

#include "Airfields.h"
#include "JA2Types.h"
#include "Types.h"

#include <string_theory/string>

#include <vector>

struct AeroplaneLook;
struct SOLDIERTYPE;


// the films' steps
constexpr UINT16 TAKE_OFF_SWEEP_STEPS = 117; // the wings from 45 to 16 degrees
constexpr UINT16 TAKE_OFF_NOSE_STEPS  = 49;  // the nose from 0 to 12 degrees
constexpr UINT16 TAKE_OFF_GEAR_STEPS  = 61;  // the wheels fold
constexpr UINT16 TAKE_OFF_FLAME_STEPS = 16;  // the afterburners light, or burn once around
constexpr UINT16 TAKE_OFF_WHEEL_STEPS = 16;  // a turn of the main wheels

// What one sees at one moment
struct AeroplaneTakeOffMoment
{
	enum class Film  : UINT8 { SWEEP, NOSE, GEAR };
	enum class Flame : UINT8 { IDLE, IGNITES, BURNS, NOSE, CLIMBS,
		IDLE_NOSE, IDLE_CLIMB }; // of the landing (Aeroplane_Landing.h): the small flame with the nose up
	Film   film;
	UINT16 step;
	Flame  flame;
	UINT16 flame_step;
	double way;    // tiles from where it stood
	double height; // of its wheels above the ground, pixels
	bool   shakes; // the brakes hold it against its afterburners
	bool   rolls;  // its wheels are on the ground and turn
};

struct AeroplaneTakeOffCourse
{
	double run;   // tiles till the main wheels leave the ground
	double speed; // then, tiles a second

	double LiftOff()    const; // seconds from the beginning
	double NoseBegins() const;
	double NoseWay()    const; // the way till then
	AeroplaneTakeOffMoment At(double seconds) const;
};

// The place of the main wheels on their turn, 0-1, after so much of the way to where the nose
// begins to come up: from where they stood they turn whole numbers of times till there, for the
// next film begins with them at 0
double TakeOffWheelTurn(double stood_at, double tiles, double nose_way, double tiles_a_turn);

// The run on a runway with so many tiles free before the main wheels; 0: too short
double AeroplaneRunLength(AeroplaneLook const&, INT32 free_tiles);

// Which way along the map's axes it points, to one step of 11 degrees: 0 north, 8 east, 16 south, 24 west; -1: along none
INT32 AeroplaneAxis(UINT8 hires_direction);

// Why it can't take off where it stands (after WhyAeroplaneCantTakeOff()); empty: it can, run and
// axis say how
ST::string WhyNoTakeOffFromHere(SOLDIERTYPE const&, double& run, INT32& axis);

// Where it stands after a landing in the loaded map and which way its hull points: on a runway, with
// the longest run before it it could take off for again; else anywhere it has room
GridNo AeroplanePlaceOnRunway(SOLDIERTYPE const&, UINT8& hull);

// It begins; the rest is up to HandleAeroplaneTakeOff(), each frame of the tactical screen
void BeginAeroplaneTakeOff(SOLDIERTYPE&, double run, INT32 axis);
void HandleAeroplaneTakeOff();
bool IsAeroplaneTakingOffNow(); // till the question afterwards has been put

// One takes off, from the beginning till it has left the sector, or lands till it stands
bool AeroplaneOnRunwayGoesOn();
bool AeroplaneIsOnRunwayFilm(SOLDIERTYPE const&);
// what is to be seen of it now; NULL: it does neither, or stands there as before
AeroplaneTakeOffMoment const* AeroplaneRunwayView(SOLDIERTYPE const&);
UINT16 AeroplaneRunwayWheelStep();


// ---- shared with the landing

struct AeroplaneHeading { INT32 x, y; };
AeroplaneHeading AeroplaneHeadingOf(INT32 axis); // tiles, of one of its four axes
AeroplaneLook const& AeroplaneLookOf(SOLDIERTYPE const&);
// how many tiles its main wheels stand behind its middle
INT32 AeroplaneWheelsBehind(SOLDIERTYPE const&);
// Why it can't run over the lane before that place for so many tiles; empty: it can
ST::string WhyLaneIsBlocked(SOLDIERTYPE const&, GridNo place, INT32 axis, double run);
// Why it can't take off standing there and pointing along that axis; empty: it can, run says how
ST::string WhyNoRunFrom(SOLDIERTYPE const&, ST::string const& field, GridNo, INT32 axis, double& run);
std::vector<Runway> AeroplaneRunways(AeroplaneLook const&); // of the loaded map, each once
// It and its height at that place, world cells; beyond the map's edge its tile stays the last one there
void PutAeroplaneAt(SOLDIERTYPE&, INT32 x, INT32 y, double height);
// The light everybody of the player's has at night goes along with it
void MoveAeroplaneLight(SOLDIERTYPE&);
void SetAeroplaneCamera(INT32 x, INT32 y); // whole cells; nothing else moves it from then on
// the time and the orders
void LockGameForAeroplane();
void UnlockGameAfterAeroplane();
