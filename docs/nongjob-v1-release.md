# Nongjob OS V1.0 — release candidate / รุ่นทดสอบก่อนเผยแพร่

Target: Xteink X3. Branch: feature/pocket-companion. This is NOT a Stable release until the physical acceptance checklist is completed. No automatic publishing or update to develop.

## Install / ติดตั้ง
1. Back up the entire SD card, including hidden .crosspoint. Keep a known-good firmware file (Build #74).
2. Download xteink-x3-firmware from a successful Build Xteink X3 run; unzip and use the device's existing SD firmware update process. Do not format the SD card or use firmware for another board.
3. Optional: merge content/ and calendar/ from the Personal Content Packs artifact into SD root. Keep /bible and all existing books. Existing Bible Expansion V2 still works; no font files are distributed by this pack.
4. Fresh setup offers language, timezone, profiles and a guide. Pure Reader keeps Books and Tools visible, with Today, Daily and Games hidden. These pages can be enabled later in Calm settings. Back skips. Existing settings remain. Tools > Getting started & support (or Settings > Display > Calm settings) reopens it.
5. Device health shows index presence, not verification of all data. OK exports /.crosspoint/nongjob-health.txt (no identifiers or personal reading content). The write/read-back confirms only this small file, not the whole card.
6. Recovery resets Personal Edition preferences only; confirmation required. It does not erase books, positions, Wi-Fi or general settings. Full rollback: reinstall #74 using the existing update process; restore SD backup if necessary.

## ภาษาไทย
- สำรอง SD ทั้งหมดรวมโฟลเดอร์ซ่อน .crosspoint ก่อนอัปเดต
- ใช้ไฟล์ firmware.bin สำหรับ X3 จาก Build ที่ผ่านเท่านั้น ไม่ต้อง Format การ์ด
- ชุดเสริม: คัดลอก content/ และ calendar/ ไปหน้าแรก SD โดยเก็บ bible/ และหนังสือเดิม
- Tools > เริ่มต้นและช่วยเหลือ: ภาษา เขตเวลา รูปแบบการใช้งาน ตรวจสุขภาพเครื่อง และกู้คืนเฉพาะการตั้งค่าส่วนตัว
- หากอ่านข้อมูลไม่ได้ ตรวจชื่อโฟลเดอร์และ SOURCE.txt กด OK ลองใหม่ หรือ Back กลับ
- บันทึกรายงานสุขภาพแล้วส่งไฟล์ nongjob-health.txt ใน .crosspoint ให้ผู้ดูแล โดยไม่ต้องต่อ USB serial

## Licensing and scope
Firmware retains the repository licence and existing upstream notices. Personal SD pack contains original Tarot reflections (78 descriptions, not illustrated decks), mindfulness and custom sample, selected Thai SuttaCentral translations with source notices, and calculated Thai civil lunar dates for 2026–27. The Tipitaka is NOT complete; Quran is a licensed-data importer only, not a bundled translation. Do not claim Arabic shaping is verified. Bible data stays separate: consult existing source notices; Thai KJV restrictions apply, so do not market the pack as unrestricted commercial content. No new religious content is mandatory. Do not redistribute unverified fonts, translations, art or calendars. See docs/personal-edition.md.

## Automated gate
- Build and all focused regressions pass on the exact candidate commit.
- Final static RAM <=25%, Flash <=85%, expected X3 capacities enforced.
- Personal SD builder and SHA256 checks pass.
- CI reports static memory only, not runtime performance.

## Hardware acceptance (pending)
Record build SHA, SD type, device, UI language, pass/fail and evidence. Do not mark done based on CI.
- Upgrade #74: books, reading position, settings, saves preserved; fresh SD: setup can be skipped, neutral profile, language/timezone work.
- Books: EPUB/TXT/XTC, Thai/English text, 2h continuous use, long navigation, dictionary and bookmarks.
- Pack selection: Off, Bible, all installed/missing packs, invalid UTF-8, corrupt index, SD failure; native Bible resume and plans.
- Today: both eras, intercalary month, missing data, cached and failed Wi-Fi forecast; no unintended networking.
- Every sleep style and scripture preview, personal BMP fallback, dark mode, 100 sleep/wake cycles; verify no periodic wake.
- Full SD, no SD boot, interrupted power and recovery: preserve reading data; no automatic format.
- Export health at start and end; record free/min/largest heap and battery before/after. Test on at least two physical devices with different SD cards.
- New users can install without developer help; verify accessibility, button labels, Thai clipping.
- No known release-blocking bugs; check source licences before redistribution.

Stable V1.0 is a separate explicit decision after recorded hardware acceptance. Optional untranslated/unavailable corpus packs are clearly labelled; do not promise complete religious data.

## V1 usability polish
Tools prioritizes Content packs, Screensaver Studio, Themes, Transfer and Settings. Each of the first three opens its picker directly; apply/back returns to the caller. Daily has Change content pack; switching off Daily returns to Tools. Pali library opens its actual SD folder, as does missing Quran EPUB fallback when the library exists. Calendar/forecast/stats shortcuts return directly instead of the intermediary companion menu. All 23 Calm options remain, reordered by frequency; carousel footer is one line shorter and most non-book menus use simpler list rows. No new corpus or SD format changes. UI acceptance on X3 pending. Complete RC78 remains the previous verified bundle until a new firmware is validated.

## Unified UI polish
Tools and Games use a two-column icon grid when screen width permits, with a bounded list fallback. Up/down moves selection in reading order; left/right switches pages. Daily puts the pack switch near the top (Bible: after resume and daily verse), using one tested mapping for labels and actions. Today includes a compact month grid when enough room remains for all action rows, with Uposatha dots from the existing data. Personalize groups all 23 existing actions into General, Home screen, Sleep & widgets; direct Tools shortcuts remain. No changes to stored content or formats. Original reader and theme variants remain; hardware appearance, button usability and runtime stability require acceptance testing. The verified RC80 bundle remains valid until a replacement is built.

## Consistent navigation and list polish
Hold Back on carousel Home to toggle Quick settings (short Back unchanged); Quick includes direct Theme, Screensaver and Content pickers. Shared two-line list treatment for Personal Content, Personalize, setup/support and Bible plans. Hold left/right in a content list to jump ten entries, with clamped endpoints; short presses unchanged. Bible plan shortcut opens the tracker directly, checks both legacy and expansion EPUB locations, and hold OK opens the selected plan book. Existing plan progress file paths are retained. Hardware acceptance remains necessary. Complete pack RC80 remains pinned until the new candidate is green.
