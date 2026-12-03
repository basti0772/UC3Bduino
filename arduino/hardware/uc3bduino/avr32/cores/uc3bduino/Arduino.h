/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "pgmspace.h"
#include "UC3BduinoVersion.h"
#define ARDUINO_ARCH_UC3B 1
typedef uint8_t byte;
typedef bool boolean;
typedef uint16_t word;
#define PI 3.14159265358979323846
#define DEG_TO_RAD (PI / 180.0)
#define RAD_TO_DEG (180.0 / PI)

#define LOW 0
#define HIGH 1
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2

#ifdef __cplusplus
extern "C" {
#endif
void init(void);
void pinMode(uint32_t pin, uint32_t mode);
void digitalWrite(uint32_t pin, uint32_t value);
int digitalRead(uint32_t pin);
/* Native 10-bit value (0..1023), or -1 on invalid pin / ADC failure. */
int analogRead(uint32_t pin);
unsigned long millis(void);
unsigned long micros(void);
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);
char *dtostrf(double value, signed char width, unsigned char precision, char *out);
char *ltoa(long value, char *out, int base);
#ifdef __cplusplus
}
/* Sketch functions use C++ linkage; the startup entry main uses C linkage. */
void setup(void);
void loop(void);
#include "HardwareSerial.h"
#include "USBSerial.h"
#include "WString.h"
void yield(void);
long random(long upper);
#if __cplusplus < 201103L
#define nullptr 0
#endif
#define min(a,b) ((a)<(b)?(a):(b))
#define max(a,b) ((a)>(b)?(a):(b))
#define constrain(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
#endif

#include "pins_arduino.h"
static inline uint32_t digitalPinToBitMask(uint32_t pin) {
    return pin < NUM_DIGITAL_PINS && uc3b_pin_map[pin].port < 2 && uc3b_pin_map[pin].pin < 32
        ? (1UL << uc3b_pin_map[pin].pin) : 0;
}
