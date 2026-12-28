/* CN24C128. Bytes 0..255 are never accessed. Records are 16-byte aligned
 * and never cross a page. Slots 16/20 are alternating settings copies on
 * different 64-byte pages, 18 is a one-time format signature, 24..1023
 * are samples. Other slots must be erased. No hot write pointer in EEPROM.
 *
 * LE record: type+slot tag (2), sequence (14 bits) + alert (2 bits),
 * 10 payload bytes, CRC16-CCITT over bytes 0..13. A label and a matching
 * record tag distinguish interrupted writes from foreign contents. */
#include "logbook.h"
#ifdef LOGBOOK_HOST
#include "tests/logbus.h"
#else
#include "i2c_hw.h"
#endif
#include <string.h>

#define EE 0x50u
#define FIRST 24u
#define LABEL 18u
#define SEQ 0x3fffu
#define RECORD (frame + 2)
static const uint8_t label[16] = "Mika-LOG-1000-v1";
static uint8_t valid[LOG_CAPACITY / 8u];
static uint16_t head, used, serial, pref_serial;
static uint8_t signed_bytes;
static bool ready, linear;

static uint16_t get16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void put16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static uint16_t crc(const uint8_t *p)
{
    uint16_t c = 0xffffu;
    uint8_t n = 14;
    do {
        uint8_t i = 8;
        c ^= (uint16_t)*p++ << 8;
        do {
            if (c & 0x8000u) c = (uint16_t)((c << 1) ^ 0x1021u);
            else c <<= 1;
        } while (--i);
    } while (--n);
    return c;
}

static bool newer(uint16_t a, uint16_t b)
{
    /* At most 1000 consecutive serials survive, less than half a cycle. */
    uint16_t d = (a - b) & SEQ;
    return d != 0 && d < 0x2000u;
}

static bool acceptable(const Prefs *p)
{
    uint8_t z = p->sleep;
    return p->hi >= 150 && p->hi <= 500 && p->wet >= 300 && p->wet <= 1000 &&
           (z == 0 || z == 15 || z == 30 || z == 60 || z == 120) &&
           p->sound <= 1 && p->near >= 10 && p->near <= 250;
}

static bool fetch(uint16_t slot, uint8_t *p)
{
    uint8_t a[2];
    a[0] = (uint8_t)(slot >> 4);
    a[1] = (uint8_t)(slot << 4);
    return I2C_WriteRead(EE, a, 2, p, 16);
}

static bool erased(const uint8_t *p, uint8_t i)
{
    for (; i < 16; ++i) if (p[i] != 0xffu) return false;
    return true;
}

static uint8_t tag(uint16_t slot)
{
    return (uint8_t)(0xb4u + (slot >> 8));
}

static bool owned(uint16_t slot, uint8_t *p)
{
    uint8_t a = p[0], b = p[1];
    bool known;
    /* A cut after the first byte of an erased slot is recoverable. */
    if (a == tag(slot) && (b == (uint8_t)slot || erased(p, 1))) return true;
    /* A damaged tag can be identified by the original CRC and one
     * surviving tag byte. Keep the bad record out of the index. */
    if (a != tag(slot) && b != (uint8_t)slot) return false;
    p[0] = tag(slot);
    p[1] = (uint8_t)slot;
    known = crc(p) == get16(p + 14);
    p[0] = a;
    p[1] = b;
    return known;
}

static uint8_t mask(uint16_t i)
{
    return (uint8_t)(1u << (i & 7u));
}

bool log_init(Prefs *p)
{
    uint8_t r[16];
    uint16_t slot;
    bool found = false;
    Prefs best;
    ready = false;
    used = 0;
    serial = pref_serial = 0;
    head = LOG_CAPACITY - 1u;
    linear = true;
    memset(valid, 0, sizeof valid);
    if (!p || !fetch(LABEL, r)) return false;
    /* Repair a torn format label only by filling its erased suffix,
     * and only if everything else in the volume is erased. */
    signed_bytes = 0;
    while (signed_bytes < 16 && r[signed_bytes] == label[signed_bytes])
        ++signed_bytes;
    if (!erased(r, signed_bytes)) return false;
    for (slot = 16; slot < FIRST + LOG_CAPACITY; ++slot) {
        uint16_t seq;
        if (slot == LABEL) continue;
        if (!fetch(slot, r)) goto fail;
        if (erased(r, 0)) continue;
        if (signed_bytes != 16 || (slot < FIRST && slot != 16 && slot != 20)
            || !owned(slot, r)) goto fail;
        if (r[0] != tag(slot) || r[1] != (uint8_t)slot || crc(r) != get16(r + 14)) continue;
        seq = get16(r + 2) & SEQ;
        if (slot < FIRST) {
            Prefs q;
            q.hi = (int16_t)get16(r + 4);
            q.wet = get16(r + 6);
            q.sleep = r[8];
            q.sound = r[9];
            q.near = r[10];
            if (acceptable(&q) && (!found || newer(seq, pref_serial))) {
                best = q;
                found = true;
                pref_serial = seq;
            }
        } else {
            uint16_t i = slot - FIRST;
            if (i != used) linear = false;
            if (!used || newer(seq, serial)) {
                serial = seq;
                head = i;
            }
            valid[i >> 3] |= mask(i);
            ++used;
        }
    }
    if (found) *p = best;
    if (used && head + 1u != used) linear = false;
    ready = true;
    return true;
fail:
    used = 0;
    return false;
}

