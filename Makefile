CC := clang
LD := ld.lld
AS := clang
OBJCOPY := objcopy
PYTHON ?= python3
CFLAGS = --target=i386-unknown-elf -m32 -ffreestanding -fno-pic -fno-stack-protector -fno-builtin -mno-sse -mno-sse2 -mno-mmx -fno-vectorize -fno-slp-vectorize -nostdlib -O2 -Wall -Wextra
.PHONY: all clean run check
all: build/draevix.img
build:
	mkdir -p build
build/boot.o: src/boot.S | build
	$(AS) --target=i386-unknown-elf -c -o $@ $<
build/boot.bin: build/boot.o
	$(LD) -m elf_i386 --image-base=0 -Ttext 0x7c00 --oformat binary -o $@ $<
build/kernel.o: src/kernel.c | build
	$(CC) $(CFLAGS) -c -o $@ $<
build/app_formats.o: src/app_formats.c src/app_formats.h | build
	$(CC) $(CFLAGS) -c -o $@ $<
build/rtl8139.o: src/rtl8139.c src/rtl8139.h | build
	$(CC) $(CFLAGS) -c -o $@ $<
build/kernel.elf: build/kernel.o build/app_formats.o build/rtl8139.o linker.ld
	$(LD) -m elf_i386 --image-base=0 -T linker.ld -o $@ build/kernel.o build/app_formats.o build/rtl8139.o
build/kernel.bin: build/kernel.elf
	$(OBJCOPY) -O binary $< $@
build/wallpaper.rgb565: tools/wallpaper.py | build
	$(PYTHON) tools/wallpaper.py $@
build/draevix.img: build/boot.bin build/kernel.bin build/wallpaper.rgb565
	$(PYTHON) tools/image.py $^
check: all
	$(PYTHON) tools/check_image.py build/draevix.img
run: all
	qemu-system-i386 -drive file=build/draevix.img,format=raw,if=ide -m 128M -vga std
clean:
	rm -rf build
