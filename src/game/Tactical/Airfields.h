#pragma once
// Runways (docs/su-24m-fencer-pipeline-plan.md, section 5): the sectors with an airfield stand in
// airfields.json, their runways are found in the loaded map as straight strips of road tiles.

#include "Types.h"

#include <functional>
#include <optional>


// A straight strip of road along one of the map's axes, all its tiles included
struct Runway
{
	bool  along_x; // from the map's west to its east; else from its north to its south
	INT32 from;    // its first and its last tile along it ...
	INT32 to;
	INT32 side_from; // ... and across it
	INT32 side_to;

	INT32 Length() const { return to - from + 1; }
	INT32 Width()  const { return side_to - side_from + 1; }
};

using RoadMap = std::function<bool(INT32 x, INT32 y)>; // a tile of road; false off the map

// The longest strip at least that wide that holds the tile and "half" tiles on both sides of it
// across the strip; none when it is shorter than least_length
std::optional<Runway> FindRunway(RoadMap const&, INT32 x, INT32 y, bool along_x, INT32 half,
	INT32 least_length, INT32 least_width);

// a tile of road in the loaded map: asphalt or, as in Estoni, "dirt road"
bool IsRunwaySurface(INT32 x, INT32 y);
// Whether the loaded map has a runway anywhere
bool MapHasRunway(INT32 least_length, INT32 least_width);
