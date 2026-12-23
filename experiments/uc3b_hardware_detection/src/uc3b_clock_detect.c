// SPDX-License-Identifier: MIT
#include "uc3b_clock_detect.h"

uint32_t clock_classify(const uint32_t *samples, uint32_t *mean)
{
    unsigned i;
    uint32_t lo = 18000000UL, hi = 0, sum = 0;
    *mean = 0;
    for (i=0; i<5; ++i) {
        uint32_t s = samples[i];
        if (s < 7200000UL || s > 17600000UL) return 0;
        if (s < lo) lo = s;
        if (s > hi) hi = s;
        sum += s;
    }
    *mean = sum / 5;
    if (hi - lo > *mean / 50) return 0;
    for (i=8; i<=16; i+=4) {
        if (lo >= i*900000UL && hi <= i*1100000UL) return i*1000000UL;
    }
    return 0;
}

#ifndef DETECT_HOST
#include "uc3b_device.h"
#include "uc3b_clock.h"
#include "uc3b_irq.h"
#include "uc3b_system_timer.h"

#define CPU_HZ 48000000UL
#define CYCLES() ((uint32_t)__builtin_mfsr(AVR32_COUNT))
#define RTC_FLAGS (AVR32_RTC_CTRL_CLKEN_MASK | AVR32_RTC_CTRL_EN_MASK | (3UL << AVR32_RTC_CTRL_PSEL_OFFSET))
#define USB_CLK (AVR32_PM_GCCTRL_PLLSEL_MASK | AVR32_PM_GCCTRL_CEN_MASK)
static uint32_t ratio, last, millis_now;
static bool running;

static bool pm_ready(uint32_t mask)
{
    unsigned n;
    for (n=0; n<200000; ++n) if (AVR32_PM.poscsr & mask) return true;
    return false;
}

static bool rtc_ready(void)
{
    unsigned n;
    for (n=0; n<100000; ++n) if (!(AVR32_RTC.ctrl & AVR32_RTC_CTRL_BUSY_MASK)) return true;
    return false;
}

static void select_main(uint32_t sel)
{
    AVR32_PM.mcctrl = (AVR32_PM.mcctrl & ~AVR32_PM_MCCTRL_MCSEL_MASK)
                    | (sel << AVR32_PM_MCCTRL_MCSEL_OFFSET);
}

/* Bound both elapsed cycles and reads. A missed edge invalidates this sample.
 * RCSYS nominal at 25 C = 112 kHz. RTC /16, 140 periods = 20 ms nominal.
 * COUNT delta times 50 is Hz before switching to PLL0. */
static bool measure(uint32_t *hz, uint32_t divisor)
{
    unsigned i;
    uint32_t base = AVR32_RTC.val, t = CYCLES(), now, delta;
    for (i=0; i<100000; ++i) {
        now = AVR32_RTC.val;
        if (now != base) break;
        if (CYCLES() - t > 200000UL) return false;
    }
    if (i == 100000) return false;
    base = now;
    t = CYCLES();
    for (i=0; i<500000; ++i) {
        now = AVR32_RTC.val - base;
        delta = CYCLES() - t;
        if (delta > 2000000UL || now > 140) return false;
        if (now == 140) {
            *hz = delta * 50UL / divisor;
            return true;
        }
    }
    return false;
}

bool clock_locked(void)
{
    return running && (AVR32_PM.poscsr & AVR32_PM_POSCSR_LOCK0_MASK)
        && (AVR32_PM.mcctrl & AVR32_PM_MCCTRL_MCSEL_MASK) == AVR32_PM_MCCTRL_MCSEL_PLL0;
}

