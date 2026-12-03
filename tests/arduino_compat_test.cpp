/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <WString.h>
#include <Print.h>
#include <pgmspace.h>
#include "../arduino/hardware/uc3bduino/avr32/cores/uc3bduino/Print.cpp"
class Sink : public Print {
public:
    Sink() : count(0) { }
    size_t write(uint8_t c) { assert(count < sizeof(text)-1); text[count++] = (char)c; text[count] = 0; return 1; }
    char text[64]; size_t count;
};
int main(void) {
    Sink sink; Print &base = sink;
    base.print("virtual "); base.print(123UL);
    assert(strcmp(sink.text,"virtual 123") == 0);
    String a("UC3B"), b(a); a = "changed";
    assert(b == "UC3B" && a.length() == 7);
    base.print(b); assert(strcmp(sink.text,"virtual 123UC3B") == 0);
    b = b; b = b.c_str(); assert(b == "UC3B");
    char out[3]; b.toCharArray(out,sizeof(out)); assert(strcmp(out,"UC") == 0);
    String empty((const char *)0); assert(empty.length() == 0);
    uint8_t bytes[8]; uint32_t expected = 0x12345678UL;
    memcpy(bytes+1,&expected,4); assert(pgm_read_dword(bytes+1) == expected);
    puts("PASS: virtual Print dispatch, owning String copy/alias/bounds, unaligned program-memory reads");
}
