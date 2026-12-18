#include "St7789.hpp"

#include "../core/Memory.hpp"

namespace {

// ST7789 commands used here (datasheet section 9).
namespace Cmd {
constexpr uint8_t SWRESET = 0x01;
constexpr uint8_t SLPOUT  = 0x11;
constexpr uint8_t INVON   = 0x21;
constexpr uint8_t DISPON  = 0x29;
constexpr uint8_t CASET   = 0x2A;
constexpr uint8_t RASET   = 0x2B;
constexpr uint8_t RAMWR   = 0x2C;
constexpr uint8_t MADCTL  = 0x36;
constexpr uint8_t COLMOD  = 0x3A;
}  // namespace Cmd

// MADCTL bits.
constexpr uint8_t MY  = 0x80;   // row order (vertical flip)
constexpr uint8_t MX  = 0x40;   // column order (horizontal flip)
constexpr uint8_t MV  = 0x20;   // row/column exchange (landscape)
constexpr uint8_t BGR = 0x08;   // set if red and blue come out swapped

// Flip to true if the test pattern shows red and blue swapped.
constexpr bool kUseBgr = false;

// H7 SPI transfer size register is 16 bits: max 65535 frames per transfer.
// Keep chunks even so a pixel never straddles two transfers.
constexpr size_t kMaxChunk = 65534;

constexpr uint32_t kSpiTimeoutMs = 100;

// One row of pixels for fillRect(). In D2 SRAM so it could also be DMA'd.
D2_BUF uint16_t g_lineBuf[St7789::kNativeHeight];

struct InitStep {
    uint8_t cmd;
    uint8_t len;
    uint8_t data[14];
};

// Panel tuning from Newhaven's example init code for NHD-2.8-240320AF-CSXP-F
// (datasheet rev 11, "Example Initialization Code"). COLMOD is changed from
// their 0x66 (18-bit, parallel bus) to 0x55 (16-bit RGB565) for SPI.
constexpr InitStep kPanelInit[] = {
    {Cmd::COLMOD, 1, {0x55}},                                   // 16-bit/pixel
    {Cmd::INVON,  0, {}},                                       // IPS needs inversion on
    {0xB2, 5, {0x0C, 0x0C, 0x00, 0x33, 0x33}},                  // PORCTRL porch
    {0xB7, 1, {0x35}},                                          // GCTRL gate
    {0xBB, 1, {0x2B}},                                          // VCOMS
    {0xC0, 1, {0x2C}},                                          // LCMCTRL
    {0xC2, 2, {0x01, 0xFF}},                                    // VDVVRHEN
    {0xC3, 1, {0x11}},                                          // VRHS
    {0xC4, 1, {0x20}},                                          // VDVS
    {0xC6, 1, {0x0F}},                                          // FRCTRL2 (60 Hz)
    {0xD0, 2, {0xA4, 0xA1}},                                    // PWCTRL1
    {0xE0, 14, {0xD0, 0x00, 0x05, 0x0E, 0x15, 0x0D, 0x37,       // PVGAMCTRL
                0x43, 0x47, 0x09, 0x15, 0x12, 0x16, 0x19}},
    {0xE1, 14, {0xD0, 0x00, 0x05, 0x0D, 0x0C, 0x06, 0x2D,       // NVGAMCTRL
                0x44, 0x40, 0x0E, 0x1C, 0x18, 0x16, 0x19}},
};

inline void csLow()   { HAL_GPIO_WritePin(LCD_CS_GPIO_Port,  LCD_CS_Pin,  GPIO_PIN_RESET); }
inline void csHigh()  { HAL_GPIO_WritePin(LCD_CS_GPIO_Port,  LCD_CS_Pin,  GPIO_PIN_SET); }
inline void dcCmd()   { HAL_GPIO_WritePin(LCD_DC_GPIO_Port,  LCD_DC_Pin,  GPIO_PIN_RESET); }
inline void dcData()  { HAL_GPIO_WritePin(LCD_DC_GPIO_Port,  LCD_DC_Pin,  GPIO_PIN_SET); }
inline void rstLow()  { HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET); }
inline void rstHigh() { HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET); }

}  // namespace

bool St7789::init(Rotation r)
{
    waitIdle();
    const uint32_t errorsBefore = errors_;

    csHigh();
    dcData();

    // Hardware reset: >10 us low, then up to 120 ms before SLPOUT is allowed.
    rstHigh();
    HAL_Delay(5);
    rstLow();
    HAL_Delay(10);
    rstHigh();
    HAL_Delay(120);

    command(Cmd::SWRESET);
    HAL_Delay(150);
    command(Cmd::SLPOUT);
    HAL_Delay(120);

    for (const auto& s : kPanelInit) {
        command(s.cmd, s.data, s.len);
    }
    setRotation(r);

    // Panel RAM is random after reset: clear it before turning the display on.
    fillScreen(rgb(0, 0, 0));
    command(Cmd::DISPON);
    HAL_Delay(20);

    return errors_ == errorsBefore;
}

