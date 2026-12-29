#include "race.h"
#include <string.h>
Race g;
static int16_t mag(int16_t x){return x<0?-x:x;}
static int16_t clip(int16_t x,int16_t lo,int16_t hi){return x<lo?lo:x>hi?hi:x;}
int16_t lane(uint8_t i){return (int16_t)(i*60)-60;}
static void scene(uint8_t s){g.scene=s;g.t=0;}
void boot_game(void){memset(&g,0,sizeof g);g.mode=1;g.hp=4;}
static uint8_t dice(void){
    g.seed=(uint16_t)(g.seed*25173u+13849u);
    return (uint8_t)(g.seed>>8);
}
static uint8_t open_lane(uint8_t mask){
    uint8_t i;
    for(i=0;i<3;i++)if(!(mask&(1u<<i)))return i;
    return 1;
}
static void wave(Wave *w,int16_t z){
    uint8_t i=(uint8_t)(dice()%3),v=dice();
    w->z=z;w->lanes=(uint8_t)(1u<<i);w->item=0;w->style=(uint8_t)(v>>6);
    if((g.kind==DEMO && (g.phase&1)) || (g.kind!=DEMO && (v&7)<g.track+2 && g.phase>0))
        w->lanes=(uint8_t)(7u^w->lanes);
    if(!g.phase)w->lanes=2;
    if(g.phase%3==0 || (g.hp<4 && (g.phase&1))){
        i=open_lane(w->lanes);
        if(!(w->lanes&4) && (v&16))i=2;
        w->item=(uint8_t)(i+1+((g.hp<4 && g.phase%3!=0)?3:0));
    }
    g.phase++;
}
static void start_stage(void){
    uint8_t i;
    g.seed=(uint16_t)(1001+251*g.track+(g.kind==DEMO?101:0));
    g.goal=(uint16_t)(g.kind==DEMO?3400:9600+1200*g.track);
    g.dist=0;g.phase=0;g.x=0;g.vel=0;g.tilt=0;g.curve=0;
    g.boost=g.led=g.grace=g.dirty=g.shoulder=g.ttl=g.tip=0;
    g.speed=0;g.roadPhase=0;
    for(i=0;i<CARS;i++)wave(&g.waves[i],(int16_t)(610+610*i));
    scene(GRID);
}
static void begin(uint8_t kind){
    uint8_t mode=g.mode,choice=g.choice;
    boot_game();g.kind=kind;g.mode=mode;g.choice=choice;
    g.track=kind==PRACTICE?choice:0;g.fuel=72;
    g.autopilot=(kind==DEMO);
    if(!g.mode && !g.autopilot)scene(STILL);else start_stage();
}
static void tip(uint8_t id){g.tip=id;g.ttl=14;}
static void points(uint16_t p){g.score=(uint16_t)(g.score>60000u-p?60000u:g.score+p);}
static void fill(uint8_t n){g.fuel=(uint8_t)(g.fuel+n>TANK?TANK:g.fuel+n);}
uint8_t rating(void){
    if(!g.won)return 3;
    if(!g.hit && g.best>=6)return 0;
    if(g.hit<=1)return 1;
    return 2;
}
static void finish(bool win){
    g.won=win;g.boost=0;g.led=0;
    if(win)points((uint16_t)(250*g.hp));
    if(g.kind==CAMPAIGN && g.score>high){high=g.score;g.record=1;save_record();}
    scene(RESULT);
}
/* The exhibition driver produces ordinary steering and boost inputs only. */
uint8_t driver(void){
    int16_t z=3000,target=0,err;
    uint8_t i,cmd=0;
    const Wave *next=0;
    for(i=0;i<CARS;i++)if(g.waves[i].z>0 && g.waves[i].z<z){next=&g.waves[i];z=next->z;}
    if(next){
        if(next->item)target=lane((uint8_t)((next->item-1)%3));
        else{
            int16_t cost=500;
            for(i=0;i<3;i++)if(!(next->lanes&(1u<<i))){
                int16_t c=mag(g.x-lane(i));
                if(c<cost){cost=c;target=lane(i);}
            }
        }
    }
    err=target-g.x-g.vel/2;
    if(err>4)cmd=K_RIGHT;else if(err<-4)cmd=K_LEFT;
    if((g.boost && g.fuel>4) || (g.fuel>=38 && g.speed>=155))cmd|=K_UP;
    return cmd;
}
static void steer(uint8_t held,int16_t ax,int16_t ay){
    int16_t dir=0,drift=0,grip=(g.track==2?2:3);
    if(g.mode||g.autopilot){
        if(held&K_LEFT)dir-=8;
        if(held&K_RIGHT)dir+=8;
    }else{
        int16_t val=(g.axis?ay-g.baseY:ax-g.baseX)*g.sign;
        g.tilt=(int16_t)((2*g.tilt+val)/3);
        if(mag(g.tilt)>100)dir=clip(g.tilt/65,-9,9);
    }
    if(g.vel<dir)g.vel=clip(g.vel+grip,-10,dir);
    else if(g.vel>dir)g.vel=clip(g.vel-grip,dir,10);
    if(g.speed>138 && mag(g.curve)>=17 && !(g.frame&1))drift=g.curve>0?1:-1;
    g.x=clip(g.x+g.vel-drift,-100,100);
}
static void contact(Wave *w){
    uint8_t i,n=0;
    int16_t gap=240;
    for(i=0;i<3;i++)if(w->lanes&(1u<<i)){
        int16_t d=mag(g.x-lane(i));if(d<gap)gap=d;
        n++;
    }
    if(gap<30){
        if(!g.grace){
            if(g.hp)g.hp--;
            g.hit++;g.grace=20;g.speed=83;g.boost=0;g.chain=0;g.led=9;tip(CRASH);
        }
        return;
    }
    if(mag(g.x)>78)return;
    g.passed+=n;
    if(g.chain<99)g.chain++;
    if(g.chain>g.best)g.best=g.chain;
    points((uint16_t)(75*n+15*(g.chain>10?10:g.chain)));
    fill(6);tip(OVERTAKE);
    if(gap<42){g.closePass++;points(120);fill(14);tip(MISS);}
    if(w->item && mag(g.x-lane((uint8_t)((w->item-1)%3)))<21){
        if(w->item>3){if(g.hp<4)g.hp++;tip(REPAIR);}
        else{fill(40);tip(REFILL);}
        points(50);g.led=4;
    }
}
static void race(uint8_t held,int16_t ax,int16_t ay){
    uint8_t i,spd,dz;
    int16_t v;
    uint16_t before=g.dist;
    uint8_t p=(uint8_t)(g.dist/16+g.track*60);
    /* Triangle turns with short straight approaches. */
    v=(p<128?p:255-p)-64;
    g.curve=clip(v/2,-26,26);
    if(g.dist<480)g.curve=(int16_t)(g.curve*(int16_t)g.dist/480);
    if(g.goal-g.dist<480)g.curve=(int16_t)(g.curve*(int16_t)(g.goal-g.dist)/480);
    if(g.ttl)g.ttl--;
    if(g.grace)g.grace--;
    if(g.led)g.led--;
    if(g.autopilot)held=driver();
    steer(held,ax,ay);
    g.dirty=mag(g.x)>78;
    g.boost=(held&(K_UP|K_BACK)) && g.fuel>=2 && !(held&K_DOWN) && !g.dirty && g.grace<12;
    spd=(uint8_t)(g.dirty?105:(held&K_DOWN)?96:g.boost?248:177+g.track*8);
    if(g.boost){g.fuel-=2;g.led=1;}
    else if(!(g.frame&7) && !(held&(K_UP|K_BACK)))fill(1);
    if(g.dirty){
        g.chain=0;
        if(++g.shoulder>=35){
            g.shoulder=0;
            if(!g.grace){if(g.hp)g.hp--;g.grace=20;g.hit++;g.led=9;tip(CRASH);}
        }
    }else g.shoulder=0;
    v=(int16_t)g.speed;
    if(v<spd)v=clip(v+(g.boost?9:4),0,spd);
    else v=clip(v-((held&K_DOWN)?9:5),spd,255);
    g.speed=(uint8_t)v;if(g.speed>g.peak)g.peak=g.speed;
    /* speed / 7.2 decimetres per 50 ms, with a carried remainder */
    v=(int16_t)(5*g.speed+g.roadPhase);g.roadPhase=(uint8_t)(v%36);
    g.dist+=(uint16_t)(v/36);
    if(g.dist>g.goal)g.dist=g.goal;
    g.meters+=(uint16_t)(g.dist/10-before/10);
    dz=(uint8_t)(g.speed>58?((g.speed-58)*5+18)/36:0);
    for(i=0;i<CARS;i++){
        Wave *w=&g.waves[i];
        int16_t old=w->z;
        w->z-=dz;
        if(old>0 && w->z<=0)contact(w);
        if(w->z< -76)wave(w,(int16_t)(w->z+3*(610-25*g.track)));
    }
    if(!g.hp){finish(false);return;}
    if(g.dist>=g.goal){
        points(300);g.boost=0;g.led=0;scene(FLAG);
    }
}
void step(uint8_t key,uint8_t held,bool imu,int16_t ax,int16_t ay){
    int16_t dx,dy;
    g.frame++;g.t++;
    ax=clip(ax,-5000,5000);ay=clip(ay,-5000,5000);
    if(!imu && !g.mode && !g.autopilot){
        g.mode=1;g.switched=1;
        if(g.scene==RUN)scene(PAUSE);
        else if(g.scene==STILL||g.scene==LEAN)start_stage();
    }
    switch(g.scene){
    case TITLE:
        if(key&(K_LEFT|K_RIGHT))g.mode=imu?!g.mode:1;
        if(key&K_OK)begin(CAMPAIGN);
        else if(key&K_BACK)begin(DEMO);
        else if(key&K_UP)scene(SELECT);
        else if(key&K_DOWN)scene(HELP);
        break;
    case SELECT:
        if(key&K_LEFT)g.choice=(uint8_t)((g.choice+3)&3);
        if(key&K_RIGHT)g.choice=(uint8_t)((g.choice+1)&3);
        if(key&K_BACK)scene(TITLE);
        else if(key&K_OK)begin(PRACTICE);
        break;
    case STILL:
        if(key&K_BACK){scene(TITLE);break;}
        if(!g.cal || mag(ax-g.baseX)>100 || mag(ay-g.baseY)>100){
            g.baseX=ax;g.baseY=ay;g.cal=1;
        }else if(++g.cal>=12){g.cal=0;scene(LEAN);}
        break;
    case LEAN:
        if(key&K_BACK){scene(TITLE);break;}
        dx=ax-g.baseX;dy=ay-g.baseY;
        if(mag(dx)>350||mag(dy)>350){
            uint8_t axis=mag(dy)>mag(dx);
            int8_t sign=(axis?dy:dx)>0?1:-1;
            if(g.axis!=axis||g.sign!=sign)g.cal=0;
            g.axis=axis;g.sign=sign;
            if(++g.cal>=5)start_stage();
        }else g.cal=0;
        break;
    case GRID:
        if(key&K_BACK){g.autopilot=0;scene(TITLE);}
        else if(g.t>=(g.kind==DEMO?19:42)||(key&K_OK)){
            g.speed=100;scene(RUN);
        }
        break;
    case RUN:
        if(key&K_OK){scene(PAUSE);break;}
        if(g.autopilot && (key&(K_UP|K_DOWN|K_LEFT|K_RIGHT|K_BACK))){
            g.autopilot=0;g.mode=1;tip(MANUAL);
        }
        race((uint8_t)(key|held),ax,ay);
        break;
    case PAUSE:
        if(key&K_BACK){g.autopilot=0;scene(TITLE);}
        else if(key&K_OK){g.switched=0;scene(RUN);}
        else if((key&K_DOWN)&&g.kind!=CAMPAIGN)begin(g.kind);
        break;
    case FLAG:
        if(g.t>=(g.kind==DEMO?12:26)){
            if(g.track==3||g.kind==PRACTICE)finish(true);
            else{g.track++;fill(25);if(g.hp<4)g.hp++;start_stage();}
        }
        break;
    case RESULT:case HELP:
        if(key&(K_BACK|K_OK)){g.autopilot=0;scene(TITLE);}
        break;
    default:break;
    }
}
