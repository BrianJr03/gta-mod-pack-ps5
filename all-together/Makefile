# Needs ps5-payload-sdk of 2026-12-17 or newer (firmware 14.42), and the three "-" files in parts/.
ifndef PS5_PAYLOAD_SDK
$(error PS5_PAYLOAD_SDK is undefined)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
gta6-all-together.elf: src/main.c src/order.c src/order.h src/parts.S $(wildcard parts/*.elf)
	$(CC) -std=gnu17 -O2 -Wall -Wextra -o $@ src/main.c src/order.c src/parts.S
