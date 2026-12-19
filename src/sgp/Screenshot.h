#pragma once

#include <cstdint>
#include <vector>


// Screenshots taken by the game itself. The Windows PrintScreen key copies
// the desktop, which can come out black while the game runs full screen.

// Encodes a picture as an 8 bit RGB PNG. rgb holds 3 bytes per pixel,
// row-major, top to bottom, without padding.
std::vector<uint8_t> EncodePNG(uint8_t const* rgb, unsigned width, unsigned height);

// Writes the picture as Screenshots/JA2_<date>_<time>.png in the user's JA2
// folder and queues it for the clipboard (Windows only). Errors are logged.
void SaveScreenshot(std::vector<uint8_t> rgb, unsigned width, unsigned height);

// Puts a queued picture on the clipboard; called once per screen refresh.
void UpdateScreenshotClipboard();
