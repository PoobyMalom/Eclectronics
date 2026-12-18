// Display bring-up test. Run order and what you should see:
//
//  1. Backlight to 50 %, then panel init (~0.5 s). Screen black but lit.
//     LED3 (D4) solid on = an SPI transfer failed during init.
//  2. Full-screen RED, GREEN, BLUE, WHITE, BLACK, 1 s each.
//       black shows white / colours look negative -> inversion wrong (INVON)
//       red and blue swapped                      -> set kUseBgr in St7789.cpp
//  3. Orientation (4 s): colour bars, with a white square marking the TOP-LEFT
//     corner and a red square marking TOP-RIGHT. Bars left -> right:
//       white, yellow, cyan, green, magenta, red, blue, black
//     Square in the wrong corner -> try another St7789::Rotation.
//  4. Gradient frame sent by DMA 50 times and timed (3 s): smooth gradient,
//     red increasing to the right, green increasing downward. Speckled or
//     banded noise means the byte order is wrong.
//  5. Timing bar (4 s): white tick marks every 10 ms, green bar = time for one
//     full-frame DMA transfer. Expect ~25 ms (between ticks 2 and 3).
//     Result is also kept in g_displayTestFrameMs for the debugger.
//  6. Forever: a bouncing orange square. LED1 (D2) blinks = still running.

#include "DisplayTest.hpp"

#include "../board.hpp"

volatile uint32_t g_displayTestFrameMs = 0;

namespace {

using board::backlight;
using board::lcd;

constexpr uint16_t kBlack   = St7789::rgb(0, 0, 0);
constexpr uint16_t kWhite   = St7789::rgb(255, 255, 255);
constexpr uint16_t kRed     = St7789::rgb(255, 0, 0);
constexpr uint16_t kGreen   = St7789::rgb(0, 255, 0);
constexpr uint16_t kBlue    = St7789::rgb(0, 0, 255);
constexpr uint16_t kYellow  = St7789::rgb(255, 255, 0);
constexpr uint16_t kCyan    = St7789::rgb(0, 255, 255);
constexpr uint16_t kMagenta = St7789::rgb(255, 0, 255);
constexpr uint16_t kOrange  = St7789::rgb(255, 128, 0);

void solidColours()
{
    const uint16_t colours[] = {kRed, kGreen, kBlue, kWhite, kBlack};
    for (uint16_t c : colours) {
        lcd.fillScreen(c);
        HAL_Delay(1000);
    }
}

void orientation()
{
    const uint16_t w = lcd.width();
    const uint16_t h = lcd.height();
    const uint16_t bars[] = {kWhite, kYellow, kCyan, kGreen, kMagenta, kRed, kBlue, kBlack};
    constexpr uint16_t kBars = sizeof(bars) / sizeof(bars[0]);

    lcd.fillScreen(kBlack);
    const uint16_t barTop = 40;
    const uint16_t barW = w / kBars;
    for (uint16_t i = 0; i < kBars; ++i) {
        lcd.fillRect(i * barW, barTop, barW, h - 2 * barTop, bars[i]);
    }
    lcd.fillRect(0, 0, 24, 24, kWhite);        // top-left marker
    lcd.fillRect(w - 24, 0, 24, 24, kRed);     // top-right marker
    HAL_Delay(4000);
}

void gradientAndBenchmark()
{
    using board::frameBuffer;
    using board::kFrameHeight;
    using board::kFrameWidth;

    for (uint32_t y = 0; y < kFrameHeight; ++y) {
        for (uint32_t x = 0; x < kFrameWidth; ++x) {
            const uint8_t r = uint8_t(x * 255 / (kFrameWidth - 1));
            const uint8_t g = uint8_t(y * 255 / (kFrameHeight - 1));
            frameBuffer[y * kFrameWidth + x] = St7789::rgb(r, g, uint8_t(255 - r));
        }
    }

    constexpr uint32_t kFrames = 50;
    const uint32_t t0 = HAL_GetTick();
    for (uint32_t i = 0; i < kFrames; ++i) {
        lcd.blitAsync(0, 0, kFrameWidth, kFrameHeight, frameBuffer);
        lcd.waitIdle();
    }
    g_displayTestFrameMs = (HAL_GetTick() - t0) / kFrames;
    HAL_Delay(3000);

    // Timing bar: 4 px per ms, ticks every 10 ms.
    const uint16_t w = lcd.width();
    const uint16_t barY = lcd.height() - 30;
    lcd.fillRect(0, barY, w, 30, kBlack);
    for (uint16_t ms = 0; ms * 4 < w; ms += 10) {
        lcd.fillRect(ms * 4, barY, 2, 30, kWhite);
    }
    uint32_t len = g_displayTestFrameMs * 4;
    if (len > w) len = w;
    lcd.fillRect(0, barY + 8, uint16_t(len), 14, kGreen);
    HAL_Delay(4000);
}

[[noreturn]] void bouncingSquare()
{
    constexpr uint16_t kSize = 30;
    int x = 0, y = 0, dx = 3, dy = 2;
    uint32_t lastBlink = HAL_GetTick();

    lcd.fillScreen(kBlack);
    for (;;) {
        lcd.fillRect(uint16_t(x), uint16_t(y), kSize, kSize, kBlack);   // erase
        x += dx;
        y += dy;
        if (x <= 0 || x + kSize >= lcd.width())  { dx = -dx; x += 2 * dx; }
        if (y <= 0 || y + kSize >= lcd.height()) { dy = -dy; y += 2 * dy; }
        lcd.fillRect(uint16_t(x), uint16_t(y), kSize, kSize, kOrange);  // draw
        HAL_Delay(16);

        if (HAL_GetTick() - lastBlink >= 500) {
            lastBlink = HAL_GetTick();
            HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
        }
    }
}

}  // namespace

void runDisplayTest()
{
    backlight.start();
    backlight.setPercent(50);

    if (!lcd.init(St7789::Rotation::Landscape)) {
        HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_SET);   // SPI error
    }

    solidColours();
    orientation();
    gradientAndBenchmark();
    bouncingSquare();
}
