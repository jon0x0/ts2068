# CPU timing performance investigation

The reported boot slowdown is real in the ARM instruction model. CPU time from
reset to the verified F1/F2 image (polled every 10 batches) is:

| CPU firmware | Modeled CPU seconds |
| --- | ---: |
| Earlier v2.7 core | 0.966 |
| v2.9 with 68008 timing | 2.939 |
| v2.10 optimized timing candidate | 1.874 |

This excludes ROM upload, Z80 work, screen transfer and physical bus waits.
The candidate reduces this workload by 36.2% relative to v2.9, but still takes
94.1% longer than the earlier core. It does not fully resolve the regression.
The v2.10 firmware was subsequently flashed to the user's board; physical timing is still pending.

The candidate retains the 68008 timing correction and v2.9 retained-file
storage. ROM accesses bypass RAM-contention calculation; register accesses
return immediately; a 120-slot table replaces a second remainder calculation;
helpers are inlined to remove repeated call overhead. Guest timing is unchanged.
Firmware flash payload is 382248 bytes, below the 524288-byte reservation;
static RAM allocation is unchanged. No cartridge/API layout change is required.

400000 comparisons check the old and new wait formulas at ROM/RAM/register
boundaries and clock wrap. The ARM boot test matches the v2.9 guest PC,
instruction count, guest clocks and complete screen hash. See build/cpu-fast
for the reports. Run tools/test_bus_waits.py under WSL/Linux and build with
tools/build_cpu_fast_runtime.sh. The separate candidate is
build/PicoCart_CPU_Fast_2.10_Experimental.uf2.

The earlier full 800-batch benchmark also included idle time after the prompt;
its 2.70/8.33/6.84-second numbers should not be presented as boot latency.
Use the prompt-specific measurements above.

The ARM directory benchmark falls from 5.951 to 4.337 modeled seconds with
identical directory output and guest clocks. A native Chess run reaches the
identical chessboard after mounting MDV2, LRUN, N and Space. Browser and media
fixes are installed on F:; the v2.10 CPU firmware was subsequently installed.

The later cartridge-only 512-clock idle batching change reduces modeled boot CPU
time to 1.476 seconds without changing guest state or timing. See
[Audio, joystick and speed update](QL_AUDIO_JOYSTICK_SPEED.md).
