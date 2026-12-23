/* SPDX-License-Identifier: MIT */
#ifndef UC3B_I2C_HW_H
#define UC3B_I2C_HW_H
#include "uc3b_device.h"
#include "uc3b_gpio.h"
#include "uc3b_irq.h"

typedef char twi_route_check[(AVR32_TWI_ADDRESS == 0xffff2c00UL && AVR32_TWI_CLK_PBA == 70
    && AVR32_TWI_SCL_0_0_PIN == 9 && AVR32_TWI_SCL_0_0_FUNCTION == 0
    && AVR32_TWI_SDA_0_0_PIN == 10 && AVR32_TWI_SDA_0_0_FUNCTION == 0) ? 1 : -1];

static inline bool i2c_hw_foreground(void)
{
    uint32_t sr = __builtin_mfsr(AVR32_SR);
    return ((sr & AVR32_SR_M_MASK) >> AVR32_SR_M_OFFSET) == AVR32_SR_M_SUP;
}
static inline uint32_t i2c_hw_count(void) { return __builtin_mfsr(AVR32_COUNT); }
static inline void i2c_hw_clock_enable(void)
{
    uint32_t key = uc3b_irq_save();
    AVR32_PM.pbamask |= 1UL << (AVR32_TWI_CLK_PBA % 32);
    uc3b_irq_restore(key);
}
static inline bool i2c_hw_clock_ready(void)
{ return (AVR32_PM.poscsr & AVR32_PM_POSCSR_MSKRDY_MASK) != 0; }

static inline void i2c_hw_pins(bool enable)
{
    const Uc3bGpioPin scl = {0, AVR32_TWI_SCL_0_0_PIN}, sda = {0, AVR32_TWI_SDA_0_0_PIN};
    if (enable) {
        uc3b_gpio_select_peripheral(scl, AVR32_TWI_SCL_0_0_FUNCTION);
        uc3b_gpio_select_peripheral(sda, AVR32_TWI_SDA_0_0_FUNCTION);
    } else {
        uc3b_gpio_config_input(scl);
        uc3b_gpio_config_input(sda);
    }
}
static inline bool i2c_hw_bus_high(void)
{
    const uint32_t pins = (1UL << AVR32_TWI_SCL_0_0_PIN) | (1UL << AVR32_TWI_SDA_0_0_PIN);
    return (AVR32_GPIO.port[0].pvr & pins) == pins;
}
static inline void i2c_hw_reset(void)
{
    AVR32_TWI.idr = 0xffffffffUL;
    AVR32_TWI.cr = AVR32_TWI_CR_SWRST_MASK;
    (void)AVR32_TWI.rhr; /* 32059L ch. 31: SWRST alone may leave RXRDY set. */
    (void)AVR32_TWI.sr;
}
static inline void i2c_hw_enable(void)
{ AVR32_TWI.cr = AVR32_TWI_CR_SVDIS_MASK | AVR32_TWI_CR_MSEN_MASK; }
static inline bool i2c_hw_scl_high(void) { return (AVR32_GPIO.port[0].pvr & (1UL << 9)) != 0; }
static inline bool i2c_hw_sda_high(void) { return (AVR32_GPIO.port[0].pvr & (1UL << 10)) != 0; }
static inline void i2c_hw_gpio(void)
{
    const uint32_t mask = (1UL << 9) | (1UL << 10);
    AVR32_GPIO.port[0].oderc = mask;
    AVR32_GPIO.port[0].ovrc = mask;
    AVR32_GPIO.port[0].gpers = mask;
}
static inline void i2c_hw_line(unsigned pin, bool release)
{
    if (release) { AVR32_GPIO.port[0].oderc = 1UL << pin; }
    else { AVR32_GPIO.port[0].oders = 1UL << pin; }
}
static inline void i2c_hw_delay(uint32_t hz)
{
    uint32_t start = i2c_hw_count(), budget = 1000;
    while ((uint32_t)(i2c_hw_count() - start) < (hz + 199999UL) / 200000UL && --budget) { }
}
static inline void i2c_hw_clock(uint32_t div, uint32_t low, uint32_t prescaler)
{
    AVR32_TWI.cwgr = (div << AVR32_TWI_CWGR_CHDIV_OFFSET) | (low << AVR32_TWI_CWGR_CLDIV_OFFSET)
        | (prescaler << AVR32_TWI_CWGR_CKDIV_OFFSET);
}
static inline void i2c_hw_mode(uint8_t address, bool read, uint32_t prefix, uint8_t bytes)
{
    AVR32_TWI.mmr = ((uint32_t)address << AVR32_TWI_MMR_DADR_OFFSET)
        | ((uint32_t)bytes << AVR32_TWI_MMR_IADRSZ_OFFSET) | (read ? AVR32_TWI_MMR_MREAD_MASK : 0);
    AVR32_TWI.iadr = prefix;
}
static inline void i2c_hw_start_read(bool single)
{ AVR32_TWI.cr = AVR32_TWI_CR_START_MASK | (single ? AVR32_TWI_CR_STOP_MASK : 0); }
static inline void i2c_hw_stop(void) { AVR32_TWI.cr = AVR32_TWI_CR_STOP_MASK; }
static inline uint32_t i2c_hw_status(void) { return AVR32_TWI.sr; }
static inline uint8_t i2c_hw_receive(void) { return (uint8_t)AVR32_TWI.rhr; }
static inline void i2c_hw_send(uint8_t byte) { AVR32_TWI.thr = byte; }
#endif
