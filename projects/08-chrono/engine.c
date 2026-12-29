#include "chrono.h"
#include <string.h>
#include "maps.h"
State g;
static Move history[HISTORY];
static const int8_t delta[4]={-11,11,-1,1};
static uint8_t queue[88],first[88],region;
static uint8_t action;
uint8_t par_push(void){return rooms[g.stage].pushes;}
uint8_t par_walk(void){return rooms[g.stage].steps;}
char tile(uint8_t p){return maps[g.stage][p];}
bool occupied(uint8_t p){
    return p!=NONE && (p==g.cr[0]||p==g.cr[1]||p==g.cr[2]);
}
static bool free_at(uint8_t p){
    return p<88 && tile(p)!='#' && !occupied(p) && (p!=g.gate||occupied(g.plate));
}
static void replace(uint8_t x,uint8_t y){
    uint8_t i;
    for(i=0;i<g.n;i++)if(g.cr[i]==x)break;
    if(i==g.n)return;
    while(i && g.cr[i-1]>y){g.cr[i]=g.cr[i-1];i--;}
    while(i+1<g.n && g.cr[i+1]<y){g.cr[i]=g.cr[i+1];i++;}
    g.cr[i]=y;
}
/* One BFS marks both the canonical player component and the first
   walking direction to every reachable tile in that component. */
