#pragma once

#include <FsHelpers.h>
#include <HalStorage.h>

#include <functional>
#include <string>

namespace RecentBookProgress {

inline float loadPercent(const std::string& bookPath) {
  if (!FsHelpers::hasEpubExtension(bookPath)) {
    return -1.0f;
  }

  const std::string cachePath = "/.crosspoint/epub_" + std::to_string(std::hash<std::string>{}(bookPath));
  FsFile file;
  if (!Storage.openFileForRead("RBPR", cachePath + "/progress_percent.bin", file)) {
    return -1.0f;
  }

  uint8_t data[2] = {};
  const int bytesRead = file.read(data, sizeof(data));
  file.close();
  if (bytesRead != 2) {
    return -1.0f;
  }

  const uint16_t basisPoints = static_cast<uint16_t>(data[0]) | (static_cast<uint16_t>(data[1]) << 8);
  if (basisPoints > 10000) {
    return -1.0f;
  }
  return static_cast<float>(basisPoints) / 100.0f;
}

inline std::string formatPercent(const float progress) {
  if (progress < 0.0f) {
    return "";
  }
  char buffer[8];
  snprintf(buffer, sizeof(buffer), "%.0f%%", progress);
  return buffer;
}

}  // namespace RecentBookProgress
