#ifndef MAP_FILE_H
#define MAP_FILE_H

#include "JA2Types.h"
#include "LoadSaveData.h"
#include "World_Size.h"

// The map files (docs/variable-map-size-plan.md, section 4): a classic map keeps the
// classic format, major version 5 or 6, with grid numbers of two bytes. A map of another
// size has major version 7: its size follows the version, and grid numbers take four.

/* "No tile" in the map files */
constexpr INT32 MAP_FILE_NOWHERE      = CLASSIC_WORLD_SIDE * CLASSIC_WORLD_SIDE + 1;
constexpr INT32 WIDE_MAP_FILE_NOWHERE = INT32_MAX;

inline INT32 GridNoFromMapFile(INT32 const g)
{
	return g == MAP_FILE_NOWHERE ? NOWHERE : g;
}

template<typename T>
inline T GridNoToMapFile(INT32 const g)
{
	return static_cast<T>(g == NOWHERE ? MAP_FILE_NOWHERE : g);
}


/* While one of these lives, the records of a map file are read and written with the grid
 * numbers of a version 7 map (wide) or of a classic one */
class WideMapFile
{
	public:
		explicit WideMapFile(bool const wide) : before_(active_) { active_ = wide; }
		~WideMapFile() { active_ = before_; }
		WideMapFile(WideMapFile const&)             = delete;
		WideMapFile& operator =(WideMapFile const&) = delete;

		static bool IsActive() { return active_; }

	private:
		bool const  before_;
		static bool active_;
};


/* While one of these lives, the grid numbers read from a map file are those of the same
 * places on a map of another size (EnlargeWorld()) */
class MovedMapFile
{
	public:
		MovedMapFile(MapSize const& from, MapSize const& to) : from_(from), to_(to) { active_ = this; }
		~MovedMapFile() { active_ = nullptr; }
		MovedMapFile(MovedMapFile const&)             = delete;
		MovedMapFile& operator =(MovedMapFile const&) = delete;

		// Numbers that are no tile stay; 0 stands for none in some records
		static INT32 Move(INT32 const g)
		{
			if (!active_ || g <= 0) return g;
			INT32 const moved = SameTileOnOtherMap(g, active_->from_, active_->to_);
			return moved != NOWHERE ? moved : g;
		}

		// How much further the classic part begins
		static INT32 Cols() { return active_ ? active_->to_.offset_col - active_->from_.offset_col : 0; }
		static INT32 Rows() { return active_ ? active_->to_.offset_row - active_->from_.offset_row : 0; }

	private:
		MapSize const              from_;
		MapSize const              to_;
		static MovedMapFile const* active_;
};


// Bytes of a record with that many grid numbers, `classic` with those of two bytes
inline size_t MapFileRecordSize(size_t const classic, size_t const n_grid_nos)
{
	return classic + (WideMapFile::IsActive() ? n_grid_nos * 2 : 0);
}

// T: the type the grid number has in the classic files, INT16 or UINT16
template<typename T>
inline INT32 ReadMapFileFixedGridNo(DataReader& d) // the number as it is in the file
{
	if (!WideMapFile::IsActive()) return GridNoFromMapFile(d.read<T>());
	INT32 const g = d.read<INT32>();
	return g == WIDE_MAP_FILE_NOWHERE ? NOWHERE : g;
}

template<typename T>
inline INT32 ReadMapFileGridNo(DataReader& d)
{
	return MovedMapFile::Move(ReadMapFileFixedGridNo<T>(d));
}

template<typename T>
inline void WriteMapFileGridNo(DataWriter& d, INT32 const g)
{
	if (!WideMapFile::IsActive()) d.write<T>(GridNoToMapFile<T>(g));
	else                          d.write<INT32>(g == NOWHERE ? WIDE_MAP_FILE_NOWHERE : g);
}


constexpr FLOAT WIDE_MAP_VERSION = 7.00;

struct MapFileHeader
{
	FLOAT   major;
	UINT8   minor; // 0 in the oldest versions
	MapSize size;

	bool IsWide() const { return major == WIDE_MAP_VERSION; }
};

/** Reads the start of a map file, up to its flags. std::runtime_error: a newer version
 * or an impossible size */
MapFileHeader ReadMapFileHeader(HWFILE);

/** Writes the start of a map file for the loaded map: the classic version if that map has
 * the classic size. wide: version 7 anyway, for numbers that need four bytes */
MapFileHeader WriteMapFileHeader(HWFILE, FLOAT classic_major, UINT8 minor, bool wide = false);

#endif
