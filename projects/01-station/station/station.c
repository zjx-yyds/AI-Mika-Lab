/* We Keep local civil minutes, never extrapolating dates over a clock reset. */
#include "station.h"
#include "../clock/sync.c"
Model m;
static const uint8_t naps[]={0,15,30,60,120};
static uint8_t hotN,wetN,nearN,frozen,lease;
static uint16_t frozenCount,shift;
static char in[24];
static uint8_t used;
static uint32_t lastMin;
static uint8_t sameSeconds;
#define NONE 0xffffffffUL
static void awake(void) {
    m.flags&=(uint8_t)~DARK; m.idle=0; m.dirty=1;
}
static void refresh_history(void) {
    Sample s;
    uint16_t n;
    uint32_t newer=NONE;
    m.cacheFail=0;
    memset(m.trace,255,sizeof m.trace);
    if(!(m.flags&DISK)) return;
    for(n=0;n<60 && n<m.points;n++){
        if(!log_at(n,&s)){m.cacheFail=1; break;}
        if(n==0) m.anchor=s.minute;
        if(s.minute>=newer || m.anchor-s.minute>=60) break;
        newer=s.minute;
        m.trace[59-(uint8_t)(m.anchor-s.minute)]=m.series==0?(uint16_t)(s.temp+500):m.series==1?s.rh:s.light;
    }
}
static void find_event(void) {
    m.evPos=m.evCount=m.evErr=m.evType=0;
    m.evSearching=(m.flags&DISK)&&m.points;
}
void station_scan(void){
    Sample s;
    uint8_t n;
    if(!m.evSearching||m.page!=EVENTS) return;
    for(n=0;n<6 && m.evPos<m.points;n++) {
        if(!log_at(m.evPos++,&s)){m.evErr=1;break;}
        if(!s.alert){ if(m.evCount) break; else continue; }
        if(!m.evCount){m.evEnd=s.minute; m.peakT=s.temp; m.peakH=s.rh;}
        else if(s.minute+1UL!=m.evStart)break;
        m.evStart=s.minute; m.evCount++; m.evType|=s.alert;
        if(s.temp>m.peakT)m.peakT=s.temp;
        if(s.rh>m.peakH)m.peakH=s.rh;
    }
    if(n<6 || m.evPos>=m.points){m.evSearching=0;m.dirty=1;}
}
static void enter(uint8_t page) {
    m.page=page; m.editing=0; m.ttl=0; m.dirty=1;
    if(page==TREND) refresh_history();
    if(page==EVENTS) find_event();
}
void station_start(void) {
    Sample s;
    memset(&m,0,sizeof m);
    m.cfg.hi=300; m.cfg.wet=700; m.cfg.sleep=60; m.cfg.sound=0; m.cfg.near=60;
    m.ps=m.live.light=65535;lastMin=NONE;
    memset(m.lux,255,sizeof m.lux);
    if(log_init(&m.cfg)){
        m.flags=DISK; m.points=log_count();
        if(m.points&&log_at(0,&s)) lastMin=s.minute;
    }
    used=hotN=wetN=nearN=frozen=lease=sameSeconds=0;sync_reset();
    enter(HOME);
}
static void edit_value(bool up) {
    Prefs *p=&m.edit;
    uint8_t i;
    switch(m.sel){
    case 0: if(up?p->hi<500:p->hi>150) p->hi=(int16_t)(p->hi+(up?5:-5)); break;
    case 1: if(up?p->wet<1000:p->wet>300) p->wet=up?p->wet+10u:p->wet-10u;break;
    case 2: for(i=0;i<4&&naps[i]!=p->sleep;i++){}
        p->sleep=naps[up?(i==4?0:i+1):(i==0?4:i-1)];break;
    case 3: p->sound^=1;break;
    default: if(up?p->near<250:p->near>10) p->near=up?p->near+10:p->near-10;break;
    }
}
void station_key(uint8_t k) {
    bool dark=(m.flags&DARK)!=0;
    awake(); if(dark)return;
    if(m.editing){
        if(k==UP||k==DOWN)edit_value(k==UP);
        if(k==OK){
            m.cfg=m.edit; m.editing=0; m.ttl=3;
            m.toast=((m.flags&DISK)&&log_save(&m.cfg))?1:2;
            if(m.toast==2)m.flags&=(uint8_t)~DISK;
            hotN=wetN=0;
        }else if(k==LEFT||k==NEXT||k==RIGHT)m.editing=0;
        return;
    }
    if(k==NEXT){enter(HOME);return;}
    if(k==LEFT||k==RIGHT){
        enter((uint8_t)(k==LEFT?(m.page?m.page-1:PAGES-1):((m.page+1)%PAGES))); return;
    }
    if(m.page==SETTINGS){
        m.ttl=0;
        if(k==OK){m.edit=m.cfg;m.editing=1;}
        else m.sel=(uint8_t)((m.sel+(k==UP?4:1))%5);
    }else if(m.page==TREND){
        m.series=(uint8_t)((m.series+(k==UP?2:1))%3);refresh_history();
    }else if((k==DOWN||k==OK)&&(m.flags&(HOT|WET))){
        m.flags^=MUTED;
    }else if(k==UP)enter(SETTINGS);
    else if(k==OK)enter(m.page==HOME?TREND:HOME);
}
void station_ps(bool ok,uint16_t proximity){
    m.ps=ok?proximity:65535u;
    if(ok&&proximity>=m.cfg.near){
        if(nearN<2)nearN++;
        if(nearN==2){if(m.flags&DARK)awake();m.idle=0;}
    }else nearN=0;
}
static uint32_t stamp(const char *s){
    static const uint16_t month[]={0,31,59,90,120,151,181,212,243,273,304,334};
    uint8_t y=number(s+2),mo=number(s+4);
    uint16_t day=(uint16_t)(365u*y+(y+3u)/4u+month[mo-1]+number(s+6)-1u);
    if(mo>=3&&!(y&3))day++;
    return (uint32_t)day*1440UL+number(s+8)*60u+number(s+10);
}
void station_time(void){
    char t[16];
    if(snapshot(t)){
        if(!strcmp(t,m.iso)){if(sameSeconds<5)sameSeconds++;}
        else sameSeconds=0;
        strcpy(m.iso,t);
        if(sameSeconds<4){m.live.minute=stamp(t);m.flags|=TIME_OK;return;}
    }
    m.flags&=(uint8_t)~TIME_OK;
}
static void detect(uint8_t bit,uint8_t *num,bool above,bool clear) {
    if(clear)m.flags&=(uint8_t)~bit;
    if(!above)*num=0;
    else if(*num<3){if(++*num==3)m.flags|=bit;}
}
void station_sample(bool th,int16_t t,uint16_t rh,bool opt,uint16_t raw) {
    uint8_t prev=m.flags;
    if(frozen&&lease&&!--lease)frozen=2;
    if(m.ttl)m.ttl--;
    if(m.editing && m.idle>=60)m.editing=0;
    if(m.idle<60000u)m.idle++;
    m.frameId++;
    station_time();
    if(opt)m.flags|=OPT;else m.flags&=(uint8_t)~OPT;
    m.live.light=opt?(raw==65535u?65534u:raw):65535u;
    m.lux[m.lightTail]=m.live.light;
    m.lightTail=(uint8_t)((m.lightTail+1)%60);
    if(th){
        m.flags|=CLIMATE;m.live.temp=t;m.live.rh=rh;
        detect(HOT,&hotN,t>=m.cfg.hi,t<=m.cfg.hi-10);
        detect(WET,&wetN,rh>=m.cfg.wet,rh<=m.cfg.wet-30u);
    }else {
        m.flags&=(uint8_t)~(CLIMATE|HOT|WET);
        m.live.temp=0;m.live.rh=0;hotN=wetN=0;
    }
    m.live.alert=(m.flags>>4)&3u;
    if(!m.live.alert)m.flags&=(uint8_t)~MUTED;
    if((m.flags&~prev)&(HOT|WET)){
        awake();m.flags&=(uint8_t)~MUTED;
        if(m.cfg.sound)beep();
    }
    if((m.flags&(DISK|TIME_OK|CLIMATE))==(DISK|TIME_OK|CLIMATE)&&m.live.minute!=lastMin){
        if(log_push(&m.live)){
            lastMin=m.live.minute;m.points=log_count();
            if(frozen==1&&shift<LOG_CAPACITY)shift++;
            if(m.page==TREND)refresh_history();
            if(m.page==EVENTS)find_event();
        }else m.flags&=(uint8_t)~DISK;
    }
    if(m.cfg.sleep&&m.idle>=m.cfg.sleep&&!m.editing&&!(m.live.alert&&!(m.flags&MUTED)))m.flags|=DARK;
    m.dirty=1;
}
static void decimal(int32_t v){
    char str[12];uint8_t i=11;
    str[i]=0;
    if(v<0){UART_Self_Write('-');v=-v;}
    do{str[--i]=(char)('0'+v%10);v/=10;}while(v);
    UART_Self_Print(str+i);
}
static void csv(int32_t v){UART_Self_Write(',');decimal(v);}
static void endline(void){UART_Self_Print("\r\n");}
static void reply(void){
    Sample a;
    uint16_t ix=0;
    uint8_t i;
    if(!strcmp(in,"!ENV")){
        UART_Self_Print("ENV,"); UART_Self_Print((m.flags&TIME_OK)?m.iso:"000000000000000");
        csv(m.live.temp);csv(m.live.rh);csv(m.live.light);csv(m.ps);csv(m.flags|(m.cfg.sound?0:256));csv(m.points);endline();
    }else if(!strcmp(in,"!FREEZE")){
        frozen=1;shift=0;lease=10;frozenCount=m.points;
        UART_Self_Print("FROZEN,");decimal(frozenCount);endline();
    }else if(!strcmp(in,"!LIVE")){
        frozen=0;UART_Self_Print("LIVE\r\n");
    }else if(used==8&&!memcmp(in,"!LOG",4)){
        for(i=4;i<8;i++){if(in[i]<'0'||in[i]>'9'){UART_Self_Print("ERR LOG\r\n");return;}
            ix=(uint16_t)(ix*10u+(uint8_t)(in[i]-'0'));}
        lease=10;
        if(frozen==2||!(m.flags&DISK)||ix>=(frozen?frozenCount:m.points)||!log_at((uint16_t)(ix+(frozen?shift:0)),&a)){
            UART_Self_Print("ERR LOG\r\n");return;}
        UART_Self_Print("LOG,");decimal(ix);csv((int32_t)a.minute);csv(a.temp);csv(a.rh);csv(a.light);csv(a.alert);endline();
    }else if(!strcmp(in,"!DIAG")){
        UART_Self_Print("DIAG,1");csv(m.frameId);csv(m.page);csv(m.cfg.hi);csv(m.cfg.wet);csv(m.cfg.sleep);csv(m.cfg.sound);csv(m.cfg.near);csv(m.lit);endline();
    }else if(!strcmp(in,"!PING"))UART_Self_Print("MIKA ENV1\r\n");
    else if(!strcmp(in,"!HELLO")||!strcmp(in,"!GET")||(used>=4&&!memcmp(in,"!SET",4))){
        sync_reset(); for(i=0;i<used;i++) sync_feed((uint8_t)in[i]);sync_feed('\n');
    }else UART_Self_Print("ERR CMD\r\n");
}
void station_bad(void){used=0;sync_reset();UART_Self_Print("ERR RX\r\n");}
void station_rx(uint8_t c){
    if(c=='!')used=0;
    else if(!used)return;
    if(c=='\r'||c=='\n'){in[used]=0;reply();used=0;}
    else if(c<32||c>126||used>=sizeof in-1)used=0;
    else in[used++]=(char)c;
}
