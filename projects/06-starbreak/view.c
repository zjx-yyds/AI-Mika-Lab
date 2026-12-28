#include "flight.h"
#include <string.h>
#include "title.h"
uint8_t panel[8][128];
static void dot(int x,int y){
    if((unsigned)x<128u && (unsigned)y<64u)
        panel[(uint8_t)y>>3][x]|=(uint8_t)(1u<<(y&7));
}
static void box(int x,int y,int w,int h){
    int j,i;
    for(j=0;j<h;j++)for(i=0;i<w;i++)dot(x+i,y+j);
}
static void border(int x,int y,int w,int h){
    box(x+1,y,w-2,1);box(x+1,y+h-1,w-2,1);
    box(x,y+1,1,h-2);box(x+w-1,y+1,1,h-2);
}
#include "font.h"
static void num(uint8_t x,uint8_t y,uint16_t v,uint8_t n,uint8_t z){
    char s[6];s[n]=0;while(n){s[--n]=(char)('0'+v%10u);v/=10u;}label(x,y,s,z);
}
static void stamp(int x,int y,const uint16_t *data,uint8_t w,uint8_t h,uint8_t z){
    uint8_t i,j;uint16_t row;
    for(j=0;j<h;j++){
        row=data[j];
        for(i=w;i;i--){
            if(row&1u)box(x+(i-1)*z,y+j*z,z,z);
            row>>=1;
        }
    }
}
static const uint16_t ship[]={0x40,0x40,0xe0,0x4e4,0x4a4,0x5f4,0xffe,0x1bfb,0x1fff,0x736,0x222};
static const uint16_t units[][8]={
    {0x401,0x222,0x1fc,0x3ae,0x1fc,0x88,0x50,0x20},
    {0x88,0x104,0x272,0x7df,0x3fe,0x154,0x222,0x401},
    {0x38e,0x2fa,0x7ff,0x5f5,0x777,0x3fe,0x14,0x22}
};
static const uint16_t heart[]={10,31,31,14,4};
static const uint16_t leftwing[]={0x001f,0x0070,0x11cf,0x3f80,0x6223,0xc77e,
    0x9910,0xb1c4,0x7f88,0x29f0,0x1f20,0x0a20,0x0e00,0x0400};
