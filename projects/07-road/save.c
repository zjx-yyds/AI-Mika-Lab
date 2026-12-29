#include "race.h"
#include <string.h>
uint16_t high;
uint8_t ram;
static uint8_t slot,serial,buf[16];
static uint16_t check(void){
    uint16_t a=1,b=0;uint8_t i;
    for(i=0;i<14;i++){a=(a+buf[i])%255u;b=(b+a)%255u;}
    return (uint16_t)(b*256u+a);
}
static bool valid(void){
    return !memcmp(buf,"RDX1",4) && check()==(uint16_t)(buf[14]+256u*buf[15]);
}
static bool empty(void){
    uint8_t i;for(i=0;i<16;i++)if(buf[i]!=255)return false;
    return true;
}
void load_book(void){
    uint8_t i;
    high=0;slot=0;serial=0;ram=0;
    for(i=48;i<=112;i+=64){
        if(!nv_read(i,buf)){ram=1;continue;}
        if(empty())continue;
        if(!valid()){ram=1;continue;}
        if(!slot || (uint8_t)(buf[4]-serial)<128){
            slot=i;serial=buf[4];high=(uint16_t)(buf[5]+256u*buf[6]);
        }
    }
}
void save_record(void){
    uint8_t a=(slot==48?112:48),next=(uint8_t)(serial+1);
    uint16_t sum;
    if(ram||g.kind!=CAMPAIGN)return;
    if(!nv_read(a,buf)||(!empty()&&!valid())){ram=1;return;}
    memset(buf,0,sizeof buf);memcpy(buf,"RDX1",4);buf[4]=next;
    buf[5]=(uint8_t)high;buf[6]=(uint8_t)(high>>8);
    sum=check();buf[14]=(uint8_t)sum;buf[15]=(uint8_t)(sum>>8);
    if(!nv_write(a,buf)||!nv_read(a,buf)||!valid()||buf[4]!=next||
       (uint16_t)(buf[5]+256u*buf[6])!=high){ram=1;return;}
    slot=a;serial=next;
}
