#ifndef WORLD_SIZE_H
#define WORLD_SIZE_H

#include "Types.h"

#include <vector>

// The size of the loaded map (docs/variable-map-size-plan.md): a value, not a constant.
// The grid stays square; a classic map has 160 x 160 tiles.

constexpr INT32 CLASSIC_WORLD_SIDE = 160;
constexpr INT32 MAX_WORLD_SIDE     = 480;

struct WorldSize
{
	INT32 cols; // tiles of a row
	INT32 rows;
	INT32 max;  // tiles of the map
};

// Read it with WORLD_COLS, WORLD_ROWS and WORLD_MAX, change it with SetWorldSize() only.
extern WorldSize g_world_size;

// "No tile", the same number whatever the size of the map: past the last tile of the
// biggest one.
constexpr INT32 NOWHERE = MAX_WORLD_SIDE * MAX_WORLD_SIDE + 1;

inline bool IsOnTheMap(INT32 const grid_no) { return 0 <= grid_no && grid_no < g_world_size.max; }

/** Makes the map a square of `side` tiles, a multiple of 4 from CLASSIC_WORLD_SIDE to
 * MAX_WORLD_SIDE (otherwise std::logic_error). A new size empties every TileArray, so
 * the world has to be trashed before; the size the map already has changes nothing. */
void SetWorldSize(INT32 side);


/* A step between tiles written for the classic map (dy * 160 + dx, |dx| < 80), as in the
 * tables of the doors and the roads: the same step on the loaded map. */
inline INT32 GridStepFromClassic(INT32 const step)
{
	INT32 const half = CLASSIC_WORLD_SIDE / 2;
	INT32 const dy   = (step + (step < 0 ? -half : half)) / CLASSIC_WORLD_SIDE;
	return dy * g_world_size.cols + (step - dy * CLASSIC_WORLD_SIDE);
}


/* "No tile" in the map files, where a grid number of a classic map takes two bytes */
constexpr INT32 MAP_FILE_NOWHERE = CLASSIC_WORLD_SIDE * CLASSIC_WORLD_SIDE + 1;

inline INT32 GridNoFromMapFile(INT32 const g)
{
	return g == MAP_FILE_NOWHERE ? NOWHERE : g;
}

template<typename T>
inline T GridNoToMapFile(INT32 const g)
{
	return static_cast<T>(g == NOWHERE ? MAP_FILE_NOWHERE : g);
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
		friend void SetWorldSize(INT32);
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