void St7789::setRotation(Rotation r)
{
    waitIdle();
    uint8_t madctl = 0;
    switch (r) {
    case Rotation::Portrait:      madctl = 0;       break;
    case Rotation::Landscape:     madctl = MV | MX; break;
    case Rotation::PortraitFlip:  madctl = MX | MY; break;
    case Rotation::LandscapeFlip: madctl = MV | MY; break;
    }
    if (kUseBgr) madctl |= BGR;
    command(Cmd::MADCTL, &madctl, 1);

    const bool landscape = (r == Rotation::Landscape || r == Rotation::LandscapeFlip);
    width_  = landscape ? kNativeHeight : kNativeWidth;
    height_ = landscape ? kNativeWidth  : kNativeHeight;
}

void St7789::fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (!clip(x, y, w, h)) return;
    waitIdle();

    for (uint16_t i = 0; i < w; ++i) g_lineBuf[i] = color;

    setWindow(x, y, w, h);
    dcData();
    csLow();
    for (uint16_t row = 0; row < h; ++row) {
        sendData(reinterpret_cast<const uint8_t*>(g_lineBuf), w * sizeof(uint16_t));
    }
    csHigh();
}

void St7789::writePixels(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* pixels)
{
    // No clipping here: a clipped block would need a source stride.
    if (w == 0 || h == 0 || x + w > width_ || y + h > height_) return;
    waitIdle();

    setWindow(x, y, w, h);
    dcData();
    csLow();
    sendData(reinterpret_cast<const uint8_t*>(pixels), size_t(w) * h * sizeof(uint16_t));
    csHigh();
}

bool St7789::blitAsync(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* pixels)
{
    if (busy_ || !dmaReachable(pixels)) return false;
    if (w == 0 || h == 0 || x + w > width_ || y + h > height_) return false;

    setWindow(x, y, w, h);

    dmaPtr_       = reinterpret_cast<const uint8_t*>(pixels);
    dmaRemaining_ = size_t(w) * h * sizeof(uint16_t);
    busy_         = true;

    dcData();
    csLow();
    startNextChunk();
    return true;
}

void St7789::startNextChunk()
{
    // Advance the cursor *before* starting: for a tiny transfer the completion
    // interrupt can fire before HAL_SPI_Transmit_DMA() even returns.
    const uint8_t* p = dmaPtr_;
    const size_t   n = dmaRemaining_ > kMaxChunk ? kMaxChunk : dmaRemaining_;
    dmaPtr_ += n;
    dmaRemaining_ = dmaRemaining_ - n;

    if (HAL_SPI_Transmit_DMA(&spi_, p, static_cast<uint16_t>(n)) != HAL_OK) {
        errors_ = errors_ + 1;
        dmaRemaining_ = 0;
        csHigh();
        busy_ = false;
    }
}

void St7789::onTxComplete(SPI_HandleTypeDef* h)
{
    if (h != &spi_ || !busy_) return;
    if (dmaRemaining_ > 0) {
        startNextChunk();      // HAL state is READY again before this callback runs
    } else {
        csHigh();
        busy_ = false;
    }
}

void St7789::onTxError(SPI_HandleTypeDef* h)
{
    if (h != &spi_) return;
    errors_ = errors_ + 1;
    dmaRemaining_ = 0;
    csHigh();
    busy_ = false;
}

// ---- private ----------------------------------------------------------------

void St7789::command(uint8_t cmd, const uint8_t* params, size_t n)
{
    csLow();
    dcCmd();
    if (HAL_SPI_Transmit(&spi_, &cmd, 1, kSpiTimeoutMs) != HAL_OK) errors_ = errors_ + 1;
    dcData();
    if (n > 0) sendData(params, n);
    csHigh();
}

void St7789::sendData(const uint8_t* data, size_t len)
{
    while (len > 0) {
        const size_t n = len > kMaxChunk ? kMaxChunk : len;
        if (HAL_SPI_Transmit(&spi_, data, static_cast<uint16_t>(n), kSpiTimeoutMs) != HAL_OK) {
            errors_ = errors_ + 1;
            return;
        }
        data += n;
        len -= n;
    }
}

void St7789::setWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    const uint16_t x1 = x + w - 1;
    const uint16_t y1 = y + h - 1;
    const uint8_t cols[4] = {uint8_t(x >> 8), uint8_t(x), uint8_t(x1 >> 8), uint8_t(x1)};
    const uint8_t rows[4] = {uint8_t(y >> 8), uint8_t(y), uint8_t(y1 >> 8), uint8_t(y1)};
    command(Cmd::CASET, cols, 4);
    command(Cmd::RASET, rows, 4);
    command(Cmd::RAMWR);   // every data byte from now on is pixel data
}

bool St7789::clip(uint16_t& x, uint16_t& y, uint16_t& w, uint16_t& h) const
{
    if (x >= width_ || y >= height_ || w == 0 || h == 0) return false;
    if (w > width_ - x)  w = width_ - x;
    if (h > height_ - y) h = height_ - y;
    return true;
}

bool St7789::dmaReachable(const void* p)
{
    const uintptr_t a = reinterpret_cast<uintptr_t>(p);
    // Only the MPU's non-cacheable windows: otherwise DMA could read stale
    // data still sitting in the D-cache. (D2 SRAM3 is cacheable, so excluded.)
    const bool axi = a >= 0x24000000u && a < 0x24080000u;   // AXI SRAM, 512 KB
    const bool d2  = a >= 0x30000000u && a < 0x30040000u;   // D2 SRAM1+2, 256 KB
    return axi || d2;
}