static void flood(void){
    uint8_t r=0,w=1,a,b,d;
    memset(first,NONE,sizeof first);
    queue[0]=region=g.who;first[g.who]=4;
    while(r<w){
        a=queue[r++];
        for(d=0;d<4;d++){
            b=(uint8_t)(a+delta[d]);
            if(first[b]!=NONE||!free_at(b))continue;
            if(b<region)region=b;
            first[b]=a==g.who?d:first[a];queue[w++]=b;
        }
    }
}
static int8_t compare(uint16_t idx){
    uint8_t j,x;
    for(j=0;j<4;j++){
        x=j==3?region:g.cr[j];
        if(x!=policy[idx][j])return x<policy[idx][j]?-1:1;
    }
    return 0;
}
static void assess(void){
    uint8_t i;int8_t cmp;
    uint16_t lo=rooms[g.stage].start,hi=rooms[g.stage].end,mid;
    action=NONE;g.remain=0;g.dead=0;
    for(i=0;i<g.n;i++)if(tile(g.cr[i])!='.'&&tile(g.cr[i])!='S')break;
    if(i==g.n)return;
    flood();
    while(lo<hi){
        mid=(uint16_t)((lo+hi)/2);cmp=compare(mid);
        if(!cmp){action=policy[mid][4];g.remain=policy[mid][5];return;}
        if(cmp<0)hi=mid;else lo=mid+1;
    }
    g.dead=1;
}
uint8_t advice(void){
    uint8_t d=(uint8_t)(action&3),side;
    if(action==NONE)return NONE;
    side=(uint8_t)(g.cr[action>>2]-delta[d]);
    if(side==g.who)return d;
    flood();return first[side];
}
void begin(uint8_t level,uint8_t demo){
    uint8_t i;
    memset(&g,0,sizeof g);g.stage=level%ROOMS;g.demo=demo;
    g.scene=PLAY;g.wait=demo?13:0;g.hint=NONE;g.dir=3;
    g.gate=g.plate=g.a=g.b=NONE;
    memset(g.cr,NONE,sizeof g.cr);
    for(i=0;i<88;i++)switch(tile(i)){
        case '@':g.who=i;break;
        case '$':g.cr[g.n++]=i;break;
        case '|':g.gate=i;break;
        case 'S':g.plate=i;break;
        case 'O':if(g.a==NONE)g.a=i;else g.b=i;break;
    }
    assess();
}
void boot_game(void){
    uint8_t i=0;while(i<23 && badges[i])i++;
    begin(i,0);g.scene=HOME;
}
static void motion(uint8_t kind,uint8_t p,uint8_t x,uint8_t y,uint8_t rev){
    g.reverse=rev;g.from=p;g.to=g.who;g.src=x;g.dst=y;g.kind=kind;
    g.anim=g.duration=kind==WARP?9:kind==SLIDE?7:rev?5:3;
    g.hint=NONE;
}
bool move_one(uint8_t dir){
    uint8_t p=g.who,x,y=NONE,k=WALK;int8_t d;
    Move *m;
    if(dir>3||g.moves>=9999||(!g.dead&&!g.remain))return false;
    g.dir=dir;d=delta[dir];x=(uint8_t)(p+d);
    if(occupied(x)){
        y=(uint8_t)(x+d);
        if(!free_at(y))return false;
        k=PUSH;
        while(tile(y)=='~'&&free_at((uint8_t)(y+d))){y=(uint8_t)(y+d);k=SLIDE;}
        if(tile(y)=='O'){
            y=y==g.a?g.b:g.a;
            if(!free_at(y))return false;
            k=WARP;
        }
        if(x==g.plate&&(y==g.gate||occupied(g.gate)))return false;
        replace(x,y);g.pushes++;
    }else if(!free_at(x))return false;
    m=&history[g.head];m->p=p;m->src=y==NONE?NONE:x;m->dst=y;
    g.head=(uint8_t)((g.head+1)%HISTORY);if(g.used<HISTORY)g.used++;
    g.who=x;g.moves++;
    motion(k,p,m->src,y,0);
    if(y!=NONE){assess();g.glow=8;}
    return true;
}
void undo_one(void){
    uint8_t p=g.who,k=REWIND;Move *m;
    if(!g.used){g.flash=6;return;}
    g.head=(uint8_t)((g.head+HISTORY-1)%HISTORY);g.used--;
    m=&history[g.head];
    if(m->dst!=NONE){
        if(tile(m->dst)=='O')k=WARP;
        replace(m->dst,m->src);g.pushes--;
    }
    g.who=m->p;g.moves--;motion(k,p,m->dst,m->src,1);assess();g.glow=9;
}
static void home(void){begin(g.stage,0);g.scene=HOME;}
static void select_room(int8_t off){
    begin((uint8_t)((g.stage+24+off)%24),0);g.scene=HOME;
}
static uint8_t direction(uint8_t key){
    if(key&K_UP)return 0;
    if(key&K_DOWN)return 1;
    if(key&K_LEFT)return 2;
    if(key&K_RIGHT)return 3;
    return NONE;
}
static void finish(void){
    g.stars=(g.pushes==par_push() && g.moves<=par_walk() && !g.hints)?3:
            (g.pushes<=par_push()+2 && g.moves<=par_walk()+12 && g.hints<=2)?2:1;
    g.scene=CLEAR_ROOM;g.wait=34;g.glow=15;g.buffer=0;
    if(!g.demo)award();
}
void step(uint8_t key,uint8_t held){
    uint8_t d;
    g.frame++;
    if(g.glow)g.glow--;
    if(g.flash)g.flash--;
    if(g.wait)g.wait--;
    switch(g.scene){
    case HOME:
        if(key&K_OK)begin(g.stage,0);
        else if(key&K_BACK)begin(g.stage,1);
        else if(key&K_LEFT)select_room(-1);
        else if(key&K_RIGHT)select_room(1);
        else if(key&K_UP)select_room(6);
        else if(key&K_DOWN){g.scene=GUIDE;g.help=0;}
        return;
    case GUIDE:
        if(key&(K_BACK|K_OK))home();
        else if(key&(K_UP|K_LEFT))g.help=(uint8_t)((g.help+2)%3);
        else if(key)g.help=(uint8_t)((g.help+1)%3);
        return;
    case CLEAR_ROOM:
        if(key&K_BACK)home();
        else if(key&K_OK|| (g.demo&&!g.wait))begin((uint8_t)((g.stage+1)%24),g.demo);
        else if(key&K_LEFT)begin(g.stage,0);
        return;
    case OPTIONS:
        if(key&K_BACK)g.scene=PLAY;
        else if(key&(K_DOWN|K_RIGHT))g.menu=(uint8_t)((g.menu+1)%5);
        else if(key&(K_UP|K_LEFT))g.menu=(uint8_t)((g.menu+4)%5);
        else if(key&K_OK){
            g.scene=PLAY;
            switch(g.menu){
            case 0:g.hint=advice();if(g.hint!=NONE&&g.hints<255)g.hints++;break;
            case 1:break;
            case 2:begin(g.stage,0);break;
            case 3:begin(g.stage,1);break;
            case 4:home();break;
            }
        }
        return;
    case PLAY:break;
    default:return;
    }
    if(g.demo && (key&K_BACK)){home();return;}
    if(g.demo && (key&K_OK)){begin(g.stage,0);return;}
    if(g.anim){
        if(!g.demo && key)g.buffer=key;
        if(--g.anim)return;
        if(!g.dead&&!g.remain){finish();return;}
    }
    if(g.demo){
        if(!g.wait){d=advice();if(d!=NONE)move_one(d);g.wait=6;}
        return;
    }
    if(!key)key=g.buffer;
    g.buffer=0;
    if(key&K_OK){g.scene=OPTIONS;g.menu=0;g.heldKey=0;return;}
    if(key&K_BACK){undo_one();g.repeat=9;return;}
    if(held&K_BACK){if(!g.repeat){undo_one();g.repeat=4;}else g.repeat--;return;}
    d=direction(key);
    if(d<4){g.repeat=8;g.heldKey=(uint8_t)(1u<<(d+3));}
    else if(g.heldKey&held){
        if(g.repeat){g.repeat--;return;}
        d=direction(g.heldKey);g.repeat=3;
    }else g.heldKey=0;
    if(d<4&&!move_one(d))g.flash=4;
}
