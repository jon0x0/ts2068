# Regular Timex ECM video

Regular ECM uses the native Timex colour set and 8×1 attributes, with ULA+
disabled. There are 15 distinct colours (normal/bright black are identical),
two colours per eight-pixel row, and a shared brightness bit per cell. FLASH
remains clear. A black border, SRAM looping, loading ETA and SPACE-to-BASIC
behaviour match the existing players. Palette registers are left alone during
playback and the previous display settings are restored on exit.

| Folder | Clip | Decode and display resolution |
|---|---|---|
| `SWECM` | Star Wars opening battle | 256×192 native |
| `BTECM` | BTTF3 train | 256×192 native |

Copy these folders into the TSPico card's `TAP` directory. Select the existing
PicoCart Video Services, enter either folder, and run `START.TAP`. From BASIC:

```basic
SAVE "tpi:cd /SWECM"
LOAD "tpi:START.TAP"
LOAD ""
```

Use `/BTECM` for BTTF3. No new UF2 or DCK/APC is required; all supported clock
profiles use the same TAPs. The source video streams are identical to the native
ULA+ and HDMI demos, allowing comparisons without an encoding change.

The desktop converter accepts `--mode ecm-standard` with every ECM picture size.
The existing `--mode ecm` continues to mean ECM/ULA+. The browser converter's
“Regular ECM” output uses the same fixed palette and matching player templates.
The generic fitter receives GRB332 approximations of the native colours; the
display itself uses its native colour levels. These are not calibrated colour
previews.

All sample frames passed native TinyH264 decoding and FLASH-attribute checks.
Two frames per clip passed actual ARM/native equality. Real PUSH/Z80 tests cover
ULA+ disabled, untouched palette registers, black border, looping without TAP
reload, startup from the current subdirectory and BASIC/display restoration.
Browser conversion and desktop/browser TAP parity passed. Hardware playback of
this new mode remains to be checked.
