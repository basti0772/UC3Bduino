// SPDX-License-Identifier: MIT
#include <Arduino.h>
#include <UC3Bduino_SD.h>

UC3Bduino_SD card;

void setup() {
    SerialUSB.begin();
    // Deselect the display and touch controller on the reference assembly.
    pinMode(SS, OUTPUT);
    digitalWrite(SS, HIGH);
    pinMode(A3, OUTPUT);
    digitalWrite(A3, HIGH);
}

void loop() {
    if (!SerialUSB) return;
    if (card.begin(A5) && card.open("/bild.jpg")) {
        uint8_t buffer[64];
        uint32_t bytes = 0;
        while (size_t n = card.read(buffer, sizeof(buffer))) bytes += n;
        SerialUSB.print("Bytes read = ");
        SerialUSB.println((unsigned long)bytes);
        card.close();
    }
    SerialUSB.print("SD error = ");
    SerialUSB.println((unsigned int)card.lastError());
    delay(5000);
}
