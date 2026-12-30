# Needs ps5-payload-sdk of 2026-12-17 or newer (firmware 14.42), and the five files in parts/.
ifndef PS5_PAYLOAD_SDK
$(error PS5_PAYLOAD_SDK is undefined)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
gta-mod-pack.elf: src/main.c src/order.c src/order.h src/panel.c src/panel.h src/reset.c src/reset.h src/reset_ps5.c src/update.c src/update.h src/added.c src/added.h src/parts.S $(wildcard web/*) $(wildcard parts/*.elf)
	$(CC) -std=gnu17 -O2 -Wall -Wextra -o $@ src/main.c src/order.c src/panel.c src/reset.c src/reset_ps5.c src/update.c src/added.c src/parts.S -lSceUserService -lSceSystemService
