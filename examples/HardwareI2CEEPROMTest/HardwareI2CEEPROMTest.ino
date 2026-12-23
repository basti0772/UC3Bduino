/* SPDX-License-Identifier: MIT */
#include <Wire.h>
#include "hal/uc3b_device.h"

// Documented AT24C16B: one volatile address byte, no EEPROM data writes.
static uint8_t reference[2048], data[256];
static bool ran, valid;
static void metric(const char *label, unsigned long value)
{
    SerialUSB.print(label);
    SerialUSB.println(value);
    SerialUSB.flush();
}
static unsigned long crc32(const uint8_t *p, unsigned n)
{
    uint32_t v = 0xffffffffUL;
    while (n--) {
        v ^= *p++;
        for (unsigned i = 0; i < 8; ++i) {
            v = (v >> 1) ^ ((v & 1) ? 0xedb88320UL : 0);
        }
    }
    return v ^ 0xffffffffUL;
}
static unsigned readAt(unsigned pos, uint8_t *out, unsigned count)
{
    while (count) {
        uint8_t chip = 0x50 | (pos >> 8);
        unsigned n = 256 - (pos & 255);
        if (n > 32) n = 32;
        if (n > count) n = count;
        Wire.beginTransmission(chip);
        Wire.write((uint8_t)pos);
        unsigned e = Wire.endTransmission(false);
        if (e) return e;
        if (Wire.requestFrom(chip, n) != n) return Wire.lastError() ? Wire.lastError() : 6;
        for (unsigned i = 0; i < n; ++i) {
            int v = Wire.read();
            if (v < 0) return 7;
            *out++ = (uint8_t)v;
        }
        pos += n;
        count -= n;
    }
    return 0;
}
static bool matches(unsigned pos, unsigned n)
{
    for (unsigned i = 0; i < n; ++i) if (data[i] != reference[pos+i]) return false;
    return true;
}
static void run(unsigned long hz)
{
    Wire.begin();
    Wire.setClock(hz);
    metric("target_Hz=", hz);
    if (!Wire) { metric("init_error=", Wire.lastError()); return; }
#if !UC3B_WIRE_SOFTWARE
    metric("CWGR=", AVR32_TWI.cwgr);
    metric("PBA_TWI=", (AVR32_PM.pbamask >> 6) & 1);
    metric("GPIO_ownership=", (AVR32_GPIO.port[0].gper >> 9) & 3);
#endif
    Wire.requestFrom(0x49, 1);
    metric("absent_error=", Wire.lastError());
    Wire.setWireTimeout(1);
    Wire.requestFrom(0x50, 1);
    metric("deadline_error=", Wire.lastError());
    metric("timeout_flag=", Wire.getWireTimeoutFlag());
    Wire.clearWireTimeoutFlag();
    Wire.end();
    delay(5);
    Wire.begin();
    Wire.setClock(hz);
    if (!Wire) { metric("reinit_error=", Wire.lastError()); return; }
    if (hz == 100000UL) {
        valid = false;
        unsigned e = readAt(0, reference, sizeof reference);
        if (e) { metric("baseline_error=", e); return; }
        valid = true;
        metric("CRC32_decimal=", crc32(reference, sizeof reference));
    }
    unsigned errors = 0, mismatches = 0, last = 0, ok = 0;
    for (unsigned i = 0; i < 8; ++i) {
        unsigned e = readAt(i*256, data, 256);
        if (e) { ++errors; last = e; }
        else if (!matches(i*256, 256)) ++mismatches;
    }
    metric("full_compare_errors=", errors + mismatches);
    if (errors || mismatches) { valid = false; metric("last_error=",last); return; }
    for (unsigned n = 16; n <= 256; n *= 16) {
        unsigned good = 0;
        unsigned long sum = 0;
        for (unsigned i = 0; i < 12; ++i) {
            unsigned long t = micros();
            unsigned e = readAt(0, data, n);
            unsigned long elapsed = micros() - t;
            if (e) { ++errors; last = e; }
            else if (!matches(0,n)) ++mismatches;
            else { sum += elapsed; ++good; }
        }
        metric(n == 16 ? "us_16=" : "us_256=", good ? sum/good : 0);
        metric("timed_ok=",good);
    }
    for (unsigned i = 0; i < 1000; ++i) {
        unsigned pos = (i * 17U) % 2033U;
        unsigned e = readAt(pos, data, 16);
        if (e) { ++errors; last = e; }
        else if (!matches(pos, 16)) ++mismatches;
        else ++ok;
        if ((i+1)%200 == 0) metric("progress=",i+1);
    }
    metric("stress_ok=",ok);
    metric("io_errors=", errors);
    metric("last_error=",last);
    metric("mismatches=", mismatches);
    Wire.end();
}
void setup() { SerialUSB.begin(115200); }
void loop()
{
    if (!SerialUSB) { ran = false; delay(10); return; }
    if (ran) { delay(10); return; }
    ran = true;
    delay(250);
    if (!SerialUSB) { ran = false; return; }
    metric("CPU=",F_CPU);
#if UC3B_WIRE_SOFTWARE
    SerialUSB.println("GPIO");
#else
    SerialUSB.println("TWI");
#endif
    run(100000UL);
#if !UC3B_WIRE_SOFTWARE
    if (valid) run(400000UL);
    Wire.begin();
    Wire.setClock(100000UL);
    unsigned result = readAt(0,data,16);
    metric("back_to_100k=",result ? result : (valid && matches(0,16) ? 0 : 7));
    Wire.end();
#endif
    SerialUSB.println("END");
    SerialUSB.flush();
}
