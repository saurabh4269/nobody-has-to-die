# Nobody Has To Die (kill -9). Top-level build. Run inside a QNX SDP 8.0 environment (qcc, mkifs on PATH),
# e.g. after: source ~/qnx800/qnxsdp-env.sh
ARCH ?= x86_64
IMG  ?= build/kill9.ifs

all: image

bin:
	$(MAKE) -C src ARCH=$(ARCH)

image: bin
	mkifs -r $(CURDIR) image/kill9.build $(IMG)

pi5:
	$(MAKE) -C src ARCH=aarch64le

clean:
	rm -rf build

.PHONY: all bin image pi5 clean
