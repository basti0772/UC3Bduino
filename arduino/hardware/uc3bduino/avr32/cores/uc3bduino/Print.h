/* SPDX-License-Identifier: MIT */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "WString.h"

/* Decimal Print subset with Arduino-compatible virtual byte dispatch. Serial
 * sinks retain their existing callback. Other subclasses can override write().
 * Core startup runs the small constructor table before setup().
 */
class Print {
public:
    Print() : write_byte_(0) { }
    virtual size_t write(uint8_t value);
    size_t write(const uint8_t *buffer, size_t size);
    size_t write(const char *text);
    size_t print(const char *text);
    size_t print(const String &text);
    size_t print(char value);
    size_t print(int value);
    size_t print(unsigned int value);
    size_t print(long value);
    size_t print(unsigned long value);
    size_t println();
    size_t println(const char *value);
    size_t println(const String &value);
    size_t println(char value);
    size_t println(int value);
    size_t println(unsigned int value);
    size_t println(long value);
    size_t println(unsigned long value);
protected:
    size_t (*write_byte_)(uint8_t);
};
