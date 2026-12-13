# Thai reading Phase 1 (initial implementation)

Build 30 baseline: 52/52 focused host tests passed; flash 5,018,803/6,553,600 bytes; static RAM 68,400/327,680 bytes. Runtime heap and page-turn latency remain unmeasured.

## Optional Thai lexicon on SD

Use a permitted UTF-8 Thai word list, one word per line, max 64 codepoints. No third-party dictionary is bundled. Build on a computer:
```
python scripts/build_thai_word_trie.py words.txt thai-words.bin
```
Copy thai-words.bin to SD root, restart, and rebuild affected book layout caches using existing cache controls (back up reading positions and notes first). Repeat after changing/removing the lexicon. This version does not automatically detect dictionary changes in cached pages. Exact Unicode spellings; include variants as needed. Longest-match segmentation applies to all-Thai parser tokens up to 240 bytes. Mixed-script tokens and unknown words retain existing cluster-safe rules; inline markup may split a word. No linguistic accuracy guarantee.

Indexed trie uses bounded random-access SD reads, not a RAM dictionary. Temporary offsets vector is bounded by token size. Missing or unreadable files preserve existing breaks; invalid node/header data aborts refinement. Cold chapter layout may be slower; benchmark before bundling a lexicon.

## Justification and fallback

Thai-containing lines cap justification at a quarter of the font ascender. Non-Thai spacing unchanged. Matched dictionary words are not split for justification; emergency wrapping remains. Protected Thai boundaries receive no tracking in the unshaped renderer. Cache format version 82.

Existing size-matched fallback mapping now prefers complete shaping coverage for Thai text. Does not automatically register another reader font; existing fallback must be configured. Legacy missing-glyph behavior retained when primary has no shaping. Per-glyph fallback unchanged. Test actual rendering and memory on X3.

## Tests

IndicTextTest exercises trie traversal, read failure, spacing cap and selection predicates. Existing Korean and hyphenation suites retained. Device checks: with/without lexicon, cold/warm open, long and mixed-script words, missing marks, page turns, sleep/wake, heap.
