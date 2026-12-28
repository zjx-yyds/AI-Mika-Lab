#include "gate.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t now;
static void feed(uint16_t value,unsigned count){
    while(count--){now+=10;sample(true,value,now);draw();}
}
static void ready(void){
    reset_gate();feed(2,16);assert(ui.phase==READY);
}
static void trigger(void){feed(132,2);}
static void scenarios(void){
    unsigned i;
    reset_gate();feed(80,18);assert(ui.phase==CLEAR_ZONE);
    feed(1,12);feed(25,1);assert(!ui.samples);
    feed(2,16);assert(ui.phase==READY && ui.base==2);
    feed(45,1);feed(1,2);assert(ui.phase==READY);
    puts("PASS calibration rejects obstructions, unstable window, single spike");
    trigger();assert(ui.phase==RUNNING && !ui.number && ui.led);
    feed(4095,30);feed(1,2);trigger();feed(25,9);trigger();
    assert(!ui.number && ui.blocked && !ui.led);
    feed(18,3);assert(!ui.blocked);
    feed(41,1);feed(42,2);assert(ui.number==1 && ui.best==51);
    puts("PASS sustained hand, hysteresis, exact thresholds, edge timestamp");
    ready();trigger();
    for(i=1;i<=12;i++){feed(1,i+3);trigger();assert(ui.number==i);}
    assert(ui.best==6 && selected_lap()==17);
    action(STOP_RUN);feed(1,6);trigger();assert(ui.number==12);
    for(i=0;i<12;i++)action(OLDER);
    assert(ui.back==7 && selected_lap()==10);
    for(i=0;i<12;i++)action(NEWER);
    assert(!ui.back && selected_lap()==17);
    action(NEW_RUN);assert(!ui.number && !ui.best && ui.phase==CLEAR_ZONE);
    puts("PASS latest eight, bounded browsing, all-run best, stop and reset");
    ready();sample(false,0,now);draw();assert(ui.phase==SENSOR_LOST);
    feed(1,16);assert(ui.phase==READY);trigger();feed(1,8);trigger();
    sample(false,0,now);draw();feed(132,12);
    assert(ui.phase==REVIEW && ui.reason==LOST && ui.number==1 && ui.best==10);
    ready();trigger();action(STOP_RUN);draw();assert(!ui.number);
    ui.phase=CLOCK_ERROR;action(NEW_RUN);feed(1,20);assert(ui.phase==CLOCK_ERROR);
    puts("PASS sensor loss before/during run, empty stop, failed clock");
    ready();now=UINT32_MAX-44u;trigger();feed(1,18);trigger();
    assert(selected_lap()==20);now=ui.start+99994u;sample(true,1,now);draw();
    assert(ui.elapsed==9999);feed(1,1);assert(ui.reason==LIMIT && ui.number==1);
    ready();trigger();
    for(i=0;i<999;i++){feed(1,3);trigger();}
    assert(ui.number==999 && ui.phase==REVIEW && ui.reason==LOG_FULL);
    puts("PASS 32-bit timer rollover, elapsed limit, 999 laps, framebuffer bounds");
}
static void replay(void){
    unsigned long t;
    unsigned v;
    reset_gate();
    while(scanf("%lu %u",&t,&v)==2){
        sample(true,(uint16_t)v,(uint32_t)t);draw();
    }
    assert(ui.number==1 && ui.best==200);
    puts("PASS prior OPT1 trace (1 Hz): two events, 20.0 s apart, no extra counts");
}
static void demo(void){
    int i;
    reset_gate();now=0;
    for(i=0;i<168;i++){
        unsigned hand=(i>=30 && i<43)||(i>=77 && i<85)||(i>=112 && i<121);
        if(i==135)action(STOP_RUN);
        if(i==150)action(OLDER);
        feed(hand?365:1,1);
        if(fwrite(panel,1,1024,stdout)!=1024)exit(2);
    }
}
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
int main(int argc,char **argv){
    if(argc==1)scenarios();
    else if(!strcmp(argv[1],"trace"))replay();
    else {
#ifdef _WIN32
        _setmode(_fileno(stdout),_O_BINARY);
#endif
        demo();
    }
    return 0;
}
