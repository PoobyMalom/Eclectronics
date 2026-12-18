#include "Backlight.hpp"

void Backlight::start()
{
    setPercent(0);
    HAL_TIM_PWM_Start(&tim_, channel_);   // also sets MOE on TIM1 (advanced timer)
}

void Backlight::setPercent(uint8_t pct)
{
    if (pct > 100) pct = 100;
    pct_ = pct;
    // PWM1 mode: output high while CNT < CCR. CCR = ARR + 1 gives 100 %.
    const uint32_t period = __HAL_TIM_GET_AUTORELOAD(&tim_) + 1;
    __HAL_TIM_SET_COMPARE(&tim_, channel_, period * pct / 100);
}
