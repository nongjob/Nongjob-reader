# Nongjob Reader SD starter files — X3

Verified baseline Build 53 (before quick reading controls):
- Firmware: https://github.com/nongjob/Nongjob-reader/actions/runs/49206916068/artifacts/16715259179
- Thai font archive: https://github.com/nongjob/Nongjob-reader/actions/runs/49206916124/artifacts/16715212066
- Thai KJV EPUB, unmodified: https://ebible.org/epub/thaKJV.epub — © 2003 Philip Pope, CC BY-NC-ND 4.0, source https://ebible.org/find/details.php?id=thaKJV . Keep all copyright information and words/punctuation unchanged; no commercial distribution.
- LEXiTRON data source and license: https://opend-portal.nectec.or.th/en/dataset/lexitron-2-0
- Existing StarDict-format archive listings: https://stardict.uber.space/misc/index.html (English-Thai and Thai-English Lexitron entries) and https://thaidictproject.wixsite.com/website/thai-dictionaries?lang=en . Third-party archive binaries were not inspected; use only after checking source license and contents. Do not assume a mirror's GPL label overrides NECTEC terms. Do not use unknown executables.

Back up the SD card, including hidden .crosspoint and .fonts. Extract font archive to the SD root, not a nested fonts/fonts directory. Duplicate families in /.fonts take precedence over /fonts. Copy original EPUB to /bible/full.epub without editing it. For independent OT/NT/reading plans use separately licensed TSV input with scripts/build_bible_epub.py; do not represent the full-book fallback as separate testaments. Extract dictionary folders under /dictionaries, one .idx stem and corresponding .dict or .dict.dz per folder, retaining .ifo, optional .syn and license. First search builds a sidecar index on SD. Select Sarabun or NotoSansThai in reader font settings; select dictionary by direction in Settings > Reader or the standalone dictionary menu.

No full Bible or dictionary text is committed to the firmware repository. A full Bible EPUB alone does not install /bible/verses.txt or plan EPUBs. Daily Verse can use its existing built-in sample or a user-provided licensed /bible.txt. Do not overwrite existing personal data. Check device navigation, Thai text, page-step behavior, boot, sleep, battery and heap before calling the firmware stable.

## Combined starter archive
The separate **Build Nongjob SD Starter Pack** action builds the two Thai font families, downloads the unmodified Thai KJV EPUB from eBible, and converts pinned NECTEC source XML to English-Thai and Thai-English StarDict files with the required license notices. The archive is published only after the synthetic index test, font-size checks, upstream download and EPUB validation succeed. It does not contain separate testament EPUBs, verse search data or reading plans. Use the latest successful artifact, not an in-progress run. No existing SD data is touched by the builder.

## When the Bible download is blocked
Use the separate `nongjob-sd-fonts-dictionaries` artifact if it successfully builds. Download the Thai KJV EPUB directly from the official translator's software page https://www.thaipope.org/tsoftware.html (EPUB link https://www.thaipope.org/modules/thai.epub), or eBible's official page. Install unchanged as `/bible/full.epub`. The complete `nongjob-sd-starter` artifact is only uploaded after a valid original EPUB is acquired.
