#include "gate.h"
#include <string.h>
Gate ui;

void reset_gate(void){
    memset(&ui,0,sizeof ui);
    ui.phase=CLEAR_ZONE;
}
uint16_t selected_lap(void){
    if(!ui.number)return 0;
    return ui.laps[(ui.number-1u-ui.back)&7u];
}
static void finish(enum reason why){
    ui.phase=REVIEW;
    ui.reason=why;
    ui.high=ui.low=ui.back=0;
    ui.led=false;
}
void action(enum command cmd){
    if(ui.phase==CLOCK_ERROR || ui.phase==SENSOR_LOST)return;
    if(cmd==NEW_RUN){reset_gate();return;}
    if(ui.phase==RUNNING && cmd==STOP_RUN){finish(MANUAL);return;}
    if(ui.phase!=REVIEW)return;
    if(cmd==OLDER && ui.back<7 && ui.back+1<ui.number)ui.back++;
    if(cmd==NEWER && ui.back)ui.back--;
}
static void calibrate(uint16_t ps){
    /* Discard the entire window if the hand is already covering OPT1. */
    if(ps>48u){ui.samples=0;return;}
    if(!ui.samples){ui.lo=ui.hi=ps;ui.sum=0;}
    if(ps<ui.lo)ui.lo=ps;
    if(ps>ui.hi)ui.hi=ps;
    if(ui.hi-ui.lo>16){ui.samples=0;return;}
    ui.sum+=ps;
    if(++ui.samples==16){
        ui.base=(ui.sum+8u)/16u;
        ui.phase=READY;
    }
}
static void pass(uint32_t now){
    uint16_t lap;
    ui.led=true;ui.flash=now;ui.blocked=true;
    if(ui.phase==READY)ui.phase=RUNNING;
    else {
        lap=(uint16_t)((ui.edge-ui.start+5u)/10u);
        ui.laps[ui.number&7u]=lap;
        ui.number++;
        ui.record=(!ui.best || lap<ui.best);
        if(ui.record)ui.best=lap;
        if(ui.number==999)finish(LOG_FULL);
    }
    ui.start=ui.edge;
}
void sample(bool ok,uint16_t ps,uint32_t now){
    uint32_t dt;
    if(ui.phase==CLOCK_ERROR || ui.phase==REVIEW)return;
    if(!ok){
        if(ui.phase==RUNNING)finish(LOST);
        else {ui.phase=SENSOR_LOST;ui.samples=0;ui.high=ui.low=0;}
        return;
    }
    if(ui.phase==SENSOR_LOST)reset_gate();
    ui.raw=ps;
    if(ui.phase==CLEAR_ZONE){calibrate(ps);return;}
    if(ui.led && now-ui.flash>=30u)ui.led=false;
    if(ui.blocked){
        if(ps<=ui.base+16u){
            if(++ui.low>=3){ui.low=0;ui.blocked=false;}
        }else ui.low=0;
    }else if(ps>=ui.base+40u){
        if(!ui.high)ui.edge=now;
        if(++ui.high>=2){ui.high=0;pass(now);}
    }else ui.high=0;
    if(ui.phase==RUNNING){
        dt=now-ui.start;
        if(dt>99994UL){finish(LIMIT);return;}
        ui.elapsed=(uint16_t)((dt+5u)/10u);
    }
}
