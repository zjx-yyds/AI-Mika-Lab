#ifndef CHRONO_H
#define CHRONO_H
#include <stdint.h>
#include <stdbool.h>
enum { K_BACK=2,K_OK=4,K_UP=8,K_DOWN=16,K_LEFT=32,K_RIGHT=64 };
enum { HOME, GUIDE, PLAY, OPTIONS, CLEAR_ROOM, BAD_CLOCK };
enum { NONE=255, HISTORY=96, ROOMS=24, BANK=40 };
enum { WALK=1, PUSH, SLIDE, WARP, REWIND, BUMP };
typedef struct { uint16_t start,end;uint8_t steps,pushes; } Room;
typedef struct { uint8_t p,src,dst; } Move;
typedef struct {
    uint16_t frame,moves,pushes;
    uint8_t scene,stage,who,cr[3],n,plate,gate,a,b,head,used;
    uint8_t demo,menu,help,dead,remain,hint,hints,stars,wait,dir,repeat,heldKey;
    uint8_t anim,duration,kind,reverse,from,to,src,dst,glow,flash,buffer;
} State;
extern State g;
extern uint8_t panel[8][128],best[24],badges[24],volatile_only;
void boot_game(void);
void begin(uint8_t level,uint8_t demo);
void step(uint8_t pressed,uint8_t held);
void render(void);
char tile(uint8_t p);
bool occupied(uint8_t p);
uint8_t advice(void);
bool move_one(uint8_t dir);
void undo_one(void);
uint8_t par_push(void);
uint8_t par_walk(void);
uint8_t total_stars(void);
void load_book(void);
void award(void);
bool nv_read(uint8_t a,uint8_t *p);
bool nv_write(uint8_t a,const uint8_t *p);
#endif
