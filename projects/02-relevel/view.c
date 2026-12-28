#include "level.h"
#include <string.h>
uint8_t panel[8][128];
static void dot(uint8_t x,uint8_t y){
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
static int8_t offset(int16_t d){
    d/=24;
    return (int8_t)(d>18?18:(d< -18?-18:d));
}
static void aim(void){
    uint8_t i,x,y;
    char axis[2]={'X',0};
    for(i=0;i<41;i+=4){dot((uint8_t)(4+i),35);dot(24,(uint8_t)(15+i));}
    box(21,32,7,1);box(21,38,7,1);box(21,33,1,5);box(27,33,1,5);
    axis[0]=(char)('X'+ui.axis1);label(46,33,axis,1);
    axis[0]=(char)('X'+ui.axis2);label(29,13,axis,1);
    x=(uint8_t)(22+offset(ui.delta[ui.axis1]));
    y=(uint8_t)(33-offset(ui.delta[ui.axis2]));
    box(x,(uint8_t)(y+1),5,3);box((uint8_t)(x+1),y,3,5);
}
void draw(void){
    uint16_t d;
    uint8_t i;
    char num[5]="00.0";
    memset(panel,0,sizeof panel);
    label(1,1,"RELEVEL",1);label(94,1,ui.bank?"BANK B":"BANK A",1);
    for(i=0;i<2;i++)box((uint8_t)(112+i*9),8,6,(ui.valid&(1u<<i))?2:1);
    box(1,8,103,1);
    if(ui.state==IDLE || ui.state==LOST || ui.armed || ui.state==MOVE){
        const char *msg=ui.state==LOST?"NO IMU":ui.state==MOVE?"MOVING":ui.state==WAIT?"RELEASE":ui.state==SAVE?"STEADY":"SET TILT";
        label(13,20,msg,3);
        label(14,46,ui.state==LOST?"AUTO RETRY":ui.armed?"AN3 TO CANCEL":ui.state==MOVE?"KEEP STILL":"PRESS OK",2);
        if(ui.armed)box(4,61,(uint8_t)(ui.samples*12),2);
        return;
    }
    aim();
    /* Chord to angle with cubic correction, up to 30 degrees. */
    if(ui.chord>2120)label(60,16,">30",4);
    else{
        d=(uint16_t)(((uint32_t)ui.chord*13988UL+50000UL)/100000UL);
        d=(uint16_t)(d+((uint32_t)d*d*d+3939368UL)/7878736UL);
        num[0]=d>=100?(char)('0'+d/100):' ';num[1]=(char)('0'+d/10%10);num[3]=(char)('0'+d%10);
        label(57,16,num,4);
    }
    label(114,39,"DEG",1);
    label(58,47,ui.state==LOCK?"LOCKED":ui.state==HOLD?"HOLD":"ADJUST",2);
    box(1,61,126,1);if(ui.count)box(1,60,(uint8_t)(ui.count*14),3);
}