uint16_t log_count(void)
{
    return ready ? used : 0;
}

bool log_at(uint16_t age, Sample *s)
{
    uint16_t i = head;
    uint8_t r[16];
    if (!ready || !s || age >= used) return false;
    if (linear || used == LOG_CAPACITY) {
        if (i < age) i += LOG_CAPACITY;
        i -= age;
    } else {
        /* Sparse ring: find the logical age in RAM, still one bus read. */
        while (age) {
            i = i ? i - 1u : LOG_CAPACITY - 1u;
            if (valid[i >> 3] & mask(i)) --age;
        }
    }
    i += FIRST;
    if (!fetch(i, r) || r[0] != tag(i) || r[1] != (uint8_t)i ||
        crc(r) != get16(r + 14)) return false;
    s->minute = get16(r + 4) | ((uint32_t)get16(r + 6) << 16);
    s->temp = (int16_t)get16(r + 8);
    s->rh = get16(r + 10);
    s->light = get16(r + 12);
    s->alert = r[3] >> 6;
    return true;
}

static bool program(uint16_t slot, uint8_t *frame, uint8_t offset)
{
    uint8_t check[16];
    uint16_t tries = 512; /* >11 ms in address clocks alone at 400 kHz */
    frame[0] = (uint8_t)(slot >> 4);
    frame[1] = (uint8_t)((slot << 4) + offset);
    if (!I2C_Write(EE, frame, 18u - offset)) return false;
    while (!I2C_Probe(EE)) if (!--tries) return false;
    return fetch(slot, check) &&
           !memcmp(check + offset, RECORD, 16u - offset);
}

static bool prepare(uint16_t slot, uint8_t *frame)
{
    /* A failed or unverifiable write may have committed. Lock until rescan. */
    ready = false;
    if (!fetch(LABEL, RECORD) || memcmp(RECORD, label, signed_bytes) ||
        !erased(RECORD, signed_bytes)) return false;
    if (signed_bytes != 16) {
        memcpy(RECORD, label + signed_bytes, 16u - signed_bytes);
        if (!program(LABEL, frame, signed_bytes)) return false;
        signed_bytes = 16;
    }
    if (!fetch(slot, RECORD) ||
        (!erased(RECORD, 0) && !owned(slot, RECORD))) return false;
    RECORD[0] = tag(slot);
    RECORD[1] = (uint8_t)slot;
    return true;
}

static bool commit(uint16_t slot, uint8_t *frame)
{
    put16(RECORD + 14, crc(RECORD));
    ready = program(slot, frame, 0);
    return ready;
}

bool log_push(const Sample *s)
{
    uint8_t frame[18];
    uint16_t i = head + 1u;
    uint16_t seq = (serial + 1u) & SEQ;
    if (i == LOG_CAPACITY) i = 0;
    if (!ready || !s || !prepare(FIRST + i, frame)) return false;
    put16(RECORD + 2, seq);
    RECORD[3] |= (uint8_t)(s->alert << 6);
    put16(RECORD + 4, (uint16_t)s->minute);
    put16(RECORD + 6, (uint16_t)(s->minute >> 16));
    put16(RECORD + 8, (uint16_t)s->temp);
    put16(RECORD + 10, s->rh);
    put16(RECORD + 12, s->light);
    if (!commit(FIRST + i, frame)) return false;
    if (!(valid[i >> 3] & mask(i))) ++used;
    valid[i >> 3] |= mask(i);
    head = i;
    serial = seq;
    return true;
}

bool log_save(const Prefs *p)
{
    uint8_t frame[18];
    uint16_t seq = (pref_serial + 1u) & SEQ;
    uint16_t slot = (seq & 1u) ? 16u : 20u;
    if (!ready || !p || !acceptable(p) || !prepare(slot, frame)) return false;
    put16(RECORD + 2, seq);
    put16(RECORD + 4, (uint16_t)p->hi);
    put16(RECORD + 6, p->wet);
    RECORD[8] = p->sleep;
    RECORD[9] = p->sound;
    RECORD[10] = p->near;
    RECORD[11] = RECORD[12] = RECORD[13] = 0;
    if (!commit(slot, frame)) return false;
    pref_serial = seq;
    return true;
}
