# Offline Bible Reader (initial integration)
Classic list Home now opens Bible with Daily Verse, Old Testament and New Testament. Existing Daily Verse and sleep source are unchanged. The testament entries open normal EPUBs using the existing reader, fonts, progress, chapter navigation and bookmarks. Cover-grid Home remains unchanged; open files through Library/File Browser if using that theme. Native verse search, favorites/notes independent of EPUB clippings, verse picker and reading plans remain future work.

Provide your own licensed translation text. No complete Bible is included or downloaded automatically. Create a UTF-8 TSV with six columns (optional header testament, book, chapter, verse, Thai, English), OT or NT, canonical reading order, one verse per row. A single language may have an empty field. Run:

    python scripts/build_bible_epub.py bible.tsv bible --language both

Copy bible/old.epub and bible/new.epub to /bible/ on SD. Choose th or en instead of both if desired. The generated chapter TOC allows book/chapter navigation via the existing reader menu. Verse numbers and anchors are included, not a dedicated verse-picker UI. Keep /bible.txt for the existing Daily Verse; this converter does not overwrite it. Rebuild EPUB cache when replacing translation data; back up notes/progress first. Actual completeness of translation data depends on your input.

CI tests the generator's EPUB structure, XML escaping and duplicate detection. On-device verification is still required.

## Reading plans
Add --plans to the generator command to create plan30.epub, plan90.epub and
plan365.epub in /bible. Each plan has independent EPUB progress, day chapters,
original verse references, and bilingual text if selected. Reading is divided
by verse counts, not a thematic plan or automatic daily completion tracker.
For a short source, fewer nonempty days are produced. Use a complete licensed
source for full-Bible plans. Existing old/new EPUB files remain supported.

## Offline verse search
Search verses opens a bilingual search keyboard (OK, EN/TH switch, DEL, SP).
Search matches exact Thai UTF-8 and ASCII-case-insensitive English in reference
or text. It scans up to 64 KiB per Next action, retains partial records across
blocks, skips oversized records, and shows one match at a time with TH/EN
toggle. Results are previews, not direct navigation into EPUB. New conversions
also generate /bible/verses.txt; if absent, search uses the existing /bible.txt
without changing it. No index or entire Bible is loaded into RAM. The native
verse favorites/notes and direct jump are still pending.

## Install a full Bible without conversion
Daily Verse works with built-in samples or /bible.txt; neither installs the complete testaments. Copy a complete licensed EPUB to /bible/full.epub on SD. If /bible/old.epub or /bible/new.epub is missing, its menu opens this full EPUB instead; choose the desired book/chapter from its TOC. Both fallback entries share the same reading position. Separate old/new EPUBs still take precedence. A Thai KJV EPUB is available directly from https://ebible.org/find/details.php?id=thaKJV (CC BY-NC-ND 4.0, Philip Pope, 2003; keep source and copyright intact). Thai Freedom Bible https://ebible.org/details.php?id=thafb is public domain but explicitly a draft translation. The firmware bundles neither. For independent testaments and plans, use the existing licensed TSV generator. Never overwrite a user's existing Bible files automatically.
