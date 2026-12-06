#ifndef RFB_H
#define RFB_H
#include <stdint.h>
#include <stddef.h>
typedef struct rfb_server rfb_server;
typedef struct {
    uint16_t width, height;
    const char *name;
} rfb_display;
rfb_server *rfb_server_open(const char *bind_address, uint16_t port,
                            const rfb_display *display);
typedef struct {
    void (*key)(void *context, uint32_t keysym, int down);
    void (*pointer)(void *context, uint16_t x, uint16_t y, uint8_t buttons);
    void *context;
} rfb_input;
void rfb_server_set_input(rfb_server *server, const rfb_input *input);
/* Wait for input up to timeout_ms: 1 ready, 0 idle, -1 error. */
int rfb_server_wait(rfb_server *server, unsigned timeout_ms);
uint16_t rfb_server_port(const rfb_server *server);
/* Blocking accept and RFB 3.8 negotiation. Returns 1 on success. */
int rfb_server_accept(rfb_server *server);
/* Process one client message; pixels are native uint32_t 0x00RRGGBB, stride in pixels. */
/* Recheck a pending incremental request after framebuffer changes. */
int rfb_server_refresh(rfb_server *server,const uint32_t *pixels,size_t stride);
int rfb_server_step(rfb_server *server,const uint32_t *pixels,size_t stride);
void rfb_server_disconnect(rfb_server *server);
void rfb_server_close(rfb_server *server);
#endif
