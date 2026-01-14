#include <common/Utils.h>

namespace solarus::launcher {
QString formatSize(const qint64 bytes) {
  constexpr auto KB = 1024.0;
  constexpr auto MB = KB * 1024.0;
  constexpr auto GB = MB * 1024.0;

  if (bytes >= GB) {
    return QString::number(bytes / GB, 'f', 1) + " GB";
  } else if (bytes >= MB) {
    return QString::number(bytes / MB, 'f', 1) + " MB";
  } else if (bytes >= KB) {
    return QString::number(bytes / KB, 'f', 1) + " KB";
  } else {
    return QString::number(bytes) + " bytes";
  }
}
} // namespace solarus::launcher
