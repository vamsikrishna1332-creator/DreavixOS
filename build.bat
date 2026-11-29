@echo off
setlocal EnableExtensions
if not exist build mkdir build
where clang >nul 2>nul || (echo ERROR: clang not found in PATH & exit /b 1)
where ld.lld >nul 2>nul || (echo ERROR: ld.lld not found in PATH & exit /b 1)
where llvm-objcopy >nul 2>nul && (set "COPYTOOL=llvm-objcopy") || (set "COPYTOOL=objcopy")
where %COPYTOOL% >nul 2>nul || (echo ERROR: llvm-objcopy or objcopy not installed & exit /b 1)
clang --target=i386-unknown-elf -c src\boot.S -o build\boot.o || exit /b 1
ld.lld -m elf_i386 --image-base=0 -Ttext 0x7c00 --oformat binary -o build\boot.bin build\boot.o || exit /b 1
clang --target=i386-unknown-elf -m32 -ffreestanding -fno-pic -fno-stack-protector -fno-builtin -mno-sse -mno-sse2 -mno-mmx -fno-vectorize -fno-slp-vectorize -nostdlib -O2 -Wall -Wextra -c src\kernel.c -o build\kernel.o || exit /b 1
ld.lld -m elf_i386 --image-base=0 -T linker.ld -o build\kernel.elf build\kernel.o || exit /b 1
%COPYTOOL% -O binary build\kernel.elf build\kernel.bin || exit /b 1
python tools\wallpaper.py build\wallpaper.rgb565 || exit /b 1
python tools\image.py build\boot.bin build\kernel.bin build\wallpaper.rgb565 || exit /b 1
python tools\check_image.py build\draevix.img || exit /b 1
echo Build completed: build\draevix.img
exit /b 0
