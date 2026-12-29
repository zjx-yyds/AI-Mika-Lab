#include "chrono.h"
#include <string.h>
/* CN24C128: 8..47 and 72..111. Each fits one page. No writes on boot,
   in autoplay, on unknown data, or until a record actually improves. */
uint8_t best[24],badges[24],volatile_only;
static uint8_t buf[BANK],active,serial;
static uint16_t sum(void){
    uint16_t a=1,b=0;uint8_t i;
    for(i=0;i<38;i++){a=(a+buf[i])%255u;b=(b+a)%255u;}
    return (uint16_t)(a+256u*b);
}
static bool empty(void){
    uint8_t i;for(i=0;i<BANK;i++)if(buf[i]!=255)return false;
    return true;
}
static bool valid(void){
    return !memcmp(buf,"CH08",4) && sum()==(uint16_t)(buf[38]+256u*buf[39]);
}
uint8_t total_stars(void){
    uint8_t i,t=0;for(i=0;i<24;i++)t+=badges[i];return t;
}
void load_book(void){
    uint8_t i,a;
    memset(best,0,sizeof best);memset(badges,0,sizeof badges);
    active=serial=volatile_only=0;
    for(a=8;a<=72;a+=64){
        if(!nv_read(a,buf)){volatile_only=1;continue;}
        if(empty())continue;
        if(!valid()){
            if(memcmp(buf,"CH08",4))volatile_only=1;
            continue;
        }
        if(!active || (uint8_t)(buf[4]-serial)<128){
            active=a;serial=buf[4];
            memcpy(best,buf+5,24);
            for(i=0;i<24;i++)badges[i]=(uint8_t)((buf[29+i/4]>>(2*(i%4)))&3);
        }
    }
}
void award(void){
    uint8_t i=g.stage,a=active==8?72:8,s=(uint8_t)(serial+1);
    uint8_t score=g.moves>255?255:(uint8_t)g.moves;
    uint16_t v;
    if(g.demo || (best[i] && score>=best[i] && badges[i]>=g.stars))return;
    if(!best[i]||score<best[i])best[i]=score;
    if(g.stars>badges[i])badges[i]=g.stars;
    if(volatile_only)return;
    if(!nv_read(a,buf)||(!empty()&&memcmp(buf,"CH08",4))){volatile_only=1;return;}
    memset(buf,0,BANK);memcpy(buf,"CH08",4);buf[4]=s;
    memcpy(buf+5,best,24);
    for(i=0;i<24;i++)buf[29+i/4]|=(uint8_t)(badges[i]<<(2*(i%4)));
    v=sum();buf[38]=(uint8_t)v;buf[39]=(uint8_t)(v>>8);
    if(!nv_write(a,buf)||!nv_read(a,buf)||!valid()||buf[4]!=s||sum()!=v){
        volatile_only=1;return;
    }
    active=a;serial=s;
}
