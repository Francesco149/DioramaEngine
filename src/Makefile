# DioramaEngine — 32-bit Win32 PE build via i686-w64-mingw32-gcc. Run inside `nix develop`
# (or with a native mingw-w64 toolchain): `make -C src -j16`.
#
# Two PE outputs from the same objects:
#   diorama.exe        GUI subsystem — the distributable drop-in.
#   diorama-debug.exe  console subsystem — same code, stdio visible (dev runs).
#
# Retail is MSVC 2008 x87 code: keep float math on the x87 (-mfpmath=387, no SSE) and
# -std=gnu11 (c11's excess-precision=standard widens float literals; see CLAUDE.md x87).
# -frounding-math: no inexact constant operation folded (docs/findings/constant-folding.md).
# --large-address-aware: retail is LAA and maps the 835 MB data.na whole.

CC      := i686-w64-mingw32-gcc
CFLAGS  ?= -std=gnu11 -O2 -g -march=i686 -mfpmath=387 -frounding-math \
           -Wall -Wextra -Wno-unused-parameter \
           -DWINVER=0x0501 -D_WIN32_WINNT=0x0501 \
           -MMD -MP
LDFLAGS ?= -static-libgcc -Wl,--large-address-aware
LIBS    ?= -ld3d9 -ld3dx9_43 -ldinput8 -ldxguid -ldsound -lwinmm -lole32 -loleaut32 \
           -lgdi32 -luser32 -lkernel32 -ladvapi32 -lshell32 -limm32 -lws2_32

SRCS      := $(wildcard *.c)
B         := ../build/obj
OBJS      := $(SRCS:%.c=$(B)/%.o)
OUT       ?= ../build/diorama.exe
OUT_DEBUG ?= ../build/diorama-debug.exe

.PHONY: all clean
all: $(OUT) $(OUT_DEBUG)

$(OUT): $(OBJS)
	$(CC) -mwindows $(LDFLAGS) -o $@ $(OBJS) $(LIBS)

$(OUT_DEBUG): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)

$(B)/%.o: %.c
	@mkdir -p $(B)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -rf $(B) $(OUT) $(OUT_DEBUG)

-include $(OBJS:.o=.d)
