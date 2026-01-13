// SPDX-License-Identifier: GPL-3.0-or-later
#include <remote/RemoteQuestInfo.h>

#include <QJsonArray>

namespace solarus::launcher {
namespace {
static constexpr auto ID_KEY = "id";
static constexpr auto VERSION_KEY = "version";
static constexpr auto DOWNLOAD_URL_KEY = "downloadUrl";
static constexpr auto DOWNLOAD_SIZE_KEY = "downloadSize";
static constexpr auto TITLE_KEY = "title";
} // namespace

bool RemoteQuestInfo::isValid() const {
  return !id.isEmpty() && !version.isNull() && !downloadUrl.isEmpty() && downloadSize > 0;
}

QJsonObject RemoteQuestInfo::toJsonObject() const {
  QJsonObject jsonObj;
  jsonObj[ID_KEY] = id;
  jsonObj[VERSION_KEY] = version.toString();
  jsonObj[DOWNLOAD_URL_KEY] = downloadUrl;
  jsonObj[DOWNLOAD_SIZE_KEY] = downloadSize;
  jsonObj[TITLE_KEY] = title;
  return jsonObj;
}

RemoteQuestInfo RemoteQuestInfo::fromJsonObject(const QJsonObject& jsonObj) {
  RemoteQuestInfo info;
  info.id = jsonObj[ID_KEY].toString();
  info.version = QVersionNumber::fromString(jsonObj[VERSION_KEY].toString());
  info.downloadUrl = jsonObj[DOWNLOAD_URL_KEY].toString();
  info.downloadSize = jsonObj[DOWNLOAD_SIZE_KEY].toInt();
  info.title = jsonObj[TITLE_KEY].toString();
  return info;
}

} // namespace solarus::launcher
