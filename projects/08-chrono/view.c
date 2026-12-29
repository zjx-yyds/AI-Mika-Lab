#include "chrono.h"
#include <string.h>
uint8_t panel[8][128];
static void pixel(int x,int y){
    if((unsigned)x<128 && (unsigned)y<64)panel[y>>3][x]|=(uint8_t)(1u<<(y&7));
}
static void box(uint8_t x,uint8_t y,uint8_t w,uint8_t h){
    uint8_t i,j;for(j=0;j<h;j++)for(i=0;i<w;i++)pixel(x+i,y+j);
}
static void invert(uint8_t x,uint8_t y,uint8_t w,uint8_t h){
    uint8_t i,j;
    for(j=y;j<y+h;j++)for(i=x;i<x+w;i++)panel[j>>3][i]^=(uint8_t)(1u<<(j&7));
}
static void outline(uint8_t x,uint8_t y,uint8_t w,uint8_t h){
    box(x,y,w,1);box(x,y+h-1,w,1);box(x,y,1,h);box(x+w-1,y,1,h);
}
#include "font.h"
static void num(uint8_t x,uint8_t y,uint16_t value,uint8_t digits,uint8_t scale){
    char tmp[5];tmp[digits]=0;
    while(digits){tmp[--digits]=(char)('0'+value%10);value/=10;}
    label(x,y,tmp,scale);
}
static const uint8_t sprites[][8]={
 {255,129,189,165,165,189,129,255}, /* wall reactor */
 {254,130,170,130,170,130,254,0},
 {254,198,170,146,170,198,254,0}, /* crate */
 {254,254,246,234,158,190,254,0}, /* docked */
 {0,16,40,68,40,16,0,0}, /* diamond */
 {0,2,36,72,144,32,64,0}, /* ice */
 {56,68,146,162,146,68,56,0},
 {56,68,146,138,146,68,56,0},
 {0,16,56,124,16,0,254,0}, /* pad */
 {254,170,170,170,170,170,254,0}, /* closed */
 {194,130,0,0,0,130,194,0},
 {16,124,254,130,170,124,40,108}, /* bot */
 {16,124,254,130,170,124,40,68},
 {16,56,84,16,16,16,0,0},
 {0,16,16,16,84,56,16,0},
 {0,32,64,254,64,32,0,0},
 {0,8,4,254,4,8,0,0},
 {16,16,124,56,56,68,0,0},
 {16,16,254,124,56,108,68,0},
 {0,16,0,68,0,16,0,0}
};
static void icon(int x,int y,uint8_t id){
    uint8_t i,j,r;
    for(j=0;j<8;j++){
        r=sprites[id][j];
        for(i=0;i<8;i++)if(r&(128u>>i))pixel(x+i,y+j);
    }
}
static const uint16_t logo[4][15]={
 {0x000c,0x7e0c,0x660c,0x66ff,0x660c,0x660c,0x7ecc,0x666c,0x663c,0x660c,0x660c,0x7e0c,0x600c,0x003c,0x0018},
 {0x0180,0x00c0,0x7ffe,0x6006,0x6666,0x0c30,0x381c,0x0000,0x1ff8,0x0180,0x0180,0x0180,0x0180,0x7ffe,0x0000},
 {0x0180,0x03c0,0x0660,0x0c30,0x381c,0x6006,0x1ff8,0x1818,0x1818,0x1878,0x1830,0x1800,0x180c,0x1ffc,0x0ff8},
 {0x00c0,0x0060,0x3ffe,0x3180,0x3180,0x3ffe,0x3300,0x3680,0x36c0,0x37fc,0x30c0,0x30c0,0x6ffe,0x60c0,0x40c0}
};
#include "han.h"
#ifndef __XC8
#include <assert.h>
#endif
/* Unaligned vertical copies cost at most three writes per column. */
static void zh(uint8_t x,uint8_t y,const char *s){
    uint8_t page=(uint8_t)(y>>3),shift=(uint8_t)(y&7),j,k;
    while(*s){
        k=(uint8_t)*s++;k--;
#ifndef __XC8
        assert(k<sizeof(han)/sizeof(han[0]) && x<=116 && y<=52);
#endif
        for(j=0;j<12;j++){
            uint16_t col=han[k][j];
            panel[page][x]|=(uint8_t)(col<<shift);
            panel[page+1][x]|=(uint8_t)(col>>(8-shift));
            if(shift>4)panel[page+2][x]|=(uint8_t)(col>>(16-shift));
            x++;
        }
    }
}
static const char *zone(uint8_t full){
    switch(g.stage/6){
    case 0:return full?Z_C0:Z_DEPOT;
    case 1:return full?Z_C1:Z_FROST;
    case 2:return full?Z_C2:Z_RIFT;
    default:return full?Z_C3:Z_CORE;
    }
}
static void title(void){
    uint8_t i,j,k,t=(uint8_t)(g.frame/5),b=(uint8_t)((g.frame/9)%2);
    for(i=0;i<4;i++)for(j=0;j<15;j++)for(k=0;k<15;k++)
        if(logo[i][j]&(0x4000u>>k))pixel(44+i*20+k,j+1);
    for(i=0;i<4;i++)box(44+i*20,18,17,i==g.stage/6?2:1);
    for(j=0;j<8;j++)for(i=0;i<8;i++)if(sprites[11+b][j]&(128>>i))box(5+3*i,9+b+3*j,3,3);
    box(23,23+b,9,2);box(30,25+b,2,6);box(25,31+b,14,2);
    outline(25,19+b,13,12);icon(28,21+b,2);
    box(2,36,37,1);box(8,38,24,1);
    icon(1,2,6+(t&1));icon(28,4,19);icon(1,19,19);
    for(i=0;i<3;i++)icon(5+11*i,42,i<badges[g.stage]?18:19);
    num(44,23,g.stage+1,2,2);zh(64,22,zone(1));
    if((g.frame/65)%2 && total_stars()){
        zh(45,37,Z_STARS);num(74,38,total_stars(),2,2);label(92,38,"/72",2);
    }else{
        icon(44,39,13);zh(54,37,Z_CHANGE);icon(86,39,14);zh(96,37,Z_HELP);
    }
    zh(9,51,Z_START);zh(72,51,Z_WATCH);
    invert(0,50,128,14);box(64,53,1,8);invert(64,53,1,8);
}
static void help(void){
    zh(5,0,g.help==0?Z_HOW:g.help==1?Z_RULE:Z_SCORE);
    num(96,1,g.help+1,1,2);label(104,1,"/3",2);
    invert(0,0,128,13);
    if(g.help==0){
        icon(4,16,11);zh(17,13,Z_H1);
        zh(9,26,Z_H2);
        icon(3,41,15);zh(17,39,Z_H3);
    }else if(g.help==1){
        icon(5,16,5);zh(17,13,Z_P1);
        icon(5,29,6);zh(17,26,Z_P2);
        icon(5,42,8);zh(17,39,Z_P3);icon(108,42,9);
        icon(73,16,4);zh(86,13,Z_GOAL);
    }else{
        icon(5,16,18);zh(17,13,Z_S1);
        icon(5,29,18);zh(17,26,Z_S2);
        icon(5,42,18);zh(17,39,Z_S3);
    }
    zh(7,52,Z_PAGE);zh(73,52,Z_RETURN);
    invert(0,51,128,13);
}
static int mixpos(uint8_t p,uint8_t q,bool vertical){
    int a=(vertical?p/11:p%11)*8,b=(vertical?q/11:q%11)*8;
    return b+(a-b)*g.anim/g.duration;
}
static void board(void){
    uint8_t p,i,x,y,s,phase=(uint8_t)((g.frame>>2)&1),id;
    int xx,yy;
    for(p=0;p<88;p++){
        x=(uint8_t)((p%11)*8);y=(uint8_t)((p/11)*8);s=NONE;
        switch(tile(p)){
        case '#':
            if(p<11||p>76||!x||x==80){
                if(!y||y==56){
                    box(x,y?62:0,8,2);box(x,y?58:3,6,2);
                    pixel(x+1,y?56:6);
                }else{
                    box(x?86:0,y,2,8);box(x?82:4,y,2,6);pixel(x?80:7,y+1);
                }
            }else{outline(x,y,7,7);box(x+2,y+2,3,3);}
            break;
        case '.':s=4;break;
        case 'S':s=8;break;
        case '~':s=5;break;
        case 'O':s=(uint8_t)(6+phase);break;
        case '|':s=occupied(g.plate)?10:9;break;
        }
        if(s!=NONE&&!occupied(p)&&p!=g.who)icon(x,y,s);
    }
    for(i=0;i<g.n;i++){
        p=g.cr[i];id=(tile(p)=='S'||tile(p)=='.')?3:2;
        if(g.anim&&p==g.dst){
            if(g.kind==WARP){
                uint8_t pos=g.anim>4?g.src:g.dst;
                s=g.anim>4?g.anim-5:4-g.anim;
                x=(uint8_t)(pos%11*8+3);y=(uint8_t)(pos/11*8+3);
                if(s<4)outline(x-s,y-s,2*s+1,2*s+1);
                icon(g.a%11*8,g.a/11*8,19);icon(g.b%11*8,g.b/11*8,19);
            }else{
                xx=mixpos(g.src,p,0);yy=mixpos(g.src,p,1);
                icon(xx,yy,2);
            }
        }else icon(p%11*8,p/11*8,id);
    }
    if(g.anim){
        xx=mixpos(g.from,g.to,0);yy=mixpos(g.from,g.to,1);
        if(g.reverse)icon(g.from%11*8,g.from/11*8,19);
    }else{xx=g.who%11*8;yy=g.who/11*8;}
    if(g.hint!=NONE&&phase)icon(xx,yy,(uint8_t)(13+g.hint));
    else icon(xx,yy,(uint8_t)(11+(g.anim?g.anim&1:0)));
    if(g.flash)invert((uint8_t)xx,(uint8_t)yy,8,8);
}
static void stat(uint8_t y,const char *name,const char *shortname,uint16_t v){
    zh(91,y,v<1000?name:shortname);
    if(v<1000)num(116,y+4,v,3,1);
    else num(111,y+4,v,4,1);
}
static void hud(void){
    uint8_t i,p;
    box(89,0,1,64);
    zh(92,0,zone(0));num(118,4,g.stage+1,2,1);
    invert(91,0,37,13);
    stat(13,Z_STEP,Z_ONE,g.moves);
    stat(26,Z_PUSH,Z_BOX,g.pushes);
    stat(39,Z_PAR,Z_BOX,par_push());
    /* Crate indicators live in the lower border, outside the playable floor. */
    for(i=0;i<g.n;i++){
        p=(uint8_t)(44-5*g.n+10*i);
        memset(&panel[7][p],0,10);
        icon(p+1,56,(tile(g.cr[i])=='S'||tile(g.cr[i])=='.')?18:4);
    }
    if(g.anim&&g.reverse){icon(92,55,15);zh(103,52,Z_UNDO);}
    else if(g.dead){icon(92,55,15);zh(103,52,Z_TRAP);if(g.frame&8)invert(91,51,37,13);}
    else if(g.hint<4){zh(92,52,Z_HINT);icon(119,55,(uint8_t)(13+g.hint));}
    else if(g.demo){zh(92,52,Z_DEMO);icon(119,55,16);}
    else if(g.anim&&g.kind==WARP){zh(92,52,Z_RIFT);icon(119,55,6);}
    else if(g.anim&&g.kind==SLIDE){zh(92,52,Z_ICE);icon(119,55,5);}
    else if(occupied(g.plate)){zh(92,52,Z_OPEN);icon(119,55,10);}
    else{zh(92,52,Z_MENU);outline(118,54,8,8);box(120,56,4,4);}
}
static void options(void){
    uint8_t i;
    zh(14,0,Z_NEXT);zh(14,13,Z_CONT);zh(14,26,Z_RETRY);
    zh(14,39,Z_AUTO);zh(14,52,Z_ROOMS);
    icon(2,2+13*g.menu,16);invert(0,13*g.menu,53,12);
    box(55,1,1,62);
    zh(60,0,zone(0));num(102,1,g.stage+1,2,2);
    if(g.dead)zh(60,13,Z_NOSOL);
    else{zh(60,13,Z_LEFT);num(102,14,g.remain,2,2);}
    zh(60,26,Z_STD);num(102,27,par_walk(),2,2);
    zh(60,39,Z_BEST);if(best[g.stage])num(102,40,best[g.stage],3,2);else label(102,40,"---",2);
    zh(60,52,Z_RECORD);
    for(i=0;i<3;i++)icon(91+12*i,54,i<badges[g.stage]?18:19);
}
static void victory(void){
    uint8_t i;
    for(i=0;i<13;i++){
        int x=(i*29+9)%128,y=(int)((g.frame+13u*i)%23);
        if(x<34||x>93){pixel(x,y);if(i%3==0)pixel(x,y+1);}
    }
    zh(40,0,(!g.demo&&total_stars()==72)?Z_ALL:Z_CLEAR);
    for(i=0;i<3;i++){
        uint8_t id=i<g.stars&&g.wait<=32-4*i?18:19,j,k;
        for(j=0;j<7;j++)for(k=0;k<8;k++)if(sprites[id][j]&(128u>>k))box(34+23*i+2*k,13+2*j,2,2);
    }
    zh(8,26,Z_STEP);num(36,30,g.moves,4,1);
    zh(72,26,Z_PUSH);num(100,30,g.pushes,4,1);
    if(g.demo)zh(34,39,Z_NOSAVE);
    else{
        zh(8,39,Z_STARS);num(36,40,total_stars(),2,2);label(52,40,"/72",2);
        zh(83,39,volatile_only?Z_RAM:Z_SAVED);
    }
    zh(8,52,g.demo?Z_OUT:Z_FORWARD);
    zh(72,52,g.demo?Z_NEXTAUTO:((g.frame/45)%2?Z_AGAIN:Z_BACK));
    invert(0,51,128,13);
}
void render(void){
    memset(panel,0,sizeof panel);
    switch(g.scene){
    case HOME:title();break;
    case GUIDE:help();break;
    case OPTIONS:options();break;
    case CLEAR_ROOM:victory();break;
    case BAD_CLOCK:zh(34,26,Z_CLOCK);break;
    default:board();hud();break;
    }
}
