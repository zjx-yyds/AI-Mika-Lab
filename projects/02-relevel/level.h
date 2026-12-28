#ifndef LEVEL_H
#define LEVEL_H
#include <stdint.h>
enum { IDLE, WAIT, SAVE, GUIDE, HOLD, LOCK, MOVE, LOST };
enum { NONE, CANCEL, MARK, BANK_A, BANK_B };
typedef struct {
    int16_t target[2][3], anchor[3], delta[3];
    int32_t sum[3];
    uint16_t chord;
    uint8_t bank, valid, state, armed, samples, count, axis1, axis2;
} Level;
extern Level ui;
extern uint8_t panel[8][128];
void action(uint8_t key);
void sample(uint8_t ok, int16_t x, int16_t y, int16_t z);
void draw(void);
#endif
