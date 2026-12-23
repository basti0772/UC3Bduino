/* SPDX-License-Identifier: MIT */
// Minimal SCPI subset. One command per line, one pending error.
#include <string.h>

static char line[32];
static unsigned used;
static bool invalid;
static bool headerError;
static const char *reply = "";

void setup() { SerialUSB.begin(115200); }

void loop()
{
    if (!SerialUSB) {
        used = 0;
        invalid = false;
        reply = "";
        return;
    }
    if (*reply) {
        if (SerialUSB.write((uint8_t)*reply) == 1) ++reply;
        return;
    }
    int c = SerialUSB.read();
    if (c < 0) return;
    if (c != '\r' && c != '\n') {
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        if (c == 0 || used == sizeof(line) - 1) invalid = true;
        else line[used++] = (char)c;
        return;
    }

    line[used] = '\0';
    const char *cmd = line + (line[0] == ':');
    if (invalid) headerError = true;
    else if (!strcmp(line, "*IDN?")) reply = "UC3Bduino,AT32UC3B0256,0,1.0\n";
    else if (!strcmp(line, "*OPC?")) reply = "1\n";
    else if (!strcmp(line, "*CLS")) headerError = false;
    else if (!strcmp(cmd, "SYST:ERR?") || !strcmp(cmd, "SYSTEM:ERROR?") ||
             !strcmp(cmd, "SYST:ERROR?") || !strcmp(cmd, "SYSTEM:ERR?")) {
        reply = headerError ? "-113,\"Undefined header\"\n" : "0,\"No error\"\n";
        headerError = false;
    } else if (used) headerError = true;
    used = 0;
    invalid = false;
}
