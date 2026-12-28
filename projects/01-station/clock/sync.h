#ifndef MIKA_SYNC_H
#define MIKA_SYNC_H
#include <stdint.h>
void sync_reset(void);
void sync_feed(uint8_t byte);
#endif
