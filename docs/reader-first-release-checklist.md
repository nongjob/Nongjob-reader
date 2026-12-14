# Reader First Edition release checklist

Scope: selected Final Master Plan only, branch feature/pocket-companion, Xteink X3. No merge develop. Target Flash <=85%; SD-first; preserve existing reader. A checked CI gate is not hardware acceptance.

- [x] Build 33: 72/72 host tests, firmware success; 5,021,031 B flash, 68,416 B static RAM.
- [ ] Phase 0/1: physical Thai rendering, actual font fallback, lexicon integration/latency, recovery power-loss test, page/chapter timing, runtime heap and battery gates.
- [ ] Phase 2: per-book typography/profiles/margins/weight, reading menu/search, dictionary integration, highlights export, time remaining, CBZ experimental only if resource-safe. Audit and reuse existing functions.
- [ ] Phase 3: Bible entry point, SD EPUB generator introduced; CI and device checks pending. Add verse navigation/search, favorites/notes and reading plans/progress. No unlicensed translation data.
- [ ] Phase 4: library collections/favorites/tags/filter and stats using existing index/session log.
- [ ] Phase 5: Modern/Classic UI, Quick Settings, remapping, Thai/English.
- [ ] Phase 6: shared sleep/verse/weather existing; widgets/preview/calendar/location/7-day forecast pending.
- [ ] Phase 7: OX, simulated Blackjack, Sudoku, save/score.
- [ ] Phase 8: extend existing web control, secure on-demand network.
- [ ] Phase 9: backup/restore, OTA, safe mode, diagnostics, cache/refresh/heap/flash/battery validation.
- [ ] Release candidate: selected features implemented or clearly deferred with reasons; build/tests pass, changelog/install/rollback and artifact; hardware checklist.
- [ ] Final Stable: physical X3 acceptance verified. Never substitute CI static RAM for runtime heap.

Track actual branch head and CI each run; avoid duplicate work, canceling an active build or overwriting concurrent commits. Existing automation should resume here and update this checklist with evidence.

## Device feedback: Build 32 Thai UI
User reports Bible works but Thai menu text appears as strange characters.
Built-in Ubuntu UI faces and SD reader fonts have separate coverage.
Automatic Thai UI selection for Default and SD-ready font packaging are
added; CI and physical Thai menu verification pending. Keep this issue
open until actual X3 menus are readable. Missing SD fonts still require installation.

### Built-in Thai UI — acceptance pending
Generate the five regular/bold UI bitmap faces with pinned Sarabun Thai glyphs
before the CI firmware build. Verify all Thai menu codepoints at generation.
This is basic bitmap coverage, not full OpenType GPOS; existing SD shaping
remains preferable. Confirm Flash <=85%, Thai menus, mixed Bible references,
Buddhist date, stacked marks and no-SD-font boot on a physical X3 before
marking this issue resolved. Local builds must run the generator first.
CI concurrency now preserves the running measurement when another commit arrives.

## Pocket Companion increment
Settings > General > Pocket Companion adds a monthly calendar (BE/CE),
recent reading time (bounded 64 KiB log tail; not full history), cached
7-day forecast with city presets and three games (OX vs simple computer,
simulated Blackjack, one Sudoku puzzle with digit permutations). Wins saved
on SD; game resume, full history/goals/streaks and more Sudoku puzzles remain
pending. Weather retains manual custom location until user explicitly selects
a preset; no new background network task; older 3-day caches still work.
UI and heap/device testing pending; five pure model tests added.

## Bible plan and game resume increment
30/90/365-day sequential Bible EPUB plans, independent reader progress,
menu access and generator tests added. Full licensed translation still
required; no automatic day-completion tracker, verse search or native notes.
Game state is saved with scores after moves and restored with range/deck/fixed
cell validation. Two host restore tests added. CI and hardware gates pending.

## Thai library and Bible search increment
Thai library fold retains vowel/tone marks and searches contiguous text by
substring; fold version 6 forces index regeneration while preserving arrival
history. A bilingual search-only keyboard is used in Thai Library UI and Bible
search. Bible search supports the existing SD text and generated verses.txt,
64 KiB per action, bounded record buffer, and bilingual previews. No direct
EPUB verse jump, native notes/favorites, or whole-book EPUB search yet.
Added LibraryTextTest to CI plus two BibleSearch tests and generator test.

