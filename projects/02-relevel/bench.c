#include "level.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
static void tilt(double degrees,int repeats){
    double a=degrees*3.141592653589793/180;
    while(repeats--)sample(1,(int16_t)lround(2048*sin(a)),0,(int16_t)lround(2048*cos(a)));
}
static void tests(void){
    int i;
    tilt(0,12);assert(ui.state==IDLE);
    action(MARK);tilt(0,14);assert(!ui.valid);
    tilt(0,1);assert(ui.valid==1 && ui.state==HOLD);
    tilt(0,7);assert(ui.state==HOLD);
    tilt(0,1);assert(ui.state==LOCK);
    tilt(1.3,1);assert(ui.state==LOCK);
    tilt(1.6,1);assert(ui.state==GUIDE);
    tilt(1.2,12);assert(ui.state==GUIDE);
    tilt(.8,9);assert(ui.state==LOCK);
    tilt(180,1);assert(ui.chord==8192 && ui.state==GUIDE);
    action(BANK_B);tilt(30,10);assert(ui.state==IDLE);
    action(MARK);tilt(30,25);assert(ui.state==LOCK && ui.valid==3);
    action(BANK_A);tilt(30,1);assert(ui.state==GUIDE);
    action(MARK);tilt(45,8);action(CANCEL);tilt(0,10);assert(ui.state==LOCK);
    action(MARK);
    for(i=0;i<101;i++)tilt(i%2?21:24,1);
    assert(!ui.armed && ui.target[0][0]==0);
    action(MARK);tilt(20,8);sample(0,0,0,0);assert(ui.state==LOST && !ui.armed);
    tilt(0,9);assert(ui.state==LOCK);
    sample(1,0,0,0);assert(ui.state==MOVE);
    sample(1,-32768,32767,0);assert(ui.state==MOVE);
    sample(1,0,0,2300);assert(ui.state==MOVE);
    for(i=-1800;i<=1800;i++){
        double ideal=8192*fabs(sin(i*3.141592653589793/3600));
        tilt(i/10.,1);assert(fabs(ideal-ui.chord)<6);draw();
    }
    action(BANK_B);tilt(30,9);assert(ui.state==LOCK);
    action(MARK);tilt(90,24);assert(ui.axis1==1 && ui.axis2==2);
    action(MARK);for(i=0;i<24;i++)sample(1,0,2048,0);
    assert(ui.axis1==0 && ui.axis2==2 && ui.state==LOCK);
    puts("PASS: timing, movement, timeout, cancel, A/B, hysteresis, inversion, dropout, recovery, vertical axes, 3601 inclinations.");
}
int main(int argc,char **argv){
    int key,ok,x,y,z;
    if(argc<2){tests();return 0;}
    FILE *fp=fopen(argv[1],"wb");assert(fp);
    while(scanf("%d%d%d%d%d",&key,&ok,&x,&y,&z)==5){
        action((uint8_t)key);sample((uint8_t)ok,(int16_t)x,(int16_t)y,(int16_t)z);draw();
        fputc(ui.state,fp);fputc(ui.bank,fp);
        if(fwrite(panel,1,1024,fp)!=1024)return 1;
    }
    return fclose(fp);
}
