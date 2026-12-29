/* Host only. Use the same internal functions to exercise a corpus of
   alternate positions generated independently by the Python solver. */
#include <assert.h>
#include <stdio.h>
#include "engine.c"
static uint8_t mem[256];
static int writes,fault;
bool nv_read(uint8_t a,uint8_t *p){
    assert(a==8||a==72);
    if(fault==2)return false;
    memcpy(p,mem+a,BANK);return true;
}
bool nv_write(uint8_t a,const uint8_t *p){
    assert((a==8||a==72) && a/64==(a+BANK-1)/64);
    writes++;
    memcpy(mem+a,p,fault?13:BANK);return fault==0;
}
static void tick(uint8_t key){step(key,key);render();}
static void rest(void){for(int j=0;j<15&&g.anim;j++)tick(0);assert(!g.anim);}
static void check(void){
    assert(g.stage<24&&g.n<=3&&g.n>=1&&g.used<=HISTORY);
    assert(g.who<88&&free_at(g.who));
    for(int j=0;j<g.n;j++){
        assert(g.cr[j]<88&&tile(g.cr[j])!='#');
        if(j)assert(g.cr[j-1]<g.cr[j]);
        if(g.cr[j]==g.gate)assert(occupied(g.plate));
    }
    if(g.scene==PLAY&&g.remain)assert(advice()<4);
}
static void save_tests(void){
    memset(mem,255,sizeof mem);load_book();boot_game();
    assert(!volatile_only&&!total_stars()&&!writes);
    tick(K_OK);tick(K_RIGHT);rest();tick(K_OK);tick(K_OK);
    assert(g.hint==3&&g.hints==1);
    tick(K_RIGHT);rest();tick(K_RIGHT);rest();
    assert(g.scene==CLEAR_ROOM&&writes==1&&g.stars==2);
    load_book();assert(best[0]==3&&badges[0]==2);
    tick(K_LEFT);for(int j=0;j<3;j++){tick(K_RIGHT);rest();}
    assert(g.stars==3&&writes==2);
    load_book();assert(total_stars()==3);
    award();assert(writes==2);
    fault=1;g.stage=1;award();assert(volatile_only);
    fault=0;load_book();assert(!best[1]&&badges[0]==3);
    award();load_book();assert(total_stars()==6);
    int before=writes;
    mem[8]=21;load_book();assert(volatile_only);
    g.stage=2;award();assert(writes==before);
    memset(mem,255,sizeof mem);fault=2;load_book();assert(volatile_only);
    fault=0;load_book();assert(!volatile_only);
    puts("PASS scoring, hint cap, dual-bank reload, power-loss rollback, foreign data, missing chip");
}
static void runall(void){
    int count=writes,total=0,steps=0,slides=0,warps=0,gates=0;
    for(int i=0;i<24;i++){
        begin(i,1);
        for(int j=0;j<1200&&g.scene==PLAY;j++){
            tick(0);check();
            if(g.anim==1){
                slides+=g.kind==SLIDE;warps+=g.kind==WARP;gates+=(g.who==g.gate);
            }
        }
        assert(g.scene==CLEAR_ROOM&&g.stars==3);
        assert(g.moves==par_walk()&&g.pushes==par_push());
        total+=g.pushes;steps+=g.moves;assert(writes==count);
        for(int f=0;f<34;f++)tick(0);
        assert(g.scene==PLAY&&g.stage==(i+1)%24&&g.demo);
    }
    assert(warps&&slides&&gates);
    printf("PASS 24 autoplay rooms, %d steps, %d pushes, %d slides, %d warps, %d gate entries, no saves\n",steps,total,slides,warps,gates);
    for(int i=0;i<24;i++){
        begin(i,0);
        for(int j=0;j<150&&g.scene==PLAY;j++){
            uint8_t d=advice();assert(d<4);tick((uint8_t)(8u<<d));rest();check();
        }
        assert(g.scene==CLEAR_ROOM&&g.stars==3&&best[i]==par_walk());
        load_book();assert(total_stars()==3*(i+1));
    }
    assert(total_stars()==72);
    puts("PASS 24 manual key routes / all 72 stars reloaded");
}
static void corpus(void){
    FILE *f=fopen("build/cases.bin","rb");assert(f);
    uint8_t row[13];int n=0,ok=0,dead=0,invalid=0;
    while(fread(row,1,sizeof row,f)==sizeof row){
        uint8_t i=row[0],p=row[1];
        if(!n||g.stage!=i)begin(i,0);
        g.who=p;memcpy(g.cr,row+2,3);g.moves=g.pushes=0;g.used=0;g.anim=0;assess();
        assert(!g.dead&&g.remain==row[5]);
        bool success=move_one(row[6]);n++;
        assert(success==(row[7]!=NONE));
        if(!success){invalid++;continue;}
        ok++;check();
        assert(g.who==row[7]&&!memcmp(g.cr,row+8,3));
        assert(g.dead==row[11]&&g.remain==row[12]);dead+=g.dead;
        undo_one();check();
        assert(g.who==p&&!memcmp(g.cr,row+2,3)&&g.moves==0&&g.pushes==0&&g.remain==row[5]);
    }
    assert(feof(f)&&n>10000&&dead>0);fclose(f);
    printf("PASS %d push cases: %d blocked, %d legal, %d dead ends, exact undo of all legal pushes\n",n,invalid,ok,dead);
}
static void stress(void){
    uint32_t rng=19;
    begin(0,0);
    for(int i=0;i<160;i++){tick(i%2?K_RIGHT:K_LEFT);rest();}
    assert(g.moves==160&&g.used==HISTORY);
    for(int i=0;i<100;i++){tick(K_BACK);rest();}
    assert(g.moves==64&&!g.used);
    tick(K_OK);tick(K_DOWN);tick(K_DOWN);tick(K_OK);assert(g.moves==0&&g.scene==PLAY);
    for(int n=0;n<50000;n++){
        rng=rng*1664525u+1013904223u;
        uint8_t key=(uint8_t)(2u<<((rng>>16)%6));
        step((rng&3)?0:key,(rng&8)?key:0);check();render();
    }
    puts("PASS 96-action ring wrap, menu restart, 50000 mixed input frames");
}
static void record(void){
    FILE *f=fopen("build/movie.bin","wb");assert(f);
    memset(mem,255,sizeof mem);load_book();boot_game();
    int c;
    while((c=getchar())!=EOF){
        if(c>=128){begin((uint8_t)((c-128)%24),c>=152);continue;}
        tick((uint8_t)c);
        uint8_t meta[]={g.stage,g.scene,g.kind,g.anim,g.dead,g.hint,g.moves&255,g.pushes&255,g.stars,g.demo,g.who,g.cr[0],g.cr[1],g.cr[2],g.reverse,occupied(g.plate)};
        fwrite(meta,1,sizeof meta,f);fwrite(panel,1,1024,f);
    }
    fclose(f);
}
int main(int argc,char **argv){
    (void)argv;
    if(argc>1){record();return 0;}
    save_tests();runall();corpus();stress();return 0;
}
