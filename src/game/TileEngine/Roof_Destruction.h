#ifndef ROOF_DESTRUCTION_H
#define ROOF_DESTRUCTION_H

#include "JA2Types.h"
#include "Types.h"

#include <vector>

// Explosions destroy roofs (docs/roof-destruction-plan.md), whatever caused them: flat ones
// by the tile, slanted ones and those of the hangars by the piece of four tiles.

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
// The piece of a slanted roof over the tile loses hit points, as any structure of several
// tiles once for each of them that is hit.
void BlastHitsRoof(GridNo, INT32 damage, UINT32 dist, UINT32 reach);

// The remembered roofs go, with all that was on them. To be called when the explosion has
// hurt whom it hurts, before the movement costs are made again (it marks the tiles).
// Those who stood on them fall and get hurt, those under them are hit by the rubble.
// Returns true if anything has changed.
bool RemoveBrokenRoofs();
// ... and after the movement costs: where the AI can climb now. Whoever is on the way to a
// roof that is gone chooses again.
void UpdateClimbingAfterRoofs();

// Life lost by a fall with the roof (decision D4) ...
INT16 RoofFallDamage(UINT32 roll);
UINT32 const ROOF_FALL_ROLLS = 16;
// ... and by the rubble of a roof (D5).
//   helmet  protection of the helmet, in percent of the best one
INT16 RoofRubbleDamage(UINT32 roll, INT32 helmet);
UINT32 const ROOF_RUBBLE_ROLLS = 11;

// Whoever is left on the roof level without a roof comes down to the ground. People who
// are climbing or falling just then come down later, in UpdateRoofFalls().
void UpdateRoofFalls();

// Roofs without support fall (section 4, step 2 of the plan). A tile is held by a standing
// wall or door of full height at one of its sides, or through other roof tiles by such a
// one farther away.

// Steps through roof tiles to the nearest support, by tile.
UINT16 const NO_ROOF_THERE    = 0xFFFF;
UINT16 const ROOF_UNSUPPORTED = 0xFFFE;
std::vector<UINT16> RoofSupportDistances(std::vector<bool> const& roof, std::vector<bool> const& support, INT32 columns);

// The tiles that fall: those that are now farther from a support than both the reach and
// their distance before, and what is left of the edge with fewer than two neighbours and
// no wall of its own (not with the pieces of slanted roofs, which are nothing but edge).
// A hall or a shed that was so from the beginning stays.
std::vector<INT32> UnsupportedRoofs(std::vector<UINT16> const& before, std::vector<bool> roof, std::vector<bool> const& support, INT32 columns, UINT16 reach, bool edges_fall = true);

// Before a blast does anything to the structures (its owner answers for the harm done by
// the falling roofs) ...
void RememberRoofSupport(SOLDIERTYPE* owner);
// ... and after it: what has lost its support falls about half a second later.
void ScheduleRoofCollapse();
// Each tactical update: lets it fall when it is time.
void UpdateRoofCollapse();
// The sector is about to be saved: at once, without dust and sound.
void FinishRoofCollapse();
// The sector goes.
void ResetRoofCollapse();

// For the map's file of changes: the roof's picture without the things on it.
void RemoveRoofTile(GridNo, UINT16 tile_index);
void AddRoofTile(GridNo, UINT16 tile_index);
void RemoveOnRoofTile(GridNo, UINT16 tile_index);

#endif
