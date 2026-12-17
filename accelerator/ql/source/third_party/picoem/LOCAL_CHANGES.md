# Bundled emulator subset

Source revision: `8e20a82e64ef0a416e21af20edd964138ecd41be` of
<https://github.com/0x4D44/picoem>.

This package includes the `picoem-common` and `rp2350-emu` crates from the
tested local checkout, including its existing changes to
`core/execute_fpu.rs` and `core/execute_thumb32.rs`. They provide the
firmware's tested floating-point/Thumb execution behaviour. The crate source
files and manifests are bundled as tested; per-file package checksums identify
their exact contents. The root Cargo.toml is a minimal two-crate workspace
instead of the upstream CLI/hardware-tool workspace.

The RP2350 boot ROM used by the instruction tests is included with
BOOTROM-NOTICE.txt. Other picoem ROMs, PicoGUS firmware, probe-rs and RP2040
emulator crates are not bundled. The original MIT/Apache licence texts are
retained. Cargo.lock pins external Rust dependencies separately.
