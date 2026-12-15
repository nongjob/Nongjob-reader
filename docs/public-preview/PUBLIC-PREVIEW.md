# Nongjob OS 2.0 — Public Preview 01 (RC93)

**Xteink X3 only · Free community evaluation · Not a stable release**

Nongjob OS is an independent, reader-first community firmware fork built on CrossPoint Reader and its upstream components. It is not an official Xteink, CrossPoint or CrossInk release. Thanks to the original contributors. This preview begins separating Nongjob's own interface from the upstream theme system, while retaining the reading engine and hardware support.

## ภาษาไทย

Nongjob OS เป็นเฟิร์มแวร์ทางเลือกสำหรับ Xteink X3 เน้นการอ่านหนังสือภาษาไทยและอังกฤษ การใช้งานแบบเรียบง่าย และเครื่องมือออฟไลน์ที่เลือกเปิดหรือปิดได้ ไม่จำเป็นต้องใช้ทุกชุดเนื้อหา

ฟีเจอร์ที่มีในรุ่น RC93:
- หน้า Home แบบเน้นหนังสือที่กำลังอ่านและ Library ที่มีหนังสือล่าสุด 4 เล่ม
- ระบบแสดงผลภาษาไทย ปรับขนาดตัวอักษร อ่าน EPUB/TXT/XTC บันทึกตำแหน่งและรายการโปรด
- Daily verse ไทย/อังกฤษ, สุ่มพระคำและโหมดอัตโนมัติเมื่อมีข้อมูลพระคัมภีร์ที่ได้รับอนุญาต
- ธีม หน้าพักจอ ปฏิทิน สภาพอากาศแบบอัปเดตผ่าน Wi-Fi และเกม Sudoku/Blackjack/Tic Tac Toe
- Native Shell แยก header, button hints และ geometry จากธีมเดิม; ยังไม่ใช่ UI ใหม่ทั้งระบบ

## Download / ดาวน์โหลด

- [Public preview releases](https://github.com/nongjob/Nongjob-reader/releases) — source, documentation and standalone original Starter Pack when the publishing job succeeds.
- [RC93 CI evaluation run](https://github.com/nongjob/Nongjob-reader/actions/runs/49525452642) — verified build and focused regression jobs, including existing evaluation artifacts. GitHub sign-in may be required. Artifacts expire 15 March 2027.
- Exact firmware source: [e6b6efce](https://github.com/nongjob/Nongjob-reader/tree/e6b6efcec3dc5d20b25d5458430a361da4e194b4).

CI passed on RC93 (static RAM 68,464 B, Flash 5,228,057 B). This is not hardware certification. RC94 was still building when this announcement was prepared; do not mix its firmware with RC93 instructions.

### Package choices

| Package | Contents |
|---|---|
| Firmware evaluation artifact | Existing CI artifact `xteink-x3-firmware` contains firmware.bin for X3. Not a permanent public binary release. |
| Public Starter Pack | Original Tarot reflections (78), mindfulness prompts, custom text example and calculated Thai civil lunar calendar 2026–2027. No scripture translations, fonts, dictionaries or firmware. |
| Existing Complete RC93 evaluation artifact | Nested ZIP includes COPY-TO-SD, optional Bible data and source notices. Contains Quran Arabic and translations, available Pali root corpus, selected Thai discourses and starter data. Not cleared for unrestricted public/commercial redistribution. Do not mirror or redistribute it as a public download. |

Bible / Quran / Tipitaka are optional. No complete Thai Tipitaka translation is promised. The Thai KJV data carries CC BY-NC-ND 4.0 restrictions; do not sell or alter it. Keep SOURCE.txt and check the original data terms. Arabic shaping and device stability still need testing.

## Install safely / วิธีติดตั้ง

Only test on an X3 with a known working update and recovery path. Do NOT use the third-party unlocker to flash this fork on a USB-locked device: permanent bricking or lock-in is possible. Do not flash X4 or other models with this X3 binary.

1. Charge and power off. Back up the **entire SD card**, including hidden `.crosspoint`, books, bookmarks and settings. Keep the previous known-good firmware.
2. For eligible evaluation devices already using the compatible SD update process: extract the CI firmware ZIP, place `firmware.bin` at SD root. On the device use Tools > Settings > General > SD Firmware Update and choose the file. Do not power off while updating. If this option is missing, stop and ask the maintainer; do not guess flashing offsets.
3. Starter Pack is optional. Extract it and merge only `content/` and `calendar/` into SD root. Preserve your existing books, Bible data, fonts and all SOURCE.txt files. Do not format the card.
4. If you have the existing Complete evaluation archive and are permitted to use its contents, extract the outer Actions ZIP then the inner Complete ZIP. Follow INSTALL-TH.txt / INSTALL-EN.txt. Copy the **contents** of COPY-TO-SD, not the folder itself. Keep DOCUMENTS and SHA256SUMS.txt on your computer. Optional Bible is separated.
5. After boot choose language, timezone and usage profile via Getting Started & Support. Enable desired content packs and sleep screen settings in Tools. Back skips setup. Weather requires location and a Wi-Fi refresh.
6. If a regression occurs, stop testing and use the previously verified recovery/update method to reinstall your known-good firmware. Restore SD backup if needed. Never format or delete .crosspoint merely to troubleshoot.

## What we need you to test

- Home and Library: cover size, brightness, text clipping, selection, recent books and favorites.
- Thai/English reading: vowel and tone-mark placement, font sizes, page turns, position recovery and EPUB images.
- Daily content: bilingual verse, random mode, synchronization with sleep screen; missing packs must fail gracefully.
- Navigation: button remapping, long press, Back, theme consistency and night mode.
- Battery, sleep/wake, ghosting, crashes, SD errors and perceived responsiveness.

Please send the maintainer a report using the template below. Public GitHub Issues and Discussions are currently disabled; use the designated feedback PR (when available) or the same channel through which you received the invitation. Never post private books, Wi-Fi credentials, serial numbers or unredacted logs.

```text
Build / commit:
Device (X3):
Previous firmware:
UI language / theme:
SD type and capacity (optional):
Area / feature:
Steps to reproduce:
Expected:
Actual:
Frequency:
Photo or screenshot (optional, redact private data):
Suggestion:
```

Optional: Tools > Getting Started & Support > Device Health > OK exports `/.crosspoint/nongjob-health.txt`. Review before sharing.

## English summary

A reading-first X3 firmware experiment with Thai/English support, a cover-focused home, recent-books library, optional daily content, configurable sleep screens and lightweight offline tools. This is an early public source preview based on a successful RC93 build, not the finished Native UI or a hardware-validated stable release. Install only with a verified recovery route, back up the SD card and report reproducible problems.

## Distribution and upstream credit

The original firmware code is MIT except as noted; the combined executable uses GPLv3 and third-party terms. See [upstream notices](https://github.com/nongjob/Nongjob-reader/blob/e6b6efcec3dc5d20b25d5458430a361da4e194b4/licenses/README.md). The repository explicitly records unresolved platform corresponding-source and license questions. Accordingly this public release does not attach the firmware binary or the full third-party Complete evaluation archive. The existing CI artifacts remain evaluation references, not a blanket redistribution permission. The original Starter Pack retains source notices and checksums. Source checkout instructions and original attribution remain in the upstream README.
