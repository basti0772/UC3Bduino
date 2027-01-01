/* SPDX-License-Identifier: MIT */
#include "uc3b_spi.h"
#include "uc3b_clock.h"
#include "uc3b_spi_hw.h"
#include "uc3b_spi_dma_hw.h"

#define SPI_POLL_LIMIT 100000UL
static bool started, configured, lsb;
static uint8_t error_code, route = UC3BDUINO_SPI_ROUTE;
static uint32_t errors;
static uint32_t actual_hz, timeout_cycles;
static bool dma_owned, dma_running;
static bool dma_queued;
static uint32_t dma_submitted, dma_released, dma_active_ticket, dma_queued_ticket;
static uint32_t dma_started, dma_deadline;
static uint32_t dma_fault_count, dma_fault_status, dma_fault_channel;

/* A failed stop retains ownership until the hardware acknowledges TDIS. */
static bool spi_dma_stop(void)
{
    uint32_t polls = SPI_POLL_LIMIT;
    if (!dma_owned) { return true; }
    spi_dma_hw_disable();
    while (spi_dma_hw_enabled() && --polls) { }
    if (spi_dma_hw_enabled()) { return false; }
    spi_dma_hw_release(); dma_running = dma_queued = false;
    dma_released = dma_submitted; /* Also releases cancelled sources after TDIS ACK. */
    return true;
}

