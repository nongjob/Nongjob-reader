# Reader First phase 1: recovery and performance instrumentation

Baseline Build 30: 5,018,803 bytes flash, 68,400 bytes static RAM, 52 tests.
Build 32: 56 focused host tests passed; firmware measurement pending at time of preparation.

Progress writes retain a transient .bak file until a complete temp file is promoted. EPUB and XTC readers accept existing binary sizes and can read the backup after an interrupted rename. They do not trust an unfinished temp file. FAT/card corruption, file content corruption of an otherwise valid length and deliberate cache removal are not repaired by this change. Back up SD data before power-loss testing. The old binary format is unchanged; no persistent backup in the usual successful path.

Page loading reads the existing five contiguous section LUT pointers together and validates offsets before seeking. No additional resident page cache is introduced. Progress saves skip intermediate chapter-size estimates when the visible anchor is stable; changed position and final count are still saved. The existing background build, font prewarm, refresh and button scheduling remain unchanged.

Debug RPF logs report chapter cache lookup, time to first ready page in the incremental build path, page load and render time, free heap, largest allocation and minimum free heap since boot. Render timing includes the existing renderer's display work; these are not yet device benchmarks. Use serial debug logs in a logging-enabled build, compare identical font, book, SD and refresh settings across builds. Measure p50/p95 and heap after repeated open/close; record battery separately. No new background tasks, network calls, or allocations proportional to chapter size.

Run focused CI tests including ReaderSessionTest (fake filesystem transaction failures). Physical card fault injection, all progress consumers, cold/warm EPUB open and E-Ink refresh remain to be verified. Do not begin phase 2 before the phase 1 quality gates.
