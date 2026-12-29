#include "race.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
static uint8_t mock[256],writes,fail;
bool nv_read(uint8_t a,uint8_t *p){
    assert(a==48||a==112);
    if(fail==1)return false;
    memcpy(p,mock+a,16);return true;
}
bool nv_write(uint8_t a,const uint8_t *p){
    assert(a==48||a==112);writes++;
    memcpy(mock+a,p,fail==2?7:16);return fail!=2;
}
static void reset(void){boot_game();load_book();}
static void input(uint8_t k){step(k,k,true,0,0);}
static void check(void){
    assert(g.x>=-100&&g.x<=100&&g.hp<=4&&g.track<4&&g.fuel<=100);
    assert(g.dist<=g.goal&&g.speed<=248);
    if(g.scene==RUN){for(int i=0;i<CARS;i++){
        const Wave *w=&g.waves[i];
        assert(w->lanes>0&&w->lanes<7&&w->z>=-76);
        if(w->item)assert(!(w->lanes&(1<<((w->item-1)%3))));
    }}
}
static void replay(void){
    unsigned mask=0,flags=0,b=0;int i;FILE *f=fopen("build/demo.raw","wb"),*m=fopen("build/demo.csv","w");
    assert(f&&m);reset();
    for(i=0;i<1200;i++){
        input(i==28?K_BACK:0);check();render();
        assert(fwrite(panel,1,1024,f)==1024);
        fprintf(m,"%d,%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",i,g.scene,g.track,g.x,g.speed,g.boost,g.hp,g.passed,g.score,g.chain,g.dist,g.tip,g.ttl,g.t);
        if(g.scene==RUN){mask|=1u<<g.track;b+=g.boost;}
        if(g.scene==FLAG)flags|=1u<<g.track;
        if(g.scene==RESULT&&g.t>=40)break;
    }
    fclose(f);fclose(m);
    printf("DEMO frames=%d stages=%u flags=%u passed=%u peak=%u boost=%u hits=%u score=%u chain=%u rank=%u\n",i+1,mask,flags,g.passed,g.peak,b,g.hit,g.score,g.best,rating());
    assert(mask==15&&flags==15&&g.scene==RESULT&&g.won&&g.kind==DEMO&&g.peak==248&&writes==0&&b>20&&g.hit==0);
}
static void by_keys(void){
    reset();input(K_OK);input(K_OK);assert(g.scene==RUN&&g.mode==1);
}
static void campaign(void){
    int i;unsigned stages=0;
    reset();input(K_OK);
    for(i=0;i<5000&&g.scene!=RESULT;i++){
        uint8_t cmd=g.scene==RUN?driver():0;
        step(0,cmd,true,0,0);check();
        if(g.scene==RUN)stages|=1u<<g.track;
        render();
    }
    printf("TOUR stages=%u distance=%u passes=%u hits=%u chain=%u score=%u rank=%u\n",stages,g.meters,g.passed,g.hit,g.best,g.score,rating());
    assert(g.scene==RESULT&&g.kind==CAMPAIGN&&g.won&&g.meters==4560&&stages==15&&g.record&&high==g.score&&writes==1);
    assert(g.passed>70&&g.peak==248);
    uint16_t first=high;
    reset();assert(first==high&&!ram);high++;save_record();reset();assert(high==first+1);
    fail=2;high+=300;save_record();assert(ram);fail=0;reset();assert(high==first+1&&ram);
    mock[48]=1;reset();uint8_t n=writes;high++;save_record();assert(writes==n&&ram);
    fail=1;reset();assert(ram);fail=0;
    for(i=0;i<256;i++)if(i<48||(i>=64&&i<112)||i>=128)assert(mock[i]==255);
    memset(mock,255,256);reset();assert(!high&&!ram);
    puts("PASS record reload, rollback after interrupted write, foreign record, missing EEPROM, restricted ranges");
}
static void calibrate(int axis,int sign){
    reset();input(K_RIGHT);input(K_OK);assert(g.scene==STILL);
    for(int i=0;i<30;i++)step(0,0,true,(int16_t)((i%2)*500),0);
    assert(g.scene==STILL);
    for(int i=0;i<13;i++)input(0);
    assert(g.scene==LEAN);
    for(int i=0;i<5;i++)step(0,0,true,axis?0:sign*600,axis?sign*600:0);
    assert(g.scene==GRID && g.axis==axis && g.sign==sign);
    input(K_OK);
    for(int i=0;i<10;i++)step(0,0,true,axis?0:sign*600,axis?sign*600:0);
    assert(g.x>25);
    step(0,0,false,0,0);assert(g.scene==PAUSE&&g.mode&&g.switched);
    uint16_t d=g.dist;for(int i=0;i<30;i++)input(K_LEFT);
    assert(g.dist==d);input(K_OK);assert(g.scene==RUN&&g.mode);
    input(K_OK);input(K_BACK);assert(g.scene==TITLE);
}
static void drive_test(void){
    for(int axis=0;axis<2;axis++){calibrate(axis,1);calibrate(axis,-1);}
    reset();input(K_LEFT);input(K_OK);step(0,0,false,0,0);assert(g.scene==GRID&&g.mode);
    reset();input(K_BACK);input(K_OK);assert(g.autopilot);input(K_LEFT);assert(!g.autopilot&&g.mode&&g.x<0);
    input(K_OK);input(K_DOWN);assert(g.scene==GRID&&g.kind==DEMO&&g.autopilot);
    input(K_BACK);input(K_DOWN);assert(g.scene==HELP);input(K_OK);assert(g.scene==TITLE);
    uint8_t count=writes;
    for(int j=0;j<4;j++){
        reset();input(K_UP);for(int k=0;k<j;k++)input(K_RIGHT);
        input(K_OK);assert(g.scene==GRID&&g.track==j&&g.kind==PRACTICE);
        for(int i=0;i<1000&&g.scene!=RESULT;i++)step(0,g.scene==RUN?driver():0,true,0,0);
        assert(g.scene==RESULT&&g.won&&g.track==j&&writes==count);
    }
    puts("PASS calibration X/Y +/- and unstable hand, IMU fallback, pause, demo takeover, practice x4 without writes");
}
static void mechanics(void){
    by_keys();
    for(int i=0;i<24;i++)input(K_UP);
    assert(g.speed==248&&g.boost&&g.fuel<40);
    for(int i=0;i<10;i++)input(K_DOWN);
    assert(g.speed<175&&!g.boost);
    by_keys();g.waves[0].z=1;g.chain=5;input(0);assert(g.hp==3&&g.hit==1&&g.grace&&g.chain==0);
    g.waves[0].z=1;input(0);assert(g.hp==3);
    by_keys();g.x=30;g.waves[0].z=1;input(0);assert(g.closePass==1&&g.chain==1&&g.hp==4);
    by_keys();g.x=29;g.waves[0].z=1;input(0);assert(g.hp==3&&!g.chain);
    by_keys();g.x=60;g.hp=3;g.waves[0].item=6;g.waves[0].z=1;input(0);assert(g.hp==4&&g.tip==REPAIR);
    by_keys();g.hp=1;g.waves[0].z=1;input(0);assert(g.scene==RESULT&&!g.won&&rating()==3);
    by_keys();for(int i=0;i<230&&g.scene==RUN;i++)input(K_RIGHT);
    assert(!g.hp&&g.scene==RESULT&&!g.won);
    puts("PASS nitro, brake, collision/near boundary, immunity, repair, wreck, shoulder damage");
}
static void fuzz(void){
    uint32_t rng=37;unsigned long h=0;
    reset();
    for(long j=0;j<50000;j++){
        rng=rng*1664525u+1013904223u;
        uint8_t k=(rng%19==0)?(uint8_t)(2u<<((rng>>9)%6)):0;
        if(g.scene==TITLE)k=(j%4)?K_OK:K_BACK;
        if(g.scene==RESULT||g.scene==PAUSE)k=K_OK;
        if(g.scene==LEAN||g.scene==STILL)k=K_BACK;
        step(k,(uint8_t)(rng&120),rng%91!=0,(int16_t)rng,(int16_t)(rng>>16));
        check();render();h=(h*33u+panel[j%8][j%128])&0xfffffffful;
    }
    printf("PASS 50000 mixed input frames, render checksum %08lx\n",h);
}
int main(void){
    setbuf(stdout,NULL);memset(mock,255,sizeof mock);
    replay();campaign();drive_test();mechanics();fuzz();return 0;
}
