# Nongjob native shell — migration 1

Baseline: Build Xteink X3 #92, commit 688319d2a7cefb77dc4e600b3ccb84084bdbfda8 (successful).
Target: feature/pocket-companion; no change to develop.

## Ownership
- src/nongjob/ui/ShellLayout.h: physical-inset based geometry, independent of UITheme.
- src/nongjob/ui/ShellChrome.h: native header, clock, battery, mapped physical key hints, centered text and cover-loading overlay.
- HomeCarousel.cpp: existing carousel interaction model and screen bodies now render through native chrome, not GUI or UITheme instance.
- HomeActivity: keeps existing lifetime, recent books, cover generation and legacy non-carousel fallback. The native carousel no longer retrieves legacy metrics on entry.

The carousel style preference continues to control row appearance. The underlying UI theme still controls legacy screens; it no longer changes the carousel chrome or overrides the Soft style.

## Boundaries / not yet migrated
ActivityManager remains the render-lock, power, task and activity lifecycle host. PocketCarouselModel retains page ordering, selection and modal handling; MappedInputManager remains the physical input adapter. UITheme::getCoverThumbPath remains a static cache-path helper, not a theme renderer. CompanionMenuUi row/icon primitives and the SmartSleep calendar/weather renderer are still shared. Full library, full Bible, reader, tools/settings subactivities and sleep are not replaced in this migration. No content or persistent storage schema changes.

## Verification
Existing pocket carousel host test exercises native geometry, insets, portrait/inverted hint reservation alongside existing routes. Build Xteink X3 workflow runs it and enforces resource limits. Hardware checks still required: Thai and English header, key alignment/remapping, inversion, theme independence, book cover loading and all routes. Compare RAM/Flash against #92 and retain its verified artifact for rollback. Do not treat successful CI as hardware validation or completion of OS 2.0.

## Migration 2 — native reading home and bookshelf
Home and Library page bodies now live in NativeBooksPages.cpp, with bounded layout contracts in ReaderPagesLayout.h. Home dedicates the available vertical space to the current book and reserves one compact title/metadata block and two actions. Bookshelf uses four recent covers and three bottom actions, preferring 226px thumbnails. Existing cache generation, selection, favorites, file browser and reading services remain in place. Small viewports retain the text list. Native action styling intentionally stays consistent across carousel styles; legacy themes and other carousel pages are unchanged. Test coverage includes geometry, action reachability and representative large cover dimensions. Device readability, actual source-cover resolution, heap and E-Ink ghosting remain hardware checks.

## Xteink family scope
RC94 (9d5c421bc7b367c6197fbb8a13c94a1622adde70) passed the existing X3 CI. Nongjob targets X3 and X4 (shared ESP32-C3 build, board tag x4) and X4 Classic (ESP32-S3 build, tag x4c). X4 Pro and other models are explicitly outside the maintained build/release matrix. Retain upstream PlatformIO environments for source compatibility, not support claims. Existing Complete RC pipeline retains the original X3 artifact; separate X3/X4 and X4C evaluation artifacts have clear names, SHA256 and board identity/static memory reports. X4C uses its own target and size report, not the X3-specific budget. Neither successful compilation nor a board tag establishes physical-device compatibility. Native carousel remains gated to button-driven portrait devices; touch/landscape fallback is unchanged. No public binary distribution or expansion of the public RC93 preview until device validation and license/source obligations are resolved.
