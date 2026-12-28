#ifndef MIKA_BEAT_H
#define MIKA_BEAT_H
#include <stdint.h>
#include <stdbool.h>
enum { HOME, PLAY, RESULT, DETAIL, CLOCK_FAULT, TIMING_FAULT };
enum { TAP=1, BACK=2, LESS=4, MORE=8 };
enum { SLOTS=8, EMPTY=999, HIT_MS=80, DEBOUNCE=8, LEAD_MS=500, PULSE_MS=110 };
typedef struct {
    uint8_t mode, speed, cursor, hits, taken, extras, cue;
    uint16_t period, start, mae;
    int16_t error[SLOTS];
} Game;
extern Game game;
extern const uint8_t bpm[4];
extern uint8_t panel[8][128];
void setup_game(uint8_t raw);
void step(uint16_t now, uint8_t raw);
void draw(void);
void draw_cues(void);
#endif
