# Personal Edition — SD installation and data licensing

## What is included
- Existing Bible data paths, reading history and native navigation remain unchanged.
- Daily content pack selector: Off, Bible, Tipitaka, Quran, Tarot, Mindfulness, Custom. Copy an optional data folder to /content/<pack>; disable by selecting Off or another pack, remove the folder only if desired. The legacy UI retains its original Bible entry.
- Today links the old monthly calendar and seven-day forecast; cached weather is offline. Gregorian/Buddhist year can display both. Thai civil lunar dates for 2026–2027 are calculated from month lengths and checked against published anchors. Other years require a verified data import. Monthly dots indicate Uposatha when data is installed.
- Screensaver Studio: Dashboard plus 12 styles, six dedicated Bible styles, independent dark/date/weather/battery options, preview before apply, optional rotating safe static styles. Explicit Bible sleep mode remains separate from the Daily pack setting. Clock is a snapshot, not a live deep-sleep clock.
- Personal photo: copy a BMP <=1024x1024 and <=2 MiB to /sleep/personal.bmp. Existing custom-image and book-cover modes remain unchanged.

## Starter pack
The Personal Content Packs workflow builds Tarot (78 original card descriptions), 12 mindfulness prompts and a custom sample. It also fetches two Thai discourses translated by Dhiranandi from a pinned SuttaCentral Bilara revision. This is **a selected-discourse sample, not a full Tipitaka**. See SOURCE.txt and the original SuttaCentral licence. https://suttacentral.net/licensing and https://github.com/suttacentral/bilara-data/blob/published/LICENSE.md
Tarot is for optional reflection; meanings are original descriptions, not predictions; no copied deck art.

## Quran
Download a licensed official Tanzil text from https://tanzil.net/download/ (Text with aya numbers; keep the copyright block). Run:
`python3 scripts/build_personal_content.py quran-sd --quran /path/to/quran.txt`
The importer validates 114 surahs and standard ayah counts, preserves the verse strings and source notice; no translations bundled. Copy /content/quran only if you already have other packs. Arabic shaping/diacritics must be reviewed on X3 before public release. Official terms: https://tanzil.net/docs/text_license. Do not use unlicensed translations or altered text.

## Thai lunar calendar
Acquire an independently verified dataset with permission to redistribute. A CSV with columns date,phase,day,month,holy is supported: date YYYY-MM-DD, phase W (waxing) or R (waning), lunar day 1..15, month 1..12, holy 0/1. Each included Gregorian month must be complete. Run:
`python3 scripts/build_personal_content.py calendar-sd --lunar-csv verified.csv --lunar-source "Provider, version, licence and URL"`
Copy /calendar/th. The importer checks structure, not historical/astronomical truth. The starter includes calculated Thai civil calendar data for 2026–2027 with reference checks (including second month 8); outside this range it requires a verified import. Not astronomical moon phase or local temple schedules.

## Pack format
UTF-8 index.txt begins NJCONTENT1, then sorted unique id|label rows. IDs use lowercase ASCII letters, digits, underscores, hyphens (1..32); labels <=160 bytes; max 512 rows and 32 KiB. text/<id>.txt max 4096 bytes. SOURCE.txt records licences and attribution. Chunk long material into records without altering quoted religious text. Firmware scans a bounded index and caches only visible rows. No executable code. Keep filenames and SOURCE files intact.

## Acceptance gate
CI build and host regressions are necessary, not hardware validation. On X3 verify Thai/Arabic shaping, SD removal and corrupt content fallback, menu cycling with optional pages off, upgrade from #69, Bible reading position retained, weather update failure, all 19 sleep previews, deep sleep and runtime free heap. Full Tipitaka collection, calendar years beyond 2026–2027 and country-specific holiday data, Quran translation coverage and hardware verification remain release gates. Do not claim public-ready until they are resolved.

## Pack selection and recovery
The Daily content pack screen now shows the current selection and index status for each pack. Index presence does not certify every referenced text. Select Off to hide Daily; switching does not erase files. Leaving Bible for another pack switches an explicitly selected Bible sleep mode back to Dashboard; it may be reselected separately. Invalid UTF-8 and unsafe control bytes are rejected, and missing/corrupt pack data offers retry/back. No background downloads or network activity are needed for the reader.

## Extended corpora (separate optional artifacts)
The Extended Offline Corpora workflow builds the available Pali root texts from the pinned SuttaCentral revision across Vinaya, Sutta and Abhidhamma as bounded EPUB volumes. It also builds the complete numbered Arabic Quran from pinned Tanzil source and builds Thai and English Rowwad EPUBs from official QuranEnc SQLite data, preserving all 6,236 translation records and footnotes per language with original database, version, source and SHA256 records. No complete Thai Tipitaka translation is claimed. Daily Quran provides direct links to the translation EPUBs; missing files fall back to the SD browser. Tipitaka's Pali library is under /content/tipitaka/library. Tarot now has 78 distinct original geometric native card designs (not traditional illustrated reproductions), with no additional image assets. Hardware display and external artifact generation still need confirmation.
