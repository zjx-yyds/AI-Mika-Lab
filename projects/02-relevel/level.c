#include "level.h"
Level ui;
static uint32_t sq(int16_t n){return (uint32_t)((int32_t)n*n);}
static uint16_t root32(uint32_t n){
    uint32_t a=0,b=1UL<<30;
    while(b>n)b>>=2;
    while(b){
        if(n>=a+b){n-=a+b;a=(a>>1)+b;}else a>>=1;
        b>>=2;
    }
    return (uint16_t)a;
}
static uint16_t dist(const int16_t *a,const int16_t *b){
    return root32(sq(a[0]-b[0])+sq(a[1]-b[1])+sq(a[2]-b[2]));
}
static void reset(uint8_t state){
    ui.samples=ui.count=0;ui.state=state;
}
void action(uint8_t key){
    if(key==NONE)return;
    if(key==BANK_A || key==BANK_B)ui.bank=(uint8_t)(key==BANK_B);
    ui.armed=(key==MARK)?1:0;
    reset(ui.armed?WAIT:IDLE);
}
void sample(uint8_t ok,int16_t x,int16_t y,int16_t z){
    int16_t v[3],*ref=ui.target[ui.bank];
    uint16_t n;
    uint8_t i,skip=2;
    if(!ok){ui.armed=0;reset(LOST);return;}
    if(ui.armed && ++ui.armed>100)action(CANCEL);
    if(x>2500||x< -2500||y>2500||y< -2500||z>2500||z< -2500){
        reset(MOVE);return;
    }
    n=root32(sq(x)+sq(y)+sq(z));
    if(n<1884||n>2212){reset(MOVE);return;}
    v[0]=(int16_t)((int32_t)x*4096L/n);
    v[1]=(int16_t)((int32_t)y*4096L/n);
    v[2]=(int16_t)((int32_t)z*4096L/n);
    if(ui.armed){
        if(ui.armed<=6){reset(WAIT);return;}
        if(ui.samples && dist(v,ui.anchor)>43){reset(SAVE);}
        for(i=0;i<3;i++){
            if(!ui.samples){ui.anchor[i]=v[i];ui.sum[i]=0;}
            ui.sum[i]+=v[i];
        }
        ui.state=SAVE;
        if(++ui.samples<10)return;
        for(i=0;i<3;i++)ref[i]=(int16_t)(ui.sum[i]/10);
        ui.valid|=(uint8_t)(1u<<ui.bank);
        ui.armed=0;reset(GUIDE);
    }
    if(!(ui.valid&(1u<<ui.bank))){reset(IDLE);return;}
    for(i=0;i<3;i++){
        if(sq(ref[i])>sq(ref[skip]))skip=i;
        ui.delta[i]=v[i]-ref[i];
    }
    /* Project onto the two axes least parallel to gravity at the target. */
    ui.axis1=(skip==0)?1:0;ui.axis2=(skip==2)?1:2;
    ui.chord=dist(v,ref);
    if(ui.state==LOCK && ui.chord<=107)return;
    if(ui.chord>71){reset(GUIDE);return;}
    if(!ui.count || dist(v,ui.anchor)>43){
        for(i=0;i<3;i++)ui.anchor[i]=v[i];
        ui.count=1;
    }else if(ui.count<9)ui.count++;
    ui.state=ui.count>=9?LOCK:HOLD;
}
