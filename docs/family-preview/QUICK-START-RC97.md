# Nongjob OS — RC97 Xteink Family | Download & setup

**Public beta recruitment · CI passed · hardware validation pending · X3, X4, X4 Classic only**

## 1. เลือกรุ่นเครื่อง / Choose your model

| Model | Download for controlled evaluation | Status |
|---|---|---|
| Xteink X3 | [X3/X4 evaluation ZIP](https://github.com/nongjob/Nongjob-reader/actions/runs/49541903950/artifacts/16880419137) | CI passed; hardware checks still required |
| Xteink X4 | [X3/X4 evaluation ZIP](https://github.com/nongjob/Nongjob-reader/actions/runs/49541903950/artifacts/16880419137) | Same C3 target; hardware checks pending |
| Xteink X4 Classic (X4C) | [X4C evaluation ZIP](https://github.com/nongjob/Nongjob-reader/actions/runs/49541903950/artifacts/16882585179) | Separate S3 target; hardware checks pending |
| X4 Pro / other devices | None | Out of scope |

These are GitHub Actions artifacts, not permanent public binary release assets. A GitHub account/sign-in may be required. If direct artifact links do not work, open [successful RC97 CI](https://github.com/nongjob/Nongjob-reader/actions/runs/49541903950) and scroll to Artifacts. Artifacts expire 15 March 2027. **Do not install X4/X4C before confirming model-specific update and recovery procedure with the maintainer.** Successful compilation is not proof of device compatibility.

## 2. ชุดข้อมูล / Content

- [Universal Starter Pack](https://github.com/nongjob/Nongjob-reader/releases/download/nongjob-v2-family-preview02/Nongjob-Universal-Starter-Preview02.zip): optional original Tarot reflections, mindfulness, custom sample, calculated Thai civil lunar calendar 2026–27; no firmware or external scripture translations. No sign-in expected for public release assets.
- [Complete RC97 evaluation archive (X3 only)](https://github.com/nongjob/Nongjob-reader/actions/runs/49541903950/artifacts/16880893224): not an X4C install pack, not cleared for unrestricted redistribution. Do not redistribute as a public mirror. It contains third-party content with source-specific terms. Bible is separated in OPTIONAL-BIBLE-NONCOMMERCIAL. No complete Thai Tipitaka translation; Arabic display not yet certified. Keep source notices.

## 3. ก่อนติดตั้ง / Before installing

1. Confirm exact model on device, prior firmware, and a known working recovery path. Do not use the third-party unlocker on USB-locked devices with this fork. Do not cross-flash C3 and S3 files.
2. Charge device and back up the entire SD card including hidden .crosspoint, books, reading positions, bookmarks and settings. Keep a known-good firmware.
3. Download the correct evaluation ZIP, unzip it, and compare SHA256 of the binary with the included SHA256SUMS.txt. The public RC97-VERIFICATION.json also records the exact CI archive hash and firmware hash. Do not use a mismatched file.
4. For an eligible X3 with the known compatible SD update flow only: copy the verified Nongjob-X3-X4.bin to SD root as firmware.bin; choose Tools > Settings > General > SD Firmware Update > firmware.bin. Never interrupt power. If the flow differs or the update rejects the image, stop. Do not guess a flash offset.
5. X4/X4C: coordinate recovery and device-specific procedure in the feedback thread before installation. Do not assume the X3 menu or flashing method applies.
6. Optional Starter Pack: extract and merge only content/ and calendar/ into the SD root. Preserve SOURCE.txt, existing Bible data, fonts, books and settings. Do not format.
7. For eligible X3 Complete evaluation only: unpack outer Actions ZIP and inner Complete ZIP. Follow the included INSTALL-TH/EN instructions. Keep DOCUMENTS and checksums on your computer. Do not distribute the bundle to others without checking every content licence.
8. If anything fails, stop and use the confirmed recovery method and known-good firmware, then restore SD backup as needed.

Thai summary: เลือกไฟล์ให้ตรงรุ่น สำรอง SD ทั้งหมดรวม .crosspoint ตรวจ SHA256 และวิธีกู้คืนก่อนอัปเดต รุ่น X4/X4C ยังต้องยืนยันขั้นตอนกับผู้ดูแลก่อนลงจริง ห้ามใช้ Unlocker กับเครื่องที่ล็อก USB ห้าม Format การ์ด

## 4. ส่งผลทดสอบ / Feedback

[Community feedback thread](https://github.com/nongjob/Nongjob-reader/pull/1). Please report exact model, RC97 commit, previous firmware, language/theme, SD type (optional), steps, expected vs actual result, frequency, and UI suggestion. Redact personal data, Wi-Fi credentials and private books. Check Thai marks, page turns, cover brightness, button mapping, battery, sleep/wake and recovery.

Source: [exact RC97](https://github.com/nongjob/Nongjob-reader/tree/e481bbcae2a3a8f7d6ddd40408c7c5bc676d5a24). Build: [CI #97](https://github.com/nongjob/Nongjob-reader/actions/runs/49541903950). Independent community fork; upstream CrossPoint and third-party credits retained. Not Stable.

Public binary release is not cleared by the existing CI. See [license review](https://github.com/nongjob/Nongjob-reader/blob/release/xteink-family-preview02/docs/family-preview/DISTRIBUTION-REVIEW.md).
