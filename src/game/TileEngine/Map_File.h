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


// Bytes of a record with that many grid numbers, `classic` with those of two bytes
inline size_t MapFileRecordSize(size_t const classic, size_t const n_grid_nos)
{
	return classic + (WideMapFile::IsActive() ? n_grid_nos * 2 : 0);
}

// T: the type the grid number has in the classic files, INT16 or UINT16
template<typename T>
inline INT32 ReadMapFileGridNo(DataReader& d)
{
	if (!WideMapFile::IsActive()) return GridNoFromMapFile(d.read<T>());
	INT32 const g = d.read<INT32>();
	return g == WIDE_MAP_FILE_NOWHERE ? NOWHERE : g;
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
 * the classic size */
MapFileHeader WriteMapFileHeader(HWFILE, FLOAT classic_major, UINT8 minor);

#endif
