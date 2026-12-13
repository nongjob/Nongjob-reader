#pragma once
#include <HalStorage.h>
#include <Logging.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include "ProgressRecovery.h"

namespace ProgressFile {
inline int readExact(const std::string& path, uint8_t* data, size_t capacity, bool epub) {
  HalFile f;
  if (!Storage.openFileForRead("PRG", path, f)) return 0;
  const size_t size = f.size();
  if (size > capacity || !ProgressRecovery::validSize(size, epub)) return 0;
  return f.read(data, size) == static_cast<int>(size) ? static_cast<int>(size) : 0;
}

inline int readRecoverable(const std::string& cachePath, uint8_t* data, size_t capacity, bool epub) {
  const std::string final = cachePath + "/progress.bin";
  const int size = readExact(final, data, capacity, epub);
  if (size) return size;
  const int recovered = readExact(final + ".bak", data, capacity, epub);
  if (recovered) LOG_INF("PRG", "Recovered reader position from interrupted save");
  return recovered;
}

// Keep the previous complete position during FAT remove/rename operations.
// A half-written temporary file is never used for recovery. Same file format.
inline bool writeAtomic(const std::string& cachePath, const uint8_t* data, size_t len) {
  const std::string final = cachePath + "/progress.bin";
  const std::string tmp = final + ".tmp";
  const std::string backup = final + ".bak";
  {
    HalFile f;
    if (!Storage.openFileForWrite("PRG", tmp, f) || f.write(data, len) != len) {
      LOG_ERR("PRG", "Could not write complete progress temp");
      return false;
    }
    f.flush();
    if (!f.close()) return false;
  }
  struct StorageOps {
    bool exists(const std::string& path) { return Storage.exists(path.c_str()); }
    bool remove(const std::string& path) { return Storage.remove(path.c_str()); }
    bool rename(const std::string& from, const std::string& to) { return Storage.rename(from.c_str(), to.c_str()); }
    bool valid(const std::string& path) {
      uint8_t bytes[10];
      return readExact(path, bytes, sizeof(bytes), true) != 0;
    }
  } ops;
  if (!ProgressRecovery::promote(ops, final, tmp, backup)) {
    LOG_ERR("PRG", "Could not promote progress; recovery copy retained if available");
    return false;
  }
  return true;
}
}