static const uint16_t core[]={0x01c0,0x07f0,0x0c18,0x180c,0x33e6,0x2622,0x6c1b,0x683b,0x6c1b,0x2622,0x33e6,0x180c,0x0ff8,0x07f0,0x0280};
static void sparkle(int x,int y){box(x-1,y,3,1);box(x,y-1,1,3);}
static void sky(uint8_t rich){
    uint8_t i,px=23,py=43;
    for(i=0;i<(rich?48:31);i++){
        int x,y;
        px=(uint8_t)(px*13u+37u);py=(uint8_t)(py*29u+31u);
        x=px&127;y=(py+(g.time>>((i%3)+1)))&63;
        if(!rich && y<10)continue;
        dot(x,y);
        if(i%11==0 && rich && !(g.time&8))sparkle(x,y);
        if(!rich && !(i%9))dot(x,y+1);
    }
}
static void opening(void){
    int i,y;
    sky(1);
    for(i=0;i<8;i++)memset(&panel[i][48],0,80);
    for(i=0;i<4;i++)stamp(55+i*17,3,title[i],16,16,1);
    label(59,21,"S T A R B R E A K",1);
    box(52,29,72,1);
    if(g.t%20<15)label(54,34,">",2);
    label(66,34,g.mode?"KEYS":"TILT",2);
    label(103,37,"L/R",1);
    label(53,46,"OK START  AN3 DEMO",1);
    label(53,56,"UP LOG   DOWN HELP",1);
    y=8+(int)((g.time/4)%6);if(y>11)y=22-y;
    for(i=0;i<6;i++){
        box(i*8+2,((int)(g.time*3u)+13*i)&63,1,4+i);
    }
    stamp(5,y,ship,13,11,3);
    for(i=0;i<2;i++){
        int x=15+i*18;
        box(x-2,y+31,5,6);box(x-1,y+35,3,6+(g.time%5));box(x,y+40,1,6+(g.time%8));
    }
}
static void mothership(void){
    int y,j,x=g.bx;
    if(g.scene!=NOVA || g.t<18){
        for(y=0;y<14;y++)for(j=0;j<16;j++){
            if(leftwing[y]&(1u<<j)){dot(x-5-j,y+15);dot(x+5+j,y+15);}
        }
        stamp(x-7,13,core,16,15,1);
        if(g.flash)box(x-2,18,5,5);
        if(g.core<35){box(x-17,23,2,4);box(x+16,23,2,4);sparkle(x,20);}
        if(g.time&2){box(x-16,28,2,3);box(x+15,28,2,3);}
    }
    if(g.scene==NOVA){
        int r=(int)g.t; /* NOVA lasts 42 ticks. */
        for(j=-r;j<=r;j++){
            int a=r-(j<0?-j:j)/2;
            dot(x+j,22-a);dot(x+j,22+a);dot(x-a,22+j);dot(x+a,22+j);
        }
    }
    if(g.beam){
        x=g.laserX;
        if(g.beam>7){
            for(j=12;j<63;j+=4){dot(x-5,j);dot(x+5,j);}
            if(g.time&2){box(x-3,47,7,2);box(x-2,49,5,1);box(x-1,50,3,1);}
        }else{
            box(x-3,11,7,53);box(x-6,11,1,53);box(x+6,11,1,53);
        }
    }
}
static void hud(void){
    memset(panel[0],0,128);
    uint8_t i;
    if(g.demo && g.boss)label(2,1,"DEMO",1);
    else num(0,1,g.score,5,1);
    if(g.boss){
        border(23,0,52,7);box(25,2,(int)(g.core*48u/CORE_HP),3);
    }else{
        label(23,1,"L",1);num(28,1,g.sector,1,1);label(32,1,"-",1);num(36,1,g.wave+1u,1,1);
        if(g.combo>1){label(46,1,"X",1);num(51,1,g.combo,1,1);}
        if(g.shield)label(60,1,"S",1);
        if(g.twin)label(67,1,"II",1);
    }
    for(i=0;i<g.charge;i++)box(79+4*i,1,2,5);
    for(i=0;i<g.hp;i++)stamp(96+6*i,1,heart,5,5,1);
    box(0,8,128,1);
}
static void arena(void){
    uint8_t i;int j,x=g.x;
    sky(0);
    if(g.boss)mothership();
    for(i=0;i<ENEMIES;i++){
        Raider *e=&g.foes[i];
        if(!e->hp)continue;
        stamp(e->x-5,e->y-4,units[e->type-1],11,8,1);
        if(e->flash)box(e->x-4,e->y-2,9,4);
    }
    for(i=0;i<SHOTS;i++)if(g.shot[i].live)box(g.shot[i].x,g.shot[i].y-1,1,3);
    for(i=0;i<FIRE;i++)if(g.fire[i].live)box(g.fire[i].x-1,g.fire[i].y-1,3,2);
    if(g.drop){
        border(g.px-4,g.py-4,9,9);
        if(g.py>=5 && g.py<62)
            label((uint8_t)(g.px-1),(uint8_t)(g.py-2),g.drop==1?"S":g.drop==2?"D":"H",1);
    }
    if(!g.grace || g.time%4!=0){
        stamp(x-6,51,ship,13,11,1);
        if(g.time&1){box(x-3,61,1,3);box(x+3,61,1,3);}
        if(g.twin){box(x-5,51,1,5);box(x+5,51,1,5);}
    }
    if(g.shield){border(x-9,49,19,15);box(x-4,48,9,1);}
    if(g.blink)border(0,9,128,55);
    if(g.pulse){
        int r=(11-g.pulse)*6;
        for(j=-r;j<=r;j++){
            int a=(j<0?-j:j)/2;
            dot(x+j,56-r+a);dot(x+j,58-r+a);
        }
    }
    for(i=0;i<5;i++)if(g.fx[i].age){
        Blast *b=&g.fx[i];int a=10-b->age;
        for(j=-1;j<=1;j+=2){
            int xx=b->x+a*j,yy=b->y+a*j;
            box(xx,b->y,2,1);box(b->x,yy,1,2);
            dot(xx,yy);dot(xx,b->y-a*j);dot(b->x+2*a*j,b->y+j*3);
        }
        if(a<4)sparkle(b->x,b->y);
    }
    if(g.notice)label(2,44,g.perk==1?"SHIELD":g.perk==2?"TWIN":"REPAIR",1);
    hud();
}
static void head(const char *s){
    label(2,1,s,2);box(1,13,126,1);
}
void render(void){
    uint8_t i;memset(panel,0,sizeof panel);
    switch(g.scene){
    case TITLE:opening();break;
    case LOGS:
        head("FLIGHT LOG");
        label(83,2,"HI",1);num(96,2,book.high,5,1);
        if(!book.count)label(14,25,"NO RECORDS",2);
        for(i=0;i<book.count;i++){
            const Record *r=&book.log[i];uint8_t y=(uint8_t)(16+8*i);
            num(3,y,i+1u,1,1);num(14,y,r->score,5,1);label(42,y,"L",1);
            num(48,y,r->sector,1,1);label(60,y,"K",1);num(66,y,r->kills,2,1);
            num(81,y,r->acc,3,1);label(96,y,"PCT",1);if(r->won)label(114,y,"WIN",1);
        }
        label(3,58,book.ram?"RAM ONLY     OK BACK":"EEPROM       OK BACK",1);break;
    case HOW:
        head("FLIGHT SCHOOL");
        label(3,17,"TILT OR L/R    AUTO FIRE",1);
        label(3,26,"UP PULSE       OK PAUSE",1);
        label(3,35,"S SHIELD  D TWIN  H REPAIR",1);
        label(3,44,"DODGE THE DOTTED LASER",1);
        label(3,56,"OK RETURN",1);break;
    case LEVEL_BOARD:case LEAN_RIGHT:
        head(g.demo?"DEMO TILT":"TILT SETUP");
        label(5,20,g.scene==LEVEL_BOARD?"HOLD STILL":"LEAN RIGHT",2);
        label(5,36,g.scene==LEVEL_BOARD?"NORMAL PLAY POSITION":"LOWER RIGHT EDGE THEN LEVEL",1);
        border(5,46,118,7);box(7,48,g.cal*(g.scene==LEVEL_BOARD?9:22),3);
        label(5,57,"AN3 BACK",1);break;
    case BRIEF:
        sky(1);
        for(i=1;i<7;i++)memset(panel[i],0,128);
        label(7,12,g.demo?(g.sector==2?"BOSS DEMO":"DEMO") :g.sector==5?"WARNING":"SECTOR",2);
        num(98,12,g.sector,2,2);box(7,26,113,1);
        label(7,30,(g.demo && g.sector==2)?"NEMESIS":g.sector==1?"ORBIT":g.sector==2?"DRIFT":g.sector==3?"SWARM":g.sector==4?"ECLIPSE":"NEMESIS",3);
        if(g.sector==5||(g.demo&&g.sector==2))label(7,50,"DODGE LASER   KEEP FIRING",1);
        else {label(7,50,"WAVE",1);num(29,50,g.wave+1u,1,1);label(39,50,"/ 2   AUTO FIRE",1);}
        break;
    case PLAY:case NOVA:arena();break;
    case PAUSED:
        head(g.demo?"DEMO PAUSED":"PAUSED");
        label(3,20,g.mode?"KEY CONTROL":"TILT CONTROL",2);
        label(3,39,"OK RESUME",2);label(3,56,g.demo?"DOWN RETRY    AN3 EXIT":"AN3 EXIT WITHOUT SAVING",1);break;
    case ENDING:
        head(g.won?"VICTORY":"GAME OVER");
        label(86,3,"RANK",1);
        label(110,1,g.graded==0?"S":g.graded==1?"A":g.graded==2?"B":"C",2);
        num(3,18,g.score,5,3);
        if(g.demo){label(71,18,g.boss?"BOSS DEMO":"DEMO",1);label(71,26,"NOT SAVED",1);}
        else {label(71,18,g.record?"NEW BEST":"BEST",1);num(71,26,book.high,5,1);}
        label(3,38,"KILLS",1);num(27,38,g.kills,2,1);
        label(43,38,"AIM",1);num(59,38,accuracy(),3,1);label(74,38,"PCT",1);
        label(94,38,"CHAIN",1);num(118,38,g.maxchain,1,1);
        box(1,48,126,1);label(3,54,g.demo?"AN3 RETRY       OK MENU":book.ram?"RAM ONLY   UP LOG  OK MENU":"SAVED    UP LOG    OK MENU",1);break;
    default:head("CLOCK ERROR");break;
    }
}
