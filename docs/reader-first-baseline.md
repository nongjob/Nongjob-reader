# Reader First Phase 0/1 baseline and acceptance gates

Baseline: Xteink X3, gh_release, GitHub Actions [Build 28](https://github.com/nongjob/Nongjob-reader/actions/runs/49110067187), ce30e33a0922f454716908b7c226c0578e63ef2f, successful firmware and artifact.
- Static RAM: 68,400 / 327,680 bytes (20.9%).
- App partition: 5,018,661 / 6,553,600 bytes (76.6%); 1,534,939 bytes free.
- Target <=85% (5,570,560 bytes): 551,899 bytes net remaining.
- Full build 835.32 s, final build 345.32 s. These are CI compile timings, NOT device performance.
- Runtime free heap, largest allocation, peak page/chapter layout latency, page-turn latency and battery consumption: unmeasured; do not infer from static RAM.

Phase 1 initial patch: preserve Thai cluster boundaries on normal and emergency wrapping, keep Thai digits together, correct stale Indic tests, invalidate old section-layout caches only. This is conservative character-cluster wrapping, not dictionary-based Thai word segmentation or proof of correct glyph placement. Existing shaping and fonts remain in use.

Host verification: configure test/CMakeLists.txt and build IndicTextTest, KoreanLineBreakingTest and HyphenationEvaluationTest; run ctest with ThaiReading, Indic, Bengali, TextScan, KoreanLineBreaking and hyphenation tests. Run gh_release firmware build.

Device baseline protocol (same X3, firmware settings, SD, font and EPUBs for both builds):
- Sample ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap() on home, first chapter layout, cached chapter, repeated page turns, sleep/wake and Wi-Fi weather sync.
- Record cold open and warm open, chapter transitions and p50/p95 over 100 page turns, distinguishing render from panel refresh. Existing test/epubs benchmark fixtures can be reused; add Thai prose and mixed Thai/Latin fixtures.
- Visually verify leading vowels, above/below marks, stacked tones, sara am, punctuation, Thai numbers, missing glyphs and mixed scripts on .cpfont. Compare left and justified layout, highlights and resume anchors after cache rebuild.
- Repeat sleep/wake and book open/close 20 times; measure heap drift. Measure battery under matching reading and sleep workloads, Wi-Fi disabled except deliberate sync.
- Existing progress recovery, dictionary-based segmentation from SD, Thai justification, font fallback and measured performance work remain outstanding. Do not begin Phase 2 until Phase 0/1 acceptance gates are met.
