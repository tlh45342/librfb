# librfb

A lightweight native C implementation of the Remote Framebuffer (RFB) protocol for virtual machine consoles and embedded display servers.

**Version:** 0.0.1 | **Author:** Thomas Hamilton | **License:** MIT

## Overview

librfb provides a reusable VNC server library independent of any guest operating system, CPU architecture or emulator. The caller supplies a framebuffer and receives keyboard and pointer events through callbacks.

```text
Emulator / application
    | framebuffer + input callbacks
  librfb
    | TCP / RFB 3.8
  VNC viewer
```

## Features

- RFB 3.8 negotiation, security type None, IPv4 loopback only.
- Raw framebuffer rectangles; 8-, 16- and 32-bit true-color pixel formats, both byte orders.
- Incremental updates using a per-client pixel snapshot and dirty bounding rectangle.
- Keyboard and pointer callbacks.
- Sequential client reconnects and idle-session persistence.
- Independent C diagnostic client, demonstration server and Python regression tests.

## Build and test

Requires GCC, GNU Make and Python 3. Native Windows (MinGW) is tested. POSIX socket code is present but Linux builds have not yet been verified.

```sh
make
make test
make install
```

Installation targets the native host prefix `~/.local` (override with the environment variable `RFB_PREFIX`). It refuses to overwrite differing existing files. No guest SDK is required.

| Output | Description |
| --- | --- |
| lib/librfb.a | Static native library |
| include/rfb.h | Public API |
| bin/rfb-demo.exe | Demonstration server |
| bin/rfb-check.exe | Independent diagnostic client |

On POSIX systems the executable names omit the .exe suffix.

## Quick start

On Windows, start the demonstration server:

```bat
bin\rfb-demo.exe --persistent 5901
```

Connect a VNC viewer to `127.0.0.1::5901` (TightVNC notation). The demo displays eight color bars, logs keyboard and pointer events, and changes one pixel when lowercase a is pressed.

Alternatively, run the diagnostic client in another terminal:

```bat
bin\rfb-check.exe 5901
```

Expected diagnostic output:

```text
PASS RFB 3.8
PASS security None
PASS ServerInit 640 x 480: RFB demo
PASS raw pixel 00 00 ff 00
```

The diagnostic occupies the single client slot while connected.

## Integration

Include `rfb.h` and link against `librfb.a` (also `-lws2_32` on Windows). The caller owns the framebuffer, represented by native uint32_t pixels in 0x00RRGGBB format, with stride measured in pixels.

| API | Purpose |
| --- | --- |
| rfb_server_open | Create listener |
| rfb_server_port | Query listening port |
| rfb_server_accept | Accept and negotiate a session |
| rfb_server_set_input | Register input callbacks |
| rfb_server_wait | Wait for client data |
| rfb_server_step | Process one client message |
| rfb_server_refresh | Check pending update against current pixels |
| rfb_server_disconnect | Disconnect client, retain listener |
| rfb_server_close | Release resources |

See [API documentation](docs/API.md) for ownership, threading and blocking behavior.

## Project layout

```text
include/   Public headers
src/       RFB server implementation
tools/     Demo, diagnostic and installer
tests/     Automated protocol regression tests
docs/      API documentation
```

## Status and roadmap

The Windows clean build, automated protocol tests and native installation have passed. Graphical interoperability with TightVNC/noVNC and Linux builds remain unverified.

Current limitations include one client and one outstanding update request, raw encoding only, blocking negotiation and partial-message reads, no clipboard or authentication, and no automatic held-key release on disconnect. Remote network exposure is deliberately disabled.

Future work includes emulator integration (T32, ARM7 and other architectures), nonblocking session handling, authenticated remote access, and more efficient rectangle encoding.

## License

Released under the [MIT License](LICENSE). Copyright (c) 2026 Thomas Hamilton.
