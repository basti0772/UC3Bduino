# Register read template

Set the device address, register and read length for the attached device.
Use external pull-ups on PA09/SCL and PA10/SDA. `endTransmission(false)` queues
the internal address. `requestFrom()` sends it, issues a hardware repeated START,
receives the data and ends with NACK and STOP. Check both return values.
See [Wire](../../docs/WIRE.md) for supported combined transfers.
