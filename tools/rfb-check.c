#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
typedef SOCKET sock_t;
#define CLOSE closesocket
#define BAD INVALID_SOCKET
#else
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <unistd.h>
typedef int sock_t;
#define CLOSE close
#define BAD (-1)
#endif
static int io(sock_t s,void *p,int n,int wr){
    char *b=p;
    while(n){int k=wr?send(s,b,n,0):recv(s,b,n,0);if(k<=0)return 0;b+=k;n-=k;}return 1;
}
static unsigned u16(unsigned char *b){return ((unsigned)b[0]<<8)|b[1];}
int main(int argc,char **argv){
    sock_t s=BAD;struct sockaddr_in a;unsigned char b[24],req[10]={3,0,0,0,0,0,0,1,0,1};
    unsigned long port=5901;unsigned n,w,h;int rc=1;char *end;
#ifdef _WIN32
    WSADATA wd;DWORD timeout=5000;
    if(WSAStartup(MAKEWORD(2,2),&wd))return 2;
#else
    struct timeval timeout={5,0};
#endif
    if(argc>1){port=strtoul(argv[1],&end,10);if(*end||!port||port>65535)goto done;}
    s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(s==BAD)goto done;
    memset(&a,0,sizeof(a));a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=htons((unsigned short)port);
    if(connect(s,(struct sockaddr *)&a,sizeof(a)))goto done;
    if(setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,(const char *)&timeout,sizeof(timeout))||setsockopt(s,SOL_SOCKET,SO_SNDTIMEO,(const char *)&timeout,sizeof(timeout)))goto done;
    if(!io(s,b,12,0)||memcmp(b,"RFB 003.008\n",12)||!io(s,b,12,1))goto done;
    puts("PASS RFB 3.8");
    if(!io(s,b,2,0)||b[0]!=1||b[1]!=1||!io(s,b+1,1,1)||!io(s,b,4,0)||memcmp(b,"\0\0\0\0",4))goto done;
    puts("PASS security None");
    b[0]=1;if(!io(s,b,1,1)||!io(s,b,24,0))goto done;
    w=u16(b);h=u16(b+2);if(!w||!h||b[4]!=32||b[5]!=24||b[6]!=0||b[7]!=1)goto done;
    n=((unsigned)b[20]<<24)|((unsigned)b[21]<<16)|((unsigned)b[22]<<8)|b[23];
    if(n>255)goto done;
    {char name[256];if(!io(s,name,n,0))goto done;name[n]=0;printf("PASS ServerInit %u x %u: %s\n",w,h,name);}
    if(!io(s,req,10,1)||!io(s,b,16,0)||b[0]!=0||u16(b+2)!=1||u16(b+4)||u16(b+6)||u16(b+8)!=1||u16(b+10)!=1||memcmp(b+12,"\0\0\0\0",4)||!io(s,b,4,0))goto done;
    printf("PASS raw pixel %02x %02x %02x %02x\n",b[0],b[1],b[2],b[3]);rc=0;
done:
    if(s!=BAD)CLOSE(s);
#ifdef _WIN32
    WSACleanup();
#endif
    if(rc)fputs("FAIL RFB diagnostic\n",stderr);
    return rc;
}
