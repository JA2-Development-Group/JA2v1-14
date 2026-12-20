#include "gtest/gtest.h"

#include "PNG.h"
#include "Screenshot.h"

#include <cstdint>
#include <vector>


static void ExpectRoundTrip(std::vector<uint8_t> const& rgb, unsigned const w, unsigned const h)
{
	std::vector<uint8_t> const png = EncodePNG(rgb.data(), w, h);
	DecodedPNG const got = DecodePNG(png.data(), png.size());
	ASSERT_EQ(got.width, w);
	ASSERT_EQ(got.height, h);
	ASSERT_EQ(got.kind, DecodedPNG::Kind::RGBA);
	ASSERT_EQ(got.pixels.size(), size_t(w) * h * 4);
	size_t wrong = 0;
	for (size_t i = 0; i < size_t(w) * h; ++i)
	{
		for (int c = 0; c < 3; ++c) wrong += got.pixels[i * 4 + c] != rgb[i * 3 + c];
		wrong += got.pixels[i * 4 + 3] != 255;
	}
	EXPECT_EQ(wrong, 0u);
}


TEST(Screenshot, pngRoundTrip)
{
	ExpectRoundTrip({ 1, 2, 3 }, 1, 1);

	// one colour: long matches
	ExpectRoundTrip(std::vector<uint8_t>(640 * 480 * 3, 40), 640, 480);

	// noise: all literals, gradients and repeats at many distances
	unsigned const w = 317, h = 201;
	std::vector<uint8_t> noise, mixed;
	uint32_t seed = 1;
	for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x) for (unsigned c = 0; c < 3; ++c)
	{
		seed = seed * 1664525 + 1013904223;
		noise.push_back(uint8_t(seed >> 24));
		mixed.push_back(x % 50 < 20 ? uint8_t(x * 3 + y + c * 60) : (x / 7 + y / 9) % 5 == 0 ? uint8_t(seed >> 24) : uint8_t((x % 13) * (y % 11)));
	}
	ExpectRoundTrip(noise, w, h);
	ExpectRoundTrip(mixed, w, h);
}
