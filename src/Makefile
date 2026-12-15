# Nobody Has To Die (kill -9). Build with QNX SDP 8.0 qcc.
#   make            x86_64 (QEMU)          -> build/x86_64/{k9,k9u}
#   make ARCH=aarch64le                     -> build/aarch64le/{k9,k9u}  (Raspberry Pi 5)
ARCH    ?= x86_64
CC       = qcc -Vgcc_nto$(ARCH)
CFLAGS  ?= -O2 -g -Wall -Wextra -std=gnu11
ifdef K9_BIN
CFLAGS  += -DK9_BIN='"$(K9_BIN)"'
endif
ifdef K9_SHARE
CFLAGS  += -DK9_SHARE='"$(K9_SHARE)"'
endif
OUT      = ../build/$(ARCH)
COMMON   = k9lib.c
HDRS     = k9.h game.h k9msg.h

all: $(OUT)/k9 $(OUT)/k9u

$(OUT)/k9: k9.c levels.c $(COMMON) $(HDRS) | $(OUT)
	$(CC) $(CFLAGS) -o $@ k9.c levels.c $(COMMON)

$(OUT)/k9u: k9u.c $(COMMON) $(HDRS) | $(OUT)
	$(CC) $(CFLAGS) -o $@ k9u.c $(COMMON)

$(OUT):
	mkdir -p $@

clean:
	rm -rf ../build

.PHONY: all clean