## Streaming EPUB search
Reader menu/More > Search book uses the shared Thai/English search keyboard,
then scans XML text one spine at a time with a fixed-size streaming matcher.
First match per spine, up to 24, jump to block ID where available or chapter
start. Skips malformed/over-1 MiB spines and reports incomplete results.
No persistent whole-book index; ASCII case/whitespace folded, Thai exact.
No cross-paragraph matching or full CSS visibility analysis. On-device
memory, responsiveness and navigation must still be tested. Reuse the
concurrent commit's Bible search and Thai library search instead of duplicating.

## Modern Home — button-board increment
Build 41 verified firmware and regression CI at bd1cc5a; flash 5,069,641 B, static RAM 68,424 B. Modern Home on Lyra (including Cover Grid fallback) uses a two-column menu on portrait button boards only when the safe area fits every tile. Existing cover/progress, Bible, library, file transfer, settings and optional plugin/OPDS routes retained. Adds direct Pocket Companion and Reader settings shortcuts. Classic, touch and insufficient-space layouts keep the legacy menu. No new timer, asset or network work. Two layout regression cases added to ReaderSessionTest; new CI pending. Physical X3 verify every selection including optional slot, Thai/English labels, night mode, return from Pocket Companion, and Classic theme. Full Quick Settings, verse/weather widgets and hardware acceptance remain open.

## Bible journal increment
Build 42 passed firmware and regression CI at e766ba0. Bible search result > Select opens Search / Save favorite / Verse note. Saved verses on Bible Home reopens append-only SD journal /.crosspoint/bible-journal-v1.txt in original order, TH/EN preview, Next and First. Notes use existing bilingual keyboard, 144-byte limit. Bounded 64 KiB scan per action, checksummed newline-terminated records, skips torn/oversized entries. Source files unchanged; no removal, edit, deduplication, reverse listing or direct EPUB jump yet. Three host cases added; actual build and hardware acceptance pending. Back up journal with personal SD data; never redistribute saved licensed verse text. Physical test: save bilingual verse, note, restart, inspect saved list, simulate interrupted append on disposable test SD, confirm next valid record remains readable.

## Reading stats and goals increment
Pocket Companion > Reading Stats now shows today's time, seven-day time, current streak (up to 31 calendar days; yesterday allowed if no reading today), unique recorded documents crossing 100% in the last 31 days (32 document cap), and configurable 15/30/45/60/90/120-minute daily goal. Goal persists separately at /.crosspoint/reading-goal-v1.json; Confirm cycles it. Existing session log is read-only and never uploaded by this screen. Reads at most 64 KiB, uses local midnight boundaries including DST, flags truncated/invalid history or cap; not all-time completed books. No background work. Four focused regression cases added, CI and X3 acceptance pending. Check midnight/DST, invalid clock, long/corrupt log, goal persistence and no changes to sync history.

## Bible plan completion tracker
Build 43 rerun passed: 129/129 focused C++ tests plus Bible generator; flash 5,074,787 B (77.4%), static RAM 68,424 B. Combined staged Reading Stats increment dd3481d with separate Bible Home > Plan progress. Manual day checklist for nominal 30/90/365-day full plans; independent SD files, count/percentage bar, next unmarked day and cached EPUB percentage where available. Does not infer daily completion from byte progress. Short source datasets can generate fewer chapters; checklist represents nominal full plan length, not generated chapter count. No marks allowed without installed plan EPUB; corrupt records are not overwritten. No unmark or automatic chapter jump yet. Three focused tests added. Device test: mark day, return/reopen, verify persistence and independent plans, verify missing EPUB and damaged-record handling. No changes to source Bible or reader progress.

## X3 owner feedback on Build 42 — priority fixes
Owner: Bible reading text too small, cannot find games, Thai reader generally OK except upper vowels (ี ื ั) collide with tone marks. Modern UI not yet tested. Build 44 passed 136/136 focused C++ tests plus Bible generator, flash 5,079,281 B, static RAM 68,424 B. New increment: larger bilingual Daily Verse using UI_12, extra line spacing, paginates instead of shrinking long verses (Confirm reads next page, then random); larger verse-search preview, still bounded preview. EPUB reader size remains user-configurable. Settings root exposes Games & tools for all themes; existing General and Modern Home entry retained. Thai unshaped bitmap path tracks upper mark extents per consonant in both drawing orientations; no change to shaped GPOS path; Thai UI hard wraps keep protected clusters together. Add two Thai mark tests and enable existing CombiningMarkAnchorTest in firmware CI. Actual X3 test: กี่ กื้ กั้ กิ๊ กึ๋ with several reader sizes and both built-in/SD fonts, verify top marks do not clip or collide with preceding line, then test long bilingual verses, games entry and navigation. If shaped SD font still overlaps, inspect actual font and GPOS/shaping path; do not declare Thai rendering fixed from CI alone.

