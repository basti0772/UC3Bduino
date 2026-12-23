// SPDX-License-Identifier: MIT
#include "UC3Bduino_SD.h"
#include <SPI.h>
#include <string.h>

static uint8_t receiveByte() { return SPI.transfer(0xff); }

void UC3Bduino_SD::release() {
    digitalWrite(cs, HIGH);
    receiveByte(); // Give the card clocks to release MISO before another SPI user.
    SPI.endTransaction();
}

uint8_t UC3Bduino_SD::command(uint8_t cmd, uint32_t arg) {
    SPI.beginTransaction(SPISettings(hz, MSBFIRST, SPI_MODE0));
    digitalWrite(cs, LOW);
    receiveByte();
    SPI.transfer(0x40 | cmd);
    for (int i = 24; i >= 0; i -= 8) SPI.transfer(uint8_t(arg >> i));
    SPI.transfer(cmd == 0 ? 0x95 : cmd == 8 ? 0x87 : 1);
    uint8_t response = 255;
    for (int i = 0; i < 16 && (response & 128); ++i) response = receiveByte();
    return response;
}

uint8_t UC3Bduino_SD::simple(uint8_t cmd, uint32_t arg) {
    uint8_t response = command(cmd, arg);
    release();
    return response;
}

bool UC3Bduino_SD::begin(uint8_t pin, uint32_t clockHz) {
    close();
    mounted = false;
    error = CARD_INIT;
    cs = pin;
    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH);
    SPI.begin();
    hz = 300000;
    SPI.beginTransaction(SPISettings(hz, MSBFIRST, SPI_MODE0));
    for (int i = 0; i < 12; ++i) receiveByte();
    SPI.endTransaction();
    for (int i = 0; simple(0, 0) != 1; ++i) if (i >= 20) return false;

    uint8_t response = command(8, 0x1aa);
    bool v2 = response == 1;
    receiveByte(); receiveByte();
    uint8_t voltage = receiveByte();
    uint8_t echo = receiveByte();
    release();
    if (v2 ? (voltage != 1 || echo != 0xaa) : response != 5) return false;
    for (int i = 0; ; ++i) {
        if (i >= 500 || simple(55, 0) > 1) return false;
        if (!simple(41, v2 ? 0x40000000UL : 0)) break;
        delay(4);
    }
    response = command(58, 0);
    uint8_t ocr = receiveByte();
    receiveByte(); receiveByte(); receiveByte();
    release();
    if (response || !(ocr & 128) || SPI.lastError()) return false;
    highCapacity = v2 && (ocr & 64);
    if (!highCapacity && simple(16, 512)) return false;
    hz = clockHz;
    error = OK;
    mounted = mount();
    return mounted;
}

bool UC3Bduino_SD::block(uint32_t lba) {
    if (!highCapacity && lba > 0x7fffffUL) return fail(IO_ERROR);
    uint8_t token = command(17, highCapacity ? lba : lba * 512);
    if (!token) {
        for (uint32_t i = 0; i < 40000; ++i)
            if ((token = receiveByte()) != 255) break;
        if (token == 0xfe) {
            for (unsigned i = 0; i < 512; ++i) sector[i] = receiveByte();
            receiveByte(); receiveByte(); // CRC
        }
    }
    release();
    if (token != 0xfe || SPI.lastError()) return fail(IO_ERROR);
    return true;
}

// FAT fields are little-endian and may be unaligned on AVR32.
uint32_t UC3Bduino_SD::le16(unsigned i) const {
    return sector[i] + 256UL * sector[i + 1];
}
uint32_t UC3Bduino_SD::le32(unsigned i) const {
    return le16(i) | (le16(i + 2) << 16);
}
bool UC3Bduino_SD::boot() const {
    return le16(510) == 0xaa55 && le16(11) == 512 && sector[13] &&
           !(sector[13] & (sector[13] - 1)) && le16(14) &&
           (sector[16] == 1 || sector[16] == 2);
}

