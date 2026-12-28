#include "scope.h"
#include <string.h>

/* One writer (timer) until FROZEN. Only foreground can re-arm. */
volatile uint8_t phase = RELEASE;
static volatile uint8_t trace[NS/8u];
static volatile uint16_t slot, quiet;
static volatile uint8_t mask, pack;
uint8_t view;
Result result;
void reset_trace(void){
    /* Called before enabling IRQ or after a completed capture. */
    view=0;
    quiet=slot=0;
    mask=1;
    pack=0;
    phase=RELEASE;
}
void sample_tick(uint8_t pressed){
    if(phase==RELEASE){
        if(pressed) quiet=0;
        else if(++quiet>=20u*TICKS_MS) phase=ARMED;
        return;
    }
    if(phase==ARMED){
        if(!pressed) return;
        phase=RECORD;
    }
    if(phase!=RECORD) return;
    if(pressed) pack|=mask;
    mask=(uint8_t)(mask<<1);
    if(!mask){
        trace[slot]=pack;
        pack=0; mask=1;
        if(++slot==NS/8u) phase=FROZEN;
    }
}

/* Only review keys use debounce before analysis. Short action on release,
 * long action once. Require a clean release before accepting another key. */
uint8_t buttons_ms(uint8_t keys){
    static uint8_t prior, stable, age, blocked;
    static uint16_t held;
    if(phase!=FROZEN) {
        stable=prior=age=0; held=0; blocked=1;
        return 0;
    }
    if(keys!=prior){prior=keys;age=0;}
    if(age<15) ++age;
    if(age==15){
        if(blocked){
            if(!keys) blocked=0;
            return 0;
        }
        if(stable!=keys){
            uint8_t old=stable;
            stable=keys; held=0;
            if(old && keys){ blocked=1; stable=0; return 0; }
            if(keys==2 || keys==4 || (old==1 && !keys)){
                view=(uint8_t)((view+(keys==2?2:1))%3);
                return 1;
            }
        }
    }
    if(stable==1 && keys==1 && ++held>=1000u){
        reset_trace();
        blocked=1; stable=0; held=0;
        return 1;
    }
    return 0;
}

/* Convert a continuous constant run to columns without losing narrow pulses. */
static uint8_t stride;
static void segment(uint8_t channel,uint16_t start,uint16_t end,uint8_t active){
    uint16_t x,stop;
    if(start>=end || start>=(uint16_t)stride*WIDTH) return;
    stop=(end-1u)/stride;
    if(stop>=WIDTH) stop=WIDTH-1;
    for(x=start/stride;x<=stop;x++) result.wave[channel][x]|=active?2u:1u;
}
void analyze(void){
    static const uint16_t limit[4]={1u,20u,100u,400u};
    static const uint8_t bin[3]={50,5,1};
    uint16_t i,run=0,from[4]={0,0,0,0};
    uint8_t state[4]={0,0,0,0},last=0,b=0,k,initial=1;
    stride=bin[view];
    memset(&result,0,sizeof result);
    for(i=0;i<NS;i++){
        uint8_t down;
        if(!(i&7u)) b=trace[i>>3];
        down=b&1u; b>>=1;
        if(last!=down){
            if(i && initial){
                ++result.extra_edges;
                result.span=i;
            }
            last=down; run=0;
        }
        ++run;
        if(run>=100u) initial=0; /* first 5 ms quiet interval, either level */
        for(k=0;k<4;k++) if(run==limit[k] && state[k]!=down){
            segment(k,from[k],i,state[k]);
            from[k]=i; state[k]=down;
            if(down) ++result.count[k];
        }
    }
    if(initial) result.span=0xffffu;
    for(k=0;k<4;k++) segment(k,from[k],NS,state[k]);
}
