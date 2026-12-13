#pragma once
#include "IndicScripts.h"
#include "Utf8.h"
#include <algorithm>
namespace thaiReading {
inline bool containsThai(const char* text) {
  if (!text) return false;
  auto* p = reinterpret_cast<const unsigned char*>(text);
  while (*p) {
    if (*p == 0xE0 && (p[1] == 0xB8 || p[1] == 0xB9)) {
      const auto* q = p;
      if (indic::isThai(utf8NextCodepoint(&q))) return true;
    }
    ++p;
  }
  return false;
}
inline int justifyExtra(int spare, size_t gaps, int ascender, bool thai) {
  if (spare <= 0 || gaps == 0) return 0;
  const int extra = spare / static_cast<int>(gaps);
  return thai ? std::min(extra, std::max(0, ascender / 4)) : extra;
}
// Whole-string fallback avoids mixing fonts inside a Thai cluster.
template <typename P, typename F>
bool preferFallback(const char* text, bool primaryShapes, bool fallbackShapes, P primaryCovers, F fallbackCovers) {
  if (!containsThai(text) || !fallbackShapes) return false;
  bool complete = true;
  const auto* p = reinterpret_cast<const unsigned char*>(text);
  while (*p) {
    const uint32_t cp = utf8NextCodepoint(&p);
    if (!cp) return false;
    if (cp == '\n' || cp == '\r' || cp == '\t' || cp == indic::ZWJ || cp == indic::ZWNJ) continue;
    if (!fallbackCovers(cp)) return false;
    complete = complete && primaryCovers(cp);
  }
  return !complete || !primaryShapes;
}
}
