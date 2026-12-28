#include <xc.h>
#include "delay.h"
#include "i2c_hw.h"
#include "keys_self.h"
#include "qmi8658b.h"
#include "level.h"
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
static volatile uint8_t tick;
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
static bool imu_init(void){
    uint8_t reg=QMI8658B_REG_CTRL2,cfg;
    return QMI8658B_Init()==QMI8658B_WHO_AM_I_VAL &&
        I2C_WriteRead(QMI8658B_Address(),&reg,1,&cfg,1) && cfg==0x35;
}
void main(void){
    uint8_t last,online,lit,retry,soft,sub;
    int16_t x,y,z;
    key_id_t k;
    LATAbits.LATA3=0;TRISAbits.TRISA3=0;
    ANSELAbits.ANSELA3=0;
    LATAbits.LATA4=0;TRISAbits.TRISA4=0;ANSELAbits.ANSELA4=0;
    LATCbits.LATC2=0;TRISCbits.TRISC2=0;ANSELCbits.ANSELC2=0;
    LATBbits.LATB5=0;TRISBbits.TRISB5=0;ANSELBbits.ANSELB5=0;
    delay_ms(120);I2C_Init();
    if(!I2C_Probe(0x3c)){I2C_SetClock(I2C_BUS_SAFE_HZ);I2C_BusRecover();}
    lit=screen_init();online=imu_init();
    Keys_Self_Init();Keys_Self_SetDebounce(3);
    T0CON0=0;T0CON1=0x46;TMR0H=249;TMR0L=0;PIR0bits.TMR0IF=0;
    PIE0bits.TMR0IE=1;T0CON0=0x89;INTCONbits.PEIE=1;INTCONbits.GIE=1;
    delay_ms(120);soft=(tick<9||tick>16);
    if(soft){T0CON0=0;PIE0bits.TMR0IE=0;}
    last=tick;retry=sub=0;x=y=z=0;
    for(;;){
        if(soft){__delay_ms(1);if(++sub==10){Keys_Self_Scan();tick++;sub=0;}}
        if(Keys_GetEvent(&k)){
            if(k==KEY_PREV)action(MARK);
            if(k==KEY_NEXT)action(CANCEL);
            if(k==KEY_LEFT)action(BANK_A);
            if(k==KEY_RIGHT)action(BANK_B);
        }
        if((uint8_t)(tick-last)<10)continue;
        last=tick;
        if(++retry>=20){
            retry=0;
            if(!online||!lit)I2C_BusRecover();
            if(!online)online=imu_init();
            if(!lit)lit=screen_init();
            last=tick;
        }
        if(online)online=QMI8658B_ReadAccel(&x,&y,&z);
        if(ui.armed && (Keys_Pressed()&KEY_BIT(KEY_PREV)))action(MARK);
        sample(online,x,y,z);
        LATAbits.LATA4=(ui.state==LOCK);
        if(lit)lit=show();
    }
}
