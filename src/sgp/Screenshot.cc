#if defined _WIN32
#	ifndef WIN32_LEAN_AND_MEAN
#		define WIN32_LEAN_AND_MEAN
#	endif
#	ifndef NOMINMAX
#		define NOMINMAX
#	endif
#	include <windows.h>
#endif

#include "Screenshot.h"

#include "ContentManager.h"
#include "DirFs.h"
#include "GameInstance.h"
#include "Logger.h"
#include "SGPFile.h"

#include <string_theory/format>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <exception>
#include <utility>

#define SCREENSHOT_DIR "Screenshots"


namespace
{

void Put32(std::vector<uint8_t>& out, uint32_t const v)
{
	for (int shift = 24; shift >= 0; shift -= 8) out.push_back(uint8_t(v >> shift));
}


uint32_t Crc32(uint8_t const* const data, size_t const size)
{
	static std::array<uint32_t, 256> const table = []
	{
		std::array<uint32_t, 256> t{};
		for (uint32_t i = 0; i < 256; ++i)
		{
			uint32_t c = i;
			for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320U ^ (c >> 1) : c >> 1;
			t[i] = c;
		}
		return t;
	}();
	uint32_t crc = 0xFFFFFFFFU;
	for (size_t i = 0; i < size; ++i) crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
	return ~crc;
}


void PutChunk(std::vector<uint8_t>& out, char const* const type, std::vector<uint8_t> const& data)
{
	Put32(out, uint32_t(data.size()));
	size_t const start = out.size();
	out.insert(out.end(), type, type + 4);
	out.insert(out.end(), data.begin(), data.end());
	Put32(out, Crc32(out.data() + start, out.size() - start));
}


// Deflate with the fixed Huffman codes (RFC 1951, 3.2.6)
class Deflater
{
public:
	explicit Deflater(std::vector<uint8_t>& out) : out_(out) {}

	void bits(uint32_t const value, int const count) // lowest bit first
	{
		buffer_ |= uint64_t(value) << used_;
		for (used_ += count; used_ >= 8; used_ -= 8)
		{
			out_.push_back(uint8_t(buffer_));
			buffer_ >>= 8;
		}
	}

	void symbol(unsigned const s) // literal, end of block or length
	{
		if      (s < 144) code(0x30  + s,         8);
		else if (s < 256) code(0x190 + (s - 144), 9);
		else if (s < 280) code(s - 256,           7);
		else              code(0xC0  + (s - 280), 8);
	}

