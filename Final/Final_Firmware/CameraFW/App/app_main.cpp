// Application entry point. main.c (CubeMX-generated, C) calls app_main()
// after HAL_Init(), SystemClock_Config() and the MX_*_Init() functions.
// Everything from here on is C++.

#include "main.h"

#include "test/DisplayTest.hpp"

// Defined only in CameraFW_FLASH.ld. If the project is ever linked with
// CubeMX's STM32H750VBTX_FLASH.ld instead, the link fails here. Fix: Project
// Properties > C/C++ Build > Settings > MCU/MPU G++ Linker > General >
// Linker Script = ${workspace_loc:/${ProjName}/CameraFW_FLASH.ld}
extern "C" const char __camerafw_linker_script[];

extern "C" void app_main()
{
    __asm__ volatile("" : : "r"(__camerafw_linker_script));  // force the reference


    // D2 SRAM1/2/3 hold DMA buffers (.d2_buf); make sure their clocks are on.
    __HAL_RCC_D2SRAM1_CLK_ENABLE();
    __HAL_RCC_D2SRAM2_CLK_ENABLE();
    __HAL_RCC_D2SRAM3_CLK_ENABLE();

    // Display bring-up: never returns. LED1 (D2) blinks once it reaches the
    // final animation. LED3 (D4) fast-blinking = Error_Handler() during init;
    // LED3 solid = SPI error talking to the panel.
    runDisplayTest();
}
