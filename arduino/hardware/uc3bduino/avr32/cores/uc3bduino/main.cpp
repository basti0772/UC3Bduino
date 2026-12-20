/* SPDX-License-Identifier: MIT */
#include <Arduino.h>
#include "hal/uc3b_clock.h"
#include "hal/uc3b_system_timer.h"
extern "C" void uc3b_run_constructors(void);

void init(void)
{
    uc3b_clock_init();
    if (!uc3b_system_timer_init()) {
        for (;;) { /* Unsupported clock/init context: do not run invalid time. */
        }
    }
}

extern "C" int main(void)
{
    init();
    uc3b_run_constructors();
#if UC3BDUINO_USB_AUTO_UPLOAD
    // Keep the 1200-baud reset available even in sketches without USB calls.
    SerialUSB.begin();
#endif
    setup();
    for (;;) {
        loop();
    }
    return 0; /* Required by the historical freestanding C++ compiler. */
}
