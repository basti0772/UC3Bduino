/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#define UC3B_SPI_HW_H
#define UC3B_SPI_DMA_HW_H
#define SPI_HW_OVERRUN 8UL
#define SPI_HW_TDRE 2UL
#define SPI_HW_RDRF 1UL
#define SPI_HW_EMPTY 0x200UL
#define SPI_HW_ENABLED 0x10000UL
#define SPI_HW_ERRORS 0x0cUL
static uint32_t mock_cpu = 12000000, mock_pba = 12000000, tick, mock_status, mock_csr, status_reads;
static unsigned int resets, writes, clock_calls, pins_on, pins_off, configurations;
static bool foreground = true, clock_ready = true, frozen_count, no_receive, no_empty, fault;
static bool loopback;
static uint8_t raw_tx, raw_rx;
static bool dma_available = true, dma_enabled, dma_fault, dma_stuck;
static bool dma_finishes_on_counter_read;
static uint32_t dma_count;
static uint32_t dma_reload_count;
static const void *dma_reload_source;
static unsigned int dma_pid;
static const void *dma_source;
static void spi_dma_hw_clock_enable(void) { }
static bool spi_dma_hw_clock_ready(void) { return clock_ready; }
static bool spi_dma_hw_available(void) { return dma_available; }
static void spi_dma_hw_prepare(void) { dma_count=0; dma_fault=false; dma_pid=12; }
static void spi_dma_hw_start(const void *p, uint16_t n) { assert(dma_pid==12); dma_source=p; dma_count=n; dma_enabled=true; }
static uint32_t spi_dma_hw_remaining(void) {
    if (dma_finishes_on_counter_read) {
        dma_count=0; mock_status &= ~SPI_HW_EMPTY; dma_finishes_on_counter_read=false;
    }
    return dma_count;
}
static uint32_t spi_dma_hw_reload_remaining(void) { return dma_reload_count; }
static void spi_dma_hw_queue(const void *p,uint16_t n) {
    assert(!dma_reload_count); dma_reload_source=p; dma_reload_count=n;
}
static bool spi_dma_hw_error(void) { return dma_fault; }
static void spi_dma_hw_disable(void) { if (!dma_stuck) { dma_enabled=false; } }
static bool spi_dma_hw_enabled(void) { return dma_enabled; }
static uint32_t spi_dma_hw_diagnostic(void) { return dma_enabled?1UL:0; }
static void spi_dma_hw_release(void) { dma_count=dma_reload_count=0; dma_fault=false; }
static void spi_dma_hw_unreserve(void) { dma_pid=0; }
uint32_t uc3b_clock_get_cpu_hz(void) { return mock_cpu; }
uint32_t uc3b_clock_get_pba_hz(void) { return mock_pba; }
static bool spi_hw_foreground(void) { return foreground; }
static uint32_t spi_hw_count(void) { if (!frozen_count) { tick += 100; } return tick; }
static void spi_hw_clock_enable(void) { ++clock_calls; }
static bool spi_hw_clock_ready(void) { return clock_ready; }
static void spi_hw_reset(void) { assert(clock_ready); ++resets; mock_status = 0; }
static void spi_hw_mode(bool value) { loopback = value; }
static void spi_hw_configure(uint32_t value) { ++configurations; mock_csr = value; }
static void spi_hw_enable(void) { mock_status = SPI_HW_ENABLED | SPI_HW_TDRE | SPI_HW_EMPTY; }
static uint32_t spi_hw_status(void) { ++status_reads; return mock_status; }
static void spi_hw_write(uint8_t value)
{
    ++writes; raw_tx = value; raw_rx = (uint8_t)(value ^ 0x12);
    mock_status = SPI_HW_ENABLED | SPI_HW_TDRE | (no_receive ? 0 : SPI_HW_RDRF)
        | (no_empty ? 0 : SPI_HW_EMPTY) | (fault ? SPI_HW_ERRORS : 0);
}
static uint8_t spi_hw_read(void) { mock_status &= ~SPI_HW_RDRF; return raw_rx; }
static void spi_hw_pins(bool enable, uint8_t r) { assert(r<3); if (enable) { ++pins_on; } else { ++pins_off; } }
#include "../src/hal/uc3b_spi.c"

