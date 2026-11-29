# DreavixOS — GENESIS (native x86)

**Maintainer / project owner:** [vamsikrishna1332-creator](https://github.com/vamsikrishna1332-creator)  
**Development assistance:** OpenAI ChatGPT (AI-assisted code generation; `openai` is **not** a GitHub commit contributor).  
**License:** No license granted. Copyright remains with the repository owner for the original portions they own.

A freestanding **32-bit x86 hobby operating system** made from a handcrafted BIOS loader, protected-mode C kernel, VBE graphics, PS/2 inputs, native terminal, and a persistent disk-backed file explorer. There is **no Linux kernel, Python shell, Xorg, Wine, or Waydroid** inside the image. The **purple graphical desktop is an original generated high-resolution interpretation** of the provided screenshot, not an extraction of third-party art.

## Current milestone

| Component | Implementation and limits |
|---|---|
| Boot | BIOS boot sector reads the kernel from disk, sets VBE `0x118`, enters x86 protected mode |
| Graphics | 1024 × 768 framebuffer, original RGB565 orbit-themed wallpaper, desktop icons and bottom dock |
| Mouse | Experimental PS/2 pointer with click hitboxes, works only in supported emulated PC configurations |
| Keyboard | Polled PS/2 keyboard with typing, function keys, and file navigation |
| Files | Custom `DRVXFS1` format on **IDE primary master**, persistent across reboots **when the same writable disk image is reused** |
| Explorer | Folder navigation; create/rename/delete entries; open text files (shown in terminal) |
| Terminal | Built-in native console, not Bash/CMD; supports the small command set below |
| Windows `.exe` | **Not supported**. Requires substantial Windows API/PE loader and driver development |
| Android `.apk` | **Not supported**. Requires Android runtime, graphics, binder-like IPC and many other subsystems |

This does **not** claim full app compatibility, general drivers, multi-tasking, networking, or a production-grade filesystem.

## Windows (CMD — no WSL)

Install LLVM (Clang and LLD), `llvm-objcopy` or GNU `objcopy`, Python 3, and QEMU x86. From the cloned repository:

```cmd
build.bat
run.bat
```

Or boot the image directly:

```cmd
qemu-system-i386 -machine pc -m 128M -vga std -drive file=build\draevix.img,format=raw,if=ide
```

## Linux build host (build tooling only, not Linux OS)

Install Clang, LLD, GNU binutils, Python, Make, and QEMU. Run:

```sh
make check
make run
```

Linux is **not used as the DRAEVIX kernel**; a Linux machine is merely one possible *build host*.

## Controls

* `F1` — Terminal, `F2` — About, `F3` — Files, `Esc` — Desktop
* Files: `Up/Down` select; `Enter` open; `Backspace` parent; `N` new text file; `M` new folder; `R` rename; `D` delete (no trash yet)
* In supported QEMU configurations, clicking desktop icons or the dock changes panels

## Terminal commands

```text
help, clear, cls, ls, dir, pwd, cd, cat, type,
touch, mkdir, write, rm, del, echo, date,
ver, version, uname, about, reboot, shutdown
```

Examples:

```text
ls
cd Documents
cat Welcome.txt
write example.txt Hello from DreavixOS
cat example.txt
mkdir Projects
cd Projects
touch notes.txt
write notes.txt Kernel project started
ls
```

Commands use one current directory, and `touch`, `mkdir`, `write` (for a new file), and GUI creation expect a simple file name. File names are case-sensitive and limited to 31 ASCII bytes. Each file is currently limited to 32 KiB; the filesystem supports 128 entries. It is a tiny bespoke learning filesystem, **not FAT/NTFS/ext4**.

## Source tree

```text
src/boot.S                  BIOS bootloader
src/kernel.c                Native kernel, graphics, shell, filesystem and input
linker.ld                   Memory layout and BSS boundaries
Makefile                    LLVM native build
build.bat / run.bat         Windows CMD build and QEMU runner
tools/image.py              Raw disk image + initial file content
tools/wallpaper.py          Original wallpaper asset generator (Python standard library)
tools/check_image.py        Static image structure validation
tools/qemu_smoke.py         Automated QEMU desktop screenshot sanity check
.github/workflows/build.yml GitHub Actions build/image artifact
```

## Safety and technical limits

Use **QEMU only** for this prototype. Do not flash the experimental raw disk image onto your computer. Wallpaper data is stored in a reserved part of the 8 MiB disk image and loaded into RAM at boot. The on-disk filesystem has no crash recovery, transactions, or thorough corruption checks. No USB, Wi-Fi, audio, GPU acceleration, executable loader, networking, multitasking, memory protection, or security isolation yet.

## Next engineering milestones

1. Runtime CI proof that BIOS boots, graphics render, and drive changes survive a reboot.
2. Interrupt descriptor table, timers, memory manager and scheduler.
3. Proper display compositor, draggable windows and better input/event handling.
4. More robust filesystem with import/export, permissions and a text editor.
5. Native executable format and program loader, process isolation, modern device drivers.
6. Long-term Windows/Android compatibility research; **no promise of universal EXE/APK execution**.
