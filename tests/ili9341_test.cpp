/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <vector>
#include <UC3Bduino_ILI9341.h>
#include "../arduino/hardware/uc3bduino/avr32/variants/uc3b0256/variant.cpp"
struct Byte { uint8_t dc, value; };
static std::vector<Byte> wire;
static std::vector<unsigned long> waits;
static uint32_t levels[NUM_DIGITAL_PINS];
static bool active;
static uint8_t error_code;
static unsigned int configurations, writes, fail_at;
static uint32_t actual;
void pinMode(uint32_t pin, uint32_t mode) { assert(pin < NUM_DIGITAL_PINS); assert(mode == OUTPUT); }
void digitalWrite(uint32_t pin, uint32_t value) { assert(pin < NUM_DIGITAL_PINS); levels[pin] = value; }
void delay(unsigned long ms) { assert(levels[SS] == HIGH); waits.push_back(ms); }
bool uc3b_spi_begin(void) { active = true; error_code = 0; return true; }
void uc3b_spi_end(void) { active = false; }
bool uc3b_spi_active(void) { return active; }
uint8_t uc3b_spi_error(void) { return error_code; }
void uc3b_spi_clear_error(void) { error_code = 0; }
uint32_t uc3b_spi_clock_hz(void) { return actual; }
bool uc3b_spi_loopback(bool) { return true; }
bool uc3b_spi_configure(uint32_t hz, bool lsb, uint8_t mode)
{
    assert(!lsb && mode == 0 && levels[SS] == HIGH);
    ++configurations;
    if (!active || !hz) { error_code = UC3B_SPI_ARGUMENT; return false; }
    uint32_t divider = 12000000UL / hz + (12000000UL % hz != 0);
    if (divider < 2) { divider = 2; }
    actual = 12000000UL / divider; error_code = 0;
    return true;
}
bool uc3b_spi_transfer(uint8_t tx, uint8_t *rx)
{
    assert(active && levels[SS] == LOW);
    ++writes;
    if (fail_at && writes == fail_at) { error_code = UC3B_SPI_TIMEOUT; active = false; return false; }
    Byte b = { (uint8_t)levels[A0], tx }; wire.push_back(b);
    *rx = 0; /* Force the in-place transfer to destroy its transmit buffer. */
    return true;
}
#include "spi_mock_exchange.h"
#include "../arduino/hardware/uc3bduino/avr32/cores/uc3bduino/SPI.cpp"
#include "../arduino/hardware/uc3bduino/avr32/libraries/UC3Bduino_ILI9341/src/UC3Bduino_ILI9341.cpp"
static void checkByte(size_t index, uint8_t dc, uint8_t value)
{
    assert(index < wire.size() && wire[index].dc == dc && wire[index].value == value);
}
static void checkWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    checkByte(0,0,0x2a); checkByte(1,1,(uint8_t)(x0>>8)); checkByte(2,1,(uint8_t)x0);
    checkByte(3,1,(uint8_t)(x1>>8)); checkByte(4,1,(uint8_t)x1);
    checkByte(5,0,0x2b); checkByte(6,1,(uint8_t)(y0>>8)); checkByte(7,1,(uint8_t)y0);
    checkByte(8,1,(uint8_t)(y1>>8)); checkByte(9,1,(uint8_t)y1); checkByte(10,0,0x2c);
}
int main(void)
{
    UC3Bduino_ILI9341 panel = {};
    assert(!panel.begin(MOSI, A0, A1)); assert(writes == 0);
    assert(!panel.begin(D0, LED_BUILTIN, A1)); assert(writes == 0);
    assert(panel.begin()); assert(panel.ready() && levels[SS] == HIGH && levels[A1] == HIGH);
    const uint8_t commands[] = { 0x01,0xc0,0xc1,0xc5,0xc7,0xb1,0xb6,0xf2,0x26,0x3a,0x36,0x11,0x29 };
    size_t command = 0;
    for (size_t i = 0; i < wire.size(); ++i) {
        if (!wire[i].dc) { assert(command < sizeof(commands) && wire[i].value == commands[command++]); }
        if (!wire[i].dc && wire[i].value == 0x3a) { checkByte(i+1, 1, 0x55); }
    }
    assert(command == sizeof(commands));
    assert(waits.size() == 6 && waits[1] >= 10 && waits[2] >= 120 && waits[3] >= 120 && waits[4] >= 120);
    assert(panel.width() == 240 && panel.height() == 320);
    wire.clear(); unsigned int before = configurations;
    panel.fillRect(1,2,70,2,0xf81f);
    assert(configurations == before + 1 && wire.size() == 11 + 280);
    checkWindow(1,2,70,3);
    for (size_t i = 11; i < wire.size(); i+=2) { checkByte(i,1,0xf8); checkByte(i+1,1,0x1f); }
    assert(levels[SS] == HIGH);
    wire.clear(); panel.fillRect(-2,-3,4,5,0x1234); checkWindow(0,0,1,1); assert(wire.size() == 19);
    wire.clear(); panel.drawPixel(239,319,0x07e0); checkWindow(239,319,239,319); assert(wire.size() == 13);
    wire.clear(); panel.drawPixel(240,320,0); panel.fillRect(32767,32767,32767,32767,0);
    panel.fillRect(-32768,-32768,32767,32767,0); panel.fillRect(0,0,-1,4,0);
    assert(wire.empty());
    const uint8_t madctl[] = {0x48,0x28,0x88,0xe8};
    for (uint8_t r = 0; r < 4; ++r) {
        wire.clear(); panel.setRotation(r); checkByte(0,0,0x36); checkByte(1,1,madctl[r]);
        assert(panel.width() == ((r&1)?320:240) && panel.height() == ((r&1)?240:320));
    }
    panel.setRotation(0);
    wire.clear(); panel.drawLine(-1,-1,1,1,0xffff); assert(wire.size() == 26);
    wire.clear(); panel.drawCircle(0,0,0,0xffff); assert(!wire.empty());
    wire.clear(); panel.drawCircle(0,0,-1,0); panel.drawCircle(0,0,32767,0); assert(wire.empty());
    panel.drawRect(-2,-2,5,5,0xffff); assert(!wire.empty());
    wire.clear(); panel.setCursor(0,0); panel.setTextColor(0x1234); panel.setTextSize(1);
    assert(panel.print("Hello UC3Bduino") == 15 && !wire.empty());
    panel.setCursor(0,310); panel.setTextSize(2); assert(panel.print("x\nx") == 3);
    assert(panel.print((unsigned long)4294967295UL) == 10);
    assert(panel.setClock(8000000UL) && panel.clockHz() == 6000000UL);
    assert(panel.requestedClockHz() == 8000000UL);
    fail_at = writes + 5; panel.fillScreen(0xffff);
    assert(panel.lastError() == UC3B_SPI_TIMEOUT && !panel.ready() && levels[SS] == HIGH);
    before = writes; panel.fillScreen(0); assert(writes == before);
    fail_at = 0; assert(panel.begin(SS,A0,-1)); /* External reset, write-only SPI. */
    assert(panel.ready());
    puts("PASS: ILI9341 sequence, reset waits, CS/DC, RGB565 blocks, clipping, rotation, text, faults and recovery");
    return 0;
}
