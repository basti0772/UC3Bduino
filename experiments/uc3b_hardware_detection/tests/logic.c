// SPDX-License-Identifier: MIT
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "uc3b_clock_detect.h"
#include "uc3b_device_detect.h"
int main(void)
{
    uint32_t v[5], mean;
    unsigned i, j, mhz, rc;
    static const unsigned code[] = {1,2,3,5};
    static const unsigned ram[] = {16,32,32,96};
    static const unsigned ids[] = {0x1eea,0x1eeb,0x1ee6,0x1ee9,0x1ee4,0x1ee5,0x2050,0x2052};
    device_info d;
    for (i=0; i<8; ++i) {
        uint32_t did = (ids[i]<<12) | 0x8000003fUL;
        device_decode(&d,did,code[i/2]);
        assert(d.consistent && d.flash==(64u<<(i/2)) && d.ram==ram[i/2]);
        assert(d.model[8]==((i&1) ? '1' : '0') && d.revision=='I');
        device_decode(&d,did,4);
        assert(!d.consistent && !d.ram && !d.flash);
    }
    device_decode(&d,0xffffffff,3);
    assert(!d.consistent && !d.ram && !strcmp(d.model,"UNKNOWN"));
    for (mhz=8; mhz<=16; mhz+=4) {
        for (rc=105; rc<=116; ++rc) {
            for (j=0; j<5; ++j) v[j]=mhz*112000000u/rc+j*1000;
            assert(clock_classify(v,&mean)==mhz*1000000u);
        }
        v[0] += 500000;
        assert(!clock_classify(v,&mean));
    }
    for (i=0; i<20; ++i) {
        if (i==8 || i==12 || i==16 || i==11 || i==13 || i==15 || i==17) continue;
        for (j=0; j<5; ++j) v[j]=i*1000000u;
        assert(!clock_classify(v,&mean));
    }
    puts("PASS: eight device IDs, FSZ cross-checks, RC sweep and rejected windows");
    return 0;
}
