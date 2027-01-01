// SPDX-License-Identifier: MIT
#include <Arduino.h>
#include <SPI.h>
#include "hal/uc3b_gpio.h"
#include "hal/uc3b_clock.h"
#include <string.h>
#include <stdlib.h>

#define OUT SerialUSB
static const Uc3bGpioPin cs = {0,24};
static unsigned long hz = 500000, failures;
static uint8_t bytes[1024];
static void field(unsigned long n) { OUT.print(n); OUT.print(','); }
static void configureBus() {
  SPI.end();
  SPI.clearError();
  if (!SPI.setRoute(SPI_ROUTE_2)) return;
  SPI.begin();
}
static void settings() {
  SPI.beginTransaction(SPISettings(hz, MSBFIRST, SPI_MODE3));
}
static void bench() {
  configureBus();
  if (!SPI.setLoopback(true)) { OUT.println("ERR LOOP"); return; }
  unsigned errors = 0;
  for (unsigned m=0; m<4; ++m) {
    for (unsigned b=0; b<2; ++b) {
      SPI.beginTransaction(SPISettings(1000000,b,m<<2));
      if (SPI.transfer16(0xa517)!=0xa517 || SPI.lastError()) ++errors;
      SPI.endTransaction();
    }
  }
  OUT.print("MODES,"); OUT.println(errors);
  SPI.beginTransaction(SPISettings(4000000,MSBFIRST,SPI_MODE3));
  for (unsigned kind=0; kind<3; ++kind) {
    if (kind==2 && !SPI.beginDMA()) { OUT.println("ERR DMA"); break; }
    for (unsigned n=1; n<=1024; n*=2) {
      unsigned long lo=~0UL, hi=0, sum=0;
      errors=0;
      for (unsigned k=0; k<16; ++k) {
        for (unsigned i=0; i<n; ++i) bytes[i]=uint8_t(i+k);
        unsigned long t=micros();
        if (!kind) {
          for (unsigned i=0; i<n; ++i) bytes[i]=SPI.transfer(bytes[i]);
        } else if (kind==1) SPI.transfer(bytes,n);
        else if (!SPI.transferDMA(bytes,n) || !SPI.waitDMA(100)) ++errors;
        t=micros()-t;
        if (t<lo) lo=t;
        if (t>hi) hi=t;
        sum+=t;
        for (unsigned i=0; kind!=2 && i<n; ++i)
          if (bytes[i]!=uint8_t(i+k)) { ++errors; break; }
        if (SPI.lastError()) ++errors;
      }
      OUT.print("B,"); field(kind); field(n); field(lo); field(sum); field(hi);
      OUT.println(errors); OUT.flush();
    }
    if (kind==2) SPI.endDMA();
  }
  SPI.endTransaction();
  configureBus();
}
static bool frame(uint8_t *p, unsigned n) {
  if (!SPI) return false;
  uc3b_gpio_clear(cs);
  SPI.transfer(p,n);
  uc3b_gpio_set(cs);
  return !SPI.lastError();
}
static bool reg(unsigned r, unsigned &value) {
  uint8_t p[5]={0x50,uint8_t(r<<2),0,0,0};
  if (!frame(p,5) || (p[2]&0xf3)) return false;
  value=(p[3]<<8)|p[4];
  return true;
}
static void reads(unsigned long n) {
  settings();
  unsigned long lo=~0UL, hi=0, sum=0, errors=0;
  if (!SPI) { OUT.println("ERR SETTINGS"); SPI.endTransaction(); return; }
  for (unsigned long i=0; i<n; ++i) {
    unsigned v;
    unsigned long t=micros();
    bool ok=reg(0,v);
    t=micros()-t;
    if (!ok || v!=0x7c) ++errors;
    if (t<lo) lo=t;
    if (t>hi) hi=t;
    sum+=t;
  }
  OUT.print("R,"); field(hz); field(SPI.clockHz()); field(n); field(errors);
  field(lo); field(sum); field(hi); OUT.println((unsigned long)SPI.lastError());
  failures+=errors;
  SPI.endTransaction();
}
static void info() {
  settings();
  OUT.print("SPI,"); field(uc3b_clock_get_cpu_hz()); field(uc3b_clock_get_hsb_hz());
  field(uc3b_clock_get_pba_hz()); field(uc3b_clock_get_pbb_hz());
  field(uc3b_clock_get_usb_hz()); field(hz); field(SPI.clockHz());
  OUT.println((unsigned long)SPI.getRoute());
  SPI.endTransaction();
}
static unsigned wordAt(const uint8_t *p) { return (unsigned(p[0])<<8)|p[1]; }
static bool startSample() {
  uint8_t p[2]={0x3f,0};
  return frame(p,2) && (p[1]&0xfc)==0x20;
}
static bool finishSample(uint8_t *p) {
  memset(p,0,10);
  p[0]=0x4f;
  return frame(p,10) && p[1]==3 && wordAt(p+2)!=0 && wordAt(p+2)!=65535;
}
static void printSample(const uint8_t *p) {
  field(wordAt(p+2));
  for (unsigned i=4; i<10; i+=2) {
    OUT.print(int(int16_t(wordAt(p+i))));
    if (i<8) OUT.print(',');
  }
  OUT.println();
}
// Only volatile configuration, restricted to timing and gain registers.
static bool ram(unsigned r, unsigned value) {
  if (r!=0 && r!=2) return false;
  uint8_t p[5]={0x60,uint8_t(value>>8),uint8_t(value),uint8_t(r<<2),0};
  bool ok=frame(p,5) && !(p[4]&0xfc);
  delay(2);
  unsigned check;
  return reg(r,check) && value==check && ok;
}
static bool profile(unsigned &r2) {
  unsigned a,b;
  return reg(0,a) && a==124 && reg(1,b) && !b && reg(2,r2) && (r2==0 || r2==18);
}
static void measure() {
  settings();
  unsigned saved;
  uint8_t p[10];
  bool known=profile(saved);
  bool ok=known && (saved==18 || ram(2,18)) && startSample();
  delay(40);
  if (ok && finishSample(p)) { OUT.print("TXYZ,"); printSample(p); }
  else { ++failures; OUT.println("ERR MEAS"); }
  if (known && !saved && !ram(2,saved)) OUT.println("ERR RESTORE");
  SPI.endTransaction();
}
static void sweep() {
  const unsigned long rates[]={50000,100000,250000,500000,1000000,2000000,
                               4000000,6000000,8000000,10000000};
  unsigned long old=hz;
  for (unsigned i=0; i<10; ++i) {
    hz=rates[i];
    settings();
    bool valid=SPI;
    SPI.endTransaction();
    if (!valid) { OUT.print("SKIP,"); OUT.println(hz); continue; }
    unsigned long before=failures;
    reads(1000);
    if (failures==before) measure();
    if (failures!=before) break;
    OUT.flush();
  }
  hz=old;
}
// One second of absolute deadlines. Defer CDC printing until after restoration.
static void capture() {
  static unsigned long stamp[500];
  static uint16_t latency[500];
  static uint8_t data[500][10];
  settings();
  unsigned saved;
  if (SPI.clockHz()<4000000) { OUT.println("ERR USE >=4MHz"); SPI.endTransaction(); return; }
  if (!profile(saved)) { OUT.println("ERR PROFILE"); SPI.endTransaction(); return; }
  // HALLCONF=0, gain=0, RES XYZ=1, OSR/OSR2/filter=0.
  bool ok=ram(0,0) && ram(2,0x2a0);
  unsigned count=0, missed=0, bad=0;
  unsigned long due=micros()+100;
  for (unsigned slot=0; ok && slot<500; ++slot,due+=2000) {
    while ((long)(micros()-due)<0) {}
    unsigned long t=micros();
    if (t-due>=2000) { ++missed; continue; }
    stamp[count]=t;
    bool started=startSample();
    while (micros()-t<1820) {}
    if (!started || !finishSample(data[count])) {
      OUT.print("ERR SAMPLE,"); field(started?1:0);
      OUT.println(started?int(data[count][1]):-1);
      ++bad;
      break;
    }
    latency[count]=uint16_t(micros()-t);
    ++count;
  }
  delay(5);
  bool restored=ram(2,saved);
  restored=ram(0,124) && restored;
  SPI.endTransaction();
  if (!restored) OUT.println("ERR RESTORE");
  if (!ok) OUT.println("ERR CONFIG");
  failures+=bad;
  for (unsigned i=0; i<count; ++i) {
    OUT.print("T,"); field(i); field(stamp[i]); field(latency[i]);
    printSample(data[i]);
    OUT.flush();
  }
  OUT.print("CAP,"); field(count); field(missed); field(bad); OUT.println(restored?1:0);
}
static bool streaming;
static void command(char *q) {
  if (!strcmp(q,"SPI:SWEEP")) sweep();
  else if (!strcmp(q,"SPI:STRESS 100000")) reads(100000);
  else if (!strcmp(q,"SENS:MEAS?")) measure();
  else if (!strcmp(q,"SENS:RATE 500")) capture();
  else if (!strcmp(q,"SENS:START")) streaming=true;
  else if (!strcmp(q,"SENS:STOP")) streaming=false;
  else if (!strcmp(q,"SPI:CLEAR")) { configureBus(); failures=0; }
  else if (!strcmp(q,"SPI:ERRORS?") || !strcmp(q,"STAT?")) {
    OUT.print("E,"); field(failures); field(SPI.getErrorCount()); OUT.println(int(SPI.lastError()));
  } else if (!strncmp(q,"SPI:FREQ ",9)) {
    char *end;
    unsigned long next=strtoul(q+9,&end,10);
    if (*end || next<100000 || next>10000000) OUT.println("ERR RATE");
    else { hz=next; info(); }
  } else if (!strcmp(q,"HELP")) {
    OUT.println("INFO SPI:INFO? SPI:ROUTE? SPI:FREQ? SPI:FREQ Hz SPI:TEST SPI:BENCH SPI:SWEEP");
    OUT.flush();
    OUT.println("SPI:STRESS 100000 SPI:ERRORS? SPI:CLEAR SENS:REGS? SENS:MEAS? SENS:START SENS:STOP SENS:RATE 500 STAT?");
  } else if (!strcmp(q,"SPI:BENCH")) bench();
  else if (!strcmp(q,"SPI:TEST")) reads(1000);
  else if (!strcmp(q,"SENS:REGS?")) {
    settings();
    OUT.print("REG,");
    for (unsigned i=0; i<4; ++i) { unsigned v; if (reg(i,v)) field(v); else OUT.print("ERR,"); }
    OUT.println("END"); SPI.endTransaction();
  } else if (!strcmp(q,"INFO") || !strcmp(q,"SPI:INFO?") || !strcmp(q,"SPI:FREQ?") || !strcmp(q,"SPI:ROUTE?")) info();
  else OUT.println("ERR COMMAND");
  OUT.println("DONE");
}
void setup() {
  uc3b_gpio_config_output(cs);
  uc3b_gpio_set(cs);
  configureBus();
  OUT.begin();
}
void loop() {
  static char line[48];
  static unsigned used;
  if (!OUT) { streaming=false; used=0; return; }
  if (!OUT.available()) { if (streaming) measure(); return; }
  int c=OUT.read();
  if (c=='\r' || c=='\n') {
    line[used]=0;
    if (used && used<sizeof(line)-1) command(line);
    used=0;
  } else if (used<sizeof(line)-1) line[used++]=char(c);
}
