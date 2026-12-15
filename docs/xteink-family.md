# Nongjob OS — Xteink family testing

Scope: Xteink X3, X4 and X4 Classic only. No X4 Pro or unrelated devices.

| Model | PlatformIO target | Evaluation artifact | Board tag |
|---|---|---|---|
| X3 / X4 | gh_release | Nongjob-X3-X4-evaluation | x4 |
| X4 Classic (X4C) | x4c-gh_release | Nongjob-X4C-evaluation | x4c |

CI verifies ESP chip ID, embedded board tag, SHA256 and final static memory report. Existing X3 budget gate remains in force. X4C static memory is recorded; runtime budget still needs to be measured on hardware. The old xteink-x3-firmware artifact is retained for Complete RC assembly; that bundle is not an X4C installation pack. A shared data-only pack can be used subject to storage capacity and the source's license. No public binary or full pack is attached by these jobs.

## Acceptance per device

- Confirm model and boot/recovery path before installing; backup SD, do not use the unlocker for a locked device. Never cross-flash the C3 and S3 files.
- Record build SHA, device, screen orientation, input type, theme and SD card. Verify boot, reading, cover quality, Thai/English, recent books, long-press and navigation, mapped button hints, sleep/wake, battery, night mode, ghosting, and rollback. Check touch support separately if present; native carousel currently uses portrait/button gate. Retain the legacy fallback when unsupported.
- Review free/minimum heap and runtime behaviour; static RAM and flash are not runtime validation.
- Do not announce X4 or X4C as supported until physical tests pass. Current RC93 public source preview remains X3-only.
