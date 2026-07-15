# Makefile - Makefile of this application
#
# Copyright (c) 2026 Ercan Ersoy
# This file licensed under the MIT License.
# Written by Ercan Ersoy helped by Anthropic Claude Fable 5.
#
# Targets:
#   make all      - build everything (default)
#   make linux    - linux32 + linux64
#   make win      - win32 + win64
#   make linux64  - 64-bit Linux executable (velocity-car-race-linux64)
#   make linux32  - 32-bit Linux executable (velocity-car-race-linux32)
#   make win64    - 64-bit Windows executable (velocity-car-race-win64.exe)
#   make win32    - 32-bit Windows executable (velocity-car-race-win32.exe)
#   make clean    - remove all build products

APP  = velocity-car-race
SRCS = src/main.c src/config.c src/i18n.c src/input.c src/font.c \
       src/render.c src/car.c src/track.c src/game.c src/hud.c \
       src/menu.c src/audio.c src/synth.c src/music.c \
       src/platform_x11.c src/platform_win32.c

# note: plain "CC = gcc" (not ?=) because make predefines CC as "cc";
# command-line overrides (make CC=... WIN64CC=... WIN32CC=...) still win
CC      = gcc
WIN64CC = x86_64-w64-mingw32-gcc
WIN32CC = i686-w64-mingw32-gcc
CFLAGS  += -std=c99 -O2 -Wall -Wextra
LDFLAGS += -s

LINUX_CFLAGS = $(CFLAGS) -D_POSIX_C_SOURCE=200809L
LINUX_CFLAGS64 = $(LINUX_CFLAGS) -m64 -march=x86-64
LINUX_CFLAGS32 = $(LINUX_CFLAGS) -m32 -march=i586
LINUX_LDFLAGS = $(LDFLAGS)
LINUX_LDFLAGS64 = $(LINUX_LDFLAGS) -m64 -march=x86-64
LINUX_LDFLAGS32 = $(LINUX_LDFLAGS) -m32 -march=i586
LINUX_LIBS   = -lGL -lX11 -lasound -lpthread -lm

WIN_CFLAGS  = $(CFLAGS)
WIN_CFLAGS64 = $(WIN_CFLAGS) -m64 -march=x86-64
WIN_CFLAGS32 = $(WIN_CFLAGS) -m32 -march=i586
WIN_LDFLAGS = $(LDFLAGS) -mwindows
WIN_LDFLAGS64 = $(WIN_LDFLAGS) -m64 -march=x86-64
WIN_LDFLAGS32 = $(WIN_LDFLAGS) -m32 -march=i586
WIN_LIBS    = -lopengl32 -lgdi32 -lwinmm -lm

LINUX64_OBJS = $(SRCS:.c=.linux64.o)
LINUX32_OBJS = $(SRCS:.c=.linux32.o)
WIN64_OBJS   = $(SRCS:.c=.win64.o)
WIN32_OBJS   = $(SRCS:.c=.win32.o)

all: linux win

linux: linux64 linux32

win: win64 win32

linux64: $(APP)-linux64

linux32: $(APP)-linux32

win64: $(APP)-win64.exe

win32: $(APP)-win32.exe

$(APP)-linux64: $(LINUX64_OBJS)
	$(CC) $(LINUX_LDFLAGS) $(LINUX_LDFLAGS64) -o $@ $(LINUX64_OBJS) $(LINUX_LIBS)

$(APP)-linux32: $(LINUX32_OBJS)
	$(CC) $(LINUX_LDFLAGS) $(LINUX_LDFLAGS32) -o $@ $(LINUX32_OBJS) $(LINUX_LIBS)

$(APP)-win64.exe: $(WIN64_OBJS)
	$(WIN64CC) $(WIN_LDFLAGS) $(WIN_LDFLAGS64) -o $@ $(WIN64_OBJS) $(WIN_LIBS)

$(APP)-win32.exe: $(WIN32_OBJS)
	$(WIN32CC) $(WIN_LDFLAGS) $(WIN_LDFLAGS32) -o $@ $(WIN32_OBJS) $(WIN_LIBS)

%.linux64.o: %.c src/velocity.h src/synth.h
	$(CC) -m64 $(LINUX_CFLAGS) $(LINUX_CFLAGS64) -c -o $@ $<

%.linux32.o: %.c src/velocity.h src/synth.h
	$(CC) -m32 $(LINUX_CFLAGS) $(LINUX_CFLAGS32) -c -o $@ $<

%.win64.o: %.c src/velocity.h src/synth.h
	$(WIN64CC) $(WIN_CFLAGS) $(WIN_CFLAGS64) -c -o $@ $<

%.win32.o: %.c src/velocity.h src/synth.h
	$(WIN32CC) $(WIN_CFLAGS) $(WIN_CFLAGS32) -c -o $@ $<

clean:
	rm -f $(LINUX64_OBJS) $(LINUX32_OBJS) $(WIN64_OBJS) $(WIN32_OBJS) \
	      $(APP)-linux64 $(APP)-linux32 \
	      $(APP)-win64.exe $(APP)-win32.exe \
		  $(APP).cfg

.PHONY: all linux win linux32 linux64 win32 win64 clean