## Owner UI feedback: Home, cards, keyboard
Add Games, Calendar, Weather, Reading Stats as direct button-board Home entries (paged when space is limited); Games opens only the three selected games. Cover Grid has a single Games & tools entry; touch list keeps existing settings route. Existing quick Reader shortcut retained on modern layout. Blackjack displays actual rank/suit cards, dealer hole card face-down until settlement, no asset files or animation; v2 score file stores suits, v1 ranks migrate deterministically on restore. Grouped two-stage Thai/English search/notes keyboard: choose row, select, choose key, select; Back returns to rows. OK/language/delete/space in first row. Does not replace unrelated Wi-Fi/password keyboards. Device test all Home entries with and without optional plugin slot, cover grid, card ranks/hole card/resume, Thai and English search and note entry. New CI pending.

## Modern Calm Home and sleep dashboard increment
Build 46 passed 145/145 focused C++ tests plus Bible generator; flash 5,084,125 B (77.6%), static RAM 68,424 B. Home on supported portrait button-board Lyra uses cached weather, reading goal and verse preview cards, adaptive paged shortcut grid and existing cover/progress. Snapshot loaded on Home entry only; no timer/network. Settings > Display > Calm dashboard widgets: four presets, eight individually toggleable sleep widgets, dark/light, BE/CE, home widget toggle, preview. Sleep uses existing Daily Dashboard mode, shared weather cache and daily verse source, reading stats and manual Bible plan files; no change to selected sleep mode. Compact cards omit detail when space is tight; calendar falls back to date when grid cannot fit, verse is preview, plan totals may be unavailable. Full detailed calendar, verse and forecast remain accessible in companion. Existing classic/touch/cover-grid Home retained, no new graphics assets. Two layout tests added. Physical acceptance: choose each preset, toggle each widget, verify preview vs actual sleep in light/dark and BE/CE, invalid clock/no SD/no weather, no clipping, Home widget toggle and menu pages, battery/heap. Pending CI and physical X3. Full UI redesign, per-book profiles, complete quick settings, web management and other master-plan work not declared complete.

## Approved Minimal UI direction
Owner selected airy monochrome concept, large clock, simple icons and uncluttered list instead of boxed dashboard and decorative graphics. Build 47 regression 147/147 passed, firmware failed due ambiguous Forecast type/group at SmartSleepDashboard.cpp:336; qualify group. Modern portrait button Home now uses clock/date and compact weather/goal line when Home widgets enabled and space permits, paged single-column icon rows, recent title/progress without cover art, no new bitmap assets; existing navigation indices and all shortcuts retained. Verse remains accessible in Bible; Home verse preview no longer shown in the minimal list. Calm sleep preset defaults to clock/date/battery/weather, centered clock scaled from existing face, unframed status line; other selectable widgets/presets remain, separators replace boxes. Existing saved custom masks are preserved. No new timer or Wi-Fi; clock is snapshot, not live in deep sleep. Classic and cover-grid remain. New page layout test; CI and physical X3 acceptance pending. Check Thai long labels, row focus and all menu routes, narrow displays, all widget presets and no clipping; this increment does not claim all screens or final stable completed.

## Build 48 compile repair
Build 48 host regression passed 148/148; firmware failed at SmartSleepDashboard.cpp lines 203, 323, 340: mixed int/long initializer-list deduction and Weather type/widget name collision. Use a single explicit 64-bit clock scaling helper and qualified widget masks; rename cached weather/forecast types. Add one clock scale boundary regression. Minimal Home no longer reads unused daily verse from SD. No feature deletion or theme rollback. Full firmware CI and physical acceptance still required. Last verified firmware remains Build 46. No claim of final stable.

