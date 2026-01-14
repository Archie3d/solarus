#pragma once

#include <QString>

namespace solarus::launcher {
/**
 * @brief Format a size in bytes to a human-readable string.
 * @param bytes The size in bytes.
 * @return The formatted size string.
 */
QString formatSize(const qint64 bytes);
} // namespace solarus::launcher
