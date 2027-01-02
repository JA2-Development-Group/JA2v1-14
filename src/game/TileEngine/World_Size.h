#ifndef WORLD_SIZE_H
#define WORLD_SIZE_H

#include "Types.h"

#include <vector>

// The size of the loaded map (docs/variable-map-size-plan.md): a value, not a constant.
// The grid stays square; a classic map has 160 x 160 tiles.

constexpr INT32 CLASSIC_WORLD_SIDE = 160;
constexpr INT32 MAX_WORLD_SIDE     = 480;

/* The size of a map as it is chosen: its visible part in percent of the classic one,
 * freely in width and height, and where the classic part lies in the grid.
 * The visible part is a rectangle on the screen, so it needs a square grid of
 * 160 * (width + height) / 200 tiles a side. */
struct MapSize
{
	INT32 width      = 100; // percent
	INT32 height     = 100;
	INT32 offset_col = 0;   // tile (0, 0) of the classic map in this one
	INT32 offset_row = 0;

	constexpr INT32 Side() const { return CLASSIC_WORLD_SIDE * (width + height) / 200; }
	constexpr bool  IsClassic() const { return width == 100 && height == 100; }
	bool            IsValid() const;

	bool operator ==(MapSize const& o) const
	{
		return width == o.width && height == o.height && offset_col == o.offset_col && offset_row == o.offset_row;
	}
};

constexpr INT32 MIN_MAP_PERCENT  = 100;
constexpr INT32 MAX_MAP_PERCENT  = 300;
constexpr INT32 MAP_PERCENT_STEP = 5; // so the side of the grid is a multiple of 4

// A new map of that size, its classic part in the middle
MapSize CentredMapSize(INT32 width, INT32 height);


/* The part of a map that can be seen, in the renderer's pixels: x is 2 * (cell x - cell y),
 * y is cell x + cell y + 25. */
struct MapLimits
{
	INT32 left;
	INT32 right;
	INT32 top;
	INT32 bottom;

	constexpr INT32 Width()  const { return right - left; }
	constexpr INT32 Height() const { return bottom - top; }
};

/** basement: of a map with the scroll restriction of the basements */
MapLimits LimitsOfMap(MapSize const&, bool basement);

/** As GetAbsoluteScreenXYFromMapPos(), on a map that need not be loaded */
void PlaceOnVisiblePart(MapSize const&, bool basement, INT32 grid_no, INT32& x, INT32& y);

/** As GridNoOnVisibleWorldTile(), on a map that need not be loaded */
bool IsOnVisiblePart(MapSize const&, bool basement, INT32 grid_no);

/** That map with more land, in percent of the classic size on every side: 10 at the left
 * moves everything 10 % of a classic screen width to the right. A size over
 * MAX_MAP_PERCENT comes out as not valid. */
MapSize EnlargedMapSize(MapSize const&, INT32 top, INT32 right, INT32 bottom, INT32 left);

/** The tile of another map at the same place of the classic part */
INT32 SameTileOnOtherMap(INT32 grid_no, MapSize const& from, MapSize const& to);


/* Where a map lies in a window for a classic map (a minimap, the overhead map): the whole of
 * it in its true proportions, in the middle, with bands at the sides or above and below. */
struct MapInWindow
{
	double x;
	double y;
	double w;
	double h;
};

MapInWindow FitMapInWindow(MapSize const&, double window_w, double window_h);


struct WorldSize
{
	INT32   cols; // tiles of a row
	INT32   rows;
	INT32   max;  // tiles of the map
	MapSize map;
};

// Read it with WORLD_COLS, WORLD_ROWS and WORLD_MAX, change it with SetWorldSize() only.
extern WorldSize g_world_size;

// "No tile", the same number whatever the size of the map: past the last tile of the
// biggest one.
constexpr INT32 NOWHERE = MAX_WORLD_SIDE * MAX_WORLD_SIDE + 1;

inline bool IsOnTheMap(INT32 const grid_no) { return 0 <= grid_no && grid_no < g_world_size.max; }

/** Gives the world the size of a map (std::logic_error: not a valid one). Another side
 * of the grid empties every TileArray, so the world has to be trashed before; the same
 * side keeps them. */
void SetWorldSize(MapSize const&);
inline void SetWorldSize(INT32 const width, INT32 const height) { SetWorldSize(CentredMapSize(width, height)); }


/* A step between tiles written for the classic map (dy * 160 + dx, |dx| < 80), as in the
 * tables of the doors and the roads: the same step on the loaded map. */
inline INT32 GridStepFromClassic(INT32 const step)
{
	INT32 const half = CLASSIC_WORLD_SIDE / 2;
	INT32 const dy   = (step + (step < 0 ? -half : half)) / CLASSIC_WORLD_SIDE;
	return dy * g_world_size.cols + (step - dy * CLASSIC_WORLD_SIDE);
}


class TileArrayBase
{
	public:
		TileArrayBase(TileArrayBase const&)            = delete;
		TileArrayBase& operator =(TileArrayBase const&) = delete;

	protected:
		TileArrayBase();
		virtual ~TileArrayBase();

	private:
		friend void SetWorldSize(MapSize const&);
		virtual void Allocate(INT32 n) = 0;
		TileArrayBase* next_;
};


/** A value for every tile of the loaded map; SetWorldSize() allocates it anew.
 * A grid number outside the map (NOWHERE, -1, a step over the edge) gives a spare
 * element, reset to the outside value every time: nothing else is read or written. */
template<typename T>
class TileArray final : public TileArrayBase
{
	public:
		explicit TileArray(T const& outside = T{}) :
			outside_(outside),
			spare_(outside)
		{
			Allocate(g_world_size.max);
		}

		T& operator [](INT32 const grid_no)
		{
			if (static_cast<UINT32>(grid_no) < static_cast<UINT32>(size_)) return data_[grid_no];
			spare_ = outside_;
			return spare_;
		}

		INT32 size() const { return size_; }
		T* data()  { return data_; }
		T* begin() { return data_; }
		T* end()   { return data_ + size_; }

		void fill(T const& v) { for (T& i : *this) i = v; }

	private:
		void Allocate(INT32 const n) override
		{
			std::vector<T>(n).swap(store_);
			data_ = store_.data();
			size_ = n;
		}

		std::vector<T> store_;
		T*             data_ = nullptr;
		INT32          size_ = 0;
		T const        outside_;
		T              spare_;
};

#endif
