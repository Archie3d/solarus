// SPDX-License-Identifier: GPL-3.0-or-later
#include <remote/QuestUpdateCache.h>

#include <remote/RemoteQuestInfo.h>

#include <SolarusLauncherConfig.h>

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>

namespace solarus::launcher {
namespace {
static QString cacheFilePath() {
  const auto tempDir = QDir::tempPath();
  return QString("%1/%2/quest_updates.json").arg(tempDir, SOLARUSLAUNCHER_APP_IDENTIFIER);
}

static constexpr auto QUEST_PATH_KEY = "questPath";
static constexpr auto UPDATES_KEY = "updates";
static constexpr auto TIMESTAMP_KEY = "timestamp";

static constexpr auto CACHE_VALIDITY_SECONDS = 3 * 60;
} // namespace

bool QuestUpdateCache::write(const QHash<QString, RemoteQuestInfo>& updates) {
  // Will store as:
  // {
  //   "timestamp": "2024-06-01T12:34:56Z",
  //   "updates": [
  //     {
  //       "questPath": "/path/to/quest.solarus",
  //       "id": "quest_id",
  //       "version": "1.2.3",
  //       "downloadUrl": "http://example.com/quest.solarus",
  //       "downloadSize": 123456,
  //       "title": "Quest Title"
  //     },
  //     ...
  //   ]
  // }
  auto root = QJsonObject{};
  root[TIMESTAMP_KEY] = QDateTime::currentDateTime().toString(Qt::ISODate);

  auto updatesArray = QJsonArray{};
  for (auto it = updates.constBegin(); it != updates.constEnd(); ++it) {
    auto updateObj = it.value().toJsonObject();
    updateObj[QUEST_PATH_KEY] = it.key();
    updatesArray.append(updateObj);
  }

  root[UPDATES_KEY] = updatesArray;
  const auto doc = QJsonDocument{ root };

  const auto filePath = cacheFilePath();
  const auto dir = QFileInfo(filePath).absoluteDir();
  if (!dir.exists() && !dir.mkpath(".")) {
    return false;
  }

  auto file = QFile{ filePath };
  if (!file.open(QIODevice::WriteOnly)) {
    return false;
  }

  file.write(doc.toJson());
  file.close();
  return true;
}

QHash<QString, RemoteQuestInfo> QuestUpdateCache::read() {
  auto result = QHash<QString, RemoteQuestInfo>{};

  auto file = QFile{ cacheFilePath() };
  if (!file.open(QIODevice::ReadOnly)) {
    return result;
  }

  const auto data = file.readAll();
  file.close();

  const auto doc = QJsonDocument::fromJson(data);
  if (!doc.isObject()) {
    return result;
  }

  const auto root = doc.object();
  const auto updatesArray = root[UPDATES_KEY].toArray();

  for (const auto& value : updatesArray) {
    const auto updateObj = value.toObject();
    const auto questPath = updateObj[QUEST_PATH_KEY].toString();
    const auto remoteInfo = RemoteQuestInfo::fromJsonObject(updateObj);

    if (!questPath.isEmpty() && remoteInfo.isValid()) {
      result[questPath] = remoteInfo;
    }
  }

  return result;
}

bool QuestUpdateCache::isValid() {
  const auto filePath = cacheFilePath();

  const auto fileInfo = QFileInfo{ filePath };
  if (!fileInfo.exists()) {
    return false;
  }

  auto file = QFile{ filePath };
  if (!file.open(QIODevice::ReadOnly)) {
    return false;
  }

  const auto data = file.readAll();
  file.close();

  const auto doc = QJsonDocument::fromJson(data);
  if (!doc.isObject()) {
    return false;
  }

  const auto root = doc.object();
  const auto timestampStr = root[TIMESTAMP_KEY].toString();
  const auto timestamp = QDateTime::fromString(timestampStr, Qt::ISODate);

  if (!timestamp.isValid()) {
    return false;
  }

  // Check if cache is still valid.
  const auto age = timestamp.secsTo(QDateTime::currentDateTime());
  return age < CACHE_VALIDITY_SECONDS;
}

} // namespace solarus::launcher
