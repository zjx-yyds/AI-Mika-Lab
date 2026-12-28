#include "beat.h"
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
    {7,1,2,4,7},{0,0,0,0,2},{0,0,7,0,0},{1,1,2,4,4}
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

/* Only OLED page 3 changes during the four guide pulses. */
void draw_cues(void){
    uint8_t i,x;
    for(i=0;i<4;i++){
        for(x=4;x<28;x++){
            panel[3][32*i+x]=(game.cue==i+1u || x==4 || x==27)?255:129;
        }
    }
}
static void header(const char *name){
    label(1,1,name,2);
    digits(79,1,bpm[game.speed],3,2);
    label(104,1,"BPM",2);
    box(0,14,128,1);
}
static void graph(void){
    uint8_t i,x,h;
    int16_t e;
    for(x=1;x<128;x+=3)dot(x,35);
    for(i=0;i<8;i++){
        x=(uint8_t)(4+i*16);
        e=game.error[i];
        if(e==EMPTY){label(x+1,31,"X",2);continue;}
        h=(uint8_t)((e<0?-e:e)/10);
        if(h>10)h=10;
        box(x,35,9,1);
        if(h)box(x+1,e<0?(uint8_t)(35-h):36,7,h);
    }
}
void draw(void){
    int16_t e;
    memset(panel,0,sizeof panel);
    switch(game.mode){
    case HOME:
        label(1,0,"MIKA",2);label(55,0,"HIDE BEAT",2);
        box(0,14,128,1);
        digits(1,20,bpm[game.speed],3,5);
        label(64,22,"BPM",3);label(65,41,"L R SPEED",1);
        label(1,53,"PRESS TO START",2); break;
    case PLAY:
        header("WATCH 4");
        draw_cues();
        label(4,39,"THEN TAP 8",3);
        label(14,58,"KEEP THE SAME INTERVAL",1);break;
    case RESULT:
        label(1,0,"HIT",2);digits(30,0,game.hits,1,2);
        label(38,0,"/8",2);label(64,0,"AVG",2);
        if(game.taken)digits(89,0,game.mae,3,2);
        else label(89,0,"---",2);
        label(113,5,"MS",1);
        label(1,15,"EARLY",1);
        label(54,15,"MISS",1);digits(74,15,8-game.taken,1,1);
        label(90,15,"EXTRA",1);digits(114,15,game.extras,3,1);
        graph();
        label(1,48,"LATE",1);
        label(1,58,"L R DETAIL  TAP RETRY  AN3 HOME",1);
        break;
    case DETAIL:
        header("BEAT");digits(41,1,game.cursor+1u,1,2);
        label(49,1,"/8",2);
        e=game.error[game.cursor];
        if(e==EMPTY)label(17,24,"MISSED",4);
        else{
            digits(2,22,(uint16_t)(e<0?-e:e),3,5);
            label(64,22,"MS",2);
            label(64,37,e<0?"EARLY":e>0?"LATE":"ON TIME",2);
        }
        label(1,58,"L R BROWSE  TAP RETRY  AN3 HOME",1);
        break;
    case CLOCK_FAULT:
        label(2,15,"CLOCK ERROR",2);label(2,38,"CHECK TIMER0",2);break;
    default:
        label(2,15,"TIMING ERROR",2);label(2,38,"AN3 HOME",2);break;
    }
}
