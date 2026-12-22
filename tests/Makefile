# tests/Makefile — host unit suite (native gcc + ASan/UBSan), from inside `nix develop`:
#   make -C tests run            # everything (real-data tests skip without the game copy)
#   make -C tests run T=nnk      # tests whose name contains "nnk"
#   DIORAMA_SLOW=1 make -C tests run   # + full sweeps over the game data
#
# Every tests/test_*.c is linked into one runner together with the portable port modules
# below (pure C, or Win32-shaped through src/win32.h → src/host/win32_host.c).

CC      := gcc
SAN     := -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
CFLAGS  := -std=gnu11 -g -O1 -Wall -Wextra -Wno-unused-parameter -I../src -I. $(SAN) -MMD -MP
LDFLAGS := $(SAN) -lm

PORT    := ../src/inflate.c ../src/zinflate.c ../src/mbcs.c ../src/nnk.c ../src/unpack.c ../src/system.c ../src/rterror.c \
           ../src/pacer.c ../src/sysapi.c ../src/ini.c ../src/ginifile.c ../src/crandom.c ../src/drawlist.c \
           ../src/crt.c ../src/crtm.c ../src/crt_fltin.c ../src/strutil.c ../src/image.c ../src/ani.c ../src/gobj.c ../src/ysf/u32sort.c \
           ../src/host/win32_host.c
TESTS   := $(wildcard test_*.c)
B       := build
OBJS    := $(patsubst ../src/%.c,$(B)/src/%.o,$(PORT)) $(patsubst %.c,$(B)/%.o,$(TESTS) t_main.c)

.PHONY: all run clean
all: $(B)/run_tests

$(B)/run_tests: $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

$(B)/src/%.o: ../src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(B)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

run: $(B)/run_tests
	./$(B)/run_tests $(T)

clean:
	rm -rf $(B)

-include $(OBJS:.o=.d)
