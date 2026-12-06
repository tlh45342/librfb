# librfb native API 0.0.1

The caller owns a stable uint32_t framebuffer containing 0x00RRGGBB values. Stride is in pixels. The library owns sockets and the per-client snapshot. All calls must be serialized on one owner thread; callbacks must not reenter the library. Callback context must outlive registration.

- open: IPv4 loopback only, port 0 selects an ephemeral port. Returns NULL on failure.
- accept: blocking single-client RFB 3.8 negotiation, returns 1 on success.
- wait: 1 readable, 0 idle, -1 error. Readability includes EOF.
- step: processes one client message; 0 on failure, normally disconnects on transport/protocol errors.
- refresh: rechecks a pending update; 1 on success or no update needed, 0 on error.
- disconnect: closes client, retains listener. Reaccept resets pixel format and validity.
- close: frees all resources.

Call wait with a short timeout, step when readable, and refresh after guest execution. Accept is still blocking; partial messages may block for socket timeout. One outstanding update request, one bounding rectangle, no clipboard, no authentication, no held-key cleanup. Native Windows tested; Linux and graphical clients not yet verified.

Windows link: gcc app.c -I<host-prefix>/include -L<host-prefix>/lib -lrfb -lws2_32
