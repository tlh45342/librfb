#include "rfb.h"
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sock_t;
#define BAD INVALID_SOCKET
#define shut_socket closesocket
#else
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>
typedef int sock_t;
#define BAD (-1)
#define shut_socket close
#endif
struct rfb_server {
    sock_t listener, client;
    uint16_t port, width, height;
    char name[256];
    unsigned bytes,big,max[3],shift[3];
    rfb_input input;
    uint32_t *sent;
    unsigned char *valid;
    unsigned char request[9];
    int pending;
};
static int transfer(sock_t s, void *buf, int n, int writing)
{
    char *p = buf;
    while (n > 0) {
#ifdef MSG_NOSIGNAL
        int k = writing ? send(s,p,n,MSG_NOSIGNAL) : recv(s,p,n,0);
#else
        int k = writing ? send(s,p,n,0) : recv(s,p,n,0);
#endif
        if (k <= 0) return 0;
        p += k; n -= k;
    }
    return 1;
}
static int put(sock_t s, const void *p, int n)
{
    return transfer(s,(void *)p,n,1);
}
static void be16(unsigned char *p, uint16_t v)
{
    p[0]=(unsigned char)(v>>8); p[1]=(unsigned char)v;
}
static void be32(unsigned char *p, uint32_t v)
{
    p[0]=(unsigned char)(v>>24); p[1]=(unsigned char)(v>>16);
    p[2]=(unsigned char)(v>>8); p[3]=(unsigned char)v;
}
rfb_server *rfb_server_open(const char *address, uint16_t port,
                            const rfb_display *d)
{
    struct sockaddr_in a;
    rfb_server *s;
#ifdef _WIN32
    WSADATA w;
#endif
    /* No authentication: deliberately restrict this release to loopback. */
    if (!address || strcmp(address,"127.0.0.1") || !d ||
        !d->width || !d->height || !d->name || strlen(d->name)>255) return NULL;
#ifdef _WIN32
    if (WSAStartup(MAKEWORD(2,2),&w)) return NULL;
#endif
    s=calloc(1,sizeof(*s));
    if (!s) {
#ifdef _WIN32
        WSACleanup();
#endif
        return NULL;
    }
    s->listener=BAD; s->client=BAD;
    if ((size_t)d->width*d->height > SIZE_MAX/sizeof(uint32_t)) {rfb_server_close(s);return NULL;}
    s->sent=malloc((size_t)d->width*d->height*sizeof(uint32_t));
    s->valid=calloc((size_t)d->width*d->height,1);
    if(!s->sent||!s->valid){rfb_server_close(s);return NULL;}
    s->width=d->width; s->height=d->height; strcpy(s->name,d->name);
    s->listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    memset(&a,0,sizeof(a)); a.sin_family=AF_INET;
    a.sin_addr.s_addr=htonl(INADDR_LOOPBACK); a.sin_port=htons(port);
#ifdef _WIN32
    int len=sizeof(a);
#else
    socklen_t len=sizeof(a);
#endif
    if (s->listener==BAD || bind(s->listener,(struct sockaddr *)&a,sizeof(a)) ||
        listen(s->listener,1) || getsockname(s->listener,(struct sockaddr *)&a,&len)) {
        rfb_server_close(s); return NULL;
    }
    s->port=ntohs(a.sin_port); return s;
}
uint16_t rfb_server_port(const rfb_server *s) { return s ? s->port : 0; }
void rfb_server_disconnect(rfb_server *s)
{
    if (s && s->client!=BAD) { shut_socket(s->client); s->client=BAD; }
}
int rfb_server_accept(rfb_server *s)
{
    static const char version[]="RFB 003.008\n";
    unsigned char b[24]={0}, security[]={1,1}, ok[]={0,0,0,0};
    uint32_t n;
    if (!s || s->client!=BAD) return 0;
    s->client=accept(s->listener,NULL,NULL);
    if (s->client==BAD) return 0;
#ifdef _WIN32
    DWORD timeout=5000;
#else
    struct timeval timeout={5,0};
#endif
    if (setsockopt(s->client,SOL_SOCKET,SO_RCVTIMEO,(const char *)&timeout,sizeof(timeout)) ||
        setsockopt(s->client,SOL_SOCKET,SO_SNDTIMEO,(const char *)&timeout,sizeof(timeout))) goto fail;
    if (!put(s->client,version,12) || !transfer(s->client,b,12,0) ||
        memcmp(b,version,12) || !put(s->client,security,2) ||
        !transfer(s->client,b,1,0) || b[0]!=1 ||
        !put(s->client,ok,4) || !transfer(s->client,b,1,0)) goto fail;
    memset(b,0,sizeof(b)); be16(b,s->width); be16(b+2,s->height);
    b[4]=32; b[5]=24; b[6]=0; b[7]=1;
    be16(b+8,255); be16(b+10,255); be16(b+12,255);
    b[14]=16; b[15]=8; b[16]=0;
    n=(uint32_t)strlen(s->name); be32(b+20,n);
    if (!put(s->client,b,24) || !put(s->client,s->name,(int)n)) goto fail;
    memset(s->valid,0,(size_t)s->width*s->height);s->pending=0;
    s->bytes=4;s->big=0;
    s->max[0]=s->max[1]=s->max[2]=255;
    s->shift[0]=16;s->shift[1]=8;s->shift[2]=0;
    return 1;
fail:
    rfb_server_disconnect(s); return 0;
}
void rfb_server_close(rfb_server *s)
{
    if (!s) return;
    rfb_server_disconnect(s);
    if (s->listener!=BAD) shut_socket(s->listener);
    free(s->sent);free(s->valid);free(s);
#ifdef _WIN32
    WSACleanup();
#endif
}

