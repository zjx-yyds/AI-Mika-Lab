#include "scope.h"
#include <string.h>

uint8_t panel[8][128];
static const uint8_t glyph[][5]={
    {62,65,65,65,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
    {24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,48},{1,113,9,5,3},
    {54,73,73,73,54},{6,73,73,73,62},
    {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
    {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
    {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
    {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
    {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67},
    {8,8,62,8,8},{0,0,96,0,0},{8,8,8,8,8},{64,48,8,6,1}
};
static void dot(uint8_t x,uint8_t y){
    if(x<128 && y<64) panel[y>>3][x]|=(uint8_t)(1u<<(y&7u));
}
static uint8_t letter(uint8_t x,uint8_t y,char c){
    uint8_t a,i,j;
    if(c>='0' && c<='9') a=(uint8_t)(c-'0');
    else if(c>='A' && c<='Z') a=(uint8_t)(10+c-'A');
    else if(c=='+') a=36;
    else if(c=='.') a=37;
    else if(c=='-') a=38;
    else if(c=='/') a=39;
    else return x+6;
    for(i=0;i<5;i++){
        uint8_t bits=glyph[a][i];
        for(j=0;j<7;j++,bits>>=1) if(bits&1u) dot(x+i,y+j);
    }
    return x+6;
}
static uint8_t text(uint8_t x,uint8_t y,const char *s){
    while(*s) x=letter(x,y,*s++);
    return x;
}
static uint8_t num(uint8_t x,uint8_t y,uint16_t n){
    char buf[5]; uint8_t len=0;
    do{buf[len++]=(char)('0'+n%10u);n/=10u;}while(n);
    while(len) x=letter(x,y,buf[--len]);
    return x;
}
static void rule(uint8_t y){
    uint8_t x;
    for(x=0;x<128;x++) dot(x,y);
}
void draw(void){
    uint8_t i,x,y,t;
    uint16_t n;
    memset(panel,0,sizeof panel);
    if(phase==FAULT){text(28,28,"TIMER ERROR");return;}
    if(phase!=FROZEN){
        text(1,0,"KEYSCOPE"); text(86,0,"20 KS/S");
        rule(10);
        text(13,19,"PRESS AN2 TO RUN");
        for(i=0;i<108;i++){
            if(i==28||i==34||i==42||i==86){
                for(y=33;y<=43;y++) dot(10+i,y);
            }else dot(10+i,(i>=28 && i<34)||(i>=42 && i<86)?43:33);
        }
        rule(51); text(13,55,"200 MS / TRIGGER");
        return;
    }
    text(0,0,"HOLD");
    if(view==0)text(33,0,"200MS");
    else if(view==1)text(33,0,"20MS");
    else text(33,0,"4MS");
    text(79,0,"N/200MS");
    rule(9);
    for(i=0;i<4;i++){
        uint8_t prev=0;
        y=12+10*i;
        if(i==0)text(0,y,"RAW");
        if(i==1)text(0,y," 1M");
        if(i==2)text(0,y," 5M");
        if(i==3)text(0,y,"20M");
        for(x=0;x<WIDTH;x++){
            uint8_t v=result.wave[i][x];
            if(v==3 || (prev && !(v&prev))){
                for(t=0;t<=6;t++)dot(21+x,y+t);
            }else dot(21+x,v==2?y+6:y);
            prev=v;
        }
        n=result.count[i];
        num(n>=1000?104:n>=100?110:n>=10?116:122,y,n);
    }
    rule(51);
    x=num(6,55,result.extra_edges);
    letter(0,55,'E');
    n=result.span;
    if(n==0xffffu)text(x+6,55,"OPEN");
    else{
        x=num(x+6,55,n/20u);
        x=letter(x,55,'.');
        t=(uint8_t)((n%20u)*5u);
        x=letter(x,55,(char)('0'+t/10));
        x=letter(x,55,(char)('0'+t%10));
        text(x,55,"MS");
    }
    letter(96,55,'+');
    num(102,55,result.count[0]-result.count[2]);
}
