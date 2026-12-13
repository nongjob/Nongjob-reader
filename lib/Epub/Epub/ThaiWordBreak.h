#pragma once
#include <IndicScripts.h>
#include <Utf8.h>
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
namespace thaiWordBreak {
// THW1 + LE32 node count; 8-byte records: LE32 first child, child count,
// Thai codepoint minus 0E00, terminal flag, reserved zero. Root index 0.
inline constexpr char PATH[] = "/thai-words.bin";
inline constexpr uint32_t MAX_NODES = 2000000;
inline constexpr size_t NODE_BYTES = 8, HEADER_BYTES = 8, MAX_TOKEN_BYTES = 240;
inline uint32_t le32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
struct Node { uint32_t first; uint8_t count, letter; bool terminal; };
template <typename Read>
bool nodeAt(Read& read, uint32_t count, uint32_t index, Node& node) {
  uint8_t b[NODE_BYTES];
  if (index >= count || !read(index, b)) return false;
  node = {le32(b), b[4], b[5], b[6] != 0};
  return b[6] <= 1 && b[7] == 0 && node.count <= 91 &&
         (!node.count || (node.first > index && node.first < count && node.count <= count - node.first));
}
// Longest match at existing cluster-safe boundaries. Unknown clusters retain
// existing breaks. I/O failure never commits a partially refined result.
template <typename Read>
bool refine(const std::string& text, std::vector<size_t>& offsets, uint32_t count, Read read) {
  if (offsets.empty() || text.size() > MAX_TOKEN_BYTES || !count || count > MAX_NODES) return false;
  const auto* base = reinterpret_cast<const unsigned char*>(text.c_str());
  for (auto* p = base; *p;) if (!indic::isThai(utf8NextCodepoint(&p))) return false;
  Node root{};
  if (!nodeAt(read, count, 0, root) || root.letter || root.terminal) return false;
  std::vector<size_t> result;
  result.reserve(offsets.size());
  size_t pos = 0, next = 0;
  while (pos < text.size()) {
    Node current = root;
    size_t best = 0;
    const auto* p = base + pos;
    for (size_t depth = 0; *p && current.count && depth < 64; ++depth) {
      const uint8_t key = static_cast<uint8_t>(utf8NextCodepoint(&p) - 0x0E00);
      uint32_t lo = current.first, hi = lo + current.count;
      bool found = false;
      Node child{};
      while (lo < hi) {
        const uint32_t mid = lo + (hi - lo) / 2;
        if (!nodeAt(read, count, mid, child) || child.letter < 1 || child.letter > 0x5B) return false;
        if (child.letter < key) lo = mid + 1;
        else if (child.letter > key) hi = mid;
        else { found = true; break; }
      }
      if (!found) break;
      current = child;
      const size_t end = static_cast<size_t>(p - base);
      if (current.terminal && (end == text.size() ||
          std::binary_search(offsets.begin() + next, offsets.end(), end))) best = end;
    }
    if (!best) best = next < offsets.size() ? offsets[next] : text.size();
    if (best <= pos) return false;
    if (best < text.size()) result.push_back(best);
    while (next < offsets.size() && offsets[next] <= best) ++next;
    pos = best;
  }
  offsets.swap(result);
  return true;
}
}