static uint8_t reversed(uint8_t value)
{
    unsigned int i; uint8_t result = 0;
    for (i = 0; i < 8; ++i) { result = (uint8_t)((result << 1) | (value & 1)); value >>= 1; }
    return result;
}
int main(void)
{
    uint8_t rx = 0x33;
    unsigned int i, m, before;
    assert(!uc3b_spi_transfer(0, &rx) && writes == 0 && rx == 0x33);
    foreground = false;
    assert(!uc3b_spi_begin() && clock_calls == 0);
    foreground = true; clock_ready = false;
    assert(!uc3b_spi_begin() && resets == 0 && pins_on == 0);
    assert(!uc3b_spi_select_route(3));
    assert(uc3b_spi_select_route(2) && uc3b_spi_route()==2);
    clock_ready = true;
    assert(uc3b_spi_begin() && mock_csr == 0x302 && pins_on == 1);
    assert(!uc3b_spi_select_route(0) && uc3b_spi_error()==UC3B_SPI_BUSY);
    uc3b_spi_clear_error();
    assert(uc3b_spi_exchange(NULL,&rx,1,0x55) && rx==0x47);
    assert(uc3b_spi_exchange(&rx,NULL,1,0) && raw_tx==0x47);
    assert(uc3b_spi_exchange(&rx,&rx,1,0) && rx==0x55);
    rx=0x33;
    before = resets;
    assert(uc3b_spi_begin() && resets == before);
    for (m = 0; m < 4; ++m) {
        assert(uc3b_spi_configure(1000000, false, (uint8_t)m));
        assert(mock_csr == (12UL << 8) + (m >= 2 ? 1UL : 0) + (m % 2 ? 0 : 2UL));
    }
    assert(uc3b_spi_configure(UINT32_MAX, false, 0) && mock_csr == 0x202);
    assert(uc3b_spi_clock_hz() == 6000000);
    assert(uc3b_spi_configure(5000000, false, 0) && uc3b_spi_clock_hz() == 4000000);
    assert(uc3b_spi_configure(47059, false, 0) && (mock_csr >> 8) == 255);
    before = configurations;
    assert(!uc3b_spi_configure(47058, false, 0) && configurations == before);
    before = writes;
    uc3b_spi_clear_error();
    assert(!uc3b_spi_transfer(0, &rx) && writes == before); /* Not stale settings. */
    assert(uc3b_spi_begin() && uc3b_spi_clock_hz() == 4000000 && !uc3b_spi_error());
    assert(!uc3b_spi_configure(0, false, 0));
    assert(!uc3b_spi_configure(1000000, false, 4));
    mock_pba = 0; assert(!uc3b_spi_configure(1000000, false, 0)); mock_pba = 12000000;
    mock_cpu = 6000000; assert(!uc3b_spi_configure(1000000, false, 0)); mock_cpu = 12000000;
    assert(uc3b_spi_configure(1000000, false, 0));
    for (i = 0; i < 256; ++i) {
        assert(uc3b_spi_transfer((uint8_t)i, &rx));
        assert(raw_tx == i && rx == (i ^ 0x12));
    }
    assert(uc3b_spi_configure(1000000, true, 0));
    for (i = 0; i < 256; ++i) {
        assert(uc3b_spi_transfer((uint8_t)i, &rx));
        assert(raw_tx == reversed((uint8_t)i) && rx == (i ^ 0x48));
    }
    assert(uc3b_spi_loopback(true) && loopback);
    assert(uc3b_spi_loopback(false) && !loopback);
    before = writes; foreground = false;
    assert(!uc3b_spi_transfer(0, &rx) && writes == before);
    uc3b_spi_end(); assert(uc3b_spi_active()); foreground = true;
    assert(uc3b_spi_configure(1000000, false, 0));
    assert(!uc3b_spi_transfer(0, 0) && writes == before);
    uc3b_spi_clear_error();
    tick = UINT32_MAX - 500; no_receive = true;
    assert(!uc3b_spi_transfer(0, &rx) && uc3b_spi_error() == UC3B_SPI_TIMEOUT);
    assert(!uc3b_spi_active() && pins_off != 0 && uc3b_spi_clock_hz() == 0);
    no_receive = false;
    assert(uc3b_spi_begin());
    no_empty = true;
    assert(!uc3b_spi_transfer(0, &rx) && uc3b_spi_error() == UC3B_SPI_TIMEOUT);
    no_empty = false;
    assert(uc3b_spi_begin());
    fault = true;
    assert(!uc3b_spi_transfer(0, &rx) && uc3b_spi_error() == UC3B_SPI_HARDWARE);
    fault = false;
    assert(uc3b_spi_begin());
    mock_status &= ~SPI_HW_ENABLED; /* TDRE may still be set on affected silicon. */
    before = writes;
    assert(!uc3b_spi_transfer(0, &rx) && writes == before);
    assert(uc3b_spi_begin());
    mock_status &= ~SPI_HW_TDRE;
    before = writes;
    assert(!uc3b_spi_transfer(0, &rx) && writes == before && uc3b_spi_error() == UC3B_SPI_TIMEOUT);
    assert(uc3b_spi_begin());
    no_receive = frozen_count = true; status_reads = 0;
    assert(!uc3b_spi_transfer(0, &rx) && status_reads <= SPI_POLL_LIMIT + 2);
    no_receive = frozen_count = false;
    mock_cpu = mock_pba = 115200;
    assert(uc3b_spi_begin() && uc3b_spi_clock_hz() == 57600);
    assert(uc3b_spi_configure(452, false, 0) && (mock_csr >> 8) == 255);
    assert(uc3b_spi_transfer(0x55, &rx));
    {
        const uint32_t clocks[] = {8000000UL,12000000UL,16000000UL,60000000UL};
        const uint32_t requests[] = {1000000UL,4000000UL,8000000UL,12000000UL,UINT32_MAX};
        unsigned int c, r;
        for (c = 0; c < sizeof(clocks)/sizeof(clocks[0]); ++c) {
            mock_cpu = mock_pba = clocks[c];
            for (r = 0; r < sizeof(requests)/sizeof(requests[0]); ++r) {
                uint32_t divider = mock_pba / requests[r] + (mock_pba % requests[r] != 0);
                if (divider < 2) { divider = 2; }
                assert(uc3b_spi_configure(requests[r], false, 0));
                assert((mock_csr >> 8) == divider);
                assert(uc3b_spi_clock_hz() == mock_pba/divider && uc3b_spi_clock_hz() <= requests[r]);
                assert(uc3b_spi_transfer(0x55, &rx) && raw_tx == 0x55 && rx == 0x47);
            }
        }
    }
    uc3b_spi_end(); before = resets; uc3b_spi_end();
    assert(!uc3b_spi_active() && resets == before);
#ifndef TEST_DMA_HZ
#define TEST_DMA_HZ 12000000
#endif
    mock_cpu=mock_pba=TEST_DMA_HZ;
    assert(uc3b_spi_begin());
    dma_available=false;
    assert(!uc3b_spi_dma_begin() && uc3b_spi_error()==UC3B_SPI_BUSY);
    dma_available=true; uc3b_spi_clear_error();
    assert(uc3b_spi_dma_begin() && uc3b_spi_dma_begin());
    foreground=false;
    assert(!uc3b_spi_dma_transfer((void*)4,1) && !dma_running);
    assert(!uc3b_spi_dma_wait(10));
    uc3b_spi_dma_end(); assert(dma_owned);
    foreground=true;uc3b_spi_clear_error();
    assert(uc3b_spi_dma_transfer(0,0) && !uc3b_spi_dma_busy());
    assert(uc3b_spi_dma_transfer((void*)4,1)); dma_finishes_on_counter_read=true;
    assert(uc3b_spi_dma_busy()); /* Reject stale TXEMPTY from before final TDR write. */
    mock_status |= SPI_HW_EMPTY; assert(!uc3b_spi_dma_busy());
    assert(!uc3b_spi_dma_transfer(0,1)); uc3b_spi_clear_error();
    assert(!uc3b_spi_dma_transfer((void*)(uintptr_t)0x80002000UL,65536)); uc3b_spi_clear_error();
    assert(!uc3b_spi_dma_transfer((void*)(uintptr_t)0x7fffUL,2)); uc3b_spi_clear_error();
    assert(!uc3b_spi_dma_transfer((void*)(uintptr_t)0x8003ffffUL,2)); uc3b_spi_clear_error();
    assert(!uc3b_spi_dma_transfer((void*)(uintptr_t)0xffff0000UL,1)); uc3b_spi_clear_error();
    assert(uc3b_spi_dma_buffer_valid((void*)4,0x7ffc));
    assert(!uc3b_spi_dma_buffer_valid((void*)4,0x7ffd));
    assert(uc3b_spi_dma_buffer_valid((void*)(uintptr_t)0x80002000UL,0x3e000));
    assert(!uc3b_spi_dma_buffer_valid((void*)(uintptr_t)0x80002000UL,0x3e001));
    assert(uc3b_spi_configure(1000000,true,0));
    assert(!uc3b_spi_dma_transfer((void*)4,1)); uc3b_spi_clear_error();
    for (m=0;m<4;++m) {
        assert(uc3b_spi_configure(1000000,false,(uint8_t)m));
        assert(uc3b_spi_dma_transfer((void*)5,1024) && dma_source==(void*)5);
        assert(uc3b_spi_dma_busy()); /* TXEMPTY alone is insufficient. */
        assert(!uc3b_spi_dma_wait(0) && dma_running);
        assert(!uc3b_spi_transfer(0,&rx));
        assert(!uc3b_spi_configure(4000000,false,0));
        assert(!uc3b_spi_loopback(true)); uc3b_spi_clear_error();
        dma_count=0; mock_status &= ~SPI_HW_EMPTY;
        assert(uc3b_spi_dma_busy()); /* Counter zero alone is insufficient. */
        mock_status |= SPI_HW_EMPTY | SPI_HW_OVERRUN;
        assert(!uc3b_spi_dma_busy()); mock_status &= ~SPI_HW_OVERRUN;
        assert(!dma_enabled && uc3b_spi_dma_wait(100));
        assert(uc3b_spi_transfer(0x55,&rx));
    }
    assert(uc3b_spi_dma_transfer((void*)(uintptr_t)0x80002001UL,65535));
    tick=UINT32_MAX-100; dma_started=tick;
    assert(!uc3b_spi_dma_wait(1) && !dma_running && !uc3b_spi_active());
    assert(uc3b_spi_begin() && uc3b_spi_dma_begin());
    assert(uc3b_spi_dma_transfer((void*)4,16)); dma_fault=true;
    before=resets;
    assert(!uc3b_spi_dma_busy() && uc3b_spi_error()==UC3B_SPI_HARDWARE && resets>before);
    assert(uc3b_spi_begin() && uc3b_spi_dma_begin());
    assert(uc3b_spi_dma_transfer((void*)4,16)); frozen_count=true;
    assert(!uc3b_spi_dma_wait(1000) && !dma_running); frozen_count=false;
    assert(uc3b_spi_begin() && uc3b_spi_dma_begin());
    assert(uc3b_spi_dma_transfer((void*)4,16)); dma_stuck=true; dma_fault=true;
    assert(uc3b_spi_dma_busy() && dma_running && dma_owned && !uc3b_spi_active());
    assert(!uc3b_spi_begin()); dma_stuck=false;
    assert(!uc3b_spi_dma_busy() && !dma_owned);
    assert(uc3b_spi_begin() && uc3b_spi_dma_begin());
    uc3b_spi_dma_end(); assert(!dma_owned && !dma_pid && uc3b_spi_transfer(0,&rx));
    assert(uc3b_spi_dma_begin() && uc3b_spi_dma_transfer((void*)4,16));
    uc3b_spi_end(); assert(!dma_running && !dma_owned && !uc3b_spi_active());
    assert(uc3b_spi_begin() && uc3b_spi_dma_begin());
    assert(uc3b_spi_dma_released_buffers()==0);
    assert(uc3b_spi_dma_transfer((void*)4,512) && dma_active_ticket==1);
    assert(uc3b_spi_dma_queue((void*)1024,512) && dma_reload_source==(void*)1024);
    assert(!uc3b_spi_dma_queue((void*)2048,512) && dma_reload_count==512);
    uc3b_spi_clear_error();
    assert(uc3b_spi_dma_released_buffers()==0);
    /* Hardware reloads MAR/TCR and clears MARR/TCRR, without a software stop. */
    dma_source=dma_reload_source;dma_count=dma_reload_count;dma_reload_count=0;
    assert(uc3b_spi_dma_released_buffers()==1 && dma_running && dma_enabled);
    assert(uc3b_spi_dma_queue((void*)4,512));
    dma_count=0; /* Queued source still pending: don't release ticket 3. */
    assert(uc3b_spi_dma_released_buffers()==1);
    dma_source=dma_reload_source;dma_count=dma_reload_count;dma_reload_count=0;
    assert(uc3b_spi_dma_released_buffers()==2);
    dma_count=0;mock_status &= ~SPI_HW_EMPTY;
    assert(uc3b_spi_dma_released_buffers()==3 && uc3b_spi_dma_busy());
    mock_status |= SPI_HW_EMPTY;assert(uc3b_spi_dma_wait(100));
    assert(uc3b_spi_dma_queue((void*)4,512) && dma_active_ticket==4); /* Idle restart. */
    assert(!uc3b_spi_dma_queue(0,512));uc3b_spi_clear_error();
    assert(uc3b_spi_dma_queue((void*)1024,512));
    dma_fault=true;assert(!uc3b_spi_dma_busy() && uc3b_spi_dma_released_buffers()==5);
    assert(uc3b_spi_begin() && uc3b_spi_dma_begin());
    assert(uc3b_spi_dma_released_buffers()==0);
    dma_submitted=dma_released=UINT32_MAX-1;
    assert(uc3b_spi_dma_transfer((void*)4,512) && dma_active_ticket==UINT32_MAX);
    assert(uc3b_spi_dma_queue((void*)1024,512) && dma_queued_ticket==0);
    dma_count=dma_reload_count;dma_reload_count=0;
    assert(uc3b_spi_dma_released_buffers()==UINT32_MAX);
    dma_count=0;assert(uc3b_spi_dma_wait(100) && uc3b_spi_dma_released_buffers()==0);
    uc3b_spi_end();
    puts("PASS: PDCA reload chaining, queued ownership, idle restart, source release before shifter completion and abort release");
    puts("PASS: PDCA byte lengths, memory bounds, ownership, modes, shifter completion, abort and frozen/wrapped deadlines");
    puts("PASS: SPI modes/dividers, all-byte bit reversal, timeout/wrap/frozen counter, errors, context and recovery (mock MMIO)");
    return 0;
}