	void match(unsigned const length, unsigned const distance)
	{
		static uint16_t const lengthBase[]  = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
		static uint8_t  const lengthExtra[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
		static uint16_t const distBase[]    = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
		static uint8_t  const distExtra[]   = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

		size_t const l = std::upper_bound(std::begin(lengthBase), std::end(lengthBase), length) - std::begin(lengthBase) - 1;
		symbol(unsigned(257 + l));
		bits(length - lengthBase[l], lengthExtra[l]);
		size_t const d = std::upper_bound(std::begin(distBase), std::end(distBase), distance) - std::begin(distBase) - 1;
		code(unsigned(d), 5);
		bits(distance - distBase[d], distExtra[d]);
	}

	void finish() { if (used_ > 0) bits(0, 8 - used_); }

private:
	void code(unsigned const value, int const length) // highest bit first
	{
		unsigned reversed = 0;
		for (int i = 0; i < length; ++i) reversed |= ((value >> i) & 1) << (length - 1 - i);
		bits(reversed, length);
	}

	std::vector<uint8_t>& out_;
	uint64_t buffer_ = 0;
	int      used_   = 0;
};


std::vector<uint8_t> ZlibCompress(std::vector<uint8_t> const& in)
{
	std::vector<uint8_t> out{ 0x78, 0x01 };
	out.reserve(in.size() / 2);
	Deflater deflate(out);
	deflate.bits(1, 1); // the last block
	deflate.bits(1, 2); // fixed codes

	constexpr int HASH_BITS = 15;
	std::vector<size_t> last(size_t{1} << HASH_BITS, SIZE_MAX); // the last place of each 4 byte hash
	auto const hashAt = [&](size_t const p)
	{
		uint32_t v;
		std::memcpy(&v, &in[p], 4);
		return (v * 2654435761U) >> (32 - HASH_BITS);
	};

	size_t const n = in.size();
	size_t pos = 0;
	while (pos < n)
	{
		size_t length   = 0;
		size_t distance = 0;
		if (pos + 4 <= n)
		{
			size_t&      slot = last[hashAt(pos)];
			size_t const from = slot;
			slot = pos;
			if (from != SIZE_MAX && pos - from <= 32768)
			{
				size_t const limit = std::min<size_t>(258, n - pos);
				while (length < limit && in[from + length] == in[pos + length]) ++length;
				distance = pos - from;
			}
		}
		if (length < 4)
		{
			deflate.symbol(in[pos++]);
			continue;
		}
		deflate.match(unsigned(length), unsigned(distance));
		size_t const end = pos + length;
		for (++pos; pos < end; ++pos)
		{
			if (pos + 4 <= n) last[hashAt(pos)] = pos;
		}
	}
	deflate.symbol(256); // end of block
	deflate.finish();

	uint32_t a = 1;
	uint32_t b = 0;
	for (uint8_t const byte : in)
	{
		a = (a + byte) % 65521;
		b = (b + a) % 65521;
	}
	Put32(out, b << 16 | a);
	return out;
}


// The picture waiting for the clipboard, see UpdateScreenshotClipboard()
using Clock = std::chrono::steady_clock;
std::vector<uint8_t> g_clipboard_rgb;
unsigned             g_clipboard_width;
unsigned             g_clipboard_height;
Clock::time_point    g_clipboard_since;


#if defined _WIN32
bool CopyToClipboard(std::vector<uint8_t> const& rgb, unsigned const width, unsigned const height)
{
	size_t const pitch = (size_t(width) * 3 + 3) & ~size_t{3};

	// The clipboard needs an owner window, else SetClipboardData() fails.
	HWND const owner = GetActiveWindow();
	if (!owner || !OpenClipboard(owner)) return false;

	bool done = false;
	HGLOBAL const memory = GlobalAlloc(GHND, sizeof(BITMAPINFOHEADER) + pitch * height);
	if (void* const p = memory ? GlobalLock(memory) : nullptr)
	{
		BITMAPINFOHEADER header{};
		header.biSize        = sizeof(header);
		header.biWidth       = LONG(width);
		header.biHeight      = LONG(height); // positive: bottom row first
		header.biPlanes      = 1;
		header.biBitCount    = 24;
		header.biCompression = BI_RGB;
		header.biSizeImage   = DWORD(pitch * height);
		std::memcpy(p, &header, sizeof(header));

		uint8_t* const pixels = static_cast<uint8_t*>(p) + sizeof(header);
		for (unsigned y = 0; y < height; ++y)
		{
			uint8_t const* src = &rgb[size_t(height - 1 - y) * width * 3];
			uint8_t*       dst = pixels + y * pitch;
			for (unsigned x = 0; x < width; ++x, src += 3, dst += 3)
			{
				dst[0] = src[2];
				dst[1] = src[1];
				dst[2] = src[0];
			}
		}
		GlobalUnlock(memory);
		done = EmptyClipboard() && SetClipboardData(CF_DIB, memory);
	}
	// The clipboard owns the memory once it was accepted.
	if (memory && !done) GlobalFree(memory);
	CloseClipboard();
	return done;
}
#endif

}


std::vector<uint8_t> EncodePNG(uint8_t const* const rgb, unsigned const width, unsigned const height)
{
	size_t const pitch = size_t(width) * 3;

	// Each row with the filter (none, sub, up) of the smallest differences
	std::vector<uint8_t> rows;
	rows.reserve((pitch + 1) * height);
	std::vector<uint8_t> candidate(pitch);
	std::vector<uint8_t> best(pitch);
	for (unsigned y = 0; y < height; ++y)
	{
		uint8_t const* const row = rgb + y * pitch;
		uint64_t bestSum    = UINT64_MAX;
		uint8_t  bestFilter = 0;
		for (uint8_t filter = 0; filter < 3; ++filter)
		{
			uint64_t sum = 0;
			for (size_t i = 0; i < pitch; ++i)
			{
				uint8_t const before =
					filter == 1 ? (i >= 3 ? row[i - 3] : 0) :
					filter == 2 ? (y > 0 ? row[i - pitch] : 0) :
					0;
				candidate[i] = uint8_t(row[i] - before);
				sum += std::abs(int(int8_t(candidate[i])));
			}
			if (sum < bestSum)
			{
				bestSum    = sum;
				bestFilter = filter;
				best.swap(candidate);
			}
		}
		rows.push_back(bestFilter);
		rows.insert(rows.end(), best.begin(), best.end());
	}

	std::vector<uint8_t> header;
	Put32(header, width);
	Put32(header, height);
	// 8 bits per channel, RGB, deflate, adaptive filters, not interlaced
	header.insert(header.end(), { 8, 2, 0, 0, 0 });

	std::vector<uint8_t> out{ 137, 'P', 'N', 'G', '\r', '\n', 26, '\n' };
	PutChunk(out, "IHDR", header);
	PutChunk(out, "IDAT", ZlibCompress(rows));
	PutChunk(out, "IEND", {});
	return out;
}


void SaveScreenshot(std::vector<uint8_t> rgb, unsigned const width, unsigned const height)
{
	try
	{
		std::time_t const now = std::time(nullptr);
		char stamp[32] = "";
		std::strftime(stamp, sizeof(stamp), "%Y-%m-%d_%H-%M-%S", std::localtime(&now));

		DirFs* const files = GCM->userPrivateFiles();
		files->createDir(SCREENSHOT_DIR);
		ST::string path = ST::format(SCREENSHOT_DIR "/JA2_{}.png", stamp);
		for (int i = 2; files->exists(path); ++i)
		{
			path = ST::format(SCREENSHOT_DIR "/JA2_{}_{}.png", stamp, i);
		}

		std::vector<uint8_t> const png = EncodePNG(rgb.data(), width, height);
		AutoSGPFile file{ files->openForWriting(path, true) };
		file->write(png.data(), png.size());
		SLOGI("Screenshot saved: {}", files->absolutePath(path));
	}
	catch (std::exception const& e)
	{
		SLOGE("Saving the screenshot failed: {}", e.what());
	}

	g_clipboard_rgb    = std::move(rgb);
	g_clipboard_width  = width;
	g_clipboard_height = height;
	g_clipboard_since  = Clock::now();
}


void UpdateScreenshotClipboard()
{
	if (g_clipboard_rgb.empty()) return;

#if defined _WIN32
	// Windows puts its own picture on the clipboard for the same key: wait
	// until that is done, so that ours replaces it. Try again for a while
	// when another program holds the clipboard open.
	auto const waited = Clock::now() - g_clipboard_since;
	if (waited < std::chrono::milliseconds(300)) return;
	if (!CopyToClipboard(g_clipboard_rgb, g_clipboard_width, g_clipboard_height))
	{
		if (waited < std::chrono::seconds(3)) return;
		SLOGW("The screenshot could not be copied to the clipboard");
	}
#endif
	std::vector<uint8_t>().swap(g_clipboard_rgb);
}