bool clock_detect(clock_info *info)
{
    unsigned i;
    select_main(AVR32_PM_MCCTRL_MCSEL_SLOW);
    if (AVR32_PM.cksel) {
        if (!pm_ready(AVR32_PM_POSCSR_CKRDY_MASK)) return false;
        AVR32_PM.cksel = 0;
        if (!pm_ready(AVR32_PM_POSCSR_CKRDY_MASK)) return false;
    }
    AVR32_PM.gcctrl[AVR32_PM_GCLK_USBB] = 0;
    AVR32_PM.pll[0] = 0;
    AVR32_PM.mcctrl &= ~AVR32_PM_MCCTRL_OSC0EN_MASK;
    AVR32_PM.oscctrl0 = (AVR32_PM_OSCCTRL0_MODE_CRYSTAL_G3 << AVR32_PM_OSCCTRL0_MODE_OFFSET)
        | (AVR32_PM_OSCCTRL0_STARTUP_16384_RCOSC << AVR32_PM_OSCCTRL0_STARTUP_OFFSET);
    AVR32_PM.mcctrl |= AVR32_PM_MCCTRL_OSC0EN_MASK;
    if (!pm_ready(AVR32_PM_POSCSR_OSC0RDY_MASK)) return false;
    select_main(AVR32_PM_MCCTRL_MCSEL_OSC0);
    if (!rtc_ready()) return false;
    /* Factory DFU left TOP=40 on the test board. Own the full counter
     * before measuring 140 edges, including after a warm handoff. */
    AVR32_RTC.ctrl = RTC_FLAGS & ~AVR32_RTC_CTRL_EN_MASK;
    if (!rtc_ready()) return false;
    AVR32_RTC.top = 0xffffffffUL;
    if (!rtc_ready() || AVR32_RTC.top != 0xffffffffUL) return false;
    AVR32_RTC.val = 0;
    if (!rtc_ready()) return false;
    AVR32_RTC.ctrl = RTC_FLAGS | AVR32_RTC_CTRL_PCLR_MASK;
    if (!rtc_ready()) return false;
    for (i=0; i<5; ++i) if (!measure(&info->samples[i],1)) return false;
    info->xtal = clock_classify(info->samples, &info->estimate);
    if (!info->xtal) return false;
    ratio = CPU_HZ / info->xtal;
    AVR32_FLASHC.fcr |= AVR32_FLASHC_FCR_FWS_MASK;
    if (!(AVR32_FLASHC.fcr & AVR32_FLASHC_FCR_FWS_MASK)) return false;
    AVR32_PM.pll[0] = ((ratio-1) << AVR32_PM_PLL0_PLLMUL_OFFSET)
        | (3UL << AVR32_PM_PLL0_PLLOPT_OFFSET) | AVR32_PM_PLL0_PLLCOUNT_MASK
        | AVR32_PM_PLL0_PLLEN_MASK;
    if (!pm_ready(AVR32_PM_POSCSR_LOCK0_MASK)) {
        AVR32_PM.pll[0] = 0;
        return false;
    }
    select_main(AVR32_PM_MCCTRL_MCSEL_PLL0);
    last = CYCLES();
    running = true;
    return clock_locked();
}

uint32_t clock_measure_live(void)
{
    uint32_t hz = 0;
    if (!clock_locked() || !measure(&hz,ratio)) return 0;
    return hz;
}

/* Called continuously in foreground, including when CDC is closed. */
uint32_t uc3b_system_timer_millis(void)
{
    uint32_t key = uc3b_irq_save();
    uint32_t elapsed = (CYCLES() - last) / 48000UL;
    last += elapsed * 48000UL;
    millis_now += elapsed;
    uc3b_irq_restore(key);
    return millis_now;
}
bool uc3b_clock_enable_usb(void)
{
    if (!clock_locked()) return false;
    AVR32_PM.gcctrl[AVR32_PM_GCLK_USBB] = USB_CLK;
    return (AVR32_PM.gcctrl[AVR32_PM_GCLK_USBB] & USB_CLK) == USB_CLK;
}
void uc3b_clock_disable_usb(void) { AVR32_PM.gcctrl[AVR32_PM_GCLK_USBB] = 0; }
uint32_t uc3b_clock_get_cpu_hz(void) { return clock_locked() ? CPU_HZ : 0; }
uint32_t uc3b_clock_get_usb_hz(void)
{
    return AVR32_PM.gcctrl[AVR32_PM_GCLK_USBB] == USB_CLK ? uc3b_clock_get_cpu_hz() : 0;
}
#endif
