// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct { uint32_t samples[5], estimate, xtal; } clock_info;
uint32_t clock_classify(const uint32_t *, uint32_t *);
bool clock_detect(clock_info *);
bool clock_locked(void);
uint32_t clock_measure_live(void);
