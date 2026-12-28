#include <xc.h>
#include "delay.h"
#include "i2c_hw.h"
#include "scope.h"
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

static volatile uint8_t ms;
static uint8_t div20;
void __interrupt() timer_irq(void){
    if(PIR0bits.TMR0IF){
        PIR0bits.TMR0IF=0;
        sample_tick((uint8_t)!PORTBbits.RB4);
        if(++div20==20){div20=0; ++ms;}
    }
}
void delay_ms(unsigned int n){while(n--){__delay_ms(1);}}
static bool screen_init(void){
    static const uint8_t cmds[]={0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
        0x20,2,0xa1,0xc8,0xda,0x12,0x81,0x91,0xd9,0xf1,0xdb,0x40,0xa4,0xa6};
    ANSELCbits.ANSELC5=0;LATCbits.LATC5=0;TRISCbits.TRISC5=0;
    delay_ms(100);LATCbits.LATC5=1;delay_ms(100);
    return I2C_WriteReg(0x3c,0,cmds,sizeof cmds);
}
static bool show(void){
    uint8_t p,cmd[3]={0,0,16};
    for(p=0;p<8;p++){
        cmd[0]=(uint8_t)(0xb0+p);
        if(!I2C_WriteReg(0x3c,0,cmd,3)||!I2C_WriteReg(0x3c,0x40,panel[p],128))return false;
    }
    cmd[0]=0xaf;return I2C_WriteReg(0x3c,0,cmd,1);
}
static void pins(void){
    ANSELBbits.ANSELB4=0; TRISBbits.TRISB4=1; WPUBbits.WPUB4=1;
    ANSELAbits.ANSELA1=0; TRISAbits.TRISA1=1; WPUAbits.WPUA1=1;
    ANSELCbits.ANSELC1=0; TRISCbits.TRISC1=1; WPUCbits.WPUC1=1;
    ANSELCbits.ANSELC0=0; TRISCbits.TRISC0=1; WPUCbits.WPUC0=1;
}
void main(void){
    uint8_t last,now,ready,keys;
    bool lit;
    LATAbits.LATA3=0;TRISAbits.TRISA3=0;ANSELAbits.ANSELA3=0;
    LATAbits.LATA4=0;TRISAbits.TRISA4=0;ANSELAbits.ANSELA4=0;
    LATCbits.LATC2=0;TRISCbits.TRISC2=0;ANSELCbits.ANSELC2=0;
    LATBbits.LATB5=0;TRISBbits.TRISB5=0;ANSELBbits.ANSELB5=0;
    ready=0; pins();
    delay_ms(120);I2C_Init();
    if(!I2C_Probe(0x3c)){I2C_SetClock(I2C_BUS_SAFE_HZ);I2C_BusRecover();}
    lit=screen_init();
    reset_trace(); buttons_ms(0);
    draw(); if(lit)lit=show();
    /* Fosc/4 = 16 MHz, prescale 4, period 200, postscale 1. */
    T0CON0=0;T0CON1=0x42;TMR0H=199;TMR0L=0;PIR0bits.TMR0IF=0;
    PIE0bits.TMR0IE=1;T0CON0=0x80;INTCONbits.PEIE=1;INTCONbits.GIE=1;
    delay_ms(50);
    now=ms;
    if(now<45 || now>75){
        INTCONbits.GIE=0;
        phase=FAULT; draw(); if(lit)show();
        for(;;){__delay_ms(10);}
    }
    last=now;
    for(;;){
        if(!lit){
            delay_ms(400);I2C_SetClock(I2C_BUS_SAFE_HZ);I2C_BusRecover();
            lit=screen_init() && show();
            if(!lit)continue;
        }
        now=ms;
        if(now==last)continue;
        last=now;
        if(phase!=FROZEN)continue;
        if(!ready){
            analyze(); draw(); lit=show(); ready=1; last=ms;
            continue;
        }
        keys=(uint8_t)((!PORTAbits.RA1?1:0)|(!PORTCbits.RC1?2:0)|(!PORTCbits.RC0?4:0));
        if(buttons_ms(keys)){
            if(phase==FROZEN)analyze();
            else ready=0;
            draw(); lit=show(); last=ms;
        }
    }
}
