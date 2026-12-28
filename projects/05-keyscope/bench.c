#include "scope.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

static void ticks(unsigned n,uint8_t bit){while(n--)sample_tick(bit);}
static void key(unsigned n,uint8_t code){while(n--)buttons_ms(code);}
int main(void){
    unsigned i,k;
    uint8_t data[NS];
#ifdef _WIN32
    _setmode(_fileno(stdin),_O_BINARY);
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    reset_trace(); buttons_ms(0); draw(); fwrite(panel,1,sizeof panel,stdout);
    while(fread(data,1,NS,stdin)==NS){
        assert(phase==RELEASE && !view);
        ticks(500,1); ticks(399,0); ticks(1,1); ticks(399,0);
        assert(phase==RELEASE);
        sample_tick(0);assert(phase==ARMED);ticks(100,0);
        assert(phase==ARMED && data[0]==1);
        for(i=0;i<NS;i++){
            sample_tick(data[i]);
            assert(phase==(i==NS-1?FROZEN:RECORD));
        }
        ticks(500,1); ticks(400,0); assert(phase==FROZEN);
        key(1100,1);assert(phase==FROZEN);key(20,0);
        key(14,1);key(15,0);assert(!view);
        key(16,2);key(16,0);assert(view==2);
        key(16,4);key(16,0);assert(view==0);
        for(k=0;k<3;k++){
            assert(view==k);
            analyze();draw();
            fwrite(&result,1,sizeof result,stdout);
            fwrite(panel,1,sizeof panel,stdout);
            key(40,1);key(20,0);
        }
        key(1013,1);assert(phase==FROZEN);
        key(1,1);assert(phase==RELEASE);
    }
    return ferror(stdin) || ferror(stdout);
}
