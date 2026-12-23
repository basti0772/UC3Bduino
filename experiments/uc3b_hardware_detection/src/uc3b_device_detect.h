// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct {
    const char *model;
    uint32_t id;
    unsigned flash, ram;
    char revision;
    uint8_t serial[15];
    bool serial_valid, consistent;
} device_info;
void device_decode(device_info *, uint32_t, unsigned);
void device_detect(device_info *);
