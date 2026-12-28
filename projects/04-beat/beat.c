#include "beat.h"
#include <string.h>
Game game;
const uint8_t bpm[4]={60,80,100,120};
static const uint16_t periods[4]={1000,750,600,500};
static uint8_t hist[4], held;

void setup_game(uint8_t raw){
    uint8_t i;
    memset(&game,0,sizeof game);
    game.speed=2;
    game.period=periods[game.speed];
    held=raw;
    for(i=0;i<4;i++)hist[i]=(raw & (1u<<i))?255:0;
}

/* One call per ms. Accept the first sample of a stable 8 ms interval.
   A key held across a page transition never becomes a second press. */
static uint8_t edges(uint8_t raw){
    uint8_t out=0,i,b;
    for(i=0;i<4;i++){
        b=(uint8_t)(1u<<i);
        hist[i]=(uint8_t)((hist[i]<<1)|((raw&b)!=0));
        if(hist[i]==0)held&=(uint8_t)~b;
        if(hist[i]==255 && !(held&b)){held|=b;out|=b;}
    }
    return out;
}

static void begin_round(uint16_t now){
    uint8_t i;
    game.start=now;
    game.mode=PLAY;
    game.cursor=game.cue=game.taken=game.hits=game.extras=0;
    game.mae=0;
    for(i=0;i<SLOTS;i++)game.error[i]=EMPTY;
}
static void run(uint16_t elapsed,uint8_t key){
    uint16_t p=game.period, first=LEAD_MS+4u*p, offset,delta;
    uint8_t slot;
    game.cue=0;
    if(elapsed>=LEAD_MS && elapsed<first){
        offset=elapsed-LEAD_MS;
        slot=1;
        while(offset>=p){offset-=p;slot++;}
        if(offset<PULSE_MS)game.cue=slot;
    }
    if(elapsed<first-p/2u+(DEBOUNCE-1u))return;
    /* Half-open windows. Wait for debounce before closing the final slot. */
    offset=elapsed-(DEBOUNCE-1u)-(first-p/2u);
    if(offset>=SLOTS*p){
        if(game.taken)game.mae=(game.mae+game.taken/2u)/game.taken;
        game.mode=RESULT;
        return;
    }
    if(!(key&TAP))return;
    slot=(uint8_t)(offset/p);
    if(game.error[slot]!=EMPTY){
        if(game.extras<255)game.extras++;
        return;
    }
    game.error[slot]=(int16_t)(offset%p)-(int16_t)(p/2u);
    delta=(uint16_t)(game.error[slot]<0?-game.error[slot]:game.error[slot]);
    game.mae+=delta;
    game.taken++;
    if(delta<=HIT_MS)game.hits++;
}

void step(uint16_t now,uint8_t raw){
    uint8_t key=edges(raw);
    if(game.mode==CLOCK_FAULT)return;
    if(key&BACK){game.mode=HOME;game.cue=0;return;}
    if(game.mode==PLAY){run((uint16_t)(now-game.start),key);return;}
    if(game.mode==TIMING_FAULT)return;
    if(key&TAP){begin_round(now);return;}
    if(key!=LESS && key!=MORE)return;
    if(game.mode==HOME){
        game.speed=(uint8_t)((game.speed+(key==LESS?3u:1u))&3u);
        game.period=periods[game.speed];
    }else{
        /* Summary, 1 .. 8, summary. */
        uint8_t page=game.mode==RESULT?0:(uint8_t)(game.cursor+1);
        page=(uint8_t)((page+(key==LESS?8u:1u))%9u);
        if(page==0)game.mode=RESULT;
        else{game.mode=DETAIL;game.cursor=(uint8_t)(page-1);}
    }
}
