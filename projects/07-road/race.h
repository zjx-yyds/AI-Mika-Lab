#ifndef RACE_H
#define RACE_H
#include <stdint.h>
#include <stdbool.h>
enum {K_BACK=2,K_OK=4,K_UP=8,K_DOWN=16,K_LEFT=32,K_RIGHT=64};
enum {TITLE,HELP,SELECT,STILL,LEAN,GRID,RUN,PAUSE,FLAG,RESULT,BAD_CLOCK};
enum {CAMPAIGN,PRACTICE,DEMO};
enum {QUIET,SLIP,REFILL,REPAIR,MISS,CRASH,OVERTAKE,MANUAL};
enum {CARS=3, TANK=100};
typedef struct {
    int16_t z;       /* relative decimetres, zero at player axle */
    uint8_t lanes;   /* bits 0,1,2 from left to right */
    uint8_t item;    /* 1..3 boost, 4..6 repair */
    uint8_t style;
} Wave;
typedef struct {
    uint16_t t,frame,meters,score,dist,goal,seed,passed;
    int16_t baseX,baseY,tilt,x,vel,curve;
    int8_t sign;
    uint8_t scene,mode,kind,track,cal,axis,speed,fuel,boost,hp,chain,best,closePass,hit,led,tip,ttl;
    uint8_t autopilot,choice,grace,phase,roadPhase,peak,record,switched,dirty,shoulder,won;
    Wave waves[CARS];
} Race;
extern Race g;
extern uint8_t panel[8][128];
extern uint16_t high;
extern uint8_t ram;
void boot_game(void);
void step(uint8_t key,uint8_t held,bool imu,int16_t ax,int16_t ay);
void render(void);
void load_book(void);
void save_record(void);
bool nv_read(uint8_t addr,uint8_t *data);
bool nv_write(uint8_t addr,const uint8_t *data);
uint8_t driver(void);
uint8_t rating(void);
int16_t lane(uint8_t i);
#endif
