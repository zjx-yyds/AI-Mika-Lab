#include "gate.h"
#include <string.h>
#ifndef __XC8
#include <stdlib.h>
#endif
uint8_t panel[8][128];
static void dot(uint8_t x,uint8_t y){
#ifndef __XC8
    if(x>=128 || y>=64)abort();
#endif
    panel[y>>3][x]|=(uint8_t)(1u<<(y&7));
}
static void box(uint8_t x,uint8_t y,uint8_t w,uint8_t h){
    uint8_t i,j;
    for(i=0;i<w;i++)for(j=0;j<h;j++)dot((uint8_t)(x+i),(uint8_t)(y+j));
}
static const uint8_t font[][5]={
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7},
    {2,5,7,5,5},{6,5,6,5,6},{7,4,4,4,7},{6,5,5,5,6},{7,4,6,4,7},
    {7,4,6,4,4},{7,4,5,5,7},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,7},
    {5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},{7,5,5,5,7},
    {7,5,7,4,4},{7,5,5,7,1},{7,5,6,5,5},{7,4,7,1,7},{7,2,2,2,2},
    {5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},
    {7,1,2,4,7},{0,0,0,0,2},{0,0,7,0,0},{4,2,1,2,4}
};
static void label(uint8_t x,uint8_t y,const char *s,uint8_t scale){
    uint8_t c,k,r,i;
    while(*s){
        c=(uint8_t)*s++;
        if(c!=' '){
            k=(uint8_t)(c>='A'?c-'A'+10:c>='0'&&c<='9'?c-'0':c=='.'?36:c=='-'?37:38);
            for(r=0;r<5;r++)for(i=0;i<3;i++)if(font[k][r]&(4>>i))
                box((uint8_t)(x+i*scale),(uint8_t)(y+r*scale),scale,scale);
        }
        x=(uint8_t)(x+4*scale);
    }
}
static void digits(uint8_t x,uint8_t y,uint16_t n,uint8_t width,uint8_t scale){
    char t[5];
    t[width]=0;
    do {t[--width]=(char)('0'+n%10u);n/=10u;}while(width);
    label(x,y,t,scale);
}
static void seconds(uint8_t x,uint8_t y,uint16_t n,uint8_t scale){
    char t[6];
    t[0]=(n>=1000u)?(char)('0'+n/1000u):' ';
    t[1]=(n>=100u)?(char)('0'+n/100u%10u):' ';
    t[2]=(char)('0'+n/10u%10u);
    t[3]='.';t[4]=(char)('0'+n%10u);t[5]=0;
    label(x,y,t,scale);
}
static void signal_bar(void){
    uint16_t v=ui.raw>ui.base?(uint16_t)(ui.raw-ui.base):0;
    box(2,59,(uint8_t)(v>62u?124u:v*2u),3);
    box(34,56,1,8);box(82,56,1,8);
}
void draw(void){
    memset(panel,0,sizeof panel);
    box(1,13,126,1);
    if(ui.phase==SENSOR_LOST || ui.phase==CLOCK_ERROR){
        label(2,1,"LIGHTGATE",2);
        label(3,24,ui.phase==CLOCK_ERROR?"CLOCK ERROR":"NO OPT1",2);
        label(3,48,ui.phase==CLOCK_ERROR?"CHECK TIMER":"RETRYING",2);
        return;
    }
    if(ui.phase==CLEAR_ZONE || ui.phase==READY){
        label(2,1,"LIGHTGATE",2);
        label(83,3,"PS",1);digits(96,1,ui.raw,4,2);
        if(ui.phase==CLEAR_ZONE){
            label(4,20,"CLEAR OPT1",3);
            label(4,42,"KEEP HAND AWAY",2);
            box(1,56,(uint8_t)(ui.samples*8u),6);
        }else{
            label(23,19,"READY",4);
            label(4,43,"COVER TO START",2);
            signal_bar();
        }
        return;
    }
    label(2,1,ui.phase==REVIEW?"REVIEW":ui.blocked?"LIFT":"RUN",2);
    label(72,1,"LAP",2);
    digits(103,1,(uint16_t)(ui.number-ui.back),3,2);
    if(ui.phase==REVIEW && !ui.number)label(6,21,"NO LAPS",3);
    else{
        seconds(7,18,ui.phase==REVIEW?selected_lap():ui.elapsed,4);
        label(93,28,"S",2);
    }
    if(ui.phase==RUNNING && ui.led)box(114,19,11,17);
    if(ui.phase==REVIEW){
        label(2,42,"BEST",1);seconds(21,40,ui.best,2);
        label(71,42,ui.reason==LOST?"SENSOR LOST":ui.reason==LIMIT?"TIME LIMIT":
            ui.reason==LOG_FULL?"LOG FULL":"STOPPED",1);
        label(2,55,"L R  HISTORY     AN3  NEW RUN",1);
    }else{
        label(2,43,"LAST",1);seconds(20,41,selected_lap(),2);
        label(65,43,ui.record?"BEST.":"BEST",1);seconds(87,41,ui.best,2);
        signal_bar();
    }
}