## Build 49 verified and plan correction increment
Build 49 at 2d61bb93cbcb25493897ca7b9a21e4c6589cfe68 passed firmware and 149/149 focused host tests plus Bible generator; flash 5,096,297 B (77.8%), static RAM 68,424 B; artifact 16704469967, run 49183400367. Compared with Build 46 flash +12,172 B, static RAM unchanged. Bible plan tracker now permits correcting a marked day using Confirm on that day; same atomic replacement and corrupt-record protection, no format change. Confirm on unmarked day still advances to next incomplete day. One new regression; CI pending. Hardware check mark, navigate back, undo, reopen and confirm independent plan state. Direct day-to-EPUB jump and other master-plan gates remain open.

## Owner feedback after Build 49 — UI and input increment
Build 50 passed firmware and 150/150 focused tests; flash 5,096,323 B, static RAM 68,424 B. Independent Home menu theme persisted in existing dashboard preferences (System / Minimal / Large cards, default Cards), uses same actions on supported portrait button boards even if system theme differs. Home distinct vector icons for Games/Calendar/Weather/Stats, no image assets. New Cover sleep widget, Reader focus preset includes clock/date/battery/cover/verse/weather; uses existing cached thumbnail only and falls back to title/progress if unavailable. Existing custom masks retained. Replaces row-first bilingual search/note keyboard with direct QWERTY / Thai Kedmanee-inspired character rows, side up/down and front left/right, wrap across rows, shift/language/delete/space/OK, hold Confirm submits. Two host cases added; firmware and hardware pending. Other menu screens not yet converted, split and standalone dictionary/translation remain pending. Existing StarDict engine is present; use licensed SD dictionaries. No changes to source books, reading position or system theme.

## Split Blackjack and offline dictionary entry
One split into two hands for matching point values (including ten-value cards). Split aces receive one card each; no resplit, double down, insurance or betting; dealer stands on soft 17. Both hands displayed, current hand marked, individual results and net-round outcome; scores count winning net rounds. Score file v3 replays bounded action log and migrates v1/v2 rank/suit state. Two host tests cover independent hands, replay, split aces, equal-value tens and invalid actions. Home button-board menu adds Dictionary / Translate; discover installed StarDict folders and select a dictionary, enter Thai/English word or exact dictionary phrase using QWERTY, existing indexed offline lookup and definition viewer. No bundled licensed data, no arbitrary sentence machine translation, no new network service. Reader selection continues existing dictionary path. Dictionary cards reachable on supported button Home; other boards use existing reader dictionary. Physical checks: split, hit/stand both hands, ace split, reboot mid-split, compare cards/results, select Thai-English and English-Thai dictionaries and inspect missing-data/error handling. Firmware CI pending.

## Independent menu style extension
Bible home and Companion/Games/Weather-city menu now use the separately stored System, Minimal or Cards preference, with large card rows and distinct lightweight line icons for Bible, bookmark, calendar, weather, games, cards, Sudoku, search and stats. Dictionary also reachable from the full Pocket Companion menu on Cover Grid and Settings. Existing system menu style preserved. Not a conversion of every reader/system settings screen. Verify icon labels, small-screen scrolling, long Thai labels and selection on X3. No system theme mutation.

## Build 51 verification
Build 51 at b1a36992aac2232291c8611bfc246e780a0b274f, run 49199474558, passed firmware and 152/152 focused host tests. Application flash 5,098,963 B (77.8%), static RAM 68,424 B; versus Build 50 flash +2,640 B, RAM unchanged. Split/dictionary/card-menu checkpoint 4b9b06c57cf55a0a949ee4138b2f3526e83e7b69 is subsequent unverified code, not part of Build 51. Physical acceptance remains pending.

## Owner feedback after Build 52
Build 52 verified 154/154 tests, firmware 5,107,501 B (77.9%), static RAM 68,424 B; artifact 16713598206. Restore original System menu default for new preferences (preserve existing explicit selections); System, Minimal, Large Cards, Cover Focus selectable, new Home modes show cached/generated recent cover and title/progress within available space. Boot/default sleep replace CrossPoint mark with simple three-circle monochrome mouse silhouette and Nongjob Reader title; no additional bitmap. Display > Sleep Screen > Daily Verse dedicated snapshot clock/date/battery/verse without changing dashboard widgets. Bible OT/NT missing-data error now gives explicit SD path; full.epub fallback both entries share full-book TOC/progress, separate files take precedence, no licensed text bundled. EPUB manual page step 1/5/10/chapter, reader list menu and Reader settings; use existing bounded queued navigation across section transitions, automatic page turning unchanged. TXT/XTC not extended in this increment. Sarabun and NotoSansThai SD font generation config expands sizes 8–28; existing built-in Noto Sans still 12/14/16/18, generated SD fonts not yet supplied. Physical and CI acceptance pending. User requested pause between instructions; do not resume automation.

