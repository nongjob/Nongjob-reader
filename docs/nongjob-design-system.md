# Nongjob unified design system (X3 RC)

New global UI theme id 5, Nongjob. Persisted values 0–4 remain unchanged; the unsupported Cover Grid slot falls back to Lyra on boards without PSRAM. New settings default to Nongjob. Existing settings remain intact; select Tools > Themes > Nongjob (preview then Apply) or Settings > Display > UI Theme > Nongjob.

Shared metrics feed FreeInkUI lists, headers, controls, sheets and popups: library, file browser, settings, reader menu, network lists and other SDK screens inherit the theme. Legacy button menus use monochrome focus outlines and left alignment. The reader menu promotes font size, text settings, chapter selection and manual navigation. Home uses simpler tabs and RC82/83 direct navigation. Previous CrossPoint themes remain selectable.

No changes to EPUB parser, stored reading progress, fonts, SD structure or button mappings. Specialised custom renderers (Bible, games, sleep artwork and individual dialogs) still need individual review and hardware acceptance. Test portrait/landscape, Thai/English, night mode, keyboard, reader status, rollback and resource budget before stable release.

## Friendly E-ink polish
A tiny static book companion appears on empty Books and reading statistics when space permits. Distinct vector icons identify content, screensavers, themes, quick settings and support. Native Bible list and screensaver picker use the common focus treatment. Calendar today marker and game cards are rounded; OX uses larger drawn marks. All artwork is monochrome and asset-free. Shortcuts and data formats are unchanged. This is one cumulative firmware candidate; CI and actual X3 visual acceptance are required before repackaging.
