#include "Map_File.h"
#include "Debug.h"
#include "SGPFile.h"

#include <iterator>
#include <stdexcept>


bool                WideMapFile::active_  = false;
MovedMapFile const* MovedMapFile::active_ = nullptr;


MapFileHeader ReadMapFileHeader(HWFILE const f)
{
	MapFileHeader h{};
	f->read(&h.major, sizeof(h.major));
	// major version 4 probably started in minor version 15 since
	// this value is needed to detect the change in the object layer
	if (h.major >= 4.00) f->read(&h.minor, sizeof(h.minor));

	if ((h.major > 6.00 && !h.IsWide()) || h.minor > 26)
	{
		throw std::runtime_error("newer versions are not supported");
	}
	if (!h.IsWide()) return h;

	BYTE data[24];
	f->read(data, sizeof(data));
	DataReader d{data};
	INT32 const cols = d.read<INT32>();
	INT32 const rows = d.read<INT32>();
	EXTR_I32(d, h.size.width)
	EXTR_I32(d, h.size.height)
	EXTR_I32(d, h.size.offset_col)
	EXTR_I32(d, h.size.offset_row)
	Assert(d.getConsumed() == std::size(data));

	if (!h.size.IsValid() || cols != h.size.Side() || rows != cols)
	{
		throw std::runtime_error("the map has an impossible size");
	}
	return h;
}


MapFileHeader WriteMapFileHeader(HWFILE const f, FLOAT const classic_major, UINT8 const minor, bool const wide)
{
	MapFileHeader const h{ g_world_size.map.IsClassic() && !wide ? classic_major : WIDE_MAP_VERSION, minor, g_world_size.map };
	f->write(&h.major, sizeof(h.major));
	if (h.major >= 4.00) f->write(&h.minor, sizeof(h.minor));
	if (!h.IsWide()) return h;

	BYTE data[24];
	DataWriter d{data};
	d.write<INT32>(g_world_size.cols);
	d.write<INT32>(g_world_size.rows);
	INJ_I32(d, h.size.width)
	INJ_I32(d, h.size.height)
	INJ_I32(d, h.size.offset_col)
	INJ_I32(d, h.size.offset_row)
	Assert(d.getConsumed() == std::size(data));
	f->write(data, sizeof(data));
	return h;
}