## Build 53 verified; quick reading controls
Build 53 passed firmware and 155/155 host cases plus Bible generator; flash 5,105,989 B (77.9%), static RAM 68,432 B; artifact 16715259179, run 49206916068. Thai font workflow run 49206916124 passed with artifact 16715212066. Place the included fonts directory on SD, avoiding duplicate hidden family directories overriding visible ones. New EPUB menu puts Font Size and Manual page step first. Font Size opens existing live preview on the Size tab with current size selected, saves selection; toolbar More shows size and supports page-step picker instead of silently dismissing. No new font renderer or changes to book format. CI and physical acceptance pending. Per-book profiles, native Bible verse picker, sentence translation, library management, web manager, backup and runtime validation remain separate. SD Starter guide uses external licensed sources; no claim that data is bundled or downloaded. User-controlled development only.

## SD Starter Pack build increment
Preserve the concurrent quick-reading-controls commit fa5cb577. Add an independent SD starter workflow: synthetic StarDict conversion regression, Thai font families, original Thai KJV EPUB, two plain StarDict dictionaries from pinned NECTEC XML, copyright notices, install instructions and checksums. Upstream data acquisition, conversion and firmware compatibility are not yet verified; only claim availability when the starter action succeeds. Existing Build 54 is left running (firmware workflow cancel-in-progress false). No changes to firmware source in this commit; no automatic development task resumed.

## Starter pack download repair
Starter run 49213434793 generated all 34 Thai font files but failed before dictionary conversion due HTTP 403 from official eBible EPUB endpoint. Build and upload fonts/dictionaries independently with checksums before trying the original Bible; alternate official translator download https://www.thaipope.org/modules/thai.epub only, validate EPUB and record actual source. If both sources fail, the separate data artifact remains available and the full pack action fails visibly; manual publisher download is needed. Do not claim independent testament, plans or search data. Quick-control Build 54 and combined Build 55 were already running/queued; no source changes or force push. CI pending.

## Build 56 verified and reader-first expansion
Build 56 passed 155/155 regression and firmware CI, application flash 5,106,793 B (77.9%), static RAM 68,432 B, artifact 16719235656. SD Starter run 49214009495 passed: 34 Thai font files, English-Thai 52,989 headwords, Thai-English 32,356 headwords, original Thai KJV EPUB, artifact 16717873155. New EPUB reader profile menu supports opt-in per-path settings (font, size, line/word/character spacing, alignment, margins, indentation, paragraph spacing, focus, manual step, hyphenation), three explicit reusable slots A/B/C, SD JSON version and key validation, save at reader exit/sleep, restore previous defaults on normal exit. Corrupt/colliding files not overwritten. Path rename changes identity; sudden power loss before exit can retain temporary global settings, not a fully isolated crash-safe settings architecture. Bible expansion separate workflow acquires official Thai KJV and WEB VPL archives, retains original Thai wording/punctuation and attribution, creates two testament EPUBs, three reading plan EPUBs, native book/chapter/verse index, full search and sampled daily text under /bible/kjv-v1/. Existing custom paths take precedence; original full EPUB remains fallback. Native picker opens generated matching EPUB with explicit spine and verse anchor; validate index bounds and partial input, no full Bible resident in RAM. Data acquisition/converter and firmware CI unverified until respective jobs succeed. Physical acceptance: reflow and positions, save/restore on two books, missing fonts, sleep/reboot, three slots, corrupt file; verify OT/NT, exact anchors (first/last, Psalm 119 and John 3:16), search and plan coverage, no personal data overwritten. Native picker requires matching expansion pack. No automatic development task resumed. Remaining translation, library organization, web manager, backup and physical X3 validation.

## Owner redesign request after Build 64
Build 64 passed 157/157 host cases, Bible generators and backup self-test, flash 5,129,513 B (78.3%), static RAM 68,432 B. New increment: Settings > Display > Theme packs & widgets > Theme packs offers Original, Paper, Studio, Bookshelf, Midnight applying system theme + menu layout + sleep widget preset together; existing independent settings retained. Existing rendering engines reused; not a full new renderer or full-screen graphical theme preview. Native Bible OT/NT and book/chapter/verse route uses generated per-chapter TXT files with bounded one-verse reads, Thai/English/both toggle and pagination. New Bible expansion pack required; 30/90/365 plan EPUBs remain for now; native reader does not yet persist reading position or link saved verses/search results. Reader menu adds typed dictionary/translate lookup, exact phrase/word glossary only, no online semantic translation. Calendar gets large localized month title and selected date, forecast large temperature and aligned date/high/low/rain columns; cache unchanged. CI and physical X3 checks pending. No merge develop.

