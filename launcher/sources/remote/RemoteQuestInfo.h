// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>
#include <QVersionNumber>
#include <QJsonObject>

namespace solarus::launcher {
/**
 * @brief Information about a quest available on the remote server.
 */
struct RemoteQuestInfo {
  QString id;
  QVersionNumber version;
  QString downloadUrl;
  qint64 downloadSize{ 0 };
  QString title;

  /**
   * @brief Checks if valid.
   */
  bool isValid() const;

  /**
   * @brief Serializes to JSON object.
   */
  QJsonObject toJsonObject() const;

  /**
   * @brief Deserializes from JSON object.
   */
  static RemoteQuestInfo fromJsonObject(const QJsonObject& jsonObj);
};
} // namespace solarus::launcher
