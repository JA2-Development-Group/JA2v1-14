#ifndef MAP_GRID_H
#define MAP_GRID_H

#include "JA2Types.h"
#include "World_Size.h"

// The fixed tile numbers of the code and the data (docs/variable-map-size-plan.md, section 5).
//
// A quest, a meanwhile, an exit grid or an NPC's record names a tile by a number, and a
// number means another tile once the sector's map has been enlarged. So these numbers stay
// those of the classic 160 x 160 map, which lies somewhere in the enlarged one (the offset
// in the file of the map), and every one of them goes through MapGrid() before it is used
// as a tile. On a classic map MapGrid() changes nothing.
//
// A tile of the new land has no such number. Its fixed number is NEW_LAND_GRID + its place
// relative to the classic part, so that it too stays right when the map is enlarged again.
// The editor shows it on the Options tab.

constexpr INT32 NEW_LAND_GRID = 300000;

/** The tile of a map of this size that a fixed number stands for. Numbers that are no
 * tile (-1, NOWHERE) stay as they are; NOWHERE for new land that this map doesn't have. */
GridNo MapGrid(MapSize const&, GridNo fixed);

/** The fixed number that stands for a tile of a map of this size, the inverse of MapGrid() */
GridNo FixedGrid(MapSize const&, GridNo tile);

/** The same for the map of a sector; it need not be loaded, but the start of its file is
 * read every time. For the loaded map use the ones without a sector. */
GridNo MapGrid(SGPSector const&, GridNo fixed);
GridNo FixedGrid(SGPSector const&, GridNo tile);

/** The same for the loaded map, also if that is the map of a meanwhile */
inline GridNo MapGrid(GridNo const fixed) { return MapGrid(g_world_size.map, fixed); }
inline GridNo FixedGrid(GridNo const tile) { return FixedGrid(g_world_size.map, tile); }

#endif
