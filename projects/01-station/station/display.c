/* 128x64 OLED. This exact renderer also emits the host proof frames. */
#include "station.h"
#include "glyphs.h"
#include "../labs/font.h"
uint8_t pixels[8][128];
static void pt(uint8_t x,uint8_t y){
    if(x<128&&y<64)pixels[y>>3][x]|=(uint8_t)(1u<<(y&7));
}
static void bar(uint8_t x,uint8_t y,uint8_t w,uint8_t h){
    while(w--){uint8_t i;for(i=0;i<h;i++)pt(x,y+i);x++;}
}
static void inv(uint8_t x,uint8_t y,uint8_t w,uint8_t h){
    uint8_t i,j;
    for(i=0;i<w;i++)for(j=0;j<h;j++){
        if((i==0||i==w-1)&&(j==0||j==h-1))continue;
        pixels[(y+j)>>3][x+i]^=(uint8_t)(1u<<((y+j)&7));
    }
}
static void glyph(uint8_t x,uint8_t y,const uint8_t *data,uint8_t w,uint8_t h){
    uint8_t i,j;
    for(j=0;j<h;j+=8)for(i=0;i<w;i++){
        uint8_t v=*data++,b=(uint8_t)((y+j)>>3),shift=y&7;
        if(x+i<128&&b<8){
            pixels[b][x+i]|=(uint8_t)(v<<shift);
            if(shift&&b<7)pixels[b+1][x+i]|=(uint8_t)(v>>(8-shift));
        }
    }
}
static uint8_t txt(uint8_t x,uint8_t y,const char *s){
    while(*s){uint8_t c=(uint8_t)*s++;if(c==37){static const uint8_t pct[]={0x43,0x23,0x18,0x64,0x62};glyph(x,y,pct,5,8);}else if(c>=32&&c<=126)glyph(x,y,font6[c-32],6,8);x+=6;}
    return x;
}
static void cn(uint8_t x,uint8_t y,const char *s){
    while(*s){glyph(x,y,han[(uint8_t)*s-1],12,12);x+=12;s++;}
}
static void mid(const char *s){cn((uint8_t)(64-6*strlen(s)),29,s);}
static uint8_t num(uint8_t x,uint8_t y,int32_t value,bool tenths){
    char t[10];uint8_t i=9;
    t[9]=0;
    if(value<0){x=txt(x,y,"-");value=-value;}
    if(tenths){t[--i]=(char)('0'+value%10);value/=10;t[--i]='.';}
    do{t[--i]=(char)('0'+value%10);value/=10;}while(value);
    return txt(x,y,t+i);
}
static void pair(uint8_t x,uint8_t y,uint8_t a){
    char s[3]={(char)('0'+a/10),(char)('0'+a%10),0};txt(x,y,s);
}
static uint8_t dec(uint8_t i){return (uint8_t)((m.iso[i]-'0')*10+m.iso[i+1]-'0');}
static void hhmm(uint8_t x,uint8_t y,uint16_t minutes){
    pair(x,y,(uint8_t)(minutes/60));txt(x+12,y,":");pair(x+18,y,(uint8_t)(minutes%60));
}
static void clock_small(uint8_t x,uint8_t y){
    if(!(m.flags&TIME_OK)){txt(x,y,"--:--");return;}
    pair(x,y,dec(8));txt(x+12,y,":");pair(x+18,y,dec(10));
}
static void sun(uint8_t x,uint8_t y){
    static const uint8_t a[]={32,34,136,84,82,83,82,84,136,34,32,0,2,0,1,2,6,2,1,0,2,0};
    glyph(x,y,a,11,11);
}
static void title(const char *s){
    cn(1,0,s);clock_small(97,2);bar(0,14,128,1);
}
static void foot(void){
    uint8_t i;
    for(i=0;i<PAGES;i++){
        if(i==m.page)bar(42+i*8,61,7,3);
        else bar(44+i*8,62,3,1);
    }
}
static void large(uint8_t center,int16_t v,bool hum){
    uint16_t u=(uint16_t)(v<0?-v:v);
    bool round=u>=1000u;
    uint8_t n=(u>=100?2:1)+(round?1:0),i;
    uint8_t w=(uint8_t)(n*14+(round?0:18)+(v<0?7:0)+8);
    uint8_t x=(uint8_t)(center-w/2);
    if(v<0){bar(x,30,6,2);x+=7;}
    for(i=n;i>0;i--){
        glyph(x,21,big[(u/(i==3?1000:(i==2?100:10)))%10],14,19);x+=14;
    }
    if(!round){bar(x,36,3,3);x+=4;glyph(x,21,big[u%10],14,19);x+=14;}
    if(!hum){bar(x,21,3,1);bar(x,24,3,1);pt(x,22);pt(x+2,22);pt(x,23);pt(x+2,23);}
    txt(x,hum?22:27,hum?"%":"C");
}
static void home(void){
    const char *state=H_OKAY;
    if(!(m.flags&CLIMATE))state=H_LOST;
    else if(m.live.alert)state=(m.flags&MUTED)?H_MUTE:m.live.alert==1?H_HOT:m.live.alert==2?H_DAMP:H_ALERT;
    else if(m.live.temp<160)state=H_COLD;
    else if(m.live.rh<350)state=H_DRY;
    else if(m.live.rh>=650)state=H_HUMID;
    else if(m.live.temp>=280)state=H_HIGH;
    clock_small(1,2);
    if(m.flags&TIME_OK){pair(40,2,dec(4));txt(52,2,"/");pair(58,2,dec(6));}
    else cn(38,0,H_TIME);
    if(!(m.flags&DISK))txt(75,2,"ERR");
    else{
        static const uint8_t disk[]={255,129,157,157,157,129,185,254,252,1,1,1,1,1,1,1,1,1};
        glyph(80,2,disk,9,9);
    }
    cn(101,0,state);inv(98,0,30,13);
    bar(0,15,128,1);bar(63,21,1,18);
    if(m.flags&CLIMATE){large(31,m.live.temp,false);large(96,(int16_t)m.live.rh,true);}
    else{txt(12,27,"--.- C");txt(78,27,"--.- %");}
    if(m.flags&HOT)bar(3,41,56,2);
    if(m.flags&WET)bar(68,41,56,2);
    sun(2,46);
    if(m.flags&OPT){
        uint16_t u=m.live.light;uint8_t i=0;
        num(18,48,u,false);
        while(u&&i<13){bar(54+4*i,50,3,4);i++;u>>=1;}
        while(i<13){bar(54+4*i,53,3,1);i++;}
    }else txt(18,48,"--");
    txt(110,48,"ALS");
}
static void plot(const uint16_t *data,uint8_t offset,uint8_t metric,bool live){
    uint16_t lo=65535,hi=0,v,last=65535;
    uint8_t i,py=0,x,y,top=live?27:20,bottom=live?55:49;
    for(i=0;i<60;i++){
        v=data[i];if(v==65535)continue;
        if(v>hi)hi=v;
        if(v<lo)lo=v;
    }
    if(lo==65535){mid(H_NODATA);return;}
    /* Tiny changes must not occupy a full screen. Labels are scale limits. */
    {
        uint16_t span=metric==0?20u:(metric==1?50u:64u);
        uint16_t end=metric==1?1000u:65534u;
        if(hi-lo<span){
            uint16_t midval=(uint16_t)(lo+(hi-lo)/2u);
            lo=midval<span/2u?0u:(uint16_t)(midval-span/2u);
            if(lo>end-span)lo=(uint16_t)(end-span);
            hi=(uint16_t)(lo+span);
        }
    }
    for(i=0;i<60;i++){
        x=(uint8_t)(4+2*i);v=data[(i+offset)%60];
        if(!(i%3)){pt(x,top);pt(x,bottom);}
        if(v==65535){py=0;continue;}
        y=hi==lo?(uint8_t)((bottom+top)/2):(uint8_t)(bottom-((uint32_t)(v-lo)*(bottom-top))/(hi-lo));
        if(py){uint8_t a=(y<py?y:py);bar(x-1,a,1,(uint8_t)((y>py?y:py)-a+1));}
        pt(x,y);pt(x,y+1);py=y;last=v;
        if(!(i%2)){uint8_t q;for(q=(uint8_t)(y+4);q<bottom;q+=4)pt(x,q);}
    }
    if(py)bar(121,py-1,3,3);
    if(!live){
        uint8_t n=0;
        for(i=0;i<60;i++)if(data[i]!=65535)n++;
        pair(50,52,n);txt(62,52,"/60");
        int16_t adjust=metric==0?500:0;
        num(2,53,(int32_t)lo-adjust,metric!=2);
        num(96,53,(int32_t)hi-adjust,metric!=2);
        if(data[59]!=65535)num(74,2,(int32_t)last-adjust,metric!=2);else txt(74,2,"--");
        txt(112,2,metric==0?"C":metric==1?"%":"");
    }
}
static void trend(void){
    cn(1,0,m.series==0?H_TEMP:m.series==1?H_RH:H_LUX);txt(34,2,"60MIN");
    bar(0,14,128,1);
    if(!(m.flags&DISK))mid(H_FAIL);
    else if(m.cacheFail)mid(H_FAULT);
    else if(!m.points)mid(m.flags&TIME_OK?H_EMPTY:H_TIME);
    else {plot(m.trace,0,m.series,false);if(!(m.flags&TIME_OK)||m.anchor!=m.live.minute)txt(64,2,"!");}
}
static void optic(void){
    cn(0,0,H_LUX);txt(31,2,"60S");cn(74,0,H_NEAR);
    if(m.flags&OPT){
        if(m.ps==65535)txt(103,2,"--");else num(103,2,m.ps,false);
        txt(1,16,"ALS");num(24,16,m.live.light,false);
        txt(77,16,"PS>=");num(104,16,m.cfg.near,false);
        plot(m.lux,m.lightTail,2,true);
    }else mid(H_LOST);
}
static void event(void){
    title(H_PEAK);
    if(!(m.flags&DISK)){mid(H_FAIL);return;}
    if(m.evErr){mid(H_FAULT);return;}
    if(m.evSearching){mid(H_SCAN);return;}
    if(!m.evCount){mid(m.points?H_NOEV:H_EMPTY);return;}
    cn(1,18,m.evType==1?H_HOT:m.evType==2?H_DAMP:H_BOTH);
    hhmm(33,20,(uint16_t)(m.evStart%1440));txt(65,20,"-");hhmm(74,20,(uint16_t)(m.evEnd%1440));
    if(m.evEnd/1440!=m.evStart/1440)txt(107,20,"+1");
    cn(num(2,34,m.evCount,false)+3,32,H_ROWS);
    txt(75,34,"T");txt(num(84,34,m.peakT,true),34,"C");
    if((m.flags&TIME_OK)&&m.evEnd<=m.live.minute&&m.live.minute-m.evEnd<100000UL){txt(2,49,"-");txt(num(9,49,(int32_t)(m.live.minute-m.evEnd),false),49,"MIN");}else txt(2,49,"--");
    txt(75,49,"H");txt(num(84,49,m.peakH,true),49,"%");
}
static void dial(void){
    uint8_t i;
    cn(1,0,H_BRAND);txt(34,3,"M I K A");bar(0,14,128,1);
    if(m.flags&TIME_OK){txt(103,3,"20");pair(115,3,dec(2));}
    if(!(m.flags&TIME_OK)){mid(H_TIME);return;}
    for(i=0;i<4;i++)glyph(1+i*21+(i>1?6:0),19,giant[(uint8_t)(m.iso[8+i]-'0')],22,31);
    bar(44,27,3,3);bar(44,38,3,3);
    glyph(97,28,big[(uint8_t)(m.iso[12]-'0')],14,19);
    glyph(111,28,big[(uint8_t)(m.iso[13]-'0')],14,19);
    pair(1,52,dec(4));txt(13,52,"/");pair(19,52,dec(6));
    cn(103,51,H_WK);glyph(115,51,han[(uint8_t)H_DAY[(uint8_t)(m.iso[14]-'1')]-1],12,12);
}
static void settings(void){
    const Prefs *p=m.editing?&m.edit:&m.cfg;
    uint8_t i;
    cn(1,0,H_PREF);
    if(m.ttl)cn(m.toast==1?91:79,0,m.toast==1?H_DONE:H_RAM);
    else{txt(50,2,"OK");cn(64,0,m.editing?H_SAVE:H_EDIT);txt(109,2,"/5");num(103,2,m.sel+1,false);}
    bar(0,14,128,1);
    for(i=0;i<3;i++){
        uint8_t row=(uint8_t)((m.sel+4+i)%5),y=(uint8_t)(17+i*14),x;
        cn(9,y,row==0?H_HI:row==1?H_WET:row==2?H_NAP:row==3?H_BEEP:H_HAND);
        if(row==0||row==1){
            x=num(78,y+2,row==0?p->hi:(int16_t)p->wet,true);txt(x,y+2,row?"%":"C");
        }else if(row==2){
            if(p->sleep)txt(num(78,y+2,p->sleep,false),y+2,"s");else cn(78,y,H_OFF);
        }else if(row==3)cn(78,y,p->sound?H_ON:H_OFF);
        else num(78,y+2,p->near,false);
        if(i==1){txt(1,y+2,">");if(m.editing)inv(68,y-1,58,14);else inv(0,y-1,128,14);}
    }
}
void render(void){
    memset(pixels,0,sizeof pixels);
    switch(m.page){
        case HOME:home();break;
        case TREND:trend();break;
        case OPTICS:optic();break;
        case EVENTS:event();break;
        case DIAL:dial();break;
        default:settings();break;
    }
    foot();
}
