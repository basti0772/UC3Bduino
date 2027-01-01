/* SPDX-License-Identifier: MIT */
#ifndef UC3BDUINO_SPI_H
#define UC3BDUINO_SPI_H
#include <Arduino.h>
#include <stddef.h>
#include "hal/uc3b_spi.h"
#ifndef LSBFIRST
#define LSBFIRST 0
#define MSBFIRST 1
#endif
#define SPI_MODE0 0x00
#define SPI_MODE1 0x04
#define SPI_MODE2 0x08
#define SPI_MODE3 0x0c
#define SPI_ROUTE_0 0
#define SPI_ROUTE_1 1
#define SPI_ROUTE_2 2
#define SPI_HAS_DMA_RELOAD 1

/* Settings are usable as local or global objects. */
class SPISettings {
public:
    SPISettings(uint32_t clock = 4000000UL, uint8_t bitOrder = MSBFIRST,
                uint8_t dataMode = SPI_MODE0)
        : clock_(clock), order_(bitOrder), mode_(dataMode) { }
private:
    uint32_t clock_;
    uint8_t order_, mode_;
    friend class SPIClass;
};

/* One bus/object; foreground only, transactions cannot nest. No usingInterrupt
 * support, so SPI_HAS_TRANSACTION is deliberately not advertised. USB/timer
 * interrupts stay enabled. Chip select is always controlled by the sketch.
 */
class SPIClass {
public:
    bool setRoute(uint8_t route);
    uint8_t getRoute() const { return uc3b_spi_route(); }
    uint32_t getClockFrequency() const { return clockHz(); }
    uint32_t getErrorCount() const { return api_errors_ + uc3b_spi_error_count(); }
    bool transfer(const void *tx, void *rx, size_t count, uint8_t dummy = 0xff);
    void begin();
    void end();
    void beginTransaction(SPISettings settings);
    void endTransaction();
    uint8_t transfer(uint8_t data);
    uint16_t transfer16(uint16_t data);
    void transfer(void *buffer, size_t count);
    /* TX-only byte stream, 0..65535 bytes, MSBFIRST, foreground only.
     * Keep source valid and unchanged until isDMABusy() is false.
     * Caller owns CS; waitDMA() includes the SPI shift register. */
    bool beginDMA();
    bool transferDMA(const void *buffer, size_t length);
    bool queueDMA(const void *buffer, size_t length);
    uint32_t dmaReleasedBuffers();
    bool isDMABusy();
    bool waitDMA(uint32_t timeoutMs);
    void endDMA();
    static bool dmaBufferValid(const void *buffer, size_t length);
    /* UC3Bduino extensions: status, actual clock, and internal diagnostic loopback. */
    uint8_t lastError() const;
    void clearError();
    uint32_t clockHz() const;
    bool setLoopback(bool enabled);
    operator bool() const;
private:
    bool transaction_, lsb_, settings_valid_;
    uint8_t api_error_;
    uint32_t api_errors_;
    void fail(uint8_t error) { api_error_ = error; ++api_errors_; }
};
extern SPIClass SPI;
#endif
