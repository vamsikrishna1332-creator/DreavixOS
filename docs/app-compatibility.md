# DreavixOS Application Compatibility — Issue #3
This branch begins the first, **read-only** compatibility milestone.

## Implemented
- Bounds-checked PE32/PE32+ header inspection: architecture, section count, entry RVA.
- ZIP signature detection (the container format used by APK files).
- Host-buildable C tests for valid and invalid headers.

## Not implemented
- Loading or running Windows EXE files; Win32 APIs; process isolation.
- APK verification, manifest parsing, installation, Android ART or Android apps.
- GUI integration. The format inspector is not yet linked into the bootable kernel.

## Test
Run `cc -std=c11 -Wall -Wextra -Werror src/app_formats.c tests/test_app_formats.c -o /tmp/drvx-app-test && /tmp/drvx-app-test` on a development host.

The next milestone must wire the inspector to the native filesystem, add fuzz tests, and implement a process/memory subsystem before attempting execution.
