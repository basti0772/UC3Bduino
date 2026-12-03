/* SPDX-License-Identifier: MIT */
#include <stddef.h>
#include <stdint.h>
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>

typedef void (*Constructor)(void);
extern "C" Constructor __ctors_start__[], __ctors_end__[];
extern "C" Constructor __init_array_start__[], __init_array_end__[];
extern "C" void uc3b_run_constructors(void)
{
    Constructor *p = __ctors_end__;
    while (p != __ctors_start__) { Constructor f = *--p; if (f && (uintptr_t)f != UINT32_MAX) { f(); } }
    for (p = __init_array_start__; p != __init_array_end__; ++p) { if (*p) { (*p)(); } }
}
extern "C" {
extern char __heap_start__, __heap_end__;
void *_sbrk(ptrdiff_t amount)
{
    static char *next = &__heap_start__;
    if (amount < 0 || (uintptr_t)amount > (uintptr_t)(&__heap_end__ - next)) { errno = ENOMEM; return (void *)-1; }
    char *previous = next; next += amount; return previous;
}
int atexit(void (*)(void)) { return 0; } /* Firmware has no process-exit phase. */
void _exit(int) { for (;;) { } }
int _write(int, const void *, size_t) { errno = ENOSYS; return -1; }
int _read(int, void *, size_t) { errno = ENOSYS; return -1; }
int _close(int) { errno = EBADF; return -1; }
int _lseek(int, int, int) { errno = ESPIPE; return -1; }
int _fstat(int, struct stat *s) { s->st_mode = S_IFCHR; return 0; }
int _isatty(int) { return 1; }
int _getpid(void) { return 1; }
int _kill(int, int) { errno = EINVAL; return -1; }
char *dtostrf(double value, signed char width, unsigned char precision, char *out) {
    /* Arduino contract requires the caller to provide sufficient storage. */
    sprintf(out,"%*.*f",(int)width,(int)precision,value); return out;
}
char *ltoa(long value, char *out, int base) {
    if (base < 2 || base > 36) { out[0] = 0; return out; }
    unsigned long magnitude = (value < 0 && base == 10) ? 0UL-(unsigned long)value : (unsigned long)value;
    char digits[32]; unsigned int count = 0, pos = 0;
    do { unsigned int d = magnitude % (unsigned int)base; digits[count++] = (char)(d < 10 ? '0'+d : 'a'+d-10); magnitude /= (unsigned int)base; } while (magnitude);
    if (value < 0 && base == 10) { out[pos++] = '-'; }
    while (count) { out[pos++] = digits[--count]; }
    out[pos] = 0; return out;
}
}
void yield(void) { }
long random(long upper) { static uint32_t state = 1; state = state*1664525UL+1013904223UL; return upper > 0 ? (long)(state % (uint32_t)upper) : 0; }
