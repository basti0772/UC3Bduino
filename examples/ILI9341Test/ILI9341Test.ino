/* SPDX-License-Identifier: MIT */
#include <UC3Bduino_ILI9341.h>
#include "BoardConfig.h"

UC3Bduino_ILI9341 display;
static unsigned long lastFrame, lastLed;
static int16_t movingX;
static bool ledOn, failed;

static void report(const char *text)
{
    if (SerialUSB) { SerialUSB.println(text); }
}
static void benchmark(uint32_t requested)
{
    if (!display.setClock(requested)) { failed = true; return; }
    unsigned long start = micros();
    display.fillScreen(0);
    unsigned long fillTime = micros() - start;
    start = micros();
    for (int16_t i = 0; i < 1000 && display.ready(); ++i) {
        display.drawPixel(i % 240, i / 240, 0xffff);
    }
    unsigned long pixelTime = micros() - start;
    start = micros();
    for (int16_t i = 0; i < 100 && display.ready(); ++i) {
        display.fillRect((i * 13) % 220, (i * 17) % 280, 20, 20, (uint16_t)(i * 601));
    }
    unsigned long rectTime = micros() - start;
    start = micros();
    display.setCursor(0, 100); display.setTextSize(2);
    display.print("Hello UC3Bduino");
    unsigned long textTime = micros() - start;
    if (SerialUSB) {
        SerialUSB.print("SPI requested Hz: "); SerialUSB.println((unsigned long)requested);
        SerialUSB.print("SPI calculated Hz: "); SerialUSB.println((unsigned long)display.clockHz());
        SerialUSB.print("fillScreen us: "); SerialUSB.println(fillTime);
        SerialUSB.print("1000 pixels us: "); SerialUSB.println(pixelTime);
        SerialUSB.print("100 filled 20x20 rectangles us: "); SerialUSB.println(rectTime);
        SerialUSB.print("text us: "); SerialUSB.println(textTime);
    }
    failed = !display.ready();
}
static void pattern()
{
    display.fillScreen(0);
    display.setCursor(12, 12); display.setTextColor(0xffff); display.setTextSize(2);
    display.println("UC3Bduino"); display.println("AT32UC3B0256");
    display.setTextSize(1); display.println("SPI + ILI9341 OK");
    display.fillRect(10, 85, 60, 35, 0xf800);
    display.fillRect(90, 85, 60, 35, 0x07e0);
    display.fillRect(170, 85, 60, 35, 0x001f);
    display.drawRect(5, 80, 230, 50, 0xffff);
    display.drawLine(10, 140, 230, 190, 0xffe0);
    display.drawLine(10, 190, 230, 140, 0xf81f);
    display.drawCircle(120, 165, 25, 0x07ff);
}
void setup()
{
    pinMode(LED_BUILTIN, OUTPUT); digitalWrite(LED_BUILTIN, LED_BUILTIN_OFF);
    for (size_t i = 0; i < sizeof(inactiveChipSelects)/sizeof(inactiveChipSelects[0]); ++i) {
        pinMode(inactiveChipSelects[i], OUTPUT); digitalWrite(inactiveChipSelects[i], HIGH);
    }
    SerialUSB.begin(); /* Optional CDC; no waiting for a host. */
    report("UC3Bduino ILI9341 test");
    SPI.begin();
    report("SPI initialized"); report("SPI clock requested: 1000000");
    report("Display reset");
    if (!display.begin(TFT_CS, TFT_DC, TFT_RST, 1000000UL,
                       TFT_BACKLIGHT, TFT_BACKLIGHT_ACTIVE_HIGH)) {
        failed = true; report("Display/SPI initialization failed"); return;
    }
    report("Display initialized");
    const uint16_t colors[] = { 0xf800, 0x07e0, 0x001f, 0x0000 };
    for (uint8_t i = 0; i < 4; ++i) { display.fillScreen(colors[i]); delay(700); }
    report("Drawing test pattern"); pattern(); delay(1500);
    const uint32_t rates[] = { 1000000UL, 4000000UL, 8000000UL, 12000000UL };
    for (uint8_t i = 0; i < 4 && display.ready(); ++i) { benchmark(rates[i]); delay(500); }
    if (!display.setClock(4000000UL)) { failed = true; }
    pattern();
    failed = failed || !display.ready();
    report(failed ? "Display test failed" : "Test complete");
    lastFrame = lastLed = millis();
}
void loop()
{
    unsigned long now = millis();
    if ((unsigned long)(now - lastLed) >= (failed ? 100UL : 500UL)) {
        lastLed = now; ledOn = !ledOn;
        digitalWrite(LED_BUILTIN, ledOn ? LED_BUILTIN_ON : LED_BUILTIN_OFF);
    }
    if (failed || (unsigned long)(now - lastFrame) < 100UL) { return; }
    lastFrame = now;
    display.fillRect(movingX, 220, 20, 20, 0);
    movingX = (int16_t)((movingX + 4) % 216);
    display.fillRect(movingX, 220, 20, 20, 0x07ff);
    display.fillRect(0, 270, 240, 20, 0);
    display.setCursor(10, 272); display.setTextSize(2);
    display.print(now); display.print(" ms");
    if (!display.ready()) { failed = true; report("SPI transfer failed; reinitialize after checking wiring"); }
    if (SerialUSB) {
        SerialUSB.print("ILI9341 demo alive ms: "); SerialUSB.println(now);
    }
}
