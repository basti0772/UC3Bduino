/* SPDX-License-Identifier: MIT */
#pragma once
/* Proposed wiring from the user's schematic, NOT yet physically confirmed.
 * Logical Arduino indices, not package pin numbers. Edit before wiring.
 */
#define TFT_CS SS                 /* PA16 */
#define TFT_DC A0                 /* PA03 */
#define TFT_RST A1                /* PA04; -1 only with external reset circuit */
#define TFT_BACKLIGHT -1          /* Module-specific supply/driver, not yet known */
#define TFT_BACKLIGHT_ACTIVE_HIGH true
/* Reserve every attached slave even when its library is not initialized. */
static const uint8_t inactiveChipSelects[] = { A3, A5, A6, A7 };
/* A3=PA06 touch, A5=PA08 SD, A6=PA30 external1, A7=PA31 external2.
 * Remove/change entries if these pads have another function on your board.
 * Touch IRQ PA07/A4 remains an input. I2C SDA/SCL stay untouched.
 */