## Pocket OS Concept V2
Default on button-only portrait device: six-page Books/Bible/Calendar/Weather/Games/Tools carousel, left/right page cycling, up/down row cycling, remembered row during Home lifetime, confirm and hold-to-resume. Existing legacy home remains via Theme packs & widgets > Carousel home Off. Native TXT Bible resume persisted on back/exit/sleep, chapter index and installed expansion required. Favorites direct entry, existing game states and old Bible menu preserved, tools retain both plugins and OPDS when available. Quick settings contains night mode, display refresh, reader settings, Wi-Fi transfer, theme and settings. Weather home reads cache; explicit Update forecast uses existing Wi-Fi selector and guarded HTTPS fetch, reports success/failure, retains prior cache on failure and turns off radio when it was opened for this operation. Theme packs reuse existing rendering, no new font assets or animation. Home recreated after pack selection. No merge develop. Host model test added; actual UI, button mapping, battery and runtime heap still require X3 tests.

Carousel appearance presets now include Soft, Classic, Pixel, Editorial, Ink and Night; existing five presets remain selectable. The new presets store a validated style and apply the related existing system/menu/sleep theme; Night applies existing global inversion except when a physical switch owns it. No new font assets or independent renderer. Scrollable theme pack picker lists all 11. Physical display comparison and theme persistence still require acceptance testing.

## Pocket OS V2.1 usability polish
Localized tab labels and directional hints; long right opens direct page chooser, long left returns to Books, existing hold Confirm resumes reading. More descriptive icons, explicit empty library state, title/author and progress, bounded row viewport, full-refresh command, and in-device illustrative theme preview before applying. No changes to book formats, SD paths, saved game data or legacy menu access. Theme preview is a sample and not a screenshot of each entire page. UI acceptance remains hardware-dependent.

## Personal Edition phase 1
Daily pack setting (Off/Bible/Tipitaka/Quran/Tarot/Mindfulness/Custom), optional Games, Today replaces separate calendar/weather carousel tabs; old Calendar and Forecast remain accessible. Gregorian and Buddhist year options, Thai lunar data loader uses verified per-month local records, explicitly reports missing data rather than estimating. Existing Bible unchanged. New content reader uses capped index and per-entry text, no executable plugins or network needed. Full religious corpora, validated lunar data and sleep studio follow separately; not implied by this commit.

Personal Edition phase 2: Screensaver Studio offers Dashboard plus 12 distinct lightweight styles and six Bible layouts, preview before applying, optional dark and date/weather/battery, optional static-style selection on sleep (no periodic wake), fixed /sleep/personal.bmp with bounded dimensions and safe missing-file fallback. Original system sleep modes remain. Explicit Daily Scripture mode continues Bible even when the Daily carousel is hidden; dashboard masks Bible widgets unless Bible pack chosen. Actual display and battery acceptance still required.

Personal Edition phase 3: fixed host Werror, bounded streaming content index, daily preview, monthly Uposatha markers when data exists, validated SD builder with 78 original Tarot cards and 12 reflection prompts, optional pinned CC0 Thai discourse sample, user-import Tanzil and verified lunar CSV, source notices and SHA256 manifest. Full Tipitaka, Quran translations and verified lunar dates not bundled. See docs/personal-edition.md.

Personal Edition phase 4: independently calculated Thai civil lunar dates for Gregorian 2026–27 from known month lengths and factual anchors cross-checked with Thai PBS and published 2027 calendars; month 88 handled correctly. No proprietary source text/art copied. Monthly parser now reads once per page and rejects incomplete/corrupt months. No astronomical phase accuracy or future years implied. New SD artifact includes 24 months of data.

## V1.0 release candidate
Fresh-SD onboarding, optional neutral usage profiles, manual support/health export with no device identifiers, confirmed reset limited to Personal Edition preferences; CI enforces 25% static RAM and 85% Flash. Existing files retained. Hardware acceptance remains required; see docs/nongjob-v1-release.md.
