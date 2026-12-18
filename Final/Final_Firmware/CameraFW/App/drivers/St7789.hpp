#pragma once
// ST7789VI driver for the NHD-2.8-240320AF-CSXP-F (2.8" 240x320 IPS).
//
// Wiring (board J3 -> MCU):  4-wire SPI, IM2..0 = 110 strapped on the board.
//   SCL  -> PB13 SPI2_SCK      SDA -> PB15 SPI2_MOSI     SDO -> PB14 (unused)
//   CSX  -> PB12 LCD_CS        DCX -> PC4  LCD_DC        RES -> PC5 LCD_RST
//   TE   -> PA3  LCD_TE (unused for now)
//
// SPI2: mode 0, 8-bit, MSB first, 200 MHz / 4 = 50 MHz (panel max ~62 MHz).
//
// Pixels are RGB565 stored *byte-swapped* in memory (high byte first), which
// is the order the panel wants over SPI and the order the OV2640 produces, so
// camera frames go straight through. Use St7789::rgb() for drawing colours.
//
// DMA (DMA1_Stream1) cannot read DTCM, where ordinary variables live. Any
// buffer passed to blitAsync() must be in D2_BUF or AXI_BUF memory.

#include <cstddef>
#include <cstdint>

#include "main.h"

class St7789 {
public:
    // Native panel is 240x320 portrait. Which landscape variant is "right side
    // up" depends on how the panel sits in the case: check with DisplayTest.
    enum class Rotation : uint8_t { Portrait, Landscape, PortraitFlip, LandscapeFlip };

    static constexpr uint16_t kNativeWidth  = 240;
    static constexpr uint16_t kNativeHeight = 320;

    explicit constexpr St7789(SPI_HandleTypeDef& spi) : spi_(spi) {}

    // Hardware reset + full init, then clears to black and turns the display
    // on. Blocking, ~400 ms. Returns false if an SPI transfer failed.
    bool init(Rotation r = Rotation::Landscape);

    void setRotation(Rotation r);
    uint16_t width()  const { return width_; }
    uint16_t height() const { return height_; }

    // ---- Blocking drawing (menus, test patterns, small updates) ----------
    void fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
    void fillScreen(uint16_t color) { fillRect(0, 0, width_, height_, color); }

    // Blocking write of a w*h block of pixels (any memory, DTCM included).
    void writePixels(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* pixels);

    // ---- Non-blocking bulk transfer (frame buffer -> panel) --------------
    // Starts a DMA transfer of w*h pixels and returns immediately. Returns
    // false (and does nothing) if a transfer is already running or the buffer
    // is not DMA-reachable. Poll busy() or waitIdle() before touching the
    // buffer or calling any other method.
    bool blitAsync(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* pixels);
    bool busy() const { return busy_; }
    void waitIdle() const { while (busy_) { } }

    // Number of SPI errors seen (should stay 0). Readable in a debugger.
    uint32_t errorCount() const { return errors_; }

    // Called from HAL_SPI_TxCpltCallback / HAL_SPI_ErrorCallback (interrupt).
    void onTxComplete(SPI_HandleTypeDef* h);
    void onTxError(SPI_HandleTypeDef* h);

    // RGB565, byte-swapped for SPI. Compile-time usable:
    //   constexpr uint16_t kOrange = St7789::rgb(255, 128, 0);
    static constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b)
    {
        const uint16_t c = static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
        return static_cast<uint16_t>((c >> 8) | (c << 8));
    }

private:
    void command(uint8_t cmd, const uint8_t* params = nullptr, size_t n = 0);
    void setWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
    bool clip(uint16_t& x, uint16_t& y, uint16_t& w, uint16_t& h) const;
    void sendData(const uint8_t* data, size_t len);   // blocking, DC must be high
    void startNextChunk();                            // DMA, called from ISR too

    static bool dmaReachable(const void* p);

    SPI_HandleTypeDef& spi_;
    uint16_t width_  = kNativeHeight;   // Landscape default
    uint16_t height_ = kNativeWidth;

    // DMA progress, shared with the SPI interrupt.
    const uint8_t*    dmaPtr_       = nullptr;
    volatile size_t   dmaRemaining_ = 0;
    volatile bool     busy_         = false;
    volatile uint32_t errors_       = 0;
};
