#include "flight.h"
#include <string.h>
Flight g;
static int mag(int n){return n<0?-n:n;}
static int clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static void scene(uint8_t s){g.scene=s;g.t=0;}
static uint8_t rand8(void){
    g.seq=(uint16_t)(g.seq*109u+89u);
    return (uint8_t)(g.seq>>8);
}
static void clean(void){
    memset(g.shot,0,sizeof g.shot);memset(g.fire,0,sizeof g.fire);
    memset(g.foes,0,sizeof g.foes);memset(g.fx,0,sizeof g.fx);
    g.beam=g.drop=g.pulse=g.cool=0;
}
void boot_game(void){memset(&g,0,sizeof g);g.x=64;g.sign=1;}
static void begin(bool demo){
    uint16_t seed=(uint16_t)(g.time+733u);
    uint8_t mode=g.mode,ready=g.ready;
    boot_game();g.ready=ready;g.mode=mode;g.seq=seed;g.hp=4;g.sector=1;g.charge=1;
    if(demo){g.demo=1;g.hp=5;g.charge=3;g.shield=1;}
    scene(g.mode?BRIEF:LEVEL_BOARD);
}
/* Retake with the same controller orientation. A fresh menu start recalibrates. */
static void retake(void){
    int16_t x=g.baseX,y=g.baseY;
    int8_t sign=g.sign;
    uint8_t axis=g.axis;
    uint8_t sector=g.sector;
    begin(true);g.sector=sector;
    g.baseX=x;g.baseY=y;g.sign=sign;g.axis=axis;
    scene(BRIEF);
}
static void wave(void){
    uint8_t i,n=(uint8_t)(g.sector<4?g.sector+4:8);
    clean();scene(PLAY);g.grace=18;
    if(g.sector==5 || (g.demo && g.sector==2)){
        if(g.demo){g.hp=5;g.charge=3;g.shield=1;g.twin=0;}
        g.boss=1;g.bx=64;g.dir=1;g.core=CORE_HP;g.attack=0;return;
    }
    g.dir=(rand8()&1)?1:-1;
    g.pattern=(uint8_t)((g.sector+g.wave-1)%4);
    for(i=0;i<n;i++){
        Raider *e=&g.foes[i];
        e->type=(uint8_t)(1+(i+g.wave)%(g.sector<3?g.sector:3));
        e->hp=e->type;
        e->vx=g.dir;
        e->x=(int16_t)(15+((int)i*96)/(n-1));
        e->y=(int16_t)(-4-3*(i%3));
    }
}
static void burst(int16_t x,int16_t y){
    uint8_t i=0;
    while(i<4 && g.fx[i].age)i++;
    g.fx[i].x=x;g.fx[i].y=y;g.fx[i].age=9;
}
static void finish(bool won){
    Record rec;
    g.won=won;g.record=!g.demo && g.score>book.high;
    rec.score=g.score;rec.sector=g.sector;rec.kills=g.kills;
    rec.acc=accuracy();rec.won=g.won;
    g.graded=(uint8_t)(won?(g.hp>=3 && rec.acc>=25?0:1):g.sector>=4?2:3);
    if(!g.demo)add_score(rec);
    scene(ENDING);
}
uint8_t accuracy(void){
    return g.shots?(uint8_t)((uint32_t)g.hits*100u/g.shots):0;
}
static void hurt(void){
    if(g.grace || g.pulse || !g.hp)return;
    if(g.shield){g.shield=0;g.grace=18;}
    else {g.hp--;g.grace=32;g.combo=0;g.blink=7;}
    g.led=5;burst(g.x,57);
}
static void kill_ship(Raider *e){
    e->hp=0;burst(e->x,e->y);g.led=2;
    if(g.combo<9)g.combo++;
    g.chain=50;if(g.maxchain<g.combo)g.maxchain=g.combo;
    g.score+=(uint16_t)(e->type*70u+g.combo*10u);
    g.kills++;
    if(g.kills%6==0 && g.charge<3)g.charge++;
    if(!g.drop && (g.kills%3==2)){
        g.drop=(uint8_t)(1+((g.kills-2)/3)%3);
        g.px=e->x;g.py=e->y;
    }
}
static void launch(Bullet *pool,uint8_t slots,int16_t x,int16_t y,int8_t dx){
    uint8_t i;
    for(i=0;i<slots;i++)if(!pool[i].live){
        pool[i].x=x;pool[i].y=y;pool[i].dx=dx;pool[i].live=1;
        if(pool==g.shot){
            if(g.shots==65000u){g.shots/=2u;g.hits/=2u;}
            g.shots++;
        }
        return;
    }
}
static void controls(uint8_t key,uint8_t held,int16_t ax,int16_t ay){
    int16_t v=0,h;
    if(!g.mode){
        h=g.axis?(int16_t)(ay-g.baseY):(int16_t)(ax-g.baseX);
        g.tilt=(int16_t)((g.tilt*2+h*g.sign)/3);
        v=(int16_t)clamp(g.tilt/120,-5,5);
    }
    if(held&K_LEFT)v=-4;
    if(held&K_RIGHT)v=4;
    g.x=(int16_t)clamp(g.x+v,7,120);
    if((key&K_UP)&&g.charge&&!g.pulse){
        uint8_t j;
        g.charge--;g.pulse=10;g.led=6;
        memset(g.fire,0,sizeof g.fire);
        for(j=0;j<ENEMIES;j++){
            Raider *e=&g.foes[j];
            if(e->hp && --e->hp==0)kill_ship(e);
        }
        if(g.boss && g.core>5)g.core-=5;
    }
    if(!g.cool){
        launch(g.shot,SHOTS,(int16_t)(g.x-(g.twin?3:0)),51,0);
        if(g.twin)launch(g.shot,SHOTS,g.x+3,51,0);
        g.cool=3;
    }
    g.cool--;
}
static void fleet(void){
    uint8_t i,count=0;
    int16_t dx=(int16_t)((g.t/(g.sector>2?1u:2u))%32u);
    int16_t sway=(int16_t)((dx<16?dx-8:24-dx)*g.dir);
    int n=g.sector<4?g.sector+4:8;
    for(i=0;i<ENEMIES;i++){
        Raider *e=&g.foes[i];
        int16_t row;
        if(!e->hp)continue;
        count++;
        if(e->flash)e->flash--;
        if(g.pattern==0)row=(int16_t)(15+(3-mag((int)i-2))*5);
        else if(g.pattern==1)row=(int16_t)(16+14*(i&1));
        else if(g.pattern==2)row=(int16_t)(33-5*mag((int)i-3));
        else row=(int16_t)(15+8*(i%3));
        if(e->age<=120u-g.sector*12u+i*3u){
            e->x=(int16_t)(15+((int)i*96)/(n-1)+sway);
            e->vx=(int8_t)(dx<16?g.dir:-g.dir);
        }
        if(e->y<row){e->y+=2;continue;}
        e->age++;
        if(e->age>120u-g.sector*12u+i*3u){
            e->y+=2;
            if(e->y>50 && mag(e->x-g.x)<9)hurt();
            if(e->y>65){e->age=0;e->y=-3;}
        }
        if(e->y>=13 && e->y<36 && (g.t+13u*i)%(84u-g.sector*10u)==0){
            int8_t aim=(int8_t)clamp((g.x-e->x)/17,-1,1);
            launch(g.fire,FIRE,e->x,e->y+4,aim);
            if(e->type==3)launch(g.fire,FIRE,e->x,e->y+4,(int8_t)(aim?0:1));
        }
    }
    if(!count && (!g.drop || g.py>=60)){
        g.wave++;
        if(g.wave>=2){
            g.wave=0;g.sector++;g.score+=300;
            if(g.hp<5)g.hp++;
            if(g.charge<3)g.charge++;
        }
        clean();scene(BRIEF);
    }
}
static void dreadnought(void){
    uint8_t phase=(uint8_t)(g.core<=CORE_HP/2);
    if(g.flash)g.flash--;
    if(g.beam){
        if(g.beam<=7 && mag(g.x-g.laserX)<=7)hurt();
        g.beam--;
    }
    if(!g.beam || g.beam>7){
        g.bx+=(int16_t)(g.dir*(phase?2:1));
        if(g.bx>=104||g.bx<=23)g.dir=(int8_t)-g.dir;
    }
    if(++g.attack>= (phase?76:96)){
        g.attack=0;g.beam=30;g.laserX=g.x;
    }
    if(g.t%(phase?16u:23u)==0){
        int8_t i;
        for(i=-1;i<=1;i++)launch(g.fire,FIRE,g.bx+10*i,30,i);
        if(phase)launch(g.fire,FIRE,g.bx,30,(int8_t)(g.bx<g.x?1:-1));
    }
}
static void projectiles(void){
    uint8_t i,j;
    for(i=0;i<SHOTS;i++){
        Bullet *b=&g.shot[i];
        if(!b->live)continue;
        b->y-=3;
        if(b->y<9){b->live=0;continue;}
        if(g.boss && b->y<=30 && b->y>=14 && mag(b->x-g.bx)<=18){
            b->live=0;g.hits++;g.flash=2;g.score+=15;
            if(!--g.core){
                g.kills++;g.score+=2000;g.led=15;
                memset(g.fire,0,sizeof g.fire);g.beam=0;
                scene(NOVA);return;
            }
        }else for(j=0;j<ENEMIES;j++){
            Raider *e=&g.foes[j];
            if(e->hp && e->y>=11 && mag(b->x-e->x)<=5 && mag(b->y-e->y)<=4){
                b->live=0;g.hits++;e->flash=2;
                if(!--e->hp)kill_ship(e);
                break;
            }
        }
    }
    for(i=0;i<FIRE;i++){
        Bullet *b=&g.fire[i];
        if(!b->live)continue;
        b->x+=b->dx;b->y+=(int16_t)(1+((g.boss||g.sector>=3) && (g.t&1)));
        if(b->x<1||b->x>=127||b->y>=64)b->live=0;
        else if(mag(b->y-57)<4 && mag(b->x-g.x)<4){b->live=0;hurt();}
    }
    if(g.drop){
        if(++g.py>=65)g.drop=0;
        else if(mag(g.py-57)<=5 && mag(g.px-g.x)<=8){
            g.perk=g.drop;g.notice=17;g.score+=80;
            if(g.drop==P_SHIELD)g.shield=1;
            if(g.drop==P_TWIN)g.twin=160;
            if(g.drop==P_HEAL && g.hp<5)g.hp++;
            g.drop=0;g.led=4;
        }
    }
}
static void expire(void){
    uint8_t i;
    if(g.twin)g.twin--;
    if(g.grace)g.grace--;
    if(g.pulse)g.pulse--;
    if(g.blink)g.blink--;
    if(g.chain && !--g.chain)g.combo=0;
    if(g.notice)g.notice--;
    for(i=0;i<5;i++)if(g.fx[i].age)g.fx[i].age--;
}
void step(uint8_t key,uint8_t held,bool imu,int16_t ax,int16_t ay){
    /* Clip before subtraction so bad IMU samples cannot overflow PIC int. */
    ax=(int16_t)clamp(ax,-2500,2500);ay=(int16_t)clamp(ay,-2500,2500);
    g.ready=imu;
    if(g.led)g.led--;
    if(g.scene!=PAUSED){g.t++;g.time++;}
    if(!imu && !g.mode){
        g.mode=1;g.tilt=0;
        if(g.scene==LEVEL_BOARD||g.scene==LEAN_RIGHT)scene(BRIEF);
        if(g.scene==PLAY)g.scene=PAUSED;
    }
    switch(g.scene){
    case TITLE:
        if((key&(K_LEFT|K_RIGHT))&&imu)g.mode^=1;
        if(key&K_OK)begin(false);
        else if(key&K_BACK)begin(true);
        else if(key&K_UP)scene(LOGS);
        else if(key&K_DOWN)scene(HOW);
        break;
    case LEVEL_BOARD:
        if(key&K_BACK){scene(TITLE);break;}
        if(!g.cal||mag(ax-g.baseX)>100||mag(ay-g.baseY)>100){
            g.baseX=ax;g.baseY=ay;g.cal=1;
        }else if(++g.cal>=12){g.cal=0;scene(LEAN_RIGHT);}
        break;
    case LEAN_RIGHT:{
        int16_t dx=(int16_t)(ax-g.baseX),dy=(int16_t)(ay-g.baseY);
        if(key&K_BACK){scene(TITLE);break;}
        if(mag(dx)>350||mag(dy)>350){
            uint8_t axis=(uint8_t)(mag(dy)>mag(dx));
            int8_t sign=(int8_t)((axis?dy:dx)>0?1:-1);
            if(g.axis!=axis||g.sign!=sign)g.cal=0;
            g.axis=axis;g.sign=sign;
            if(++g.cal>=5){g.cal=0;scene(BRIEF);}
        }else g.cal=0;
        break;}
    case BRIEF:
        if(key&K_BACK)scene(TITLE);
        else if(g.t>=(g.wave?14:32) || (key&K_OK))wave();
        break;
    case PLAY:
        if(key&(K_OK|K_BACK)){g.scene=PAUSED;break;}
        expire();controls(key,held,ax,ay);
        if(g.boss)dreadnought();else fleet();
        if(g.hp && g.scene==PLAY)projectiles();
        if(!g.hp){g.led=10;finish(false);}
        break;
    case PAUSED:
        if(key&K_BACK)scene(TITLE);
        else if(g.demo && (key&K_DOWN))retake();
        else if(key&K_OK){g.scene=PLAY;}
        break;
    case NOVA:
        expire();
        if(g.t%3==1)burst((int16_t)(g.bx+rand8()%39-19),(int16_t)(13+rand8()%24));
        if(g.t>=42)finish(true);
        break;
    case LOGS:case HOW:case ENDING:
        if(g.scene==ENDING && g.demo && (key&K_BACK))retake();
        else if(key&(K_OK|K_BACK))scene(TITLE);
        else if(g.scene==ENDING && (key&K_UP))scene(LOGS);
        break;
    default:break;
    }
}
