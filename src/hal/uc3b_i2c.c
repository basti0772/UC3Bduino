/* SPDX-License-Identifier: MIT */
#if defined(UC3B_WIRE_SOFTWARE) && UC3B_WIRE_SOFTWARE
#include "uc3b_i2c_soft.inc"
#else
#include "uc3b_i2c.h"
#include "uc3b_clock.h"
#include "uc3b_i2c_hw.h"

static bool fast_mode;
static bool active, clock_valid, timed_out;
static uint32_t cpu_hz, timeout_cycles, started, divider, low_divider, prescaler;

/* COUNT wrap is harmless for these sub-wrap intervals. The independent poll
 * budget also bounds a stalled COUNT. One deadline covers the entire frame. */
static bool expired(uint32_t *polls)
{
    if (--*polls && (uint32_t)(i2c_hw_count() - started) < timeout_cycles) { return false; }
    timed_out = true;
    return true;
}
bool uc3b_i2c_set_timeout(uint32_t us)
{
    if (!active || !i2c_hw_foreground() || !us || us > 1000000UL) { return false; }
    timeout_cycles = ((cpu_hz + 999999UL) / 1000000UL) * us;
    return true;
}
bool uc3b_i2c_set_clock(uint32_t hz)
{
    uint32_t half, pba = uc3b_clock_get_pba_hz();
    if (!active || !i2c_hw_foreground()) { return false; }
    clock_valid = false;
    if (hz < 1000UL || hz > 400000UL) { return false; }
    half = (pba + 2 * hz - 1) / (2 * hz);
    if (half <= 4) { return false; }
    /* 32059L 19.14.5: each half takes 4 + DIV * 2^CKDIV PBA cycles. */
    divider = half - 4;
    prescaler = 0;
    while (divider > 255 && prescaler < 7) {
        divider = (divider + 1) / 2;
        ++prescaler;
    }
    if (divider > 255) { return false; }
    low_divider = divider;
    if (hz > 100000UL && !prescaler) {
        /* Fast-mode tLOW >= 1.3 us. Preserve the requested period. */
        uint32_t low = (pba * 13UL + 9999999UL) / 10000000UL;
        if (low > half) {
            if (2 * half <= low + 4) { return false; }
            low_divider = low - 4;
            divider = 2 * half - low - 4;
        }
    }
    i2c_hw_clock(divider, low_divider, prescaler);
    fast_mode = hz > 100000UL;
    clock_valid = true;
    return true;
}
bool uc3b_i2c_begin(void)
{
    uint32_t polls;
    if (!i2c_hw_foreground()) { return false; }
    if (active) { return clock_valid; }
    cpu_hz = uc3b_clock_get_cpu_hz();
    if (cpu_hz < 1000000UL || cpu_hz > 60000000UL) { return false; }
    active = true;
    timed_out = false;
    uc3b_i2c_set_timeout(25000);
    i2c_hw_clock_enable();
    started = i2c_hw_count();
    polls = timeout_cycles + 1;
    while (!i2c_hw_clock_ready()) {
        if (expired(&polls)) { active = false; return false; }
    }
    i2c_hw_reset();
    if (!uc3b_i2c_set_clock(100000UL)) { active = false; return false; }
    i2c_hw_enable();
    i2c_hw_pins(true);
    return true;
}
void uc3b_i2c_end(void)
{
    if (!active || !i2c_hw_foreground()) { return; }
    i2c_hw_reset();
    i2c_hw_pins(false);
    clock_valid = active = false;
}

/* Single-master bus clear. Never drive a line high. Keep the failed
 * transaction visible to the caller, even when the bus becomes idle. */
static void bus_clear(void)
{
    unsigned n;
    if (!i2c_hw_scl_high() || i2c_hw_sda_high()) { return; }
    i2c_hw_reset();
    i2c_hw_gpio();
    for (n = 0; n < 9 && !i2c_hw_sda_high(); ++n) {
        i2c_hw_line(9, false);
        i2c_hw_delay(cpu_hz);
        i2c_hw_line(9, true);
        i2c_hw_delay(cpu_hz);
        if (!i2c_hw_scl_high()) { break; }
    }
    if (i2c_hw_scl_high() && i2c_hw_sda_high()) {
        i2c_hw_line(9, false);
        i2c_hw_line(10, false);
        i2c_hw_delay(cpu_hz);
        i2c_hw_line(9, true);
        i2c_hw_delay(cpu_hz);
        i2c_hw_line(10, true);
        i2c_hw_delay(cpu_hz);
    }
    i2c_hw_clock(divider, low_divider, prescaler);
    i2c_hw_enable();
    i2c_hw_pins(true);
}
static uint8_t prepare(uint8_t address)
{
    uint32_t polls = timeout_cycles + 1;
    if (!i2c_hw_foreground() || !active || !clock_valid || address < 8 || address > 0x77) {
        return UC3B_I2C_OTHER;
    }
    started = i2c_hw_count();
    while (!i2c_hw_bus_high()) {
        if (expired(&polls)) { bus_clear(); return UC3B_I2C_TIMEOUT; }
    }
    return UC3B_I2C_OK;
}
static uint8_t recover(uint8_t error)
{
    i2c_hw_reset();
    i2c_hw_clock(divider, low_divider, prescaler);
    i2c_hw_enable();
    return error;
}
/* Read SR once per poll (NACK/ARBLST clear on read). Service ready data in
 * the same short critical section so a USB IRQ cannot intervene between a
 * TXRDY check and THR, or between the penultimate RXRDY and STOP. */
