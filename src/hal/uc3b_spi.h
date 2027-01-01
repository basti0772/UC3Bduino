/* SPDX-License-Identifier: MIT */
#ifndef UC3B_SPI_H
#define UC3B_SPI_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
/* Explicit board build option. Route 1 avoids the OSC0 PA18/PA19 pads. */
#ifndef UC3BDUINO_SPI_ROUTE
#define UC3BDUINO_SPI_ROUTE 0
#endif
#if UC3BDUINO_SPI_ROUTE != 0 && UC3BDUINO_SPI_ROUTE != 1 && UC3BDUINO_SPI_ROUTE != 2
#error "UC3BDUINO_SPI_ROUTE must be 0 (PA14/25/15 A) or 1 (PA29/28/17 C) or 2 (PA29/28 C, PA15 A)"
#endif
#ifdef __cplusplus
extern "C" {
#endif
enum {
    UC3B_SPI_OK = 0, UC3B_SPI_NOT_STARTED, UC3B_SPI_ARGUMENT,
    UC3B_SPI_CONTEXT, UC3B_SPI_TIMEOUT, UC3B_SPI_HARDWARE, UC3B_SPI_BUSY
};
/* Single master, foreground only. No ISR or automatic chip select.
 * Route 0: PA14=MOSI/A, PA25=MISO/A, PA15=SCK/A.
 * Route 1: PA29=MOSI/C, PA28=MISO/C, PA17=SCK/C. Caller owns chip selects.
 */
bool uc3b_spi_select_route(uint8_t route);
uint8_t uc3b_spi_route(void);
uint32_t uc3b_spi_error_count(void);
bool uc3b_spi_exchange(const uint8_t *tx, uint8_t *rx, size_t n, uint8_t dummy);
bool uc3b_spi_begin(void);
void uc3b_spi_end(void);
bool uc3b_spi_configure(uint32_t hz, bool lsb_first, uint8_t mode);
bool uc3b_spi_transfer(uint8_t tx, uint8_t *rx);
bool uc3b_spi_loopback(bool enabled);
bool uc3b_spi_active(void);
uint32_t uc3b_spi_clock_hz(void);
uint8_t uc3b_spi_error(void);
void uc3b_spi_clear_error(void);
/* Optional PDCA byte stream, MSBFIRST, 0..65535 bytes per submission.
 * Source remains owned by caller and immutable until busy() becomes false.
 * Busy includes the SPI shifter. wait(0) is a non-cancelling poll.
 */
bool uc3b_spi_dma_begin(void);
bool uc3b_spi_dma_transfer(const void *buffer, size_t length);
/* One additional zero-copy source via MARR/TCRR. Starts if idle. Nonzero
 * submissions get consecutive tickets from 1, reset by a fresh dma_begin.
 * released_buffers returns the last ticket no longer read by PDCA. This is
 * memory ownership, not SPI-shifter completion; errors must also be checked. */
bool uc3b_spi_dma_queue(const void *buffer, size_t length);
uint32_t uc3b_spi_dma_released_buffers(void);
bool uc3b_spi_dma_busy(void);
bool uc3b_spi_dma_wait(uint32_t timeout_ms);
void uc3b_spi_dma_end(void);
bool uc3b_spi_dma_buffer_valid(const void *buffer, size_t length);
/* Fault snapshot; reset on submission, retained across abort. Channel packs
 * SR.TEN bit0, PID bits8..15, ISR bits16..18, HSB/PBA clock-enabled bits30/31. */
void uc3b_spi_dma_last_fault(uint32_t *remaining, uint32_t *spi_status, uint32_t *channel);
#ifdef __cplusplus
}
#endif
#endif
