#include "sync.h"
#include "i2c_hw.h"
#include "rtcc_mcp79410.h"
#include "uart_self.h"
#include <string.h>
#define _XTAL_FREQ 64000000
/* !SETYYYYMMDDhhmmssW*CC + LF. W=1 for Sunday, CC=CRC-8/ATM
 * (poly 07, init 0, xorout 0) over the 15 digits only. */
static char frame[23];
static uint8_t count;
static const char hex[] = "0123456789ABCDEF";

static uint8_t checksum(const char *p)
{
    uint8_t crc = 0, n, i;
    for (n = 0; n < 15; n++) {
        crc ^= (uint8_t)p[n];
        for (i = 0; i < 8; i++)
            crc = (uint8_t)((crc << 1) ^ ((crc & 128u) ? 7 : 0));
    }
    return crc;
}

static uint8_t number(const char *s)
{
    return (uint8_t)((s[0]-'0')*10 + (s[1]-'0'));
}

static bool valid(const char *s)
{
    static const uint8_t days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    uint8_t i, y, m, d, limit;
    uint16_t elapsed;
    for (i = 0; i < 15; i++) if (s[i] < '0' || s[i] > '9') return false;
    if (number(s)!=20 || number(s+8)>23 || number(s+10)>59 || number(s+12)>59)
        return false;
    y = number(s+2);
    m = number(s+4);
    d = number(s+6);
    if (!m || m>12 || !d) return false;
    /* 2000-01-01 was Saturday. Only the years 2000..2099 are supported. */
    elapsed = (uint16_t)(365u*y + (y+3u)/4u + d-1u);
    for (i=1; i<=m; i++) {
        limit=days[i-1];
        if (i==2 && y%4==0) limit++;
        if (i<m) elapsed+=limit;
        else if (d>limit) return false;
    }
    return s[14] == (char)('1'+(elapsed+6u)%7u);
}

static uint8_t bcd(const char *p)
{
    return (uint8_t)((p[0]-'0')*16 + (p[1]-'0'));
}

static bool read_regs(uint8_t *r)
{
    uint8_t reg=0;
    return I2C_WriteRead(RTCC_ADDR,&reg,1,r,7);
}

static bool seconds(uint8_t value)
{
    uint8_t pair[2]={0,value};
    return I2C_Write(RTCC_ADDR,pair,2);
}

static bool apply_time(const char *s)
{
    uint8_t old[8]={0}, data[8]={0}, status, reg=RTCC_REG_DAY, i;
    if (!read_regs(old+1)) return false;
    data[1]=bcd(s+12);
    data[2]=bcd(s+10);
    data[3]=bcd(s+8);
    data[4]=(uint8_t)(s[14]-'0') | RTCC_BIT_VBATEN | (old[4]&RTCC_BIT_PWRFAIL);
    data[5]=bcd(s+6);
    data[6]=bcd(s+4);
    data[7]=bcd(s+2);
    if (!seconds(old[1]&0x7f)) goto restart;
    for (i=0; i<80; i++) {
        if (!I2C_WriteRead(RTCC_ADDR,&reg,1,&status,1)) goto restart;
        if (!(status & RTCC_BIT_OSCON)) break;
        __delay_ms(1);
    }
    if (i==80) goto restart;
    if (!I2C_Write(RTCC_ADDR,data,8)) goto restore;
    if (seconds(data[1] | RTCC_BIT_ST)) return true;
restore:
    /* Best effort after a partial transfer. Never acknowledge a failed set. */
    old[1] &= 0x7f;
    old[4] &= 0x1f;
    old[6] &= 0x1f;
    I2C_Write(RTCC_ADDR,old,8);
restart:
    seconds(old[1] | RTCC_BIT_ST);
    return false;
}

static bool snapshot(char *s)
{
    static const uint8_t idx[]={6,5,4,2,1,0};
    uint8_t r[7], i, v;
    if (!read_regs(r) || !(r[0]&RTCC_BIT_ST) || !(r[3]&RTCC_BIT_VBATEN) ||
        (r[2]&RTCC_BIT_12_24)) return false;
    r[0]&=0x7f;
    r[5]&=0x1f;
    s[0]='2'; s[1]='0';
    for (i=0;i<6;i++) {
        v=r[idx[i]];
        s[2+i*2]=(char)('0'+(v>>4));
        s[3+i*2]=(char)('0'+(v&15));
    }
    s[14]=(char)('0'+(r[3]&7));
    s[15]=0;
    return valid(s);
}

static void dispatch(void)
{
    char result[16];
    uint8_t crc;
    bool setting=false;
    if (!strcmp(frame,"!HELLO")) { UART_Self_Print("MIKA RTC1\r\n"); return; }
    if (count==22 && !memcmp(frame,"!SET",4) && frame[19]=='*') {
        crc=checksum(frame+4);
        if (frame[20]!=hex[crc>>4] || frame[21]!=hex[crc&15] || !valid(frame+4)) {
            UART_Self_Print("ERR FORMAT\r\n"); return;
        }
        if (!apply_time(frame+4)) { UART_Self_Print("ERR WRITE\r\n"); return; }
        setting=true;
    } else if (strcmp(frame,"!GET")) return;
    if (!snapshot(result) || (setting && memcmp(result,frame+4,15))) {
        UART_Self_Print("ERR VERIFY\r\n"); return;
    }
    UART_Self_Print(setting ? "SET " : "RTC ");
    UART_Self_Print(result);
    UART_Self_Print("\r\n");
}

void sync_reset(void) { count=0; }
void sync_feed(uint8_t byte)
{
    if (byte=='!') count=0;
    else if (count==0) return;
    if (byte=='\n' || byte=='\r') {
        frame[count]=0;
        dispatch();
        count=0;
    } else if (byte<32 || byte>126 || count>=sizeof frame-1) count=0;
    else frame[count++]=(char)byte;
}
