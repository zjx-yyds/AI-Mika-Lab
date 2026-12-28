#include <xc.h>
#include "delay.h"
#include "i2c_hw.h"
#include "beat.h"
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

static volatile uint16_t tick;
void delay_ms(unsigned int n){while(n--){__delay_ms(1);}}
void __interrupt() timer_irq(void){
    if(PIR0bits.TMR0IF){PIR0bits.TMR0IF=0;tick++;}
}
static bool screen_init(void){
    static const uint8_t cmds[]={0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
        0x20,2,0xa1,0xc8,0xda,0x12,0x81,0x91,0xd9,0xf1,0xdb,0x40,0xa4,0xa6};
    ANSELCbits.ANSELC5=0;LATCbits.LATC5=0;TRISCbits.TRISC5=0;
    delay_ms(100);LATCbits.LATC5=1;delay_ms(100);
    return I2C_WriteReg(0x3c,0,cmds,sizeof cmds);
}
static bool show(void){
    uint8_t p,cmd[3]={0,0,16};
    draw();
    for(p=0;p<8;p++){
        cmd[0]=(uint8_t)(0xb0+p);
        if(!I2C_WriteReg(0x3c,0,cmd,3)||!I2C_WriteReg(0x3c,0x40,panel[p],128))return false;
    }
    cmd[0]=0xaf;return I2C_WriteReg(0x3c,0,cmd,1);
}

static uint16_t stamp(void){
    uint16_t n;
    INTCONbits.GIE=0;n=tick;INTCONbits.GIE=1;
    return n;
}
static bool clock_ok(void){
    /* Match TMR0H every 250 counts. Check against 100 ms of CPU cycles
       before accepting a divider. Do not score rounds on a bad timebase. */
    static const uint8_t settings[]={0x46,0x68,0x48};
    uint8_t i;
    uint16_t n;
    for(i=0;i<sizeof settings;i++){
        INTCONbits.GIE=0;
        T0CON0=0;T0CON1=settings[i];TMR0H=249;TMR0L=0;
        tick=0;PIR0bits.TMR0IF=0;PIE0bits.TMR0IE=1;
        INTCONbits.PEIE=1;T0CON0=0x80;INTCONbits.GIE=1;
        __delay_ms(100);
        n=stamp();
        if(n>=98 && n<=104)return true;
    }
    T0CON0=0;PIE0bits.TMR0IE=0;
    return false;
}
static uint8_t buttons(void){
    uint8_t b=0;
    if(!PORTBbits.RB4)b|=TAP;
    if(!PORTAbits.RA1)b|=BACK;
    if(!PORTCbits.RC1)b|=LESS;
    if(!PORTCbits.RC0)b|=MORE;
    return b;
}
static bool pulse(uint8_t index){
    uint8_t x=(uint8_t)(4+32*(index-1));
    uint8_t cmd[3]={0xb3,4,(uint8_t)(0x10+(x>>4))};
    draw_cues();
    return I2C_WriteReg(0x3c,0,cmd,3) && I2C_WriteReg(0x3c,0x40,&panel[3][x],24);
}
static void recover_screen(void){
    LATAbits.LATA4=0;
    game.cue=0;
    if(game.mode==PLAY)game.mode=TIMING_FAULT;
    I2C_SetClock(I2C_BUS_SAFE_HZ);
    do{
        delay_ms(200);
        I2C_BusRecover();
    }while(!screen_init() || !show());
}
void main(void){
    uint16_t now,last;
    uint8_t old,prev,speed,cursor;
    LATAbits.LATA3=0;TRISAbits.TRISA3=0;
    ANSELAbits.ANSELA3=0;
    LATAbits.LATA4=0;TRISAbits.TRISA4=0;ANSELAbits.ANSELA4=0;
    LATCbits.LATC2=0;TRISCbits.TRISC2=0;ANSELCbits.ANSELC2=0;
    LATBbits.LATB5=0;TRISBbits.TRISB5=0;ANSELBbits.ANSELB5=0;
    ANSELAbits.ANSELA1=0;TRISAbits.TRISA1=1;WPUAbits.WPUA1=1;
    ANSELBbits.ANSELB4=0;TRISBbits.TRISB4=1;WPUBbits.WPUB4=1;
    ANSELCbits.ANSELC1=0;TRISCbits.TRISC1=1;WPUCbits.WPUC1=1;
    ANSELCbits.ANSELC0=0;TRISCbits.TRISC0=1;WPUCbits.WPUC0=1;
    delay_ms(120);I2C_Init();
    setup_game(buttons());
    if(!clock_ok())game.mode=CLOCK_FAULT;
    if(!screen_init() || !show())recover_screen();
    if(game.mode==CLOCK_FAULT)for(;;){__delay_ms(10);}
    last=stamp();
    for(;;){
        now=stamp();
        if(now==last)continue;
        old=game.mode;prev=game.cue;speed=game.speed;cursor=game.cursor;
        if(old==PLAY && (uint16_t)(now-last)>6u){
            game.mode=TIMING_FAULT;game.cue=0;
        }else step(now,buttons());
        last=now;
        LATAbits.LATA4=(game.cue!=0);
        if(old!=game.mode || speed!=game.speed || cursor!=game.cursor){
            if(!show())recover_screen();
            last=stamp();
            if(game.mode==PLAY)game.start=last;
        }else if(prev!=game.cue && !pulse(prev?prev:game.cue)){
            recover_screen();last=stamp();
        }
    }
}
