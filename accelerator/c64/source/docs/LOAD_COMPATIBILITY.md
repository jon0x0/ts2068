# Accelerated LOAD and screen-editor scripts

The private `sxchristmasdemo.d64` reproduced a stall at its LOADING screen.
Its BASIC program prints several LOAD/NEW commands onto the screen and
queues cursor/Return keystrokes to execute them. The old public-LOAD trap
transferred the data but omitted the normal KERNAL status messages. That
changed the screen editor's cursor positions, skipped the last queued
LOAD, and left the program waiting indefinitely. Waiting longer did not
complete the loader.

For a KERNAL with recognized message-routine signatures, LOAD now executes
the actual ROM SEARCHING FOR and LOADING/VERIFYING routines via a staged
guest-side call/return. The C64's CHROUT, message flags, screen editor and
IRQs therefore run normally. Native storage still transfers the file;
no disk-speed delay is added. Caller registers and stack are preserved,
and the LOAD address/end pointers are supplied as expected. Failed file
loads retain the error/carry return rather than reporting success.

The known routines are signature-checked before execution. Other ROMs
retain the previous fast path instead of jumping into unverified code.
This does not add a 1541 CPU, custom fastloader or arbitrary IEC support.
The routine addresses/behavior are documented in the original
[Commodore KERNAL listing](https://www.pagetable.com/docs/C64_KERNAL_03_LST.pdf).

Native ASAN/UBSAN testing mounts the exact D64, starts its first program,
chooses continuous play and lets its own chained loader fetch
CHRISTMASMUSIC, CHRISTMASCODE and CHRISTMASROOT. It then starts the intro
and asserts the SEASONS GREETINGS / FROM COMMODORE screen. The private
image SHA-256 is `121769c90941cee83eb1f606dc0cdf1d7dfc668388e92da5d50e2f030d90305c`.
The full ARM/Z80 menu/storage test separately follows actual prompts and
asserts that all chained loading finishes at PRESS ANY KEY TO START.
The intro's blank/snow animation after that prompt is guest program
execution, not ongoing disk loading. Its full duration is not a disk-speed
benchmark. Physical hardware validation remains necessary.

Install the matching APC and /C64/C64CORE.DAT from the updated package
(the DCK remains paired in the ZIP). This is an emulator change, not a
PicoCart firmware update. The private disk and guest ROMs are not included.

The native private-image regression is:

```sh
bash tools/test.sh build/test-roms 'c64 software/sxchristmasdemo.d64'
```
