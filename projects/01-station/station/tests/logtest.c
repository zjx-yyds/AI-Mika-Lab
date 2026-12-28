/* Run from station: gcc -std=c99 -O2 -Wall -Wextra -Werror -DLOGBOOK_HOST
 * logbook.c tests/logtest.c -o tests/logtest.exe && tests/logtest.exe */
#include "../logbook.h"
#include "logbus.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t nv[16384], saved[16384];
static int writes, reads, probes, busy, cut = -1, fail_read = -1;
static bool locked, forever;
static Prefs d = {300, 750, 15, 0, 55};
static Prefs a = {150, 300, 0, 1, 10}, b = {500, 1000, 120, 0, 250};

static unsigned address(uint8_t slave, const uint8_t *p, unsigned size)
{
    unsigned off = (unsigned)p[0]*256 + p[1];
    assert(slave == 0x50 && off >= 256 && off + size <= sizeof nv);
    return off;
}
bool I2C_WriteRead(uint8_t slave, const uint8_t *w, uint8_t nw, uint8_t *r, uint8_t n)
{
    assert(nw == 2 && n == 16 && busy == 0);
    if (++reads == fail_read) return false;
    memcpy(r, nv + address(slave, w, n), n);
    return true;
}
bool I2C_Probe(uint8_t slave)
{
    assert(slave == 0x50);
    ++probes;
    if (forever) return false;
    if (busy) { --busy; return false; }
    return true;
}
bool I2C_Write(uint8_t slave, const uint8_t *w, uint8_t n)
{
    unsigned off = address(slave, w, n-2);
    assert(n >= 3 && n <= 18 && off/64 == (off+n-3)/64 && !busy);
    ++writes;
    if (cut >= 0 && cut <= n-2) {
        memcpy(nv + off, w+2, cut); /* completed bytes; missing STOP/ack */
        return false;
    }
    if (cut >= 0) cut -= n-2;
    if (!locked) memcpy(nv + off, w+2, n-2);
    busy = 5;
    return true;
}

static void reset(void)
{
    memset(nv, 0xff, sizeof nv);
    memset(nv, 0x5a, 256);
    writes = reads = probes = busy = 0;
    cut = fail_read = -1;
    locked = forever = false;
}
static bool same(Prefs x, Prefs y)
{
    return x.hi == y.hi && x.wet == y.wet && x.sleep == y.sleep &&
           x.sound == y.sound && x.near == y.near;
}
static void mount(Prefs expected)
{
    Prefs p = d;
    int n = writes;
    assert(log_init(&p) && same(p, expected) && writes == n);
}
static Sample make(unsigned i)
{
    Sample s = {0x2345678u - i, -123 + (int)(i % 101), i % 1001u,
                (uint16_t)(65535u - i), i & 3u};
    return s;
}
static void push(unsigned i)
{
    Sample s = make(i);
    assert(log_push(&s));
}
static void check(unsigned age, unsigned i)
{
    Sample s, e = make(i);
    int n = reads;
    assert(log_at(age, &s) && reads == n+1);
    assert(e.temp == s.temp && e.light == s.light && e.rh == s.rh &&
           e.minute == s.minute && e.alert == s.alert);
}
static void ring(void)
{
    Sample s;
    reset();
    mount(d);
    assert(log_count() == 0 && !log_at(0, &s));
    for (unsigned i = 0; i <= 33000; ++i) {
        push(i);
        if (i == 0 || i == 999 || i == 1000 || i == 16383 ||
            i == 16384 || i == 32767 || i == 33000) {
            mount(d);
            assert(log_count() == (i < 1000 ? i + 1 : 1000));
            assert(!log_at(log_count(), &s));
            for (unsigned j = 0; j < log_count(); ++j) check(j, i-j);
        }
    }
    assert(writes == 33002 && probes == writes*6);
    nv[384 + 15] ^= 1; /* latest */
    nv[384 + 750*16 + 9] ^= 1;
    nv[384 + 751*16] ^= 1;
    nv[384 + 752*16 + 1] ^= 1;
    nv[384 + 509*16 + 3] ^= 1;
    mount(d);
    assert(log_count() == 995);
    unsigned age = 0;
    for (int i = 32999; i > 32000; --i) {
        if ((i < 32750 || i > 32752) && i != 32509) check(age++, i);
    }
    for (unsigned i = 33000; i < 34000; ++i) push(i);
    mount(d);
    assert(log_count() == 1000);
    for (unsigned i = 0; i < 1000; ++i) check(i, 33999-i);
    puts("PASS 33001 pushes, 14-bit sequence wrap twice, RTC rollback, alerts, 5 damaged slots, refill");
}

