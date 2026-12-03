/* SPDX-License-Identifier: MIT */
#ifndef UC3B_SPI_H
#define UC3B_SPI_H
#include <stdbool.h>
#include <stdint.h>
/* Explicit board build option. Route 1 avoids the OSC0 PA18/PA19 pads. */
#ifndef UC3BDUINO_SPI_ROUTE
#define UC3BDUINO_SPI_ROUTE 0
#endif
#if UC3BDUINO_SPI_ROUTE != 0 && UC3BDUINO_SPI_ROUTE != 1
#error "UC3BDUINO_SPI_ROUTE must be 0 (PA14/25/15 A) or 1 (PA29/28/17 C)"
#endif
#ifdef __cplusplus
extern "C" {
#endif
enum {
    UC3B_SPI_OK = 0, UC3B_SPI_NOT_STARTED, UC3B_SPI_ARGUMENT,
    UC3B_SPI_CONTEXT, UC3B_SPI_TIMEOUT, UC3B_SPI_HARDWARE
};
/* Single master, foreground only. No ISR, DMA or automatic chip select.
 * Route 0: PA14=MOSI/A, PA25=MISO/A, PA15=SCK/A.
 * Route 1: PA29=MOSI/C, PA28=MISO/C, PA17=SCK/C. Caller owns chip selects.
 */
bool uc3b_spi_begin(void);
void uc3b_spi_end(void);
bool uc3b_spi_configure(uint32_t hz, bool lsb_first, uint8_t mode);
bool uc3b_spi_transfer(uint8_t tx, uint8_t *rx);
bool uc3b_spi_loopback(bool enabled);
bool uc3b_spi_active(void);
uint32_t uc3b_spi_clock_hz(void);
uint8_t uc3b_spi_error(void);
void uc3b_spi_clear_error(void);
#ifdef __cplusplus
}
#endif
#endif
