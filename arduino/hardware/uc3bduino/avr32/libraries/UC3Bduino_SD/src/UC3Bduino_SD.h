// SPDX-License-Identifier: MIT
#ifndef UC3BDUINO_SD_H
#define UC3BDUINO_SD_H
#include <Arduino.h>

class UC3Bduino_SD {
public:
    enum Error { OK, CARD_INIT, IO_ERROR, BAD_VOLUME, BAD_NAME, NOT_FOUND,
                 BAD_CHAIN, NOT_MOUNTED, NOT_OPEN };
    UC3Bduino_SD() : mounted(false), opened(false), error(NOT_MOUNTED), remaining(0), length(0) {}
    bool begin(uint8_t chipSelect, uint32_t clockHz = 3000000UL);
    bool open(const char *name);
    void close() { remaining = length = 0; opened = false; }
    uint32_t available() const { return remaining; }
    uint32_t size() const { return length; }
    int read();
    // A null destination skips bytes, including across cluster boundaries.
    size_t read(uint8_t *dest, size_t count);
    Error lastError() const { return error; }
private:
    bool mounted, opened, highCapacity, fat32;
    Error error;
    uint8_t cs, sector[512];
    uint32_t remaining, length, hz, fat, root, dataStart, spc, maxCluster;
    uint32_t cluster, sectorIndex, offset;
    bool fail(Error e) { error = e; return false; }
    uint8_t command(uint8_t cmd, uint32_t arg);
    void release();
    uint8_t simple(uint8_t cmd, uint32_t arg);
    bool block(uint32_t lba);
    uint32_t le16(unsigned i) const;
    uint32_t le32(unsigned i) const;
    bool boot() const;
    bool mount();
    uint32_t next(uint32_t c);
    uint32_t first(uint32_t c) const { return dataStart + (c - 2) * spc; }
};
#endif
