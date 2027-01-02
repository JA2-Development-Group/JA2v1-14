#pragma once
// An aeroplane lands (docs/su-24m-fencer-pipeline-plan.md, section 11k): it comes down over the map's
// edge along a runway with its wings spread, lowers its wheels, touches down, lets its nose down,
// rolls out, folds its wings and turns round at the runway's end, so that the whole of it lies before
// it for the next take-off. Seen when the player is in its sector, or gets there soon after it has
// come; else it stands there at once. The pictures are the films of the take-off, backwards.

#include "Aeroplane_TakeOff.h"
#include "JA2Types.h"
#include "Types.h"


struct AeroplaneLandingCourse
{
	double run;   // tiles from the touch-down till it stands
	double speed; // at the touch-down, tiles a second

	double Touches() const; // seconds from the beginning
	double NoseIsDown() const;
	double Stands() const;  // it rolls no more
	double Ends() const;    // its wings are back
	double WayAtNoseDown() const;
	// (its way: tiles from the touch-down, negative before)
	AeroplaneTakeOffMoment At(double seconds) const;
};

// The place of the main wheels on their turn, 0-1: from the end of the nose's film, where they are
// at 0, they turn whole numbers of times till it stands
double LandingWheelTurn(double tiles_since, double tiles_in_all, double tiles_a_turn);

// It has come to land in its sector (Aeroplane_Travel.cc)
void AeroplaneHasLandedIn(SOLDIERTYPE const&);
// All of it forgotten: another game, or a loaded one
void ResetAeroplaneLanding();
// each frame of the tactical screen
void HandleAeroplaneLanding();

bool AeroplaneLandingGoesOn(); // or is about to begin
bool AeroplaneIsLanding(SOLDIERTYPE const&);
bool AeroplaneIsNotThereYet(SOLDIERTYPE const&); // to be landing, not drawn till it does
// what is to be seen of it now; NULL: it doesn't land, or stands as on any other day
AeroplaneTakeOffMoment const* AeroplaneLandingView(SOLDIERTYPE const&);
UINT16 AeroplaneLandingWheelStep();