static unsigned get16(const unsigned char *p) { return ((unsigned)p[0]<<8)|p[1]; }
static int format_set(rfb_server *s,const unsigned char *p)
{
    unsigned bits=p[0], depth=p[1], used=0, i;
    unsigned max[3], shift[3];
    if ((bits!=8 && bits!=16 && bits!=32)||!depth||depth>bits||p[2]>1||p[3]!=1) return 0;
    for(i=0;i<3;i++) {
        unsigned m=get16(p+4+2*i), sh=p[10+i], mask;
        if (!m || (m&(m+1)) || sh>=bits || m>(UINT32_MAX>>sh)) return 0;
        mask=m<<sh;
        if ((bits<32 && (mask>>bits)) || (used&mask)) return 0;
        used|=mask; max[i]=m; shift[i]=sh;
    }
    { unsigned n=0; while(used){n+=used&1;used>>=1;} if(n>depth)return 0; }
    memset(s->valid,0,(size_t)s->width*s->height);
    s->bytes=bits/8; s->big=p[2];
    for(i=0;i<3;i++){s->max[i]=max[i];s->shift[i]=shift[i];}
    return 1;
}
static int raw_update(rfb_server *s,const uint32_t *pixels,size_t stride,const unsigned char *b)
{
    unsigned x=get16(b+1),y=get16(b+3),w=get16(b+5),h=get16(b+7),i,j,k;
    unsigned char header[16]={0}, *row;
    if(x>=s->width||y>=s->height||!w||!h) return put(s->client,header,4);
    if(w>s->width-x)w=s->width-x;
    if(h>s->height-y)h=s->height-y;
    if(b[0]){
        unsigned left=x+w,top=y+h,right=x,bottom=y;
        for(j=y;j<y+h;j++)for(i=x;i<x+w;i++){
            size_t at=(size_t)j*s->width+i;
            if(!s->valid[at]||s->sent[at]!=(pixels[(size_t)j*stride+i]&0xffffffu)){
                if(i<left)left=i;
                if(j<top)top=j;
                if(i+1>right)right=i+1;
                if(j+1>bottom)bottom=j+1;
            }
        }
        if(right<=left||bottom<=top)return 2;
        x=left;y=top;w=right-left;h=bottom-top;
    }
    row=malloc((size_t)w*s->bytes); if(!row)return 0;
    header[3]=1;be16(header+4,x);be16(header+6,y);be16(header+8,w);be16(header+10,h);
    if(!put(s->client,header,16)){free(row);return 0;}
    for(j=0;j<h;j++){
        for(i=0;i<w;i++){
            uint32_t p=pixels[(size_t)(y+j)*stride+x+i],v=0;
            size_t at=(size_t)(y+j)*s->width+x+i;
            s->sent[at]=p&0xffffffu;s->valid[at]=1;
            for(k=0;k<3;k++)v|=((((p>>(16-8*k))&255)*s->max[k]+127)/255)<<s->shift[k];
            for(k=0;k<s->bytes;k++)row[i*s->bytes+k]=(unsigned char)(v>>(8*(s->big?s->bytes-1-k:k)));
        }
        if(!put(s->client,row,(int)(w*s->bytes))){free(row);return 0;}
    }
    free(row);return 1;
}
int rfb_server_refresh(rfb_server *s,const uint32_t *pixels,size_t stride)
{
    int result;
    if(!s||s->client==BAD||!pixels||stride<s->width||stride>SIZE_MAX/s->height)return 0;
    if(!s->pending)return 1;
    result=raw_update(s,pixels,stride,s->request);
    if(!result){rfb_server_disconnect(s);return 0;}
    if(result==1)s->pending=0;
    return 1;
}
int rfb_server_step(rfb_server *s,const uint32_t *pixels,size_t stride)
{
    unsigned char type,b[19], discard[4];
    unsigned n;
    if(!s||s->client==BAD||!pixels||stride<s->width||stride>SIZE_MAX/s->height)return 0;
    if(!transfer(s->client,&type,1,0))goto fail;
    switch(type){
    case 0:
        if(!transfer(s->client,b,19,0)||!format_set(s,b+3))goto fail;
        return 1;
    case 2:
        if(!transfer(s->client,b,3,0))goto fail;
        n=get16(b+1);
        while(n--)if(!transfer(s->client,discard,4,0))goto fail;
        return 1;
    case 3:
        if(!transfer(s->client,b,9,0)||b[0]>1)goto fail;
        memcpy(s->request,b,9);s->pending=1;
        return rfb_server_refresh(s,pixels,stride);
    case 4:
        if(!transfer(s->client,b,7,0)||b[0]>1)goto fail;
        if(s->input.key)s->input.key(s->input.context,((uint32_t)b[3]<<24)|((uint32_t)b[4]<<16)|((uint32_t)b[5]<<8)|b[6],b[0]);
        return 1;
    case 5:
        if(!transfer(s->client,b,5,0))goto fail;
        if(s->input.pointer)s->input.pointer(s->input.context,get16(b+1),get16(b+3),b[0]);
        return 1;
    default: break;
    }
fail:
    rfb_server_disconnect(s);return 0;
}

void rfb_server_set_input(rfb_server *s,const rfb_input *input)
{
    if(s){if(input)s->input=*input;else memset(&s->input,0,sizeof(s->input));}
}
int rfb_server_wait(rfb_server *s,unsigned ms)
{
    fd_set f; struct timeval tv; int n;
    if(!s||s->client==BAD)return -1;
#ifndef _WIN32
    if(s->client>=FD_SETSIZE)return -1;
#endif
    FD_ZERO(&f);FD_SET(s->client,&f);
    tv.tv_sec=ms/1000;tv.tv_usec=(ms%1000)*1000;
#ifdef _WIN32
    n=select(0,&f,NULL,NULL,&tv);
#else
    n=select(s->client+1,&f,NULL,NULL,&tv);
#endif
    return n<0?-1:n?1:0;
}
