/* SPDX-License-Identifier: MIT */
#ifndef UC3B_SPI_DMA_HW_H
#define UC3B_SPI_DMA_HW_H
#include "uc3b_device.h"
#include "uc3b_irq.h"

/* 32059L ch16, uc3b0256.h and pdca_102.h. Channel 0 is reserved while enabled. */
typedef char spi_pdca_layout[(AVR32_PDCA_ADDRESS == 0xffff0000UL &&
    AVR32_PDCA_CHANNEL_LENGTH == 7 && AVR32_PDCA_PID_SPI_TX == 12 &&
    AVR32_PDCA_CLK_HSB == 36 && AVR32_PDCA_CLK_PBA == 66 &&
    sizeof(avr32_pdca_channel_t) == 0x40 &&
    __builtin_offsetof(avr32_pdca_channel_t, mar) == 0 &&
    __builtin_offsetof(avr32_pdca_channel_t, psr) == 4 &&
    __builtin_offsetof(avr32_pdca_channel_t, tcr) == 8 &&
    __builtin_offsetof(avr32_pdca_channel_t, marr) == 12 &&
    __builtin_offsetof(avr32_pdca_channel_t, tcrr) == 16 &&
    __builtin_offsetof(avr32_pdca_channel_t, cr) == 20 &&
    __builtin_offsetof(avr32_pdca_channel_t, mr) == 24 &&
    __builtin_offsetof(avr32_pdca_channel_t, sr) == 28 &&
    __builtin_offsetof(avr32_pdca_channel_t, isr) == 44) ? 1 : -1];

static inline void spi_dma_hw_clock_enable(void) {
    uint32_t key = uc3b_irq_save();
    AVR32_PM.hsbmask |= 1UL << (AVR32_PDCA_CLK_HSB % 32);
    AVR32_PM.pbamask |= 1UL << (AVR32_PDCA_CLK_PBA % 32);
    uc3b_irq_restore(key);
}
static inline bool spi_dma_hw_clock_ready(void) { return (AVR32_PM.poscsr & AVR32_PM_POSCSR_MSKRDY_MASK) != 0; }
static inline bool spi_dma_hw_available(void) {
    unsigned int i;
    for (i=0; i<AVR32_PDCA_CHANNEL_LENGTH; ++i) {
        volatile avr32_pdca_channel_t *c = &AVR32_PDCA.channel[i];
        bool occupied = (c->sr & AVR32_PDCA_SR_TEN_MASK) || c->tcr || c->tcrr || c->imr;
        /* Errata forbids duplicate PIDs even on a currently disabled channel. */
        if ((i == 0 && occupied) || (i != 0 && c->psr == AVR32_PDCA_PID_SPI_TX)) { return false; }
    }
    return true;
}
static inline void spi_dma_hw_prepare(void) {
    AVR32_PDCA.channel[0].idr = 0xffffffffUL;
    AVR32_PDCA.channel[0].cr = AVR32_PDCA_CR_ECLR_MASK;
    AVR32_PDCA.channel[0].tcr = 0;
    AVR32_PDCA.channel[0].tcrr = 0;
    AVR32_PDCA.channel[0].marr = 0;
    AVR32_PDCA.channel[0].psr = AVR32_PDCA_PID_SPI_TX;
    AVR32_PDCA.channel[0].mr = AVR32_PDCA_MR_SIZE_BYTE;
}
static inline void spi_dma_hw_start(const void *buffer, uint16_t length) {
    AVR32_PDCA.channel[0].mar = (uint32_t)(uintptr_t)buffer;
    AVR32_PDCA.channel[0].tcr = length;
    __asm__ __volatile__("sync 0" ::: "memory");
    AVR32_PDCA.channel[0].cr = AVR32_PDCA_CR_TEN_MASK;
}
static inline uint32_t spi_dma_hw_remaining(void) { return AVR32_PDCA.channel[0].tcr; }
static inline uint32_t spi_dma_hw_reload_remaining(void) { return AVR32_PDCA.channel[0].tcrr; }
static inline void spi_dma_hw_queue(const void *buffer, uint16_t length) {
    AVR32_PDCA.channel[0].marr = (uint32_t)(uintptr_t)buffer;
    __asm__ __volatile__("sync 0" ::: "memory");
    /* With TCR==0 this reloads immediately; otherwise at the next boundary. */
    AVR32_PDCA.channel[0].tcrr = length;
    __asm__ __volatile__("sync 0" ::: "memory");
}
static inline bool spi_dma_hw_error(void) { return (AVR32_PDCA.channel[0].isr & AVR32_PDCA_ISR_TERR_MASK) != 0; }
static inline void spi_dma_hw_disable(void) {
    AVR32_PDCA.channel[0].cr = AVR32_PDCA_CR_TDIS_MASK;
    /* SPI/PDCA errata: disable PDCA before stopping SPI, with two NOPs. */
    __asm__ __volatile__("nop\n\tnop" ::: "memory");
}
static inline bool spi_dma_hw_enabled(void) { return (AVR32_PDCA.channel[0].sr & AVR32_PDCA_SR_TEN_MASK) != 0; }
static inline uint32_t spi_dma_hw_diagnostic(void) {
    return (AVR32_PDCA.channel[0].sr & 1UL) |
        (AVR32_PDCA.channel[0].psr << 8) | (AVR32_PDCA.channel[0].isr << 16) |
        ((AVR32_PM.hsbmask & (1UL << 4)) ? (1UL << 30) : 0) |
        ((AVR32_PM.pbamask & (1UL << 2)) ? (1UL << 31) : 0);
}
static inline void spi_dma_hw_release(void) {
    AVR32_PDCA.channel[0].tcr = 0;
    AVR32_PDCA.channel[0].tcrr = 0;
    AVR32_PDCA.channel[0].cr = AVR32_PDCA_CR_ECLR_MASK;
    __asm__ __volatile__("sync 0" ::: "memory");
}
static inline void spi_dma_hw_unreserve(void) { AVR32_PDCA.channel[0].psr = 0; }
#endif
