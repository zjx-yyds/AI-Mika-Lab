#ifndef STATION_H
#define STATION_H
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "logbook.h"
enum { HOME, TREND, OPTICS, EVENTS, DIAL, SETTINGS, PAGES };
enum { CLIMATE=1, OPT=2, TIME_OK=4, DISK=8, HOT=16, WET=32, DARK=64, MUTED=128 };
enum { NEXT=1, OK=2, UP=3, DOWN=4, LEFT=5, RIGHT=6 };
typedef struct {
    Prefs cfg,edit;
    Sample live;
    char iso[16];
    uint16_t ps, points, evCount, evPos, idle;
    uint8_t flags,page,series,sel,editing,dirty,toast,ttl;
    uint8_t lightTail,lit,evSearching,evErr,evType,cacheFail,frameId;
    uint32_t evStart,evEnd;
    int16_t peakT;
    uint16_t peakH;
    uint16_t trace[60],lux[60];
    uint32_t anchor;
} Model;
extern Model m;
extern uint8_t pixels[8][128];
void render(void);
void station_start(void);
void station_key(uint8_t key);
void station_ps(bool ok,uint16_t proximity);
void station_sample(bool th,int16_t t,uint16_t rh,bool opt,uint16_t raw);
void station_rx(uint8_t c);
void station_bad(void);
void station_scan(void);
void station_time(void);
void beep(void);
#endif
