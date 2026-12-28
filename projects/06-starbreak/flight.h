#ifndef FLIGHT_H
#define FLIGHT_H
#include <stdint.h>
#include <stdbool.h>
enum { K_BACK=2,K_OK=4,K_UP=8,K_DOWN=16,K_LEFT=32,K_RIGHT=64 };
enum { TITLE, LOGS, HOW, LEVEL_BOARD, LEAN_RIGHT, BRIEF, PLAY, PAUSED, NOVA, ENDING, BAD_CLOCK };
enum { P_SHIELD=1,P_TWIN,P_HEAL };
#define ENEMIES 8
#define SHOTS 12
#define FIRE 16
#define HISTORY 5
#define CORE_HP 68
typedef struct {int16_t x,y; int8_t vx; uint8_t type,hp,age,flash;} Raider;
typedef struct {int16_t x,y; int8_t dx; uint8_t live;} Bullet;
typedef struct {int16_t x,y; uint8_t age;} Blast;
typedef struct {uint16_t score;uint8_t sector,kills,acc,won;} Record;
typedef struct {Record log[HISTORY];uint16_t high;uint8_t count,ram;} Book;
typedef struct {
    uint16_t time,t,score,shots,hits,seq;
    int16_t x,baseX,baseY,tilt,bx,laserX,px,py;
    int8_t sign,dir;
    uint8_t scene,mode,ready,axis,cal,sector,wave,hp,kills,combo,chain,maxchain;
    uint8_t shield,twin,grace,charge,pulse,drop,perk,notice,blink,led,cool;
    uint8_t boss,core,beam,flash,attack,won,record,graded,pattern,demo;
    Raider foes[ENEMIES];
    Bullet shot[SHOTS],fire[FIRE];
    Blast fx[5];
} Flight;
extern Flight g;
extern Book book;
extern uint8_t panel[8][128];
void boot_game(void);
void step(uint8_t key,uint8_t held,bool imu,int16_t ax,int16_t ay);
void render(void);
uint8_t accuracy(void);
void load_book(void);
void add_score(Record rec);
bool nv_read(uint8_t addr,uint8_t *data);
bool nv_write(uint8_t addr,const uint8_t *data);
#endif
