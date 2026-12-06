#include "rfb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t pixels[640*480];
static void key(void *ctx,uint32_t k,int down)
{ (void)ctx; if(down && k==97)pixels[10*640+79]=0xffffff; printf("KEY %u %d\n",(unsigned)k,down);fflush(stdout); }
static void pointer(void *ctx,uint16_t x,uint16_t y,uint8_t b)
{ (void)ctx;printf("POINTER %u %u %u\n",x,y,b);fflush(stdout); }
int main(int argc,char **argv)
{
    rfb_display d={640,480,"RFB demo"};
    int persistent=argc>1&&!strcmp(argv[1],"--persistent");
    int pattern=persistent||(argc>1&&!strcmp(argv[1],"--pattern"));
    rfb_input input={key,pointer,NULL};
    unsigned port=pattern&&argc>2?(unsigned)strtoul(argv[2],NULL,10):0;
    rfb_server *s;
    int ok;
    unsigned x,y;
    if(port>65535)return 2;
    s=rfb_server_open("127.0.0.1",(uint16_t)port,&d);
    if (!s) return 2;
    printf("%u\n",(unsigned)rfb_server_port(s)); fflush(stdout);
    rfb_server_set_input(s,&input);
    do {
    ok=rfb_server_accept(s);
    if(ok&&pattern){
        for(y=0;y<480;y++)for(x=0;x<640;x++){
            static const uint32_t bars[]={0xff0000,0x00ff00,0x0000ff,0xffffff,0xffff00,0x00ffff,0xff00ff,0};
            pixels[y*640+x]=bars[x/80];
        }
        for(;;){int ready=rfb_server_wait(s,250);if(ready<0||(ready&& !rfb_server_step(s,pixels,640))||!rfb_server_refresh(s,pixels,640))break;}
        rfb_server_disconnect(s);
    }
    } while(persistent);
    rfb_server_close(s);
    return ok ? 0 : 1;
}
