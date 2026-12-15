# RC97 distribution review — open gates

This is a technical review, not a legal opinion. CI verified compilation, reader regressions, board identity and archive assembly. It does not verify all third-party terms, corresponding source, or physical hardware.

| Item | Evidence | Status |
|---|---|---|
| Firmware source | exact commit e481bbcae2a3a8f7d6ddd40408c7c5bc676d5a24, SDK gitlink, PlatformIO configuration, patches | source reference available |
| Installed library/framework notices | scripts/build_release_license.py collects notices and source references after build | collect for both targets; inspect completeness |
| GPLv3 corresponding source | licenses/README.md and licenses/platform.txt | platform binary source obligations explicitly open; resolve before public binary publication |
| Hyphenation | licenses/hyphenation.txt, LPPL-1.3c.txt | Russian, Swedish, Ukrainian compatibility explicitly open; obtain clarification or exclude in a separately tested build |
| Fonts | licenses/fonts.txt | preserve notices; confirm converted font naming conditions |
| Content | original Starter Pack, third-party Complete archive SOURCE.txt | starter public; Complete not approved for unrestricted distribution |
| Device testing | CI #97 | X4/X4C boot, update, recovery and UX validation pending |

Public assets may contain guides, verification reports, source references and original data-only starter. Do not attach RC97 binary or Complete ZIP until the relevant distribution review is resolved. No automatic publication on build success. A subsequent release must identify the exact firmware source and matching notice/source package, preserve upstream notices, use correct board names, and make verified checksums available. Do not describe compilation as hardware validation.