bool UC3Bduino_SD::mount() {
    if (!block(0)) return false;
    uint32_t base = 0;
    if (!boot()) {
        base = le32(454); // First MBR partition
        if (!base || le16(510) != 0xaa55) return fail(BAD_VOLUME);
        if (!block(base)) return false;
        if (!boot()) return fail(BAD_VOLUME);
    }
    spc = sector[13];
    uint32_t total = le16(19) ? le16(19) : le32(32);
    uint32_t rootBlocks = (le16(17) + 15) / 16;
    fat32 = !rootBlocks;
    uint32_t fatSize = fat32 ? le32(36) : le16(22);
    uint32_t overhead = le16(14) + rootBlocks;
    if (total <= overhead || base > 0xffffffffUL - total ||
        !fatSize || fatSize > (total - overhead) / sector[16]) return fail(BAD_VOLUME);
    fat = base + le16(14);
    root = fat + sector[16] * fatSize;
    dataStart = root + rootBlocks;
    uint32_t clusters = (base + total - dataStart) / spc;
    if (clusters < 4085 || clusters >= 0x0ffffff0UL ||
        fat32 != (clusters >= 65525) ||
        (clusters + 1) / (fat32 ? 128 : 256) >= fatSize) return fail(BAD_VOLUME);
    maxCluster = clusters + 1;
    if (fat32) {
        root = le32(44) & 0x0fffffffUL;
        if (root < 2 || root > maxCluster) return fail(BAD_VOLUME);
    }
    return true;
}

uint32_t UC3Bduino_SD::next(uint32_t c) {
    uint32_t index = c * (fat32 ? 4 : 2);
    if (!block(fat + index / 512)) return 0;
    index %= 512;
    uint32_t n = fat32 ? le32(index) & 0x0fffffffUL : le16(index);
    if (n >= (fat32 ? 0x0ffffff8UL : 0xfff8UL)) return 0;
    if (n < 2 || n > maxCluster || n == c || n >= (fat32 ? 0x0ffffff0UL : 0xfff0UL)) {
        fail(BAD_CHAIN);
        return 0;
    }
    return n;
}
static bool shortName(const char *s, char *key) {
    if (!s) return false;
    if (*s == '/') ++s;
    memset(key, ' ', 11);
    unsigned i = 0;
    bool ext = false;
    while (*s) {
        char ch = *s++;
        if (ch == '.') {
            if (ext || !i || !*s) return false;
            ext = true;
            i = 8;
            continue;
        }
        if (ch < 33 || ch > 126 || strchr("\"*+,/:;<=>?[\\]|", ch) ||
            i >= (ext ? 11U : 8U)) return false;
        key[i++] = (ch >= 'a' && ch <= 'z') ? ch - 'a' + 'A' : ch;
    }
    return i != 0;
}

bool UC3Bduino_SD::open(const char *name) {
    close();
    if (!mounted) return fail(NOT_MOUNTED);
    char key[11];
    if (!shortName(name, key)) return fail(BAD_NAME);
    error = OK;
    uint32_t dir = root;
    // Bound searches even on a cyclic directory chain.
    for (uint32_t k = 0; k < 4096; ++k) {
        if (fat32 && k && !(k % spc)) {
            dir = next(dir);
            if (!dir) return error == OK ? fail(NOT_FOUND) : false;
        }
        if (!fat32 && k >= dataStart - root) break;
        if (!block(fat32 ? first(dir) + k % spc : root + k)) return false;
        for (unsigned i = 0; i < 512; i += 32) {
            if (!sector[i]) return fail(NOT_FOUND);
            if ((sector[i + 11] & 24) || memcmp(sector + i, key, 11)) continue;
            cluster = le16(i + 26);
            if (fat32) cluster |= (le16(i + 20) & 0xfff) << 16;
            if (le32(i + 28) && (cluster < 2 || cluster > maxCluster))
                return fail(BAD_CHAIN);
            remaining = length = le32(i + 28);
            sectorIndex = 0;
            offset = 512;
            opened = true;
            return true;
        }
    }
    return fail(NOT_FOUND);
}

int UC3Bduino_SD::read() {
    uint8_t value;
    return read(&value, 1) ? int(value) : -1;
}

size_t UC3Bduino_SD::read(uint8_t *dest, size_t count) {
    if (!opened) { fail(NOT_OPEN); return 0; }
    size_t done = 0;
    while (remaining && done < count && error == OK) {
        if (offset == 512) {
            if (sectorIndex == spc) {
                cluster = next(cluster);
                if (!cluster) {
                    if (error == OK) fail(BAD_CHAIN);
                    break;
                }
                sectorIndex = 0;
            }
            if (!block(first(cluster) + sectorIndex)) break;
            ++sectorIndex;
            offset = 0;
        }
        size_t n = 512 - offset;
        if (n > remaining) n = remaining;
        if (n > count - done) n = count - done;
        if (dest) memcpy(dest + done, sector + offset, n);
        done += n;
        remaining -= n;
        offset += n;
    }
    return done;
}
