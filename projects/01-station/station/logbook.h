#ifndef STATION_LOGBOOK_H
#define STATION_LOGBOOK_H

#include <stdbool.h>
#include <stdint.h>

#define LOG_CAPACITY 1000u

typedef struct {
    uint32_t minute;      /* minutes since 2000-01-01 00:00 */
    int16_t temp;         /* 0.1 deg C */
    uint16_t rh, light;   /* 0.1 %RH, raw light (65535 = unavailable) */
    uint8_t alert;        /* bit 0: high temperature, bit 1: high humidity */
} Sample;

typedef struct {
    int16_t hi;           /* 150..500 in 0.1 deg C */
    uint16_t wet;         /* 300..1000 in 0.1 %RH */
    uint8_t sleep, sound, near; /* 0/15/30/60/120 s, 0/1, 10..250 */
} Prefs;

/* Main loop only. Call after I2C_Init, with valid defaults in *p.
 * No write on mount. Only a fully checked volume can accept writes.
 * After an uncertain write (bus/verify error), remount before using it.
 * Caller schedules minute samples. Order is insertion order, even after
 * an RTC correction. age=0 is newest and age >= log_count() fails. */
bool log_init(Prefs *p);
uint16_t log_count(void);
bool log_at(uint16_t age, Sample *s);
bool log_push(const Sample *s);
bool log_save(const Prefs *p);

#endif
