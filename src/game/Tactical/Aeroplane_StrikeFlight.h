#pragma once
// The flight of an aeroplane's air strike over the loaded map (docs/su-24m-fencer-pipeline-plan.md,
// sections 8 and 11j): from one side of the screen to the other, its weapon on the way to the target,
// the smoke behind that. The course is a function of the time alone. Its pictures are loaded for the
// strike only. Aeroplane_Strike.cc says when; RenderWorld.cc draws it. Nothing here knows any one type.

#include "JA2Types.h"
#include "Types.h"

#include <vector>

class SGPVObject;
struct SOLDIERTYPE;


constexpr UINT16 STRIKE_STEPS         = 121; // of the aeroplane's films a direction; the first: it comes
constexpr double STRIKE_STEPS_SECOND  = 60;  // the others from the release on
constexpr UINT16 STRIKE_DIVE_STEPS    = 61;  // of a weapon's pictures: degrees below the horizon
constexpr UINT16 STRIKE_FLAME_PHASES  = 6;   // of its motor

// In screen pixels along the flight and above the ground, from the target; in seconds from the moment
// the aeroplane's middle is above it
struct AeroplaneStrikeCourse
{
	double speed;          // of the aeroplane, pixels a second
	double height;         // it flies so high
	double weapon_ahead;   // where the weapon hangs: so far before the aeroplane's middle ...
	double weapon_height;  // ... and so high above the ground
	double fall;           // seconds from its release till it hits
	double release;        // it is released so long before; 0: a bomb, it keeps the aeroplane's speed
	double motor;          // its motor lights so long after the release; negative: it has none

	double Release()                const;
	double Hit()                    const { return Release() + fall; }
	double Aeroplane(double t)      const { return speed * t; }
	UINT16 AeroplaneStep(double t)  const; // of its films
	struct Weapon { double along, height, dive; }; // dive: degrees below the horizon
	Weapon WeaponAt(double t)       const;
};

// What is to be seen of it now, in the order it is drawn
struct AeroplaneStrikeScene
{
	enum class Kind : UINT8 { AEROPLANE_SHADOW, WEAPON_SHADOW, SMOKE, PAINTED, SHINES };
	struct Sprite
	{
		SGPVObject* vo;
		UINT16      frame;
		Kind        kind;
		double      x, y;   // pixels on the ground from the target's
		double      height; // pixels above that
	};
	std::vector<Sprite> sprites;
	GridNo              target;
	SOLDIERTYPE const*  aeroplane;
};

// One more of the pictures for a strike with a weapon of this rack. False: they are all there
bool LoadAeroplaneStrikePictures(SOLDIERTYPE const&, size_t rack);
void FreeAeroplaneStrikePictures();

// Where the target lies on the whole map, not in the view: tiles right of its middle, negative: left
int StrikeTargetFromMiddle(GridNo target);

// It begins, from the edge of the map farther from the target; the weapon, the left (0) or the right (1) of its rack, is no longer the aeroplane's.
// weapons_left: AeroplaneWeaponsShown()
void BeginAeroplaneStrikeFlight(SOLDIERTYPE const&, size_t rack, size_t weapon, UINT8 weapons_left, GridNo target);
// each frame, with the seconds since the last one
void UpdateAeroplaneStrikeFlight(double seconds);
void EndAeroplaneStrikeFlight();
bool AeroplaneStrikeWeaponHits();  // it has reached the target
bool AeroplaneStrikeFlightIsOver(); // nothing of it is on the screen any more
bool AeroplaneStrikeMovesCamera(); // to the target; it goes by cells then, not by tiles

// NULL: nothing flies
AeroplaneStrikeScene const* AeroplaneStrikeSceneNow();
