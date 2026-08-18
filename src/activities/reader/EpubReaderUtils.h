#pragma once

#include <Epub.h>
#include <HalStorage.h>
#include <Logging.h>

#include <algorithm>
#include <optional>

#include "ProgressFile.h"

namespace EpubReaderUtils {

inline void saveProgressPercent(const Epub& epub, int spineIndex, int pageNumber, int pageCount) {
  if (pageCount <= 0 || spineIndex < 0 || pageNumber < 0) {
    return;
  }

  const float chapterProgress =
      std::clamp(static_cast<float>(pageNumber + 1) / static_cast<float>(pageCount), 0.0f, 1.0f);
  const float percent = std::clamp(epub.calculateProgress(spineIndex, chapterProgress) * 100.0f, 0.0f, 100.0f);
  const uint16_t basisPoints = static_cast<uint16_t>((percent * 100.0f) + 0.5f);

  FsFile file;
  if (!Storage.openFileForWrite("ERS", epub.getCachePath() + "/progress_percent.bin", file)) {
    LOG_ERR("ERS", "Could not cache reading percent");
    return;
  }

  const uint8_t data[2] = {static_cast<uint8_t>(basisPoints & 0xFF),
                           static_cast<uint8_t>((basisPoints >> 8) & 0xFF)};
  file.write(data, sizeof(data));
  file.close();
}

// Persists reader progress for an EPUB to its cache directory. Returns true on success.
inline bool saveProgress(const Epub& epub, int spineIndex, int pageNumber, int pageCount,
                         std::optional<uint32_t> visibleTextOffset = std::nullopt) {
  if (spineIndex < 0 || spineIndex > 0xFFFF || pageNumber < 0 || pageNumber > 0xFFFF || pageCount < 0 ||
      pageCount > 0xFFFF) {
    LOG_ERR("ERS", "Progress values out of range: spine=%d page=%d count=%d", spineIndex, pageNumber, pageCount);
    return false;
  }
  uint8_t data[10];
  data[0] = spineIndex & 0xFF;
  data[1] = (spineIndex >> 8) & 0xFF;
  data[2] = pageNumber & 0xFF;
  data[3] = (pageNumber >> 8) & 0xFF;
  data[4] = pageCount & 0xFF;
  data[5] = (pageCount >> 8) & 0xFF;
  size_t dataSize = 6;
  if (visibleTextOffset.has_value()) {
    data[6] = *visibleTextOffset & 0xFF;
    data[7] = (*visibleTextOffset >> 8) & 0xFF;
    data[8] = (*visibleTextOffset >> 16) & 0xFF;
    data[9] = (*visibleTextOffset >> 24) & 0xFF;
    dataSize = sizeof(data);
  }
  if (!ProgressFile::writeAtomic(epub.getCachePath(), data, dataSize)) {
    return false;
  }
  saveProgressPercent(epub, spineIndex, pageNumber, pageCount);
  LOG_DBG("ERS", "Progress saved: spine=%d offset=%u page=%d", spineIndex, visibleTextOffset.value_or(0), pageNumber);
  return true;
}

}  // namespace EpubReaderUtils
