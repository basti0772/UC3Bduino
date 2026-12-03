/* SPDX-License-Identifier: MIT */
#ifndef UC3BDUINO_ILI9341_H
#define UC3BDUINO_ILI9341_H
#include <SPI.h>

/* Trivial class: a global instance needs only the core's existing BSS startup.
 * begin() assigns every field. Call it before any drawing operation.
 */
class UC3Bduino_ILI9341 {
public:
    bool begin(uint8_t cs = SS, uint8_t dc = A0, int8_t rst = A1,
               uint32_t clock = 1000000UL, int8_t backlight = -1,
               bool backlightActiveHigh = true);
    bool setClock(uint32_t requested);
    uint32_t clockHz() const { return actual_; }
    uint32_t requestedClockHz() const { return requested_; }
    uint8_t lastError() const { return error_; }
    bool ready() const { return ready_ && !error_; }
    int16_t width() const { return width_; }
    int16_t height() const { return height_; }
    void setRotation(uint8_t rotation);
    void fillScreen(uint16_t color);
    void drawPixel(int16_t x, int16_t y, uint16_t color);
    void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color);
    void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color);
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
    void drawCircle(int16_t x, int16_t y, int16_t radius, uint16_t color);
    void setCursor(int16_t x, int16_t y) { cursor_x_ = x; cursor_y_ = y; }
    void setTextColor(uint16_t color) { text_color_ = color; }
    void setTextSize(uint8_t size) { text_size_ = size ? (size > 8 ? 8 : size) : 1; }
    size_t write(uint8_t character);
    size_t print(const char *text);
    size_t print(unsigned long value);
    size_t println(const char *text);
    static uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
        return (uint16_t)(((r & 0xf8U) << 8) | ((g & 0xfcU) << 3) | (b >> 3));
    }
private:
    uint32_t requested_, actual_;
    int32_t cursor_x_, cursor_y_;
    int16_t width_, height_;
    uint16_t text_color_;
    uint8_t cs_, dc_, error_, text_size_;
    bool ready_;
    bool start();
    void finish();
    bool byte(uint8_t value);
    bool command(uint8_t value, const uint8_t *data = 0, size_t count = 0);
    void window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
    void plot(int32_t x, int32_t y, uint16_t color);
};
#endif
