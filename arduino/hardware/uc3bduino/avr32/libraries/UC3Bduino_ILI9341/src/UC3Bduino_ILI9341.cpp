/* SPDX-License-Identifier: MIT */
#include "UC3Bduino_ILI9341.h"
#include "font5x7.h"

static bool samePin(int a, int b)
{
    return a >= 0 && b >= 0 && a < NUM_DIGITAL_PINS && b < NUM_DIGITAL_PINS &&
        uc3b_pin_map[a].port == uc3b_pin_map[b].port && uc3b_pin_map[a].pin == uc3b_pin_map[b].pin;
}
static bool controlPin(int pin)
{
    return pin >= 0 && pin < NUM_DIGITAL_PINS && uc3b_pin_map[pin].port < 2 &&
        !samePin(pin, MOSI) && !samePin(pin, MISO) && !samePin(pin, SCK);
}
bool UC3Bduino_ILI9341::start()
{
    if (error_) { return false; }
    SPI.beginTransaction(SPISettings(requested_, MSBFIRST, SPI_MODE0));
    if (!SPI) {
        error_ = SPI.lastError();
        SPI.endTransaction();
        return false;
    }
    actual_ = SPI.clockHz();
    digitalWrite(cs_, LOW);
    return true;
}
void UC3Bduino_ILI9341::finish()
{
    /* Each SPI transfer returns only after TXEMPTY, including buffer transfers. */
    digitalWrite(cs_, HIGH);
    SPI.endTransaction();
    if (SPI.lastError()) { error_ = SPI.lastError(); }
}
bool UC3Bduino_ILI9341::byte(uint8_t value)
{
    SPI.transfer(value);
    if (SPI.lastError()) { error_ = SPI.lastError(); }
    return !error_;
}
bool UC3Bduino_ILI9341::command(uint8_t value, const uint8_t *data, size_t count)
{
    if (error_) { return false; }
    digitalWrite(dc_, LOW);
    if (!byte(value)) { return false; }
    digitalWrite(dc_, HIGH);
    for (size_t i = 0; i < count; ++i) {
        if (!byte(data[i])) { return false; }
    }
    return true;
}
bool UC3Bduino_ILI9341::begin(uint8_t cs, uint8_t dc, int8_t rst,
                             uint32_t clock, int8_t backlight, bool backlightActiveHigh)
{
    ready_ = false; error_ = 0; actual_ = 0;
    cs_ = cs; dc_ = dc; requested_ = clock;
    width_ = 240; height_ = 320; cursor_x_ = cursor_y_ = 0;
    text_color_ = 0xffff; text_size_ = 1;
    if (!controlPin(cs) || !controlPin(dc) || samePin(cs, dc) || !clock ||
        (rst != -1 && (!controlPin(rst) || samePin(rst, cs) || samePin(rst, dc))) ||
        (backlight != -1 && (!controlPin(backlight) || samePin(backlight, cs) ||
                            samePin(backlight, dc) || samePin(backlight, rst)))) {
        error_ = UC3B_SPI_ARGUMENT;
        return false;
    }
    /* This core initializes outputs LOW. Deselect before enabling SPI clocks. */
    pinMode(cs_, OUTPUT); digitalWrite(cs_, HIGH);
    pinMode(dc_, OUTPUT); digitalWrite(dc_, HIGH);
    if (backlight >= 0) {
        pinMode((uint8_t)backlight, OUTPUT);
        digitalWrite((uint8_t)backlight, backlightActiveHigh ? LOW : HIGH);
    }
    if (rst >= 0) {
        pinMode((uint8_t)rst, OUTPUT); digitalWrite((uint8_t)rst, HIGH);
        delay(5);
        digitalWrite((uint8_t)rst, LOW); delay(20);
        digitalWrite((uint8_t)rst, HIGH); delay(150);
    }
    if (SPI.lastError()) { SPI.end(); }
    SPI.begin();
    if (!start()) { return false; }
    command(0x01); finish(); delay(150); /* SWRESET, including awake-panel recovery. */
    if (!start()) { return false; }
    const uint8_t power1[] = { 0x23 }, power2[] = { 0x10 };
    const uint8_t vcom1[] = { 0x3e, 0x28 }, vcom2[] = { 0x86 };
    const uint8_t frame[] = { 0x00, 0x18 }, function[] = { 0x08, 0x82, 0x27 };
    const uint8_t gammaDisable[] = { 0x00 }, gammaCurve[] = { 0x01 }, rgb565[] = { 0x55 };
    command(0xc0, power1, sizeof(power1)); command(0xc1, power2, sizeof(power2));
    command(0xc5, vcom1, sizeof(vcom1)); command(0xc7, vcom2, sizeof(vcom2));
    command(0xb1, frame, sizeof(frame)); command(0xb6, function, sizeof(function));
    command(0xf2, gammaDisable, sizeof(gammaDisable));
    command(0x26, gammaCurve, sizeof(gammaCurve)); command(0x3a, rgb565, sizeof(rgb565));
    finish();
    ready_ = !error_;
    setRotation(0);
    if (!start()) { ready_ = false; return false; }
    command(0x11); finish(); delay(120); /* SLPOUT, wait for full stabilization. */
    if (!start()) { ready_ = false; return false; }
    command(0x29); finish(); delay(20);
    ready_ = !error_;
    if (ready_ && backlight >= 0) { digitalWrite((uint8_t)backlight, backlightActiveHigh ? HIGH : LOW); }
    return ready_;
}
bool UC3Bduino_ILI9341::setClock(uint32_t requested)
{
    if (!ready() || !requested) { return false; }
    requested_ = requested;
    if (!start()) { return false; }
    finish();
    return !error_;
}
void UC3Bduino_ILI9341::setRotation(uint8_t rotation)
{
    if (!ready() || !start()) { return; }
    const uint8_t orientations[] = { 0x48, 0x28, 0x88, 0xe8 }; /* BGR + MX/MY/MV */
    rotation &= 3;
    command(0x36, &orientations[rotation], 1); finish();
    if (!error_) { width_ = (rotation & 1) ? 320 : 240; height_ = (rotation & 1) ? 240 : 320; }
}
void UC3Bduino_ILI9341::window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    const uint8_t columns[] = { (uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1 };
    const uint8_t rows[] = { (uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1 };
    command(0x2a, columns, sizeof(columns)); command(0x2b, rows, sizeof(rows)); command(0x2c);
}
void UC3Bduino_ILI9341::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (!ready() || w <= 0 || h <= 0) { return; }
    int32_t left = x < 0 ? 0 : x, top = y < 0 ? 0 : y;
    int32_t right = (int32_t)x + w, bottom = (int32_t)y + h;
    if (right > width_) { right = width_; }
    if (bottom > height_) { bottom = height_; }
    if (left >= right || top >= bottom || !start()) { return; }
    window((uint16_t)left, (uint16_t)top, (uint16_t)(right - 1), (uint16_t)(bottom - 1));
    uint32_t remaining = (uint32_t)(right - left) * (uint32_t)(bottom - top);
    uint8_t block[64];
    while (remaining && !error_) {
        size_t pixels = remaining > 32 ? 32 : (size_t)remaining;
        /* SPI.transfer is in-place. Refill after every received block. */
        for (size_t i = 0; i < pixels; ++i) { block[2*i] = (uint8_t)(color >> 8); block[2*i+1] = (uint8_t)color; }
        SPI.transfer(block, pixels * 2);
        if (SPI.lastError()) { error_ = SPI.lastError(); }
        remaining -= (uint32_t)pixels;
    }
    finish();
}
void UC3Bduino_ILI9341::fillScreen(uint16_t color) { fillRect(0, 0, width_, height_, color); }
void UC3Bduino_ILI9341::drawPixel(int16_t x, int16_t y, uint16_t color) { fillRect(x, y, 1, 1, color); }
void UC3Bduino_ILI9341::drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) { fillRect(x, y, w, 1, color); }
void UC3Bduino_ILI9341::drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) { fillRect(x, y, 1, h, color); }
void UC3Bduino_ILI9341::plot(int32_t x, int32_t y, uint16_t color)
{
    if (x >= 0 && x < width_ && y >= 0 && y < height_) { drawPixel((int16_t)x, (int16_t)y, color); }
}
void UC3Bduino_ILI9341::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (w <= 0 || h <= 0) { return; }
    drawFastHLine(x, y, w, color);
    int32_t bottom = (int32_t)y + h - 1, right = (int32_t)x + w - 1;
    if (bottom >= 0 && bottom < height_) { drawFastHLine(x, (int16_t)bottom, w, color); }
    drawFastVLine(x, y, h, color);
    if (right >= 0 && right < width_) { drawFastVLine((int16_t)right, y, h, color); }
}
void UC3Bduino_ILI9341::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    int32_t x = x0, y = y0;
    int32_t dx = (int32_t)x1 - x0, dy = (int32_t)y1 - y0;
    int32_t sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
    if (dx < 0) { dx = -dx; }
    if (dy < 0) { dy = -dy; }
    dy = -dy;
    int32_t error = dx + dy;
    /* At most 65536 steps for int16 coordinates, without arithmetic overflow. */
    while (ready()) {
        plot(x, y, color);
        if (x == x1 && y == y1) { break; }
        int32_t twice = error * 2;
        if (twice >= dy) { error += dy; x += sx; }
        if (twice <= dx) { error += dx; y += sy; }
    }
}
void UC3Bduino_ILI9341::drawCircle(int16_t cx, int16_t cy, int16_t radius, uint16_t color)
{
    if (!ready() || radius < 0 || radius > 1024) { return; }
    int32_t x = radius, y = 0, error = 1 - radius;
    while (x >= y && ready()) {
        plot(cx+x, cy+y, color); plot(cx+y, cy+x, color);
        plot(cx-y, cy+x, color); plot(cx-x, cy+y, color);
        plot(cx-x, cy-y, color); plot(cx-y, cy-x, color);
        plot(cx+y, cy-x, color); plot(cx+x, cy-y, color);
        ++y;
        if (error < 0) { error += 2*y + 1; }
        else { --x; error += 2*(y-x) + 1; }
    }
}
size_t UC3Bduino_ILI9341::write(uint8_t character)
{
    if (!ready()) { return 0; }
    if (character == '\r') { return 1; }
    if (character == '\n') { cursor_x_ = 0; cursor_y_ += 8*text_size_; return 1; }
    if (character < 32 || character > 126) { character = '?'; }
    if (cursor_x_ + 6*text_size_ > width_) { cursor_x_ = 0; cursor_y_ += 8*text_size_; }
    if (cursor_y_ >= height_) { cursor_y_ = height_; return 1; }
    const uint8_t *glyph = ili9341_font[character - 32];
    for (uint8_t col = 0; col < 5; ++col) {
        for (uint8_t row = 0; row < 7; ++row) {
            if (glyph[col] & (1U << row)) {
                int32_t px = cursor_x_ + col*text_size_, py = cursor_y_ + row*text_size_;
                if (px > -8 && px < width_ && py > -8 && py < height_) {
                    fillRect((int16_t)px, (int16_t)py, text_size_, text_size_, text_color_);
                }
            }
        }
    }
    cursor_x_ += 6*text_size_;
    return error_ ? 0 : 1;
}
size_t UC3Bduino_ILI9341::print(const char *text)
{
    size_t count = 0;
    if (text) { while (*text && write((uint8_t)*text)) { ++text; ++count; } }
    return count;
}
size_t UC3Bduino_ILI9341::print(unsigned long value)
{
    char digits[3 * sizeof(value)]; uint8_t count = 0;
    do { digits[count++] = (char)('0' + value % 10); value /= 10; } while (value);
    size_t written = 0;
    while (count && write((uint8_t)digits[--count])) { ++written; }
    return written;
}
size_t UC3Bduino_ILI9341::println(const char *text) { size_t n = print(text); return n + write('\n'); }
