/* SPDX-License-Identifier: MIT */
#include <Wire.h>
#include "hal/uc3b_device.h"

// For EEPROM-only buses. Reading a byte can consume data on FIFO devices.
static void hexByte(unsigned a)
{
    const char *digits = "0123456789ABCDEF";
    SerialUSB.print("0x");
    SerialUSB.print(digits[a >> 4]);
    SerialUSB.print(digits[a & 15]);
}
void setup()
{
    SerialUSB.begin(115200);
    Wire.begin();
    Wire.setClock(100000UL);
}
void loop()
{
    if (!SerialUSB) { delay(10); return; }
#if UC3B_WIRE_SOFTWARE
    SerialUSB.println("GPIO software 100000 Hz target");
#else
    SerialUSB.println("Hardware TWI 100000 Hz target");
    SerialUSB.print("PBA mask bit 6=");
    SerialUSB.println((unsigned long)((AVR32_PM.pbamask >> 6) & 1));
    SerialUSB.print("CWGR=");
    SerialUSB.println((unsigned long)AVR32_TWI.cwgr);
    SerialUSB.print("GPIO ownership PA09/10=");
    SerialUSB.println((unsigned long)((AVR32_GPIO.port[0].gper >> 9) & 3));
#endif
    SerialUSB.flush();
    unsigned found = 0, nack = 0, errors = 0;
    for (unsigned a = 8; a <= 0x77; ++a) {
        if (Wire.requestFrom(a, 1) == 1) {
            Wire.read();
            hexByte(a);
            SerialUSB.println(" ACK");
            ++found;
        } else if (Wire.lastError() == 2) {
            ++nack;
            continue;
        } else {
            hexByte(a);
            SerialUSB.print(" error=");
            SerialUSB.println((int)Wire.lastError());
            ++errors;
        }
        SerialUSB.flush();
    }
    SerialUSB.print("found="); SerialUSB.print(found);
    SerialUSB.print(" NACK="); SerialUSB.print(nack);
    SerialUSB.print(" errors="); SerialUSB.println(errors);
    SerialUSB.flush();
    delay(2000);
}
