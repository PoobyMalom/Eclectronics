#include "board.hpp"

#include "core/Memory.hpp"
#include "spi.h"
#include "tim.h"

namespace board {

St7789    lcd{hspi2};
Backlight backlight{htim1};

D2_BUF uint16_t frameBuffer[kFrameWidth * kFrameHeight];

}  // namespace board
