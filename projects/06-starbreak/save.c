/* Two alternated 40-byte snapshots at 0x80 and 0xc0. Never touch the
   logger range (>=0x100) or the demo byte at 0. Refuse foreign content. */
#include "flight.h"
#include <string.h>
Book book;
static uint8_t buf[40],seq,slot;
static uint16_t sum16(void){
    uint16_t a=1,b=0;uint8_t i;
    for(i=0;i<38;i++){a=(a+buf[i])%255u;b=(b+a)%255u;}
    return (uint16_t)((b<<8)|a);
}
static uint16_t get(uint8_t i){return (uint16_t)(buf[i]|((uint16_t)buf[i+1]<<8));}
static void put(uint8_t i,uint16_t x){buf[i]=(uint8_t)x;buf[i+1]=(uint8_t)(x>>8);}
static bool blank(void){
    uint8_t i;
    for(i=0;i<40;i++)if(buf[i]!=255)return false;
    return true;
}
static bool valid(void){
    uint8_t i;
    if(memcmp(buf,"SB01",4)||buf[5]>HISTORY||get(38)!=sum16())return false;
    for(i=8;i<8+6*buf[5];i+=6)
        if(get(i)>get(6)||!buf[i+2]||buf[i+2]>5||buf[i+4]>100||buf[i+5]>1)return false;
    return true;
}
static void unpack(void){
    uint8_t i,j;
    book.high=get(6);book.count=buf[5];seq=buf[4];
    for(i=0,j=8;i<book.count;i++,j+=6){
        Record *r=&book.log[i];r->score=get(j);r->sector=buf[j+2];
        r->kills=buf[j+3];r->acc=buf[j+4];r->won=buf[j+5];
    }
}
void load_book(void){
    uint8_t i;
    memset(&book,0,sizeof book);seq=0;slot=0;
    for(i=128;i;i=(uint8_t)(i+64)){
        if(!nv_read(i,buf)){book.ram=1;continue;}
        if(blank())continue;
        if(!valid()){book.ram=1;continue;}
        if(!slot||(uint8_t)(buf[4]-seq)<128){slot=i;unpack();}
    }
}
void add_score(Record rec){
    uint8_t i,j,addr,next;
    for(i=HISTORY-1;i;i--)book.log[i]=book.log[i-1];
    book.log[0]=rec;
    if(rec.score>book.high)book.high=rec.score;
    if(book.count<HISTORY)book.count++;
    if(book.ram)return;
    addr=slot==128?192:128;
    if(!nv_read(addr,buf)||(!blank()&&!valid())){book.ram=1;return;}
    memset(buf,0,sizeof buf);memcpy(buf,"SB01",4);
    next=(uint8_t)(seq+1);buf[4]=next;buf[5]=book.count;put(6,book.high);
    for(i=0,j=8;i<book.count;i++,j+=6){
        const Record *r=&book.log[i];put(j,r->score);buf[j+2]=r->sector;
        buf[j+3]=r->kills;buf[j+4]=r->acc;buf[j+5]=r->won;
    }
    put(38,sum16());
    if(!nv_write(addr,buf)||!nv_read(addr,buf)||!valid()||buf[4]!=next){
        book.ram=1;return;
    }
    seq=next;slot=addr;
}
