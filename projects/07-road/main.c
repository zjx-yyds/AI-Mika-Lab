#include <xc.h>
#include "delay.h"
#include "i2c_hw.h"
#include "keys_self.h"
#include "qmi8658b.h"
#include "race.h"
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
    render();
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
    uint8_t last,lit,online,retry,pressed,held,delta,n;
    int16_t x,y,z;key_id_t k;
    LATAbits.LATA3=0;TRISAbits.TRISA3=0;
    ANSELAbits.ANSELA3=0;
    LATAbits.LATA4=0;TRISAbits.TRISA4=0;ANSELAbits.ANSELA4=0;
    LATCbits.LATC2=0;TRISCbits.TRISC2=0;ANSELCbits.ANSELC2=0;
    LATBbits.LATB5=0;TRISBbits.TRISB5=0;ANSELBbits.ANSELB5=0;
    delay_ms(120);I2C_Init();
    if(!I2C_Probe(0x3c)){I2C_SetClock(I2C_BUS_SAFE_HZ);I2C_BusRecover();}
    lit=screen_init();online=imu_init();
    Keys_Self_Init();Keys_Self_SetDebounce(2);
    T0CON0=0;T0CON1=0x46;TMR0H=249;TMR0L=0;PIR0bits.TMR0IF=0;
    PIE0bits.TMR0IE=1;T0CON0=0x89;INTCONbits.PEIE=1;INTCONbits.GIE=1;
    delay_ms(100);boot_game();
    if(tick<7 || tick>15){
        g.scene=BAD_CLOCK;if(lit)show();
        for(;;){__delay_ms(10);}
    }
    load_book();last=tick;retry=0;x=y=z=0;
    for(;;){
        delta=(uint8_t)(tick-last);
        if(delta<5)continue;
        if(!lit){
            I2C_SetClock(I2C_BUS_SAFE_HZ);I2C_BusRecover();lit=screen_init();
            if(g.scene==RUN)g.scene=PAUSE;
            while(Keys_GetEvent(&k)){}
            last=tick;continue;
        }
        if(!online && g.scene==TITLE && ++retry>=60){online=imu_init();retry=0;}
        if(online && !g.mode && !g.autopilot)online=QMI8658B_ReadAccel(&x,&y,&z);
        pressed=0;while(Keys_GetEvent(&k))pressed|=KEY_BIT(k);
        held=Keys_Pressed();
        if(delta>20){last=tick;delta=5;last-=5;}
        for(n=0;n<3 && delta>=5;n++){
            step(pressed,held,online,x,y);
            pressed=0;delta-=5;last+=5;
        }
        LATAbits.LATA4=g.led!=0;
        lit=show();
    }
}
/* 0x30 and 0x70: two distinct 64-byte pages, preserving address zero,
   Starbreak (0x80+), and Station (0x100+). */
bool nv_read(uint8_t addr,uint8_t *data){
    uint8_t a[2];
    a[0]=0;a[1]=addr;
    return (addr==48||addr==112)&&I2C_WriteRead(0x50,a,2,data,16);
}
bool nv_write(uint8_t addr,const uint8_t *data){
    uint8_t i,b[18];
    if(addr!=48 && addr!=112)return false;
    b[0]=0;b[1]=addr;
    for(i=0;i<16;i++)b[i+2]=data[i];
    if(!I2C_Write(0x50,b,18))return false;
    delay_ms(10);return true;
}
