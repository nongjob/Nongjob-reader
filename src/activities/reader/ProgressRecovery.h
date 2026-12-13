#pragma once
#include <cstddef>
#include <string>

namespace ProgressRecovery {
// Existing binary formats: XTC 4 bytes; EPUB 4, 6, or 10 bytes.
constexpr bool validSize(size_t size, bool epub) {
  return size == 4 || (epub && (size == 6 || size == 10));
}

// tmp has been fully written and closed. Never discard the old complete file
// until a new complete canonical file exists. Backup is normally transient.
template <typename Ops>
bool promote(Ops& ops, const std::string& final, const std::string& tmp, const std::string& backup) {
  if (ops.exists(final)) {
    if (ops.exists(backup)) {
      // Interrupted transaction: retain the recovery copy if canonical is invalid.
      if (!ops.valid(final)) {
        if (!ops.valid(backup) || !ops.remove(final)) return false;
      } else if (!ops.remove(backup)) {
        return false;
      }
    }
    if (ops.exists(final) && !ops.rename(final, backup)) return false;
  }
  if (!ops.rename(tmp, final)) return false; // backup remains available
  if (ops.exists(backup)) ops.remove(backup); // canonical is now complete
  return true;
}
}
