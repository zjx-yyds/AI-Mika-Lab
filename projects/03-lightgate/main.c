#include <xc.h>
#include "delay.h"
#include "i2c_hw.h"
#include "keys_self.h"
#include "rpr0521rs.h"
#include "gate.h"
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
static volatile uint32_t tick;
void delay_ms(unsigned int n){while(n--){__delay_ms(1);}}
void __interrupt() timer_irq(void){
    if(PIR0bits.TMR0IF){PIR0bits.TMR0IF=0;Keys_Self_Scan();tick++;}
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

static uint32_t stamp(void){
    uint32_t n;
    INTCONbits.GIE=0;n=tick;INTCONbits.GIE=1;
    return n;
}
static bool optical_init(void){
    uint8_t mode;
    return RPR0521RS_Init()==RPR0521RS_MANUFACT_ID &&
        RPR0521RS_ReadReg(RPR0521RS_REG_MODE,&mode) &&
        mode==(RPR0521RS_MODE_ALS_EN|RPR0521RS_MODE_PS_EN|RPR0521RS_TIME_ALS400_PS100);
}
void main(void){
    uint32_t last,retry,now;
    uint16_t ps;
    bool lit,online;
    key_id_t k;
    LATAbits.LATA3=0;TRISAbits.TRISA3=0;
    ANSELAbits.ANSELA3=0;
    LATAbits.LATA4=0;TRISAbits.TRISA4=0;ANSELAbits.ANSELA4=0;
    LATCbits.LATC2=0;TRISCbits.TRISC2=0;ANSELCbits.ANSELC2=0;
    LATBbits.LATB5=0;TRISBbits.TRISB5=0;ANSELBbits.ANSELB5=0;
    delay_ms(120);I2C_Init();
    if(!I2C_Probe(0x3c)){I2C_SetClock(I2C_BUS_SAFE_HZ);I2C_BusRecover();}
    lit=screen_init();online=optical_init();
    Keys_Self_Init();Keys_Self_SetDebounce(3);
    T0CON0=0;T0CON1=0x46;TMR0H=249;TMR0L=0;PIR0bits.TMR0IF=0;
    PIE0bits.TMR0IE=1;T0CON0=0x89;INTCONbits.PEIE=1;INTCONbits.GIE=1;

    reset_gate();
    delay_ms(120);now=stamp();
    if(now<9 || now>16){
        ui.phase=CLOCK_ERROR;
        if(lit)show();
        for(;;){__delay_ms(10);}
    }
    last=retry=now;ps=0;
    for(;;){
        if(Keys_GetEvent(&k)){
            if(k==KEY_PREV)action(STOP_RUN);
            if(k==KEY_NEXT)action(NEW_RUN);
            if(k==KEY_LEFT)action(OLDER);
            if(k==KEY_RIGHT)action(NEWER);
        }
        now=stamp();
        if(now-last<10u)continue;
        last=now;
        if(now-retry>=200u){
            if(!online||!lit)I2C_BusRecover();
            if(!online)online=optical_init();
            if(!lit)lit=screen_init();
            retry=stamp();
        }
        if(online)online=RPR0521RS_ReadPS(&ps);
        now=stamp();
        if(now-last>=30u)last=now;
        sample(online,ps,now);
        LATAbits.LATA4=ui.led;
        if(lit)lit=show();
    }
}
