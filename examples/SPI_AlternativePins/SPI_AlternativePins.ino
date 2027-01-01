// SPDX-License-Identifier: MIT
// PA29 MOSI, PA28 MISO, PA15 SCK. Disconnect slaves or hold every CS high.
#include <SPI.h>
void setup() {
  SerialUSB.begin();
  if (!SPI.setRoute(SPI_ROUTE_2)) return;
  SPI.begin();
}
void loop() {
  if (!SerialUSB) return;
  uint8_t tx[] = {0x69,0xb4}, rx[2];
  bool ok = SPI && SPI.setLoopback(true);
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE3));
  ok = ok && SPI.transfer(tx, rx, sizeof(tx)) && rx[0]==tx[0] && rx[1]==tx[1];
  SPI.endTransaction();
  SerialUSB.println(ok ? "PASS" : "FAIL");
  delay(1000);
}
