@echo off
setlocal
if not exist build\draevix.img call build.bat || exit /b 1
where qemu-system-i386 >nul 2>nul || (echo ERROR: QEMU not found in PATH & exit /b 1)
qemu-system-i386 -machine pc -m 128M -vga std -drive file=build\draevix.img,format=raw,if=ide
