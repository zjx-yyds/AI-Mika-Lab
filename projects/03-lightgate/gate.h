#ifndef LIGHTGATE_H
#define LIGHTGATE_H
#include <stdint.h>
#include <stdbool.h>
enum phase {CLEAR_ZONE, READY, RUNNING, REVIEW, SENSOR_LOST, CLOCK_ERROR};
enum command {STOP_RUN, NEW_RUN, OLDER, NEWER};
enum reason {MANUAL, LOST, LIMIT, LOG_FULL};
typedef struct {
    enum phase phase;
    enum reason reason;
    uint16_t raw,lo,hi,sum,base,number,best,laps[8],elapsed;
    uint32_t start,edge,flash;
    uint8_t samples,high,low,back;
    bool blocked,led,record;
} Gate;
extern Gate ui;
extern uint8_t panel[8][128];
void reset_gate(void);
void action(enum command cmd);
void sample(bool ok,uint16_t ps,uint32_t now);
uint16_t selected_lap(void);
void draw(void);
#endif
