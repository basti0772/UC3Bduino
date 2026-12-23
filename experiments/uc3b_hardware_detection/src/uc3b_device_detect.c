// SPDX-License-Identifier: MIT
#include "uc3b_device_detect.h"
#ifndef DETECT_HOST
#include "uc3b_device.h"
#endif

/* 32059L tables 7-1, 14-7, 27-27. No compiler target macro participates. */
struct part { uint32_t did; const char *name; uint16_t flash; };
static const struct part parts[] = {
    {0x01eea03f, "AT32UC3B064", 64},   {0x01eeb03f, "AT32UC3B164", 64},
    {0x01ee603f, "AT32UC3B0128", 128}, {0x01ee903f, "AT32UC3B1128", 128},
    {0x01ee403f, "AT32UC3B0256", 256}, {0x01ee503f, "AT32UC3B1256", 256},
    {0x0205003f, "AT32UC3B0512", 512}, {0x0205203f, "AT32UC3B1512", 512}
};

void device_decode(device_info *d, uint32_t did, unsigned fsz)
{
    static const unsigned capacities[] = {0,64,128,256,0,512,0,0};
    unsigned i;
    d->id = did;
    d->model = "UNKNOWN";
    d->revision = 0;
    d->flash = fsz < 8 ? capacities[fsz] : 0;
    d->ram = 0;
    d->consistent = false;
    d->serial_valid = false;
    for (i=0; i<sizeof(parts)/sizeof(parts[0]); ++i) {
        const struct part *p = &parts[i];
        if ((did & 0x0fffffffUL) != p->did) continue;
        d->model = p->name;
        d->revision = 'A' + (did >> 28);
        d->consistent = d->flash == p->flash;
        if (d->consistent) d->ram = d->flash == 512 ? 96 : d->flash == 64 ? 16 : 32;
        return;
    }
}

#ifndef DETECT_HOST
void device_detect(device_info *d)
{
    uint32_t did, fsr;
    unsigned i, any = 0, all = 255;
    volatile const uint8_t *uid = (volatile const uint8_t *)0x80800204UL;
    __asm__ __volatile__("mfdr %0, 0" : "=r"(did));
    fsr = AVR32_FLASHC.fsr;
    device_decode(d, did, (fsr & AVR32_FLASHC_FSR_FSZ_MASK) >> AVR32_FLASHC_FSR_FSZ_OFFSET);
    if (!d->consistent || d->revision == 'B') return;
    for (i=0; i<15; ++i) {
        d->serial[i] = uid[i];
        any |= d->serial[i];
        all &= d->serial[i];
    }
    d->serial_valid = any != 0 && all != 255;
}
#endif
