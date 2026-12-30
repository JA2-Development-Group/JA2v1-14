#ifndef ROOF_DESTRUCTION_H
#define ROOF_DESTRUCTION_H

#include "JA2Types.h"
#include "Types.h"

// Explosions destroy flat roofs (docs/roof-destruction-plan.md), whatever caused them.

// The sides of a roof tile that end in the air, where its picture has a raised rim.
enum RoofSide : UINT8
{
	ROOF_SIDE_TOP    = 0x1, // north
	ROOF_SIDE_BOTTOM = 0x2, // south
	ROOF_SIDE_LEFT   = 0x4, // west
	ROOF_SIDE_RIGHT  = 0x8, // east
};

// The rims of a flat roof's picture (sub-index 1-11, others: none) ...
UINT8 RoofRims(UINT16 sub_index);
// ... and the picture for the rims; there are none for more than two sides or for two
// opposite ones, there the top and the left side go first, as in the editor.
// Without rims: 0, any picture of the roof's middle.
UINT16 RoofPictureForRims(UINT8 rims);

// Is a flat roof destroyed by this damage to structures?
//   dist   tiles from the middle of the explosion
//   reach  the last distance at which the explosion damages structures; there half of
//          the tiles survive, so that the hole is no drawn circle
//   roll   0-99
bool BlastBreaksFlatRoof(INT32 damage, UINT32 strength, UINT32 dist, UINT32 reach, UINT32 roll);

// An explosion does this damage to structures on the tile: remembers the roof if it breaks.
void BlastHitsRoof(GridNo, INT32 damage, UINT32 dist, UINT32 reach);

// The remembered roofs go, with all that was on them. To be called when the explosion has
// hurt whom it hurts, before the movement costs are made again (it marks the tiles).
// Returns true if anything has changed.
bool RemoveBrokenRoofs();

// Whoever is left on the roof level without a roof comes down to the ground. People who
// are climbing or falling just then come down later, in UpdateRoofFalls().
void UpdateRoofFalls();

// For the map's file of changes: the roof's picture without the things on it.
void RemoveRoofTile(GridNo, UINT16 tile_index);
void AddRoofTile(GridNo, UINT16 tile_index);
void RemoveOnRoofTile(GridNo, UINT16 tile_index);

#endif
