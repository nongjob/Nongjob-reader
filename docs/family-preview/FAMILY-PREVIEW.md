# Nongjob OS 2.0 — Xteink Family Preview 02

**Community source preview / เปิดรับผู้ทดลอง · Not Stable**

Target family: Xteink X3, X4, X4 Classic (X4C) only. X4 Pro and other devices are excluded.

Nongjob OS is an independent community firmware fork based on CrossPoint Reader and upstream components. It is not an official Xteink release. Thanks to upstream contributors.

## Status / สถานะ

- X3: RC94 passed CI; physical testing remains necessary.
- X4: shares the ESP32-C3 gh_release target with X3, but device testing is pending.
- X4 Classic: separate ESP32-S3 x4c-gh_release target; compilation and device testing are pending at publication.
- Family candidate source: e481bbcae2a3a8f7d6ddd40408c7c5bc676d5a24. See [Family CI #97](https://github.com/nongjob/Nongjob-reader/actions/runs/49541903950) for live results; reader regressions passed at publication. No claim that a successful build certifies device compatibility.
- [Verified X3 RC94 evaluation artifacts](https://github.com/nongjob/Nongjob-reader/actions/runs/49536877821) are available for eligible X3 evaluators. GitHub sign-in may be needed; expire 15 March 2027.
- No public firmware binary or full third-party Complete Pack is attached to this release. Unresolved corresponding-source and redistribution questions are documented in [licenses/README.md](https://github.com/nongjob/Nongjob-reader/blob/e481bbcae2a3a8f7d6ddd40408c7c5bc676d5a24/licenses/README.md).

## Firmware / เฟิร์มแวร์

| Model | Evaluation target | Status |
|---|---|---|
| X3 | Nongjob-X3-X4.bin (shared C3 target) | RC94 X3 evaluation available; family build pending |
| X4 | Nongjob-X3-X4.bin (shared C3 target) | Hardware validation pending; no installation recommendation |
| X4C | Nongjob-X4C.bin (separate S3 target) | Build and hardware validation pending; no installation recommendation |
| X4 Pro | None | Out of scope |

The names above are planned evaluation filenames, not public release downloads. Never cross-flash C3/S3 devices. No X4 Pro support. The current Complete RC94 bundle was prepared for X3 and is not an X4C installation package.

## Features / ฟีเจอร์

Reader-first Home with large current cover and two main actions; Library with four recent books, Files and Favorites; Thai/English reader and adjustable font sizes; optional daily bilingual Bible verse with licensed data, random/automatic verse, configurable sleep screens, themes, calendar, weather and lightweight games. RC94 has dedicated native Home and Library page layouts. Native carousel currently requires a button-driven portrait layout; legacy fallback remains on unsupported input/orientation. No claim of complete native UI or verified Arabic/Thai rendering on every device.

## Public Starter Pack

The downloadable ZIP contains original Tarot reflections (78), mindfulness prompts, a custom sample and calculated Thai civil lunar dates for 2026–2027. No firmware, external scripture translations, fonts or dictionaries. It is a data-only pack intended for the family; validate on each device. Copy only content/ and calendar/ into the SD root, retaining SOURCE.txt, existing files and backup. Do not format the card.

The separate Complete evaluation archive contains third-party Bible, Quran and Pali data, with source-specific terms. It is not cleared for unrestricted redistribution; do not mirror or sell it. Thai KJV is subject to CC BY-NC-ND 4.0; no claim of complete Thai Tipitaka translation.

## วิธีทดลองอย่างปลอดภัย / Safe evaluation

For X3 evaluators with a confirmed recovery route only: charge device, back up the entire SD including hidden .crosspoint, keep known-good firmware, and follow the documented existing SD Firmware Update process with the correct X3 firmware.bin. Do not power off during flashing. Stop if the update option or recovery path is unclear. Do not use the third-party unlocker to flash this fork on a USB-locked device: permanent lock-in or bricking is possible. X4/X4C volunteers should register feedback before installing; wait for device-specific evaluation instructions and validation.

## Feedback / แจ้งบั๊กและข้อเสนอแนะ

[Public feedback thread](https://github.com/nongjob/Nongjob-reader/pull/1) — leave a comment; do not merge. Issues/Discussions are disabled at publication.

Please include model (X3/X4/X4C), build/commit, previous firmware, language/theme, input type, SD card type (optional), steps, expected/actual result, frequency, and suggestion. Test cover size/brightness, Thai marks, reading/resume, button remapping, night mode, sleep/wake, battery, SD errors and E-Ink ghosting. Redact private books, Wi-Fi credentials, serial numbers and personal data. Optional device health report: review /.crosspoint/nongjob-health.txt before sharing.

## Build source / เครดิต

Exact family source and upstream notices: https://github.com/nongjob/Nongjob-reader/tree/e481bbcae2a3a8f7d6ddd40408c7c5bc676d5a24. Original MIT license and third-party terms retained; combined executable includes GPLv3 components. See repository build instructions and source notices. Public source preview is not a hardware-certified or unrestricted binary release.
