#include <stdint.h>
#include "console.hpp"
static volatile uint16_t* const VGA = (volatile uint16_t*)0xB8000;
static unsigned x=0, y=0;
static const uint8_t ATTR=0x0F;
static void scroll(){
    for(unsigned row=1;row<25;row++) for(unsigned col=0;col<80;col++) VGA[(row-1)*80+col]=VGA[row*80+col];
    for(unsigned col=0;col<80;col++) VGA[24*80+col]=(uint16_t)ATTR<<8|' ';
    y=24;
}
void console_clear(){ for(unsigned i=0;i<80*25;i++) VGA[i]=((uint16_t)ATTR<<8)|' '; x=0;y=0; }
void console_put(char c){
    if(c=='\r'){x=0;return;} if(c=='\n'){x=0;if(++y>=25)scroll();return;}
    if(c=='\b'){if(x){--x;VGA[y*80+x]=((uint16_t)ATTR<<8)|' ';}return;}
    VGA[y*80+x]=((uint16_t)ATTR<<8)|(uint8_t)c;
    if(++x>=80){x=0;if(++y>=25)scroll();}
}
void console_write(const char*s){while(*s)console_put(*s++);}
