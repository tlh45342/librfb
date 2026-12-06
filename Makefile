CC = gcc
AR ?= ar
CFLAGS ?= -O2 -Wall -Wextra -std=c11
ifeq ($(OS),Windows_NT)
EXE := .exe
NETLIB := -lws2_32
endif
.PHONY: all test install clean
all: lib/librfb.a bin/rfb-demo$(EXE) bin/rfb-check$(EXE)
build/rfb.o: src/rfb.c include/rfb.h
	python -c "from pathlib import Path; [Path(d).mkdir(exist_ok=True) for d in ('build','lib','bin')]"
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@
lib/librfb.a: build/rfb.o
	$(AR) rcs $@ $<
bin/rfb-demo$(EXE): tools/rfb-demo.c lib/librfb.a
	$(CC) $(CFLAGS) -Iinclude $< lib/librfb.a $(NETLIB) -o $@
test: all
	python tests/test_handshake.py
	python tests/test_framebuffer.py
	python tests/test_session.py
	python tests/test_dirty.py
	python tests/test_check.py

bin/rfb-check$(EXE): tools/rfb-check.c
	$(CC) $(CFLAGS) $< $(NETLIB) -o $@
install: test
	python tools/install.py
clean:
	python -c "import shutil; [shutil.rmtree(d,ignore_errors=True) for d in ('build','lib','bin')]"