static void cuts(void)
{
    Sample s = make(1000);
    for (int n = 0; n <= 32; ++n) {
        reset();
        mount(d);
        cut = n;
        assert(!log_push(&s));
        cut = -1;
        mount(d);
        assert(log_count() <= 1);
        if (log_count()) check(0, 1000);
        push(1001);
        check(0, 1001);
    }
    reset();
    mount(d);
    assert(log_save(&a) && log_save(&b));
    for (unsigned i = 0; i < 1000; ++i) push(i);
    memcpy(saved, nv, sizeof nv);
    for (int n = 0; n <= 16; ++n) {
        memcpy(nv, saved, sizeof nv);
        mount(b);
        cut = n;
        assert(!log_push(&s));
        cut = -1;
        mount(b);
        assert(log_count() >= 999);
        Sample newest;
        assert(log_at(0, &newest));
        unsigned top = newest.minute == s.minute ? 1000 : 999;
        for (unsigned i = 0; i < log_count(); ++i) check(i, top-i);

        memcpy(nv, saved, sizeof nv);
        mount(b);
        cut = n;
        assert(!log_save(&d));
        cut = -1;
        Prefs p = a;
        assert(log_init(&p) && (same(p, b) || same(p, d)));
        if (n == 16) assert(same(p, d));
        assert(log_save(&a));
        mount(a);
    }
    puts("PASS 67 byte-cut cases (first format, full-ring replacement, settings replacement)");
}
static void prefs(void)
{
    reset();
    mount(d);
    assert(!log_save(NULL) && !log_push(NULL));
    Prefs bad[] = {{149,300,0,1,10}, {501,300,0,1,10}, {150,299,0,1,10},
                   {150,1001,0,1,10}, {150,300,16,1,10}, {150,300,0,2,10},
                   {150,300,0,1,9}, {150,300,0,1,251}};
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; ++i) assert(!log_save(&bad[i]));
    assert(writes == 0);
    for (unsigned i = 0; i < 8192; ++i) {
        assert(log_save(&a) && log_save(&b));
    }
    mount(b);
    nv[320 + 15] ^= 1;
    mount(a);
    nv[256 + 7] ^= 1;
    mount(d);
    puts("PASS 16384 alternating settings saves, range checks, CRC fallback, defaults");
}
static void faults(void)
{
    Sample s = make(111);
    Prefs p = d;
    reset();
    nv[16383] = 0;
    assert(!log_init(&p) && !log_push(&s) && !log_save(&p) && !writes);
    reset();
    mount(d);
    assert(log_save(&a));
    push(110);
    int n = writes;
    nv[16383] = 0;
    assert(!log_init(&p) && same(p,d) && !log_count() && !log_save(&p) && writes == n);
    nv[16383] = 0xff;
    fail_read = reads + 1008;
    assert(!log_init(&p) && same(p,d) && !log_count());
    mount(a);
    nv[288] ^= 1;
    assert(!log_push(&s) && writes == n && !log_count());
    nv[288] ^= 1;
    mount(a);
    nv[400] = 0x36;
    assert(!log_push(&s) && writes == n);
    nv[400] = 0xff;
    mount(a);
    locked = true;
    assert(!log_push(&s));
    locked = false;
    mount(a);
    assert(log_count() == 1);
    check(0, 110);
    probes = 0;
    forever = true;
    assert(!log_push(&s) && probes == 512);
    busy = 0;
    forever = false;
    assert(!log_push(&s));
    mount(a);
    check(0, 111);
    for (unsigned i = 0; i < 256; ++i) assert(nv[i] == 0x5a);
    puts("PASS foreign data, failed reads, write protection, 512-probe bound, lost ACK, factory area");
}
int main(void)
{
    ring();
    cuts();
    prefs();
    faults();
    return 0;
}
