#include "../station.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
static uint8_t nv[16384],rt[8];
static bool rtcok=true;
static char tx[200];static unsigned pos,beeps;
void beep(void){beeps++;}
void UART_Self_Write(uint8_t c){assert(pos<sizeof tx-1);tx[pos++]=(char)c;tx[pos]=0;}
void UART_Self_Print(const char *p){while(*p)UART_Self_Write(*p++);}
bool I2C_Probe(uint8_t a){return a==0x50;}
bool I2C_WriteRead(uint8_t a,const uint8_t *p,uint8_t n,uint8_t *r,uint8_t nr){
 if(a==0x50){unsigned addr=256u*p[0]+p[1];assert(addr>=256&&addr+nr<=sizeof nv&&n==2);memcpy(r,nv+addr,nr);return true;}
 assert(a==0x6f&&n==1&&p[0]+nr<=8);memcpy(r,rt+p[0],nr);return rtcok;
}
bool I2C_Write(uint8_t a,const uint8_t *p,uint8_t n){
 if(a==0x50){unsigned addr=256u*p[0]+p[1];assert(addr>=256&&addr+n-2<=sizeof nv);memcpy(nv+addr,p+2,n-2);return true;}
 assert(a==0x6f&&*p+n<=9);memcpy(rt+*p,p+1,n-1);return rtcok;
}
static char *cmd(const char *p){tx[0]=0;pos=0;while(*p)station_rx(*p++);station_rx('\n');return tx;}
static uint8_t bcd(int n){return n/10*16+n%10;}
static void timeof(int h,int min,int s){uint8_t b[7]={bcd(s)|128,bcd(min),bcd(h),9,0x27,0x12,0x26};memcpy(rt,b,7);}
static void snap(const char *name){
 char path[100];snprintf(path,sizeof path,"artwork/%s.bin",name);render();FILE *f=fopen(path,"wb");assert(f);assert(fwrite(pixels,1,1024,f)==1024);fclose(f);
}
int main(void){
 memset(nv,255,sizeof nv);station_start();assert(m.flags==DISK&&m.points==0);
 assert(!strcmp(cmd("!HELLO"),"MIKA RTC1\r\n"));assert(!strcmp(cmd("!SET202612270745242*75"),"ERR FORMAT\r\n"));
 assert(!strcmp(cmd("!PING"),"MIKA ENV1\r\n"));assert(!strcmp(cmd("!DIAG"),"DIAG,1,0,0,300,700,60,0,60,0\r\n"));
 timeof(8,0,0);station_sample(true,245,536,true,105);
 assert(!strcmp(cmd("!ENV"),"ENV,202612270800001,245,536,105,65535,271,1\r\n"));
 assert(m.flags==15&&m.points==1);assert(!strcmp(m.iso,"202612270800001"));
 assert(!strcmp(cmd("!GET"),"RTC 202612270800001\r\n"));
 assert(!strcmp(cmd("!FREEZE"),"FROZEN,1\r\n"));
 char first[128];strcpy(first,cmd("!LOG0000"));assert(strstr(first,",245,536,105,0"));
 timeof(8,1,0);station_sample(true,246,541,true,112);
 assert(m.points==2&&!strcmp(first,cmd("!LOG0000")));assert(!strcmp(cmd("!LIVE"),"LIVE\r\n"));
 assert(strstr(cmd("!LOG0000"),",246,541,112,0"));assert(!strcmp(cmd("!LOG0002"),"ERR LOG\r\n"));
 station_key(RIGHT);for(int k=0;k<60;k++)m.trace[k]=k<56?65535:(uint16_t)(763+(k&1));snap("small");
 station_key(NEXT);station_key(LEFT);station_key(OK);station_key(UP);station_key(OK);
 assert(m.cfg.hi==305&&m.toast==1);station_start();assert(m.points==2&&m.cfg.hi==305);
 station_key(LEFT);station_key(OK);station_key(DOWN);station_key(LEFT);assert(m.cfg.hi==305);station_key(NEXT);
 m.cfg.sleep=15;m.cfg.sound=1;cmd("!FREEZE");
 for(int i=0;i<15;i++){timeof(8,1,i);station_sample(true,260,590,true,48);}
 assert(!strcmp(cmd("!LOG0000"),"ERR LOG\r\n"));cmd("!LIVE");
 assert(m.flags&DARK);station_ps(true,100);
 assert(m.flags&DARK);station_ps(true,102);assert(!(m.flags&DARK));
 for(int i=1;i<=3;i++){timeof(8,1,15+i);station_sample(true,310,720,true,111);assert(m.live.alert==(i==3?3:0));}
 assert(beeps==1);station_key(OK);assert(m.flags&MUTED);timeof(8,1,19);station_sample(true,300,690,true,100);assert(m.live.alert==3);
 timeof(8,1,20);station_sample(true,295,670,true,100);assert(!m.live.alert&&!(m.flags&MUTED));
 for(int i=2;i<60;i++){
    timeof(8,i,2);
    int t=227+i/4+12*sin(i/6.)+5*cos(i/3.1);
    int r=(i>=31&&i<=40)?768:474+45*cos(i/7.);
    station_sample(true,t,r,true,110+(int)(80*cos(i/4.)+12*sin(i)));
 }
 timeof(9,0,0);station_sample(true,246,533,true,381);station_ps(true,18);station_key(NEXT);
 assert(m.points==61&&m.page==HOME);snap("home");
 station_key(RIGHT);snap("trend");station_key(DOWN);snap("rh");station_key(RIGHT);snap("optics");
 station_key(RIGHT);for(int i=0;i<200;i++)station_scan();assert(m.evCount==8&&m.evType==2&&m.peakH==768);snap("events");
 station_key(RIGHT);snap("clock");station_key(RIGHT);snap("prefs");station_key(OK);snap("edit");station_key(OK);
 station_start();assert(m.points==61);timeof(9,0,2);station_sample(true,250,540,true,180);assert(m.points==61);station_key(RIGHT);station_key(RIGHT);station_key(RIGHT);
 for(int i=0;i<200;i++)station_scan();
 assert(m.evCount==8);station_key(NEXT);rtcok=false;station_sample(false,210,520,false,555);assert(m.flags==DISK);snap("fault");
 rtcok=true;for(int i=0;i<6;i++)station_sample(true,340,520,false,1);
 assert(!(m.flags&TIME_OK));m.live.temp=-123;m.live.rh=1000;snap("extreme");
 for(int i=0;i<20000;i++){station_rx((uint8_t)rand());if(i%37==0){pos=0;station_key((uint8_t)(1+rand()%6));render();}}
 puts("PASS: live core + EEPROM + RTC/UART + controls + alert/debounce + wake + gap + reboot + 20000 random bytes");
 return 0;
}
