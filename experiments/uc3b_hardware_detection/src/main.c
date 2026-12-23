// SPDX-License-Identifier: MIT
#include <string.h>
#include "uc3b_device_detect.h"
#include "uc3b_clock_detect.h"
#include "uc3b_irq.h"
#include "uc3b_system_timer.h"
#include "uc3b_clock.h"
#include "uc3b_bootloader.h"
#include "usb_cdc.h"

static device_info dev;
static clock_info clock_data;
static bool stalled;
static const char digits[] = "0123456789ABCDEF";
#define ms uc3b_system_timer_millis

static void emit(char c)
{
    uint32_t start = ms();
    unsigned guard = 100000;
    if (stalled) return;
    while (!usb_cdc_write((uint8_t)c)) {
        if (!--guard || !usb_cdc_ready() || ms()-start >= 100) {
            stalled = true;
            return;
        }
    }
}
static void text(const char *p) { while (*p && !stalled) emit(*p++); }
static void line(const char *p) { text(p); emit('\n'); }
static void number(uint32_t n)
{
    char s[10];
    unsigned i=0;
    do { s[i++] = '0'+n%10; n/=10; } while (n);
    while (i) emit(s[--i]);
}
static void value(uint32_t n, const char *unit)
{
    if (!n) { line("UNKNOWN"); return; }
    number(n); line(unit);
}
static void chip(void)
{
    int i;
    if (!dev.revision) { line("UNKNOWN"); return; }
    text("0x");
    for (i=28; i>=0; i-=4) emit(digits[(dev.id >> i) & 15]);
    emit('\n');
}
static void revision(void)
{
    if (dev.revision) { emit(dev.revision); emit('\n'); }
    else line("UNKNOWN");
}
static void serial(void)
{
    unsigned i;
    if (!dev.serial_valid) { line("UNKNOWN"); return; }
    for (i=0; i<15; ++i) {
        emit(digits[dev.serial[i] >> 4]); emit(digits[dev.serial[i] & 15]);
    }
    emit('\n');
}
static bool passed(void)
{
    return dev.consistent && clock_locked() && uc3b_clock_get_usb_hz() == 48000000UL
        && clock_data.xtal && dev.serial_valid;
}
static void clocks(void)
{
    text("Crystal detected: "); value(clock_data.xtal," Hz");
    text("Crystal estimate: "); value(clock_data.estimate," Hz");
    line("Detection mode: AUTO");
    text("CPU clock: "); value(uc3b_clock_get_cpu_hz()," Hz");
    text("USB clock: "); value(uc3b_clock_get_usb_hz()," Hz");
    text("PLL status: "); line(clock_locked() ? "LOCKED" : "UNLOCKED");
}
static void info(void)
{
    unsigned i;
    line("=== UC3Bduino Hardware Detection ===");
    text("MCU family: "); line(dev.revision ? "AVR32 UC3B" : "UNKNOWN");
    text("MCU type: "); line(dev.model);
    text("Flash: "); value(dev.flash," KiB");
    text("RAM: "); value(dev.ram," KiB");
    text("Chip ID: "); chip();
    text("Silicon revision: "); revision();
    text("Serial number: "); serial();
    clocks();
    text("Samples Hz:");
    for (i=0; i<5; ++i) { emit(' '); number(clock_data.samples[i]); }
    emit('\n');
    text("Hardware detection: "); line(passed() ? "PASS" : "FAIL");
    line("=== END ===");
}

static void command(const char *cmd)
{
    if (*cmd == ':') ++cmd;
#define IS(x) (strcmp(cmd,x) == 0)
    if (IS("*IDN?")) { text("UC3Bduino,"); text(dev.model); line(",0,HWDET-1"); }
    else if (IS("SYST:INFO?")) info();
    else if (IS("SYST:MCU?")) line(dev.model);
    else if (IS("SYST:FLASH?")) value(dev.flash," KiB");
    else if (IS("SYST:RAM?")) value(dev.ram," KiB");
    else if (IS("SYST:CHIPID?")) chip();
    else if (IS("SYST:REVISION?")) revision();
    else if (IS("SYST:SERIAL?")) serial();
    else if (IS("SYST:CLOCK?")) { clocks(); line("=== END ==="); }
    else if (IS("SYST:CLOCK:XTAL?")) value(clock_data.xtal,"");
    else if (IS("SYST:CLOCK:CPU?")) value(uc3b_clock_get_cpu_hz(),"");
    else if (IS("SYST:CLOCK:USB?")) value(uc3b_clock_get_usb_hz(),"");
    else if (IS("SYST:CLOCK:MEASURE?")) value(clock_measure_live(),"");
    else if (IS("SYST:CLOCK:PLL?")) line(clock_locked() ? "LOCKED" : "UNLOCKED");
    else if (IS("SYST:UPTIME?")) { number(ms()); emit('\n'); }
    else if (IS("TEST:ALL?")) line(passed() ? "PASS" : "FAIL");
    else if (IS("SYST:RESET")) {
        line("RESET"); usb_cdc_flush(); usb_cdc_end();
        uc3b_system_reset(); /* watchdog only, no ISP request */
    } else line("ERROR");
#undef IS
}

int main(void)
{
    char buf[48];
    unsigned len=0;
    bool opened=false, bad=false;
    /* A watchdog survives its own reset. Disable before oscillator settling. */
    AVR32_WDT.ctrl = 0x55UL << AVR32_WDT_CTRL_KEY_OFFSET;
    AVR32_WDT.ctrl = 0xaaUL << AVR32_WDT_CTRL_KEY_OFFSET;
    device_detect(&dev);
    if (!dev.revision || dev.revision == 'B' || !clock_detect(&clock_data)) return 1;
    __asm__ __volatile__("csrf %0\n\tcsrf %1" : : "i"(AVR32_SR_I0M), "i"(AVR32_SR_GM) : "memory");
    if (!usb_cdc_begin()) return 2;
    for (;;) {
        int c;
        (void)ms();
        if (!usb_cdc_ready()) { opened=false; len=0; bad=false; continue; }
        if (!opened) { opened=true; stalled=false; info(); }
        c = usb_cdc_read();
        if (c < 0) continue;
        if (c == '\r' || c == '\n') {
            stalled=false;
            buf[len]=0;
            if (bad) line("ERROR");
            else if (len) command(buf);
            len=0; bad=false;
        } else if (c < 32 || c > 126 || len == sizeof(buf)-1) bad=true;
        else buf[len++] = (char)((c>='a' && c<='z') ? c-'a'+'A' : c);
    }
}
