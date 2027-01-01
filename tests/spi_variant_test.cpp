/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include "../arduino/hardware/uc3bduino/avr32/variants/uc3b0256/variant.cpp"
int main(void)
{
#if UC3BDUINO_SPI_ROUTE == 0
    assert(uc3b_pin_map[MOSI].pin == 14 && uc3b_pin_map[MISO].pin == 25 && uc3b_pin_map[SCK].pin == 15);
#else
    assert(uc3b_pin_map[MOSI].pin == 29 && uc3b_pin_map[MISO].pin == 28 && uc3b_pin_map[SCK].pin == (UC3BDUINO_SPI_ROUTE == 1 ? 17 : 15));
#endif
    assert(uc3b_pin_map[SS].pin == 16 && uc3b_pin_map[LED_BUILTIN].pin == 23);
    puts("PASS: selected SPI route and stable Arduino indices");
    return 0;
}
