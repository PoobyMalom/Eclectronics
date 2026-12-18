#pragma once
// Placement attributes for DMA buffers. Both regions are marked non-cacheable
// by the MPU (CubeMX CORTEX_M7 regions 1 and 2), so no cache clean/invalidate
// is needed. Sections are defined in CameraFW_FLASH.ld and are NOLOAD:
// contents are NOT zeroed at startup.
//
//   AXI_BUF: AXI SRAM, 512 KB @ 0x24000000. Reachable by DMA1/2, MDMA, SDMMC1.
//   D2_BUF:  D2 SRAM1+2, 256 KB @ 0x30000000. Reachable by DMA1/2 (DCMI, SPI2).
//            NOT reachable by SDMMC1's internal DMA (fine, SD runs in blocking mode).
//
// Usage:  AXI_BUF static uint8_t jpegBuf[384 * 1024];

#define AXI_BUF __attribute__((section(".axi_buf"), aligned(32)))
#define D2_BUF  __attribute__((section(".d2_buf"),  aligned(32)))
