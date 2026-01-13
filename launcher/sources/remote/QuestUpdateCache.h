// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>
#include <QHash>

#include <remote/RemoteQuestInfo.h>

namespace solarus::launcher {
/**
 * @brief Utility class for caching quest update information.
 */
class QuestUpdateCache {
public:
  /**
   * @brief Writes update information to cache.
   * @param updates Map of quest paths to RemoteQuestInfo.
   * @return True if successful, false otherwise.
   */
  static bool write(const QHash<QString, RemoteQuestInfo>& updates);

  /**
   * @brief Reads update information from cache.
   * @return Map of quest paths to RemoteQuestInfo.
   */
  static QHash<QString, RemoteQuestInfo> read();

  /**
   * @brief Checks if the cache is valid (exists and not stale).
   * @return True if cache is valid, false otherwise.
   */
  static bool isValid();
};
} // namespace solarus::launcher
