#include <xc.h>
#include "station.h"
#include "i2c_hw.h"
#include "keys_self.h"
#include "uart_self.h"
#include "sht40.h"
#include "rpr0521rs.h"
#include "delay.h"
#pragma config FEXTOSC = OFF
#pragma config RSTOSC = HFINTOSC_64MHZ
#pragma config CLKOUTEN = OFF
#pragma config MCLRE = EXTMCLR
#pragma config WDTE = OFF
#pragma config WDTCWS = WDTCWS_7
#pragma config WDTCCS = SC
#pragma config WRT0 = OFF
#pragma config XINST = OFF
#pragma config LVP = ON
static volatile uint16_t ticks;
static volatile uint8_t rx[64],rd,wr,bad;
static uint8_t softTick,asleep,displayOK,optOK,contrast;
void delay_ms(unsigned int ms){while(ms--){__delay_ms(1);}}
void beep(void){
    uint8_t i;
    for(i=0;i<100;i++){LATCbits.LATC2=1;__delay_us(200);LATCbits.LATC2=0;__delay_us(800);}
}
void __interrupt() irq(void){
    if(PIR0bits.TMR0IF){PIR0bits.TMR0IF=0;++ticks;Keys_Self_Scan();}
    if(RC1STAbits.OERR){RC1STAbits.CREN=0;RC1STAbits.CREN=1;bad=1;}
    if(PIR3bits.RC1IF){
        uint8_t err=RC1STAbits.FERR,c=RC1REG,next=(uint8_t)((wr+1u)&63u);
        if(err||next==rd)bad=1;else{rx[wr]=c;wr=next;}
    }
}
static uint16_t now(void){
    uint16_t t;INTCONbits.GIE=0;t=ticks;INTCONbits.GIE=1;return t;
}
static bool setup_panel(void){
    static const uint8_t init[]={0xAE,0xD5,0x80,0xA8,0x3F,0xD3,0,0x40,
        0x8D,0x14,0x20,0x02,0xA1,0xC8,0xDA,0x12,0x81,0x9F,
        0xD9,0xF1,0xDB,0x40,0xA4,0xA6};
    ANSELCbits.ANSELC5=0;LATCbits.LATC5=0;TRISCbits.TRISC5=0;
    __delay_ms(100);LATCbits.LATC5=1;__delay_ms(100);
    asleep=1;contrast=0x9f;
    return I2C_WriteReg(0x3c,0,init,sizeof init);
}
static bool flush(void){
    uint8_t p,c[3]={0,0,0x10},level=0x9f;
    if(m.flags&DARK){
        if(asleep)return true;
        c[0]=0xae;asleep=1;return I2C_WriteReg(0x3c,0,c,1);
    }
    if(m.flags&OPT)level=m.live.light<30?0x32:(m.live.light>800?0xcf:0x90);
    if(level!=contrast){
        c[0]=0x81;c[1]=level;contrast=level;
        if(!I2C_WriteReg(0x3c,0,c,2))return false;
    }
    render();c[1]=0;
    for(p=0;p<8;p++){
        c[0]=(uint8_t)(0xb0|p);
        if(!I2C_WriteReg(0x3c,0,c,3)||!I2C_WriteReg(0x3c,0x40,pixels[p],128))return false;
    }
    if(asleep){c[0]=0xaf;asleep=0;return I2C_WriteReg(0x3c,0,c,1);}
    return true;
}
static void sense(void){
    int16_t t=0,rh=0;
    uint16_t raw=0,ir;
    bool ok=SHT40_MeasureRaw(&t,&rh)!=0;
    if(!optOK && (m.frameId%10)==9)optOK=RPR0521RS_Init()==RPR0521RS_MANUFACT_ID;
    if(optOK)optOK=RPR0521RS_ReadAls(&raw,&ir)!=0;
    station_sample(ok,(int16_t)((t+(t<0?-5:5))/10),(uint16_t)((rh+5)/10),optOK!=0,raw);
}
void main(void){
    uint16_t t,last,psTime,ps;
    key_id_t key;
    uint8_t sub;
    LATAbits.LATA3=0; TRISAbits.TRISA3=0;
    ANSELAbits.ANSELA3=0;sub=0;
    LATBbits.LATB5=0;TRISBbits.TRISB5=0;ANSELBbits.ANSELB5=0;
    LATCbits.LATC2=0;TRISCbits.TRISC2=0;ANSELCbits.ANSELC2=0;
    LATAbits.LATA4=0;TRISAbits.TRISA4=0;ANSELAbits.ANSELA4=0;
    __delay_ms(120);I2C_Init();if(!I2C_Probe(0x3c)){I2C_SetClock(I2C_BUS_SAFE_HZ);I2C_BusRecover();}
    displayOK=setup_panel();Keys_Self_Init();Keys_Self_SetDebounce(3);
    UART_Self_Init();PIE3bits.RC1IE=1;
    T0CON0=0;T0CON1=0x46;TMR0H=249;TMR0L=0;PIR0bits.TMR0IF=0;
    PIE0bits.TMR0IE=1;T0CON0=0x89;INTCONbits.PEIE=1;INTCONbits.GIE=1;
    /* Verify the 10 ms tick before relying on key scanning and RTC polling.
       Some board revisions route T0CS differently. Retain full UI fallback. */
    __delay_ms(120);
    if(now()<9||now()>16){
        T0CON0=0;PIE0bits.TMR0IE=0;PIR0bits.TMR0IF=0;softTick=1;
    }
    SHT40_Init();optOK=RPR0521RS_Init()==RPR0521RS_MANUFACT_ID;
    station_start();if(optOK&&RPR0521RS_ReadPS(&ps))station_ps(true,ps);sense();last=psTime=now();
    for(;;){
        if(bad){INTCONbits.GIE=0;rd=wr;bad=0;INTCONbits.GIE=1;station_bad();}
        if(rd!=wr){uint8_t ch=rx[rd];rd=(uint8_t)((rd+1u)&63u);station_rx(ch);}
        if(Keys_GetEvent(&key))station_key((uint8_t)key);
        if(softTick){__delay_ms(1);if(++sub==10){sub=0;ticks++;Keys_Self_Scan();}}
        t=now();
        if((uint16_t)(t-psTime)>=10u){
            psTime=t;
            if(optOK&&RPR0521RS_ReadPS(&ps))station_ps(true,ps);else station_ps(false,0);
        }
        if((uint16_t)(t-last)>=100u){
            last+=100u;if((uint16_t)(t-last)>=100u)last=t;
            sense();
            if(!displayOK&&m.frameId%5==0)displayOK=setup_panel();
        }
        station_scan();
        LATAbits.LATA4=(m.live.alert&&!(m.flags&MUTED)&&((t&63u)<18u))?1:0;
        if(m.dirty){m.dirty=0;if(displayOK)displayOK=flush();m.lit=displayOK?(asleep?1:2):0;}
    }
}