static bool spi_fail(uint8_t error)
{
    if (error_code == UC3B_SPI_OK) { error_code = error; ++errors; }
    return false;
}
static bool spi_wait(uint32_t mask)
{
    uint32_t count = spi_hw_count(), remaining = SPI_POLL_LIMIT;
    do {
        uint32_t status = spi_hw_status();
        if ((status & SPI_HW_ERRORS) || !(status & SPI_HW_ENABLED)) {
            return spi_fail(UC3B_SPI_HARDWARE);
        }
        if ((status & mask) == mask) { return true; }
        if ((uint32_t)(spi_hw_count() - count) >= timeout_cycles) { break; }
    } while (--remaining);
    return spi_fail(UC3B_SPI_TIMEOUT);
}
static void spi_abort(void)
{
    bool stopped = spi_dma_stop();
    spi_hw_reset();
    spi_hw_pins(false, route);
    started = configured = false;
    actual_hz = 0;
    if (stopped && dma_owned) { spi_dma_hw_unreserve(); dma_owned = false; }
}
static uint8_t spi_reverse(uint8_t b)
{
    b = (uint8_t)(((b & 0x55U) << 1) | ((b >> 1) & 0x55U));
    b = (uint8_t)(((b & 0x33U) << 2) | ((b >> 2) & 0x33U));
    return (uint8_t)((b << 4) | (b >> 4));
}
uint32_t uc3b_spi_error_count(void) { return errors; }
uint8_t uc3b_spi_route(void) { return route; }
bool uc3b_spi_select_route(uint8_t next)
{
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    if (started || dma_owned) { return spi_fail(UC3B_SPI_BUSY); }
    if (next > 2) { return spi_fail(UC3B_SPI_ARGUMENT); }
    route = next;
    return true;
}
bool uc3b_spi_begin(void)
{
    uint32_t count, remaining = SPI_POLL_LIMIT, cpu = uc3b_clock_get_cpu_hz();
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    if (dma_running) { return spi_fail(UC3B_SPI_BUSY); }
    if (started && configured) { return true; } /* Idempotent; no ownership refcount. */
    if (started) { spi_abort(); } /* Recover a rejected configuration with defaults. */
    error_code = UC3B_SPI_OK;
    if (cpu < 100000UL || cpu > 60000000UL) { return spi_fail(UC3B_SPI_ARGUMENT); }
    spi_hw_clock_enable();
    count = spi_hw_count();
    while (!spi_hw_clock_ready()) {
        if (--remaining == 0 || (uint32_t)(spi_hw_count() - count) >= cpu / 100UL) {
            return spi_fail(UC3B_SPI_TIMEOUT); /* No SPI MMIO without clock. */
        }
    }
    spi_hw_reset();
    spi_hw_mode(false);
    /* Configure a valid divider BEFORE enabling/connecting the controller. */
    started = true;
    if (!uc3b_spi_configure(4000000UL, false, 0)) { spi_abort(); return false; }
    spi_hw_pins(true, route);
    spi_hw_enable();
    if (!spi_wait(SPI_HW_EMPTY)) { spi_abort(); return false; }
    return true;
}
void uc3b_spi_end(void)
{
    if (!spi_hw_foreground()) { (void)spi_fail(UC3B_SPI_CONTEXT); return; }
    if (started) { spi_abort(); } /* Cancel DMA; polling transfers already waited for TXEMPTY. */
}
bool uc3b_spi_configure(uint32_t hz, bool lsb_first, uint8_t mode)
{
    uint32_t pba, cpu, divider, csr;
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    if (dma_running) { return spi_fail(UC3B_SPI_BUSY); }
    if (!started) { return spi_fail(UC3B_SPI_NOT_STARTED); }
    pba = uc3b_clock_get_pba_hz(); cpu = uc3b_clock_get_cpu_hz();
    configured = false; actual_hz = 0;
    if (!hz || mode > 3 || pba < 100000UL || pba > cpu || cpu > 60000000UL) {
        return spi_fail(UC3B_SPI_ARGUMENT);
    }
    divider = pba / hz + (pba % hz != 0); /* Ceiling without overflow. */
    if (divider < 2) { divider = 2; } /* Conservative PBA/2; never SCBR=1. */
    if (divider > 255) { return spi_fail(UC3B_SPI_ARGUMENT); } /* Never overspeed. */
    csr = (divider << 8) | ((mode & 2) ? 1UL : 0) | ((mode & 1) ? 0 : 2UL);
    spi_hw_configure(csr); /* 8 bits, no hardware CS hold or delays. */
    timeout_cycles = ((cpu + pba - 1) / pba) * divider * 8UL + cpu / 100UL;
    actual_hz = pba / divider;
    lsb = lsb_first; configured = true;
    error_code = UC3B_SPI_OK;
    return true;
}
bool uc3b_spi_transfer(uint8_t tx, uint8_t *rx)
{
    uint8_t value;
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    if (dma_running) { return spi_fail(UC3B_SPI_BUSY); }
    if (!rx) { return spi_fail(UC3B_SPI_ARGUMENT); }
    if (!started || !configured) { return spi_fail(UC3B_SPI_NOT_STARTED); }
    if (error_code) { return false; }
    if (!spi_wait(SPI_HW_TDRE | SPI_HW_EMPTY)) { spi_abort(); return false; }
    (void)spi_hw_read(); /* Discard any stale receive holding register. */
    spi_hw_write(lsb ? spi_reverse(tx) : tx);
    if (!spi_wait(SPI_HW_RDRF)) { spi_abort(); return false; }
    value = spi_hw_read();
    if (!spi_wait(SPI_HW_EMPTY)) { spi_abort(); return false; }
    *rx = lsb ? spi_reverse(value) : value;
    return true;
}
/* One outstanding byte. RDRF gates every subsequent write, so even a
 * long USB interrupt cannot overrun the holding register. */
bool uc3b_spi_exchange(const uint8_t *tx, uint8_t *rx, size_t n, uint8_t dummy)
{
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    if (dma_running) { return spi_fail(UC3B_SPI_BUSY); }
    if (!started || !configured) { return spi_fail(UC3B_SPI_NOT_STARTED); }
    if (error_code || !n) { return !error_code; }
    if (!tx && !rx) { return spi_fail(UC3B_SPI_ARGUMENT); }
    if (!spi_wait(SPI_HW_TDRE | SPI_HW_EMPTY)) { spi_abort(); return false; }
    (void)spi_hw_read();
    while (n--) {
        uint8_t value = tx ? *tx++ : dummy;
        spi_hw_write(lsb ? spi_reverse(value) : value);
        if (!spi_wait(SPI_HW_RDRF | SPI_HW_TDRE)) { spi_abort(); return false; }
        value = spi_hw_read();
        if (rx) { *rx++ = lsb ? spi_reverse(value) : value; }
    }
    if (!spi_wait(SPI_HW_EMPTY)) { spi_abort(); return false; }
    return true;
}
bool uc3b_spi_loopback(bool enabled)
{
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    if (dma_running) { return spi_fail(UC3B_SPI_BUSY); }
    if (!started || !configured) { return spi_fail(UC3B_SPI_NOT_STARTED); }
    if (!spi_wait(SPI_HW_EMPTY)) { spi_abort(); return false; }
    spi_hw_mode(enabled);
    return true;
}
bool uc3b_spi_active(void) { return started && configured; }
uint32_t uc3b_spi_clock_hz(void) { return actual_hz; }
uint8_t uc3b_spi_error(void) { return error_code; }
void uc3b_spi_clear_error(void) { error_code = UC3B_SPI_OK; }

