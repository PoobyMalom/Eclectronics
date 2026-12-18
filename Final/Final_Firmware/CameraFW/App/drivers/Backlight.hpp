#pragma once
// LCD backlight: PA8 = TIM1_CH1 PWM at 40 kHz (PSC 0, ARR 4999, 200 MHz timer
// clock). The RC filter (10k / 390R / 1 uF) turns duty cycle into a DC level
// for the op-amp current sink (Q3, R30 = 1 ohm). Higher duty = more current:
// 100 % is about 124 mA (panel max 160 mA).

#include <cstdint>

#include "main.h"

class Backlight {
public:
    explicit constexpr Backlight(TIM_HandleTypeDef& tim, uint32_t channel = TIM_CHANNEL_1)
        : tim_(tim), channel_(channel) {}

    void start();                    // starts PWM at 0 % (dark)
    void setPercent(uint8_t pct);    // 0..100, clamped
    uint8_t percent() const { return pct_; }

private:
    TIM_HandleTypeDef& tim_;
    uint32_t channel_;
    uint8_t pct_ = 0;
};
