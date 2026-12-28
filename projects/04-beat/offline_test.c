/* Host-only regression tests. No MCU headers, probes or serial ports. */
#include "beat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint16_t now;
static unsigned rounds;
static void sample(uint8_t raw){step(++now,raw);}
static void hold(uint8_t k,unsigned n){while(n--)sample(k);}
static void press(uint8_t k){hold(k,10);hold(0,12);}
static void capture(void){
    draw();
    assert(fwrite(panel,1,sizeof panel,stdout)==sizeof panel);
}
static void start(unsigned speed){
    setup_game(0);
    while(game.speed!=speed)press(MORE);
    assert(game.period*bpm[speed]==60000);
    hold(TAP,8);
    assert(game.mode==PLAY && game.start==now);
    rounds++;
}
/* These inputs are timed against independent, exact BPM targets. */
static void trial(unsigned speed,const int *err,int extra,int preview){
    uint8_t snapshot[8][128],raw,lit;
    unsigned p=60000/bpm[speed],t,i,k,first=500+4*p;
    start(speed);
    for(t=1;t<=first+7*p+p/2+7;t++){
        raw=0;
        for(i=0;i<8;i++){
            int d=(int)t-(int)(first+i*p)-err[i];
            if(err[i]!=EMPTY && d>=0 && d<15)raw=TAP;
        }
        if(extra && t>=first+100 && t<first+120)raw=TAP;
        sample(raw);
        lit=0;
        for(k=0;k<4;k++)if(t>=500+k*p && t<610+k*p)lit=(uint8_t)(k+1);
        assert(game.cue==lit);
        if(t<first+7*p+p/2+7)assert(game.mode==PLAY);
        if(t==first-p/2){draw();memcpy(snapshot,panel,sizeof panel);}
        if(t>=first-p/2 && game.mode==PLAY && t%33==0){
            draw();assert(!memcmp(snapshot,panel,sizeof panel));
        }
        if(preview && (t==1 || t==500 || t==500+p || t==500+2*p || t==500+3*p))capture();
    }
    assert(game.mode==RESULT && game.cue==0);
    assert(game.extras==extra);
    unsigned total=0,hits=0,taken=0;
    for(i=0;i<8;i++){
        if(game.error[i]!=err[i])fprintf(stderr,"round %u slot %u got %d expected %d\n",rounds,i,game.error[i],err[i]);
        assert(game.error[i]==err[i]);
        if(err[i]==EMPTY)continue;
        int mag=err[i]<0?-err[i]:err[i];
        taken++;total+=(unsigned)mag;hits+=(mag<=80);
    }
    assert(game.taken==taken && game.hits==hits);
    assert(game.mae==(taken?(total+taken/2)/taken:0));
    if(preview)capture();else draw();
    hold(0,15);
    for(i=0;i<8;i++){
        press(MORE);assert(game.mode==DETAIL && game.cursor==i);
        if(preview)capture();else draw();
    }
    press(MORE);assert(game.mode==RESULT);
    press(LESS);assert(game.mode==DETAIL && game.cursor==7);
    press(TAP);assert(game.mode==PLAY && game.speed==speed && !game.taken && !game.extras);
    press(BACK);assert(game.mode==HOME && !game.cue);draw();
}
int main(void){
    const int example[8]={-40,10,-80,50,EMPTY,110,130,170};
    const int normal[8]={0,0,0,0,0,0,0,0};
    const int none[8]={EMPTY,EMPTY,EMPTY,EMPTY,EMPTY,EMPTY,EMPTY,EMPTY};
    const int edge[8]={-81,-80,-79,0,79,80,81,17};
    unsigned i,j,t;
    unsigned long rng=17;
    int test[8];

    if(!freopen("frames.bin","wb",stdout))return 2;
    setup_game(TAP);hold(TAP,400);assert(game.mode==HOME);
    hold(0,20);capture();
    now=64000;
    trial(2,example,1,1);
    for(i=0;i<4;i++){
        now=65500;trial(i,normal,0,0);trial(i,none,0,0);trial(i,edge,0,0);
        int half=30000/bpm[i];
        for(j=0;j<8;j++)test[j]=-half;
        trial(i,test,0,0);
        for(j=0;j<8;j++)test[j]=half-1;
        trial(i,test,0,0);
        for(j=0;j<40;j++){
            for(t=0;t<8;t++){
                rng=(rng*1664525UL+1013904223UL)&0xffffffffUL;
                test[t]=(rng%5==0)?EMPTY:((int)(rng%401)-200);
            }
            trial(i,test,0,0);
        }
    }
    start(3);hold(TAP,7000);
    assert(game.mode==RESULT && !game.taken && !game.extras);
    start(3);hold(0,2490);hold(TAP,3);hold(0,6);hold(TAP,520);hold(0,3450);
    assert(game.mode==RESULT && game.error[0]==0 && game.taken==1 && !game.extras);
    start(3);hold(0,500);assert(game.cue==1);press(BACK);
    assert(game.mode==HOME && !game.cue);
    start(3);hold(0,2248);hold(TAP,9);hold(0,100);assert(!game.taken);
    hold(0,392);hold(TAP,10);assert(game.error[1]==-250 && game.error[0]==EMPTY);
    press(BACK);press(MORE);assert(game.speed==0);press(LESS);assert(game.speed==3);
    game.mode=CLOCK_FAULT;press(TAP);assert(game.mode==CLOCK_FAULT);draw();
    game.mode=TIMING_FAULT;draw();press(BACK);assert(game.mode==HOME);
    fprintf(stderr,"PASS %u rounds, 4 tempos, cue timing, blank intervals, scoring, key bounce, wrap, navigation, display bounds\n",rounds);
    return fclose(stdout)!=0;
}