static uint8_t transfer(const uint8_t *tx, uint8_t *rx, size_t count)
{
    size_t sent = tx ? 1 : 0, received = 0;
    bool address_acked = false;
    /* UC3B overrun erratum: RHR cannot stall the bus. Guard a single
     * fast frame from START, including the first RX byte. Release once
     * after <= 0.9 ms even if the slave stretches the clock. */
    bool guarded = fast_mode;
    uint32_t guard_cycles = cpu_hz / 1100UL;
    uint32_t saved = guarded ? uc3b_irq_save() : 0;
    uint32_t guard_start = i2c_hw_count();
    if (tx) { i2c_hw_send(tx[0]); }
    else { i2c_hw_start_read(count == 1); }
    uint32_t polls = timeout_cycles + 1;
    for (;;) {
        uint8_t error = UC3B_I2C_OK;
        bool done = false;
        uint32_t key = uc3b_irq_save();
        uint32_t status = i2c_hw_status();
        if (status & (AVR32_TWI_SR_ARBLST_MASK | AVR32_TWI_SR_OVRE_MASK)) {
            error = UC3B_I2C_OTHER;
        } else if (status & AVR32_TWI_SR_NACK_MASK) {
            error = address_acked ? UC3B_I2C_DATA_NACK : UC3B_I2C_ADDRESS_NACK;
        } else if (tx) {
            if (status & AVR32_TWI_SR_TXCOMP_MASK) {
                /* A late refill after automatic STOP would start another frame. */
                done = sent == count;
                if (!done) { error = UC3B_I2C_OTHER; }
            } else if (status & AVR32_TWI_SR_TXRDY_MASK) {
                address_acked = true;
                if (sent < count) { i2c_hw_send(tx[sent++]); }
            }
        } else {
            if ((status & AVR32_TWI_SR_RXRDY_MASK) && received < count) {
                rx[received++] = i2c_hw_receive();
                if (received + 1 == count) { i2c_hw_stop(); }
            }
            if (status & AVR32_TWI_SR_TXCOMP_MASK) {
                done = received == count;
                if (!done) { error = UC3B_I2C_OTHER; }
            }
        }
        uc3b_irq_restore(key);
        if (!error && expired(&polls)) { error = UC3B_I2C_TIMEOUT; }
        if (guarded && (done || error || (uint32_t)(i2c_hw_count() - guard_start) >= guard_cycles)) {
            uc3b_irq_restore(saved);
            guarded = false;
        }
        if (error) { return recover(error); }
        if (done) { return UC3B_I2C_OK; }
    }
}
uint8_t uc3b_i2c_write(uint8_t address, const uint8_t *data, size_t count)
{
    uint8_t error;
    if (!count || count > 32 || !data) { return UC3B_I2C_OTHER; }
    error = prepare(address);
    if (error) { return error; }
    i2c_hw_mode(address, false, 0, 0);
    return transfer(data, NULL, count);
}
uint8_t uc3b_i2c_read(uint8_t address, uint8_t *data, size_t count,
                      const uint8_t *prefix, uint8_t prefix_size)
{
    uint32_t iadr = 0;
    uint8_t i, error;
    if (count > 32 || !count || !data || prefix_size > 3 || (prefix_size && !prefix)) {
        return UC3B_I2C_OTHER;
    }
    error = prepare(address);
    if (error) { return error; }
    for (i = 0; i < prefix_size; ++i) { iadr = (iadr << 8) | prefix[i]; }
    i2c_hw_mode(address, true, iadr, prefix_size);
    return transfer(NULL, data, count);
}
bool uc3b_i2c_timeout_flag(void) { return timed_out; }
void uc3b_i2c_clear_timeout(void) { timed_out = false; }
bool uc3b_i2c_active(void) { return active && clock_valid; }

#endif
