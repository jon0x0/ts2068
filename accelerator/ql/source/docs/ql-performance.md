# QL performance measurement

The mode 7 integration run recorded 17.7626 guest-clock seconds over
105.0905 modeled serialized seconds: a clock-equivalent ratio of **0.169**,
or about six times slower. It completed 100 client-loop checkpoints and
8695 mailbox exchanges, including the final timing query. The firmware-model
ARM work accounts for 95.7984 seconds and the Z80 work for 9.2921 seconds.
These are modeled costs, not execution times measured on the physical board.
The exact tested binary hashes are recorded with the result in the package.

The standard ECM run recorded the same 17.7626 guest-clock seconds over
101.2695 modeled serialized seconds: **0.1754** clock-equivalent. It passed
100 client-loop checkpoints and 8497 exchanges, including the timing query.
It also passed native colour/keyboard/boot checks under address and undefined
behaviour sanitizers. Neither colour result is a CPU-only benchmark.

Do not infer real-QL performance from native desktop C test time or from
instruction counts alone. The guest uses a 68000 timing model, not exact
68008 bus timing, and its RTC advances with guest cycles rather than wall time.

The colour integration test reports `timing` in
`build/ql-boot/arm-results.json`:

- `guest_seconds`: guest cycles expressed at the configured 7.5 MHz clock.
- `modeled_serial_seconds`: ARM cycles at 150 MHz plus Z80 cycles at 3.528 MHz.
- `clock_equivalent_ratio`: the first divided by the second.

The ARM runner models firmware instructions and the relocated emulator.
The Z80 runner models the cartridge and memory-copy instructions. Their test
exchanges pause the Z80 during ARM service; adding the two cycle durations
approximates that serialized work. It excludes physical bus-serving costs,
contention and hardware-specific instruction/peripheral timing differences.
The workload includes startup, keyboard polling and full-screen mode 7
refreshes. Its ratio is a model estimate, not a hardware speed claim or an
exact percentage of a real QL.

For a usable hardware comparison, run exactly the same JS ROM and BASIC
program on a real QL and the TS2068/PicoCart, for example:

```basic
10 FOR I=1 TO 10000
20 NEXT I
30 PRINT "DONE"
```

Use an external wall clock from RUN/Enter to visible DONE, repeat several
times after boot, and record the display backend and firmware versions.
The real QL's elapsed time divided by the emulator's elapsed time gives that
workload's speed ratio. Use a sufficiently long loop to reduce keyboard and
display-latency error. Do not time it with DATE in the emulator. Separately
measure screen-heavy workloads, since mode 7 conversion and Z80 transfers
pause guest execution in this implementation.

Control calls clear only their 64-byte header, not the entire 12 KiB output
buffer. This removes avoidable memory traffic from CPU, ROM and keyboard
requests. Colour frames still convert a complete 512x192 image and upload
both bitmap and attribute planes; dirty-region rendering is future work.