bool uc3b_spi_dma_buffer_valid(const void *buffer, size_t length)
{
    uintptr_t first = (uintptr_t)buffer;
    if (!length) { return true; }
    if (first >= 4 && first < 0x8000UL) { return length <= 0x8000UL-first; }
    if (first >= 0x80002000UL && first < 0x80040000UL) { return length <= 0x80040000UL-first; }
    return false;
}
void uc3b_spi_dma_last_fault(uint32_t *remaining, uint32_t *status, uint32_t *channel)
{
    if (remaining) { *remaining=dma_fault_count; }
    if (status) { *status=dma_fault_status; }
    if (channel) { *channel=dma_fault_channel; }
}

bool uc3b_spi_dma_begin(void)
{
    uint32_t count, polls = SPI_POLL_LIMIT;
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    if (!started || !configured) { return spi_fail(UC3B_SPI_NOT_STARTED); }
    if (dma_owned) { return true; }
    spi_dma_hw_clock_enable(); count = spi_hw_count();
    while (!spi_dma_hw_clock_ready()) {
        if (!--polls || (uint32_t)(spi_hw_count()-count) >= uc3b_clock_get_cpu_hz()/100) {
            return spi_fail(UC3B_SPI_TIMEOUT);
        }
    }
    if (!spi_dma_hw_available()) { return spi_fail(UC3B_SPI_BUSY); }
    spi_dma_hw_prepare(); dma_owned = true;
    dma_submitted = dma_released = 0;
    return true;
}
bool uc3b_spi_dma_transfer(const void *buffer, size_t length)
{
    uint64_t cycles;
    uint32_t cpu = uc3b_clock_get_cpu_hz();
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    if (dma_running) { return spi_fail(UC3B_SPI_BUSY); }
    if (!started || !configured || !dma_owned) { return spi_fail(UC3B_SPI_NOT_STARTED); }
    if (error_code) { return false; }
    if (!length) { return true; }
    if (lsb || length > 65535UL || !uc3b_spi_dma_buffer_valid(buffer,length)) {
        return spi_fail(UC3B_SPI_ARGUMENT);
    }
    cycles = ((uint64_t)cpu * 8 * length + actual_hz-1)/actual_hz + cpu/10;
    if (cycles > 0x7fffffffUL) { return spi_fail(UC3B_SPI_ARGUMENT); }
    if (!spi_wait(SPI_HW_EMPTY | SPI_HW_TDRE)) { spi_abort(); return false; }
    (void)spi_hw_read(); (void)spi_hw_status();
    dma_started = spi_hw_count(); dma_deadline = (uint32_t)cycles;
    dma_fault_count=dma_fault_status=dma_fault_channel=0;
    dma_running = true;
    dma_queued = false; dma_active_ticket = ++dma_submitted;
    spi_dma_hw_start(buffer,(uint16_t)length);
    return true;
}
bool uc3b_spi_dma_busy(void)
{
    uint32_t status;
    if (!spi_hw_foreground()) { (void)spi_fail(UC3B_SPI_CONTEXT); return dma_running; }
    if (!dma_running) { return false; }
    /* Observe reload BEFORE the current counter. A queued source can become
     * active asynchronously; never release it using the previous counter. */
    if (dma_queued && !spi_dma_hw_reload_remaining()) {
        dma_released = dma_active_ticket;
        dma_active_ticket = dma_queued_ticket;
        dma_queued = false;
    }
    if (!dma_queued && !spi_dma_hw_remaining()) { dma_released = dma_active_ticket; }
    status = spi_hw_status();
    /* RX is discarded; OVRES is expected during a TX-only stream. */
    if (spi_dma_hw_error() || (status & (SPI_HW_ERRORS & ~SPI_HW_OVERRUN)) ||
        !(status & SPI_HW_ENABLED)) {
        dma_fault_count=spi_dma_hw_remaining(); dma_fault_status=status;
        dma_fault_channel=spi_dma_hw_diagnostic();
        (void)spi_fail(UC3B_SPI_HARDWARE); spi_abort();
    /* Read TXEMPTY AFTER counter zero: an earlier status sample may precede
     * the final PDCA write into TDR, especially for a one-byte submission. */
    } else if (!dma_queued && !spi_dma_hw_remaining() && ((status=spi_hw_status()) & SPI_HW_EMPTY)) {
        if (!spi_dma_stop()) { (void)spi_fail(UC3B_SPI_HARDWARE); spi_abort(); }
        else { (void)spi_hw_read(); (void)spi_hw_status(); }
    } else if ((uint32_t)(spi_hw_count()-dma_started) >= dma_deadline) {
        dma_fault_count=spi_dma_hw_remaining(); dma_fault_status=status;
        dma_fault_channel=spi_dma_hw_diagnostic();
        (void)spi_fail(UC3B_SPI_TIMEOUT); spi_abort();
    }
    return dma_running;
}
bool uc3b_spi_dma_queue(const void *buffer, size_t length)
{
    uint64_t cycles;
    uint32_t cpu = uc3b_clock_get_cpu_hz();
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    (void)uc3b_spi_dma_busy();
    if (!dma_running) { return uc3b_spi_dma_transfer(buffer,length); }
    if (error_code) { return false; }
    if (!length) { return true; }
    if (dma_queued || spi_dma_hw_reload_remaining()) { return spi_fail(UC3B_SPI_BUSY); }
    if (length>65535UL || !uc3b_spi_dma_buffer_valid(buffer,length)) {
        return spi_fail(UC3B_SPI_ARGUMENT);
    }
    cycles=((uint64_t)cpu*8*(spi_dma_hw_remaining()+length)+actual_hz-1)/actual_hz+cpu/10;
    if (cycles>0x7fffffffUL) { return spi_fail(UC3B_SPI_ARGUMENT); }
    dma_started=spi_hw_count(); dma_deadline=(uint32_t)cycles;
    dma_queued_ticket=++dma_submitted; dma_queued=true;
    spi_dma_hw_queue(buffer,(uint16_t)length);
    return true;
}
uint32_t uc3b_spi_dma_released_buffers(void)
{
    (void)uc3b_spi_dma_busy();
    return dma_released;
}
bool uc3b_spi_dma_wait(uint32_t timeout_ms)
{
    uint32_t start, previous, polls = SPI_POLL_LIMIT;
    uint64_t cycles;
    if (!spi_hw_foreground()) { return spi_fail(UC3B_SPI_CONTEXT); }
    if (!timeout_ms) { return !uc3b_spi_dma_busy() && !error_code; }
    cycles = (uint64_t)uc3b_clock_get_cpu_hz()*timeout_ms/1000;
    if (cycles > 0x7fffffffUL) { cycles = 0x7fffffffUL; }
    start = previous = spi_hw_count();
    while (uc3b_spi_dma_busy()) {
        uint32_t now = spi_hw_count();
        if (now != previous) { polls = SPI_POLL_LIMIT; previous = now; }
        if (!--polls || (uint32_t)(now-start) >= cycles) {
            dma_fault_count=spi_dma_hw_remaining(); dma_fault_status=spi_hw_status();
            dma_fault_channel=spi_dma_hw_diagnostic();
            (void)spi_fail(UC3B_SPI_TIMEOUT); spi_abort(); return false;
        }
    }
    return !error_code;
}
void uc3b_spi_dma_end(void)
{
    if (!spi_hw_foreground()) { (void)spi_fail(UC3B_SPI_CONTEXT); return; }
    if (dma_running && !uc3b_spi_dma_wait(UINT32_MAX)) { return; }
    if (spi_dma_stop()) {
        if (dma_owned) { spi_dma_hw_unreserve(); dma_owned = false; }
    }
    else { (void)spi_fail(UC3B_SPI_HARDWARE); spi_abort(); }
}
