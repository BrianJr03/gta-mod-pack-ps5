# GTA Reset, from the pack's own reset (../gta-mod-pack/src/reset.c and reset_ps5.c).  Needs ps5-payload-sdk of 2026-12-17 or
# newer (firmware 14.42).  RESET_SOURCE, the SHA-256 of the shared files, goes into the ELF: tests/test_sources.cjs checks
# that GTA Reset.elf at the root was built from the files as they are now.
ifdef PS5_PAYLOAD_SDK
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
endif
SHARED = ../gta-mod-pack/src/reset.c ../gta-mod-pack/src/reset.h ../gta-mod-pack/src/reset_ps5.c
RESET_SOURCE := $(shell cat $(SHARED) | (sha256sum 2>/dev/null || shasum -a 256) | cut -c1-64)
gta-reset.elf: src/main.c src/manager.c src/manager.h $(SHARED)
	$(if $(PS5_PAYLOAD_SDK),,$(error PS5_PAYLOAD_SDK is undefined))
	$(CC) -std=gnu17 -O2 -Wall -Wextra '-DRESET_SOURCE="$(RESET_SOURCE)"' -o $@ src/main.c src/manager.c ../gta-mod-pack/src/reset.c ../gta-mod-pack/src/reset_ps5.c
