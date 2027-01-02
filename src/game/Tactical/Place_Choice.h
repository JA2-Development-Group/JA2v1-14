#pragma once
// The player picks a place on the loaded map with the mouse: where a helicopter's soldiers go
// down (Map_Screen_Helicopter.cc), what an aeroplane strikes (Aeroplane_Strike.cc). The game is
// paused; scrolling, zoom, the radar map and the level switch (TAB) work as usual, the panels
// too. The tiles around the mouse that count are marked in the LOS display's green.

#include "JA2Types.h"
#include "Types.h"

#include <functional>
#include <utility>
#include <vector>


struct PlaceChoice
{
	// the tiles to mark around the one under the mouse, each on the ground or on its roof, at this
	// level of the interface; none: no place there
	std::function<std::vector<std::pair<GridNo, INT8>>(GridNo, INT8 level)> area;
	// a click on it (the choice still goes on)
	std::function<void(GridNo, INT8 level)>                                 chosen;
	bool hides_people = false; // nobody is drawn meanwhile
};

void BeginPlaceChoice(PlaceChoice);
// (does nothing without one; world_gone: the map with its marks is no longer there)
void EndPlaceChoice(bool world_gone);
bool IsPlaceChoiceGoingOn();
bool PlaceChoiceHidesPeople();
// each frame of the tactical screen while it goes on
void UpdatePlaceChoice();
