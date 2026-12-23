/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#define UC3B_I2C_HW_H
#define AVR32_TWI_SR_TXCOMP_MASK 1
#define AVR32_TWI_SR_RXRDY_MASK 2
#define AVR32_TWI_SR_TXRDY_MASK 4
#define AVR32_TWI_SR_OVRE_MASK 64
#define AVR32_TWI_SR_NACK_MASK 256
#define AVR32_TWI_SR_ARBLST_MASK 512

static uint32_t cpu = 16000000, mock_pba = 12000000, ticks, div_reg, ckdiv_reg, internal_addr;
static bool foreground = true, clock_ready = true, bus_high = true, frozen, pins, single, reading;
static uint8_t chip, prefix_len, transmitted[32];
static unsigned resets, tx_count, rx_count, stop_at, status_index, status_count;
static const unsigned *script;
uint32_t uc3b_clock_get_cpu_hz(void) { return cpu; }
uint32_t uc3b_clock_get_pba_hz(void) { return mock_pba; }
static unsigned irq_depth, pulses, release_after, low_reg;
static bool scl = true;
static uint32_t uc3b_irq_save(void) { return irq_depth++; }
static void uc3b_irq_restore(uint32_t key) { assert(irq_depth == key + 1); irq_depth = key; }
static bool i2c_hw_foreground(void) { return foreground; }
static uint32_t i2c_hw_count(void) { if (!frozen) { ++ticks; } return ticks; }
static void i2c_hw_clock_enable(void) { }
static bool i2c_hw_clock_ready(void) { return clock_ready; }
static void i2c_hw_pins(bool enable) { pins = enable; }
static void i2c_hw_reset(void) { ++resets; }
static void i2c_hw_enable(void) { }
static bool i2c_hw_scl_high(void) { return scl; }
static bool i2c_hw_sda_high(void) { return bus_high; }
static void i2c_hw_gpio(void) { pulses = 0; }
static void i2c_hw_delay(uint32_t hz) { assert(hz == cpu); }
static void i2c_hw_line(unsigned pin, bool release)
{
    if (pin == 9 && release && ++pulses == release_after) { bus_high = true; }
}
static void i2c_hw_clock(uint32_t div, uint32_t low, uint32_t scale) { low_reg = low; div_reg = div; ckdiv_reg = scale; }
static bool i2c_hw_bus_high(void) { return bus_high; }
static void i2c_hw_mode(uint8_t addr, bool read, uint32_t prefix, uint8_t bytes)
{ chip = addr; reading = read; internal_addr = prefix; prefix_len = bytes; }
static void i2c_hw_start_read(bool one) { single = one; }
static void i2c_hw_stop(void) { stop_at = rx_count; }
static uint8_t i2c_hw_receive(void) { return (uint8_t)(0x80 + rx_count++); }
static void i2c_hw_send(uint8_t byte) { assert(tx_count < sizeof(transmitted)); transmitted[tx_count++] = byte; }
static uint32_t i2c_hw_status(void)
{ return status_index < status_count ? script[status_index++] : 0; }
#include "../src/hal/uc3b_i2c.c"
static void trace(const unsigned *statuses, unsigned n)
{
    script = statuses; status_count = n;
    status_index = tx_count = rx_count = stop_at = 0;
}
#define TRACE(a) trace(a, sizeof(a) / sizeof((a)[0]))
int main(void)
{
    const unsigned write3[] = {4, 0, 4, 4, 1};
    const unsigned read3[] = {0, 2, 2, 3};
    const unsigned read1[] = {3};
    const unsigned address_nack[] = {1 | 4 | 256};
    const unsigned data_nack[] = {4, 1 | 4 | 256};
    const unsigned arbitration[] = {512 | 1 | 4};
    const unsigned overrun[] = {64 | 2};
    const unsigned premature_stop[] = {1 | 4};
    uint8_t data[] = {0x12, 0x34, 0xab}, rx[3];
    unsigned before;
    foreground = false; assert(!uc3b_i2c_begin() && !pins); foreground = true;
    clock_ready = false; assert(!uc3b_i2c_begin() && uc3b_i2c_timeout_flag() && !pins);
    clock_ready = true;
    assert(uc3b_i2c_begin() && pins && !uc3b_i2c_timeout_flag());
    assert(div_reg == 56 && ckdiv_reg == 0); /* CPU 16 MHz, PBA 12 MHz. */
    assert(uc3b_i2c_set_clock(400000) && div_reg == 10 && low_reg == 12);
    mock_pba = 16000000;
    assert(uc3b_i2c_set_clock(400000) && div_reg == 15 && low_reg == 17);
    TRACE(read3);
    assert(!uc3b_i2c_read(0x50, rx, 3, NULL, 0) && !irq_depth);
    TRACE(overrun);
    assert(uc3b_i2c_read(0x50, rx, 3, NULL, 0) == 4 && !irq_depth);
    assert(uc3b_i2c_set_clock(100000) && div_reg == 76 && ckdiv_reg == 0);
    assert(uc3b_i2c_set_clock(1000) && div_reg == 250 && ckdiv_reg == 5);
    assert(!uc3b_i2c_set_clock(400001) && !uc3b_i2c_active());
    assert(uc3b_i2c_set_clock(99000) && div_reg == 77);
    assert(!uc3b_i2c_set_timeout(0) && !uc3b_i2c_set_timeout(1000001));
    assert(uc3b_i2c_set_timeout(100));
    assert(uc3b_i2c_write(0x50, NULL, 0) == 4 && !tx_count);
    assert(uc3b_i2c_write(0x78, data, 1) == 4 && !tx_count);
    TRACE(write3);
    assert(!uc3b_i2c_write(0x50, data, 3) && tx_count == 3 && !reading && chip == 0x50);
    assert(transmitted[0] == 0x12 && transmitted[1] == 0x34 && transmitted[2] == 0xab);
    TRACE(read3); ticks = UINT32_MAX - 2;
    assert(!uc3b_i2c_read(0x51, rx, 3, data, 3) && reading && chip == 0x51);
    assert(!single && stop_at == 2 && prefix_len == 3 && internal_addr == 0x1234ab);
    assert(rx[0] == 0x80 && rx[2] == 0x82);
    TRACE(read1);
    assert(!uc3b_i2c_read(0x57, rx, 1, NULL, 0) && single && !stop_at && !prefix_len);
    TRACE(address_nack);
    assert(uc3b_i2c_read(0x50, rx, 1, NULL, 0) == 2 && !rx_count);
    TRACE(data_nack);
    assert(uc3b_i2c_write(0x50, data, 3) == 3 && tx_count == 2);
    TRACE(arbitration);
    assert(uc3b_i2c_write(0x50, data, 3) == 4 && tx_count == 1);
    TRACE(premature_stop);
    assert(uc3b_i2c_write(0x50, data, 3) == 4 && tx_count == 1);
    TRACE(overrun);
    assert(uc3b_i2c_read(0x50, rx, 3, data, 1) == 4 && !rx_count);
    trace(NULL, 0); bus_high = false;
    assert(uc3b_i2c_write(0x50, data, 1) == 5 && !tx_count);
    assert(pulses == 9 && !tx_count);
    scl = false; pulses = 0;
    assert(uc3b_i2c_write(0x50, data, 1) == 5 && !pulses);
    scl = true; release_after = 3;
    assert(uc3b_i2c_write(0x50, data, 1) == 5 && pulses == 4 && bus_high);
    frozen = true; before = resets;
    assert(uc3b_i2c_read(0x50, rx, 1, NULL, 0) == 5 && resets == before + 1);
    assert(uc3b_i2c_timeout_flag() && div_reg == 77);
    frozen = false; uc3b_i2c_clear_timeout(); TRACE(read1);
    assert(!uc3b_i2c_read(0x50, rx, 1, NULL, 0) && !uc3b_i2c_timeout_flag());
    uc3b_i2c_end(); assert(!pins && !uc3b_i2c_active());
    puts("PASS: TWI clocks, THR, IADR, single/multi-byte STOP, faults and bounded recovery");
    return 0;
}
