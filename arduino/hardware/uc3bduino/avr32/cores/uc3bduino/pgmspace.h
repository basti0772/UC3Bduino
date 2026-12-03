/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>
#include <string.h>
#define PROGMEM
#define PGM_P const char *
#define PSTR(s) (s)
#define pgm_read_byte(p) (*(const uint8_t *)(p))
/* AVR32 can fault on unaligned halfwords. Copy bytes instead of casting. */
static inline uint16_t pgm_read_word(const void *p) { uint16_t v; memcpy(&v,p,sizeof(v)); return v; }
static inline uint32_t pgm_read_dword(const void *p) { uint32_t v; memcpy(&v,p,sizeof(v)); return v; }
#define pgm_read_ptr(p) ((void *)(uintptr_t)pgm_read_dword(p))
#define memcpy_P memcpy
#define strlen_P strlen
#define strcpy_P strcpy
