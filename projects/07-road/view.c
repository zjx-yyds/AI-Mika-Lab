#include "race.h"
#include "title.h"
#include <string.h>
uint8_t panel[8][128];
static const char *course(uint8_t k){
    switch(k){case 0:return "METRO";case 1:return "DUNES";case 2:return "ALPINE";default:return "MIDNIGHT";}
}
static void px(int x,int y){
    if((unsigned)x<128u&&(unsigned)y<64u)panel[y>>3][x]|=(uint8_t)(1u<<(y&7));
}
static void hline(int x,int y,int w,uint8_t ink){
    uint8_t *p,m;
    if((unsigned)y>=64u||x>=128)return;
    if(x<0){w+=x;x=0;}if(w>128-x)w=128-x;
    if(w<=0)return;
    p=&panel[y>>3][x];m=(uint8_t)(1u<<(y&7));
    if(ink){while(w--)*p++|=m;}
    else{m=(uint8_t)~m;while(w--)*p++&=m;}
}
static void rect(int x,int y,int w,int h,uint8_t ink){
    while(h-->0)hline(x,y++,w,ink);
}
static void box(int x,int y,int w,int h){rect(x,y,w,h,1);}
static void wipe(int x,int y,int w,int h){rect(x,y,w,h,0);}
static void border(int x,int y,int w,int h){
    box(x,y,w,1);box(x,y+h-1,w,1);box(x,y,1,h);box(x+w-1,y,1,h);
}
#include "font.h"
static void num(uint8_t x,uint8_t y,uint16_t val,uint8_t digits,uint8_t size){
    char str[6];str[digits]=0;
    while(digits){str[--digits]=(char)('0'+val%10);val/=10;}
    label(x,y,str,size);
}
static void center(uint8_t y,const char *s,uint8_t size){
    label((uint8_t)(64-strlen(s)*2*size),y,s,size);
}
static void flag(int x,int y,int cols,int rows){
    int j,i;for(j=0;j<rows;j++)for(i=j&1;i<cols;i+=2)box(x+3*i,y+3*j,3,3);
}
static void banner(uint8_t y,const char *s){
    int w=(int)strlen(s)*8+12;
    wipe(63-w/2,y-4,w+2,18);border(64-w/2,y-3,w,16);center(y,s,2);
}
static void title_car(void){
    uint8_t j,k;
    for(j=0;j<4;j++)for(k=0;k<16;k++){
        uint16_t bits=title[j][k];uint8_t x;
        for(x=0;x<16;x++)if(bits&(0x8000u>>x))px(2+16*j+x,4+k);
    }
    label(4,24,"RUSH  /  64",1);
    flag(103,1,8,3);
    for(j=0;j<4;j++)box(66-3*j,19+3*j,16-2*j,1);
    /* low coupe silhouette, nose points right */
    box(72,19,42,9);box(69,22,55,5);box(74,16,31,3);
    for(j=0;j<6;j++){box(84-j,11+j,15+3*j,1);box(107,17+j,3+3*j,1);}
    for(j=0;j<5;j++){wipe(86-j,12+j,5+j,1);wipe(93,12+j,5+2*j,1);}
    box(66,14,12,2);box(71,15,2,6);wipe(75,20,20,1);wipe(73,21,7,2);
    for(k=0;k<2;k++){
        int x=k?112:83;wipe(x-5,23,11,8);wipe(x-4,22,9,2);
        box(x-3,23,7,8);box(x-4,24,9,6);wipe(x-2,25,5,4);box(x,26,1,2);
    }
    box(3,33,122,1);
}
static void sky(uint8_t tr,int off){
    int x,j,h,k;
    if(tr==0||tr==3){
        if(tr==3){
            box(94,10,6,7);box(93,11,8,5);wipe(96,9,6,6);
            for(x=3;x<128;x+=13)px(x,9+x%5);
        }
        for(j=-1;j<=17;j++){
            x=j*8-off;h=3+((j+4)*13%9);if(tr==3)h=h/2+1;
            box(x,20-h,7,h);if(j%3==1)box(x+3,19-h,1,3);
            for(k=0;k<h-1;k+=3)wipe(x+2,21-h+k,3,1);
        }
    }else{
        int sun=tr==1?92:28;
        box(sun-4,10,9,9);box(sun-5,12,11,5);wipe(sun-5,15,11,1);
        for(j=-1;j<=6;j++){
            x=j*25-off;h=5+((j+2)*7%6);
            for(k=0;k<h;k++){
                int w=tr==1?(k<h-3?5:k*2-3):k*2;
                if(k<4 || tr==1)box(x-w,20-h+k,2*w+1,1);
                else{box(x-w,20-h+k,5,1);box(x+w-3,20-h+k,4,1);}
            }
        }
    }
    box(0,20,128,1);
}
static int mid(int r){
    int k=36-r;
    return 64+((g.curve*k/36)*k)/36-(g.x*r)/77;
}
static int width(int r){return (r*13+4)/8;}
static int pos(int r,int side){return mid(r)+(side*width(r))/90;}
static void post(int x,int y,int s,int side){
    int h=s+2;
    if((unsigned)(x+12)>151u)return;
    if(g.track==0){
        box(x,y-2*h,1,2*h);box(x+(side>0?-s:0),y-2*h,s+1,2);
    }else if(g.track==1){
        box(x,y-h,2,h);box(x-s/2,y-h/2,s+2,1);box(x-s/2,y-h+1,1,h/2);box(x+s+1,y-h,1,h/2);
    }else if(g.track==2){
        int i;box(x,y-3,1,3);
        for(i=0;i<h;i++)box(x-i/2,y-2-h+i,1+(i/2)*2,1);
    }else{
        box(x,y-h,1,h);box(x-s/2,y-h-4,s+1,4);wipe(x-s/2+1,y-h-3,s-1,2);
    }
}
static const uint16_t depth[45]={0,6300,3060,1980,1440,1116,900,746,630,540,468,409,360,318,283,252,225,201,180,161,144,129,115,102,90,79,69,60,51,43,36,29,23,16,11,5,0,0,0,0,0,0,0,0,0};
static void asphalt(void){
    int r,w,c,a,y,x,k;
    uint16_t z;
    uint8_t m;
    for(r=2;r<=44;r++){
        y=19+r;w=width(r);c=mid(r);a=1+r/10;
        z=(uint16_t)(g.dist+depth[r]);m=(uint8_t)(z>>6);
        if(!(m&1)){
            box(c-w-a,y,a+1,1);box(c+w,y,a+1,1);
        }else{px(c-w,y);px(c+w,y);}
        if((z&255u)<112u){
            box(c-w/3,y,1+r/21,1);box(c+w/3,y,1+r/21,1);
        }
        if(r>6 && (m&1)){
            px(c-w-6-r/5,y);px(c+w+6+r/5,y);
        }
        if(g.track==3 && r>7 && !(r&3)){
            box(c-w+3,y,2,1);box(c+w-4,y,2,1);
        }
        if((g.goal-g.dist)<=1050 && depth[r]>=g.goal-g.dist &&
           depth[r]<g.goal-g.dist+28 && r<=36){
            for(k=-w;k<w;k+=4)if(((k+w)/4+y)&1)box(c+k,y,4,1);
        }
    }
    for(k=0;k<5;k++){
        z=(uint16_t)(k*196+195-(int)(g.dist%196));
        r=6480/(z+154);if(r>42)continue;
        x=width(r)+4+r/4;y=19+r;c=mid(r);
        post(c-x,y,1+r/5,-1);post(c+x,y,1+r/5,1);
    }
}
static void traffic_car(int x,int y,int r,uint8_t van){
    int w=1+r/4,h=w+1,i;
    if(van)h+=w/2;
    wipe(x-w-1,y-h-1,2*w+3,h+3);
    box(x-w,y-h/2,2*w+1,h/2+1);
    box(x-w+1,y-h,2*w-1,h);
    if(w<3){wipe(x,y-1,1,1);return;}
    wipe(x-w+2,y-h+1,2*w-3,h/3);
    wipe(x-w+1,y-2,2*w-1,2);
    if(w>=4){px(x-w+2,y-2);px(x+w-2,y-2);}
    if(van)box(x,y-h,1,h/2);
    else if(w>=5)for(i=-1;i<=1;i++)px(x+i,y-1);
}
static void wave_draw(const Wave *v){
    int i,r,y,x;
    if(v->z>1100||v->z< -34)return;
    r=6480/(180+v->z);y=19+r;
    for(i=0;i<3;i++)if(v->lanes&(1u<<i))
        traffic_car(pos(r,lane((uint8_t)i)),y,r,(v->style+i)&1);
    if(v->item && r>5){
        int s=r<12?2:4;
        x=pos(r,lane((uint8_t)((v->item-1)%3)));y-=s;
        wipe(x-s-1,y-s-1,2*s+3,2*s+3);
        border(x-s,y-s,2*s+1,2*s+1);
        if(s==4) {
            if(v->item>3){box(x-2,y,5,1);box(x,y-2,1,5);}
            else label((uint8_t)(x-1),(uint8_t)(y-2),"N",1);
        }else px(x,y);
    }
}
static void player(void){
    int x=64+g.x*15/90,y=56,j;
    if(g.grace>=16)x+=g.frame&1?2:-2;
    wipe(x-12,y-9,25,12);wipe(x-8,y-13,17,5);
    box(x-10,y-6,21,7);box(x-11,y-5,23,4);
    for(j=0;j<5;j++)box(x-6-j,y-12+j,13+2*j,1);
    wipe(x-5,y-11,11,3);wipe(x-6,y-10,13,2);
    box(x-10,y-8,21,3);
    box(x-11,y-8,23,1);wipe(x-9,y-7,19,1);
    wipe(x-9,y-5,19,3);box(x-8,y-4,5,1);box(x+4,y-4,5,1);
    box(x-10,y,4,2);box(x+7,y,4,2);wipe(x-3,y-1,7,2);box(x-1,y-3,3,1);
    if(g.boost){
        for(j=-1;j<2;j+=2){
            box(x+j*5-1,y+1,3,3);box(x+j*5,y+4,1,2+(g.frame&1));
        }
    }
    if(g.grace>13 || g.dirty){
        for(j=0;j<12;j++)px(x+(j%2?1:-1)*(11+(j*3+(int)(g.frame&255))%8),y-5+(j*7+(int)(g.frame&255))%11);
    }
}
static void scenery(void){
    uint8_t i,first=0;
    int x,y;
    sky(g.track,g.curve/4);asphalt();
    if(g.track==2||g.track==3|| (g.track==0 && g.dist>g.goal/2)){
        for(i=0;i<20;i++){
            x=(i*47+(g.frame>>1))&127;y=10+((i*37+g.frame*(g.track==2?2:4))%50);
            if(g.track==2){px(x,y);if((i&3)==0)px(x+1,y);}
            else{px(x,y);px(x-1,y+1);}
        }
    }
    for(i=1;i<CARS;i++)if(g.waves[i].z>g.waves[first].z)first=i;
    for(i=0;i<CARS;i++){
        wave_draw(&g.waves[first]);first=first?first-1:CARS-1;
    }
    if(g.boost){
        for(i=0;i<6;i++){
            y=29+((i*7+g.frame*5)%31);x=57-(y-26);
            px(64-x,y);px(63-x,y+1);px(64+x,y);px(65+x,y+1);
        }
    }
    player();
}
static void hud(void){
    uint8_t i,span=(uint8_t)(g.dist/(g.goal/100));
    wipe(0,0,128,9);
    num(1,1,g.speed,3,1);label(14,1,"KMH",1);
    label(32,1,g.kind==DEMO?(g.autopilot?"AUTO":"DEMO"):g.kind==PRACTICE?"FREE":"ST",1);
    num(50,1,g.track+1,1,1);
    num(62,1,g.score,5,1);
    for(i=0;i<4;i++){
        if(i<g.hp)box(88+4*i,1,3,5);
        else box(88+4*i,5,3,1);
    }
    label(107,1,"X",1);num(112,1,g.chain,2,1);
    box(0,7,span*127/100+1,1);box(127,7,1,1);
    wipe(0,57,38,7);label(1,58,"N",1);border(6,58,31,5);
    box(8,60,g.fuel*27/100,1);
    wipe(93,57,35,7);num(95,58,g.meters,4,1);label(113,58,"M",1);
    if(g.ttl || g.dirty || g.boost){
        const char *s=g.dirty?"EDGE":g.boost?"NITRO":"";
        if(g.ttl && (!g.dirty||g.tip==CRASH))s=g.tip==CRASH?"HIT":g.tip==REPAIR?"FIX":
            g.tip==REFILL?"N PLUS":g.tip==MISS?"CLOSE":g.tip==MANUAL?"KEYS":"PASS";
        wipe(0,9,26,9);label(1,10,s,1);
    }
}
void render(void){
    uint8_t i;
    memset(panel,0,sizeof panel);
    switch(g.scene){
    case TITLE:
        title_car();
        label(4,38,"LR",1);label(15,38,g.mode?"KEYS":"TILT",1);
        label(41,38,"BEST",1);num(62,38,high,5,1);label(91,38,ram?"RAM":"SAVED",1);
        if((g.frame&15)<13)label(4,48,"OK RACE",1);
        label(65,48,"AN3 DEMO",1);
        label(4,57,"UP TRACK",1);label(65,57,"DOWN HELP",1);break;
    case HELP:
        center(3,"DRIVE",2);center(20,"AUTO THROTTLE",1);
        center(29,"UP / AN3 NITRO   DOWN BRAKE",1);
        center(38,"OK PAUSE     N FUEL   HP FIX",1);
        center(47,"PASS CLOSE FOR BONUS",1);center(57,"OK MENU",1);break;
    case SELECT:
        center(1,"PRACTICE",1);sky(g.choice,0);
        center(26,course(g.choice),2);num(26,41,g.choice+1,1,1);
        label(31,41,"/4",1);num(64,41,(uint16_t)(960+g.choice*120),4,1);label(83,41,"M",1);
        center(55,"LR SELECT   OK DRIVE   AN3 EXIT",1);break;
    case STILL:case LEAN:
        center(4,"TILT SETUP",1);center(18,g.scene==STILL?"HOLD STILL":"LEAN RIGHT",2);
        border(32,35,64,7);box(34,37,g.cal*(g.scene==STILL?5:12),3);
        center(48,"CENTER AFTER LEAN",1);center(57,"AN3 BACK",1);break;
    case GRID:
        scenery();center(1,g.kind==DEMO?"AUTO DEMO":g.kind==PRACTICE?"PRACTICE":"CHAMPIONSHIP",1);
        banner(23,course(g.track));wipe(46,37,36,6);
        for(i=0;i<3;i++)if(i<=g.t/(g.kind==DEMO?6:14))box(50+i*10,38,7,4);
        break;
    case RUN:scenery();hud();break;
    case PAUSE:
        center(5,"PAUSED",2);center(24,g.switched?"IMU LOST / KEYS":"OK RESUME",1);
        center(35,"AN3 MENU",1);
        if(g.switched)center(46,"OK RESUME",1);
        else if(g.kind!=CAMPAIGN)center(46,"DOWN RESTART",1);
        break;
    case FLAG:
        scenery();flag(0,0,43,3);banner(23,"CLEAR");break;
    case RESULT:
        flag(0,0,43,2);center(9,g.won?"FINISH":"WRECK",2);
        label(4,24,"SCORE",1);num(30,24,g.score,5,1);
        label(65,24,"TOP",1);num(85,24,g.peak,3,1);
        label(4,33,"PASS",1);num(30,33,g.passed,3,1);
        label(65,33,"CHAIN",1);num(91,33,g.best,2,1);
        label(4,42,"NEAR",1);num(30,42,g.closePass,2,1);
        label(65,42,"RANK",1);label(91,42,rating()==0?"S":rating()==1?"A":rating()==2?"B":"C",1);
        center(55,g.kind==DEMO?"DEMO / OK MENU":g.kind==PRACTICE?"PRACTICE / OK MENU":g.record?
            (ram?"BEST RAM / OK MENU":"NEW BEST / OK MENU"):"OK MENU",1);break;
    default:center(22,"TIMER ERROR",2);break;
    }
}
