#include "flight.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char rom[256];
static int unavailable,broken,writes;
bool nv_read(uint8_t addr,uint8_t *d){
    assert(addr==128||addr==192);if(unavailable)return false;
    memcpy(d,rom+addr,40);return true;
}
bool nv_write(uint8_t addr,const uint8_t *d){
    assert(addr==128||addr==192);writes++;
    memcpy(rom+addr,d,broken?10:40);return !broken;
}
static void fresh(void){
    memset(rom,255,sizeof rom);unavailable=broken=writes=0;load_book();boot_game();
}
static void test_save(void){
    Record r={10,1,2,80,0};int i;
    fresh();
    for(i=0;i<520;i++){
        r.score=(uint16_t)(100+i);add_score(r);load_book();
        assert(!book.ram&&book.high==r.score&&book.log[0].score==r.score);
    }
    assert(book.count==5 && book.log[4].score==615);
    r.score=10;add_score(r);load_book();assert(book.high==619&&book.log[0].score==10);
    broken=1;r.score=850;add_score(r);assert(book.ram);
    load_book();assert(book.high==619 && book.ram);
    fresh();rom[131]=3;load_book();add_score(r);assert(book.ram && !writes && rom[131]==3);
    fresh();unavailable=1;load_book();add_score(r);assert(book.ram&&!writes&&book.high==850);
    puts("PASS 1  EEPROM wrap x2, alternate snapshots, interrupted write, foreign and absent EEPROM");
}
static void keys(uint8_t k){step(k,k,true,0,0);}
static void test_inputs(void){
    int i;
    fresh();keys(K_UP);assert(g.scene==LOGS);render();keys(K_OK);keys(K_DOWN);
    assert(g.scene==HOW);render();keys(K_BACK);
    keys(K_OK);for(i=0;i<15;i++)keys(0);assert(g.scene==LEAN_RIGHT);
    for(i=0;i<6;i++)step(0,0,true,30,-550);
    assert(g.axis==1&&g.sign==-1 && g.scene==BRIEF);
    keys(K_OK);
    for(i=0;i<20;i++)step(0,0,true,200,-800);
    assert(g.x==120);for(i=0;i<34;i++)step(0,0,true,-22,1024);
    assert(g.x==7);step(0,0,false,0,0);assert(g.mode==1&&g.scene==PAUSED);
    keys(K_OK);keys(K_RIGHT);assert(g.x==11);
    keys(K_OK);assert(g.scene==PAUSED);uint16_t t=g.t;
    for(i=0;i<15;i++)keys(0);
    assert(g.t==t);keys(K_BACK);assert(g.scene==TITLE&&!book.count);
    puts("PASS 2  menus, reversed Y calibration, clipping, sensor loss, key fallback, pause, exit");
}
static void fight(void){fresh();keys(K_LEFT);keys(K_OK);keys(K_OK);assert(g.scene==PLAY);g.grace=0;}
static void hit(void){g.fire[0]=(Bullet){g.x,56,0,1};keys(0);}
static void test_play(void){
    fight();
    for(int i=1;i<4;i++){g.drop=(uint8_t)i;g.px=g.x;g.py=54;keys(0);}
    assert(g.hp==5&&g.twin&&g.shield);
    hit();assert(!g.shield&&g.hp==5);hit();assert(g.hp==5);
    g.grace=0;hit();assert(g.hp==4&&g.blink);
    uint8_t before=g.charge;keys(K_UP);assert(g.charge==before-1&&g.pulse);
    hit();assert(g.hp==4);
    puts("PASS 3  shield, double cannon, repair, hit cooldown, pulse consumption and immunity");
    fight();g.hp=1;hit();assert(g.scene==ENDING&&!g.won&&book.count==1);
    for(int i=0;i<10;i++)keys(0);
    assert(book.count==1&&writes==1);
    puts("PASS 4  game over, result committed only once");
    fight();g.sector=5;g.scene=BRIEF;keys(K_OK);g.grace=0;
    g.laserX=g.x;g.beam=8;keys(0);assert(g.hp==4);
    keys(0);assert(g.hp==3);keys(0);assert(g.hp==3);
    g.core=1;g.shot[0]=(Bullet){g.bx,31,0,1};g.shots++;keys(0);
    assert(g.scene==NOVA);for(int i=0;i<42;i++)keys(0);
    assert(g.won&&g.scene==ENDING&&book.log[0].won&&g.score>=2000);
    puts("PASS 5  laser warning vs impact, boss destruction and victory");
}
static void fuzz(void){
    fresh();srand(51);
    for(int i=0;i<50000;i++){
        int k=0;
        if(g.scene==TITLE||g.scene==ENDING)k=K_OK;
        if(g.scene==PAUSED)k=K_OK;
        if(g.scene==PLAY && rand()%75==0)k=K_UP;
        step((uint8_t)k,0,false,(int16_t)rand(),(int16_t)-rand());
        assert(g.hp<=5&&g.charge<=3&&g.x>=7&&g.x<=120&&g.hits<=g.shots);
        assert(g.sector<=5&&g.wave<=1&&g.scene<=BAD_CLOCK&&book.count<=5);
        if(!(i%13))render();
    }
    puts("PASS 6  50000 simulated frames and render checks");
}
/* The replay driver only supplies keys and raw accelerometer samples. */
static int pilot(int *action){
    int target=64,cost=20000,i;
    if(g.boss)target=g.bx+g.dir*(g.core<=CORE_HP/2?14:8);
    else for(i=0;i<ENEMIES;i++){
        const Raider *e=&g.foes[i];if(!e->hp)continue;
        int c=abs(g.x-e->x)-e->y/2;
        if(c<cost){cost=c;target=e->x+e->vx*(e->type==2?8:4);}
    }
    if(g.drop && (g.py>31||cost==20000))target=g.px;
    if(g.beam && g.beam<=22 && abs(target-g.laserX)<15)
        target=g.laserX+(g.laserX>64?-19:19);
    int risk=0;
    for(i=0;i<FIRE;i++)if(g.fire[i].live&&g.fire[i].y>=45&&abs(g.fire[i].x-g.x)<7)risk++;
    if((risk && !g.grace && !g.shield)||(g.sector==4&&g.wave==0&&g.t==28))*action=K_UP;
    int v=(target-g.x)*95-g.tilt;
    return v>860?860:v< -860?-860:v;
}
static void replay(void){
    FILE *out=fopen("build/screen.raw","wb"),*info=fopen("build/trace.csv","w");
    assert(out&&info);fresh();
    int intro=0,ending=0,mask=0,seen=0,steps=0,last=-1;
    fprintf(info,"frame,scene,t,sector,wave,x,ax,score,hp,shield,twin,drop,perk,notice,core,beam,pulse,kills,led\n");
    for(int i=0;i<4500;i++){
        int ax=0,key=0;
        if(g.scene==TITLE&&intro++>=42)key=K_OK;
        if(g.scene==LEAN_RIGHT&&g.t>9)ax=540;
        if(g.scene==PLAY)ax=pilot(&key);
        if(g.scene==ENDING && ++ending==62)key=K_UP;
        if(g.scene==LOGS && g.t>37)break;
        step((uint8_t)key,0,true,(int16_t)ax,0);render();
        if(g.scene==PLAY)mask|=1<<g.sector;
        if(g.notice)seen|=1<<g.perk;
        if(g.scene!=last){
            printf("%d state %d sector %d wave %d hp %d score %u\n",i,g.scene,g.sector,g.wave,g.hp,g.score);
            last=g.scene;
        }
        assert(fwrite(panel,1,1024,out)==1024);
        fprintf(info,"%d,%d,%u,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            i,g.scene,g.t,g.sector,g.wave,g.x,ax,g.score,g.hp,g.shield,g.twin,g.drop,g.perk,g.notice,g.core,g.beam,g.pulse,g.kills,g.led);
        steps++;
    }
    fclose(out);fclose(info);
    printf("complete=%d frames=%d sector_mask=%d powerups=%d kills=%d accuracy=%d score=%u\n",g.won,steps,mask,seen,g.kills,accuracy(),g.score);
    fflush(stdout);
    assert(g.won&&mask==62&&seen==14&&g.kills==53&&g.scene==LOGS&&book.count==1);
    puts("PASS 7  end-to-end tilt-only movement, sectors 1-5, boss, victory and log");
}
static void test_demo(void){
    fresh();
    Record rec={345,1,3,40,0};add_score(rec);
    unsigned char saved[256];memcpy(saved,rom,sizeof saved);
    Book prior=book;
    FILE *f=fopen("build/demo.raw","wb");assert(f);
    int stages=0,waves=0,boss=0,beam=0;
    for(int i=0;i<2500;i++){
        int k=0,x=0;
        if(i==30)k=K_BACK;
        if(g.scene==LEAN_RIGHT && g.t>=7)x=540;
        if(g.scene==PLAY)x=pilot(&k);
        step((uint8_t)k,0,true,(int16_t)x,0);render();
        assert(fwrite(panel,1,1024,f)==1024);
        if(g.scene==PLAY){
            assert(g.demo&&g.sector<=2);
            stages|=1<<g.sector;
            if(g.sector==1){assert(!g.boss);waves|=1<<g.wave;}
            if(g.sector==2){
                assert(g.boss);
                if(!boss){assert(g.hp==5&&g.shield&&g.charge==3&&g.core==CORE_HP);printf("Boss 02 frame %d\n",i);}
                boss++;
                if(g.beam && g.beam<=7)beam++;
            }
        }
        if(g.scene==ENDING&&g.t>=34)break;
    }
    fclose(f);
    printf("demo stages=%d waves=%d boss_frames=%d beam_frames=%d kills=%d won=%d\n",stages,waves,boss,beam,g.kills,g.won);
    fflush(stdout);
    assert(g.scene==ENDING && g.won && stages==6 && waves==3 && boss && beam && g.kills==11);
    assert(!g.record && writes==1 && !memcmp(rom,saved,sizeof saved) && !memcmp(&book,&prior,sizeof book));
    puts("PASS 9  demo start via AN3, 2 waves then sector 02 boss, laser, victory, no log writes");
    keys(K_BACK);assert(g.demo && !g.mode && g.scene==BRIEF && g.sector==2);
    keys(K_OK);assert(g.boss && g.hp==5);
    keys(K_OK);keys(K_DOWN);assert(g.scene==BRIEF&&g.sector==2);
    keys(K_OK);g.grace=0;g.shield=0;g.hp=1;hit();
    assert(g.scene==ENDING && !g.won && writes==1 && !memcmp(rom,saved,sizeof saved));
    keys(K_OK);keys(K_OK);assert(!g.demo && g.sector==1 && g.hp==4 && g.scene==LEVEL_BOARD);
    keys(K_BACK);keys(K_RIGHT);keys(K_BACK);assert(g.scene==BRIEF && g.demo && g.mode);
    keys(K_OK);keys(K_OK);keys(K_BACK);assert(g.scene==TITLE);
    puts("PASS 10  retry same sector, pause retake, defeat, no writes, normal reset and KEYS mode");
}
int main(void){
    test_save();test_inputs();test_play();fuzz();replay();test_demo();return 0;
}
