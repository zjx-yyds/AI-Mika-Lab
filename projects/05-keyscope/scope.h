#ifndef BOUNCE_SCOPE_H
#define BOUNCE_SCOPE_H
#include <stdint.h>
#define TICKS_MS 20u
#define NS (200u*TICKS_MS)
#define WIDTH 80u
enum { RELEASE, ARMED, RECORD, FROZEN, FAULT };
enum { ZOOM, LEFT, RIGHT };
extern volatile uint8_t phase;
extern uint8_t view;
extern uint8_t panel[8][128];
typedef struct {
    uint16_t count[4], extra_edges, span;
    uint8_t wave[4][WIDTH]; /* bit 0 = released, bit 1 = pressed */
} Result;
extern Result result;
void sample_tick(uint8_t pressed);
void reset_trace(void);
uint8_t buttons_ms(uint8_t keys);
void analyze(void);
void draw(void);
#endif
