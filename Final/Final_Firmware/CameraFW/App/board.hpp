#pragma once
// Every hardware object in the application, created once with static storage
// (no heap). Include this wherever a driver is needed, including
// hal_callbacks.cpp, which routes HAL interrupt callbacks to these objects.

#include <cstdint>

#include "drivers/Backlight.hpp"
#include "drivers/St7789.hpp"

namespace board {

extern St7789    lcd;
extern Backlight backlight;

// Shared 320x240 RGB565 frame buffer in D2 SRAM (150 KB): camera DMA writes
// it, SPI DMA sends it to the panel. Only one exists: D2 SRAM is 256 KB.
constexpr uint16_t kFrameWidth  = 320;
constexpr uint16_t kFrameHeight = 240;
extern uint16_t frameBuffer[kFrameWidth * kFrameHeight];

}  // namespace board
