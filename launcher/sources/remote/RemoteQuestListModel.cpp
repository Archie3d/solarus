// SPDX-License-Identifier: GPL-3.0-or-later
#include <remote/RemoteQuestListModel.h>

#include <SolarusLauncherConfig.h>

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

namespace solarus::launcher {
RemoteQuestListModel::RemoteQuestListModel(QObject* parent)
  : QAbstractListModel(parent) {
  _networkManager = new QNetworkAccessManager(this);
}

void RemoteQuestListModel::load() {
  if (_reply) {
    // A request is already in progress.
    return;
  }

  auto request = QNetworkRequest{ QUrl(SOLARUSLAUNCHER_QUESTS_UPDATE_ENDPOINT) };
  request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

  _reply = _networkManager->get(request);
  QObject::connect(
    _reply, &QNetworkReply::finished, this,
    [this]() {
      onReplyFinished();
    },
    Qt::QueuedConnection | Qt::SingleShotConnection);
}

void RemoteQuestListModel::onReplyFinished() {
  if (!_reply) {
    return;
  }

  // Guard to ensure safe deletion at the end of this function
  QScopedPointer<QNetworkReply, QScopedPointerDeleteLater> guard(_reply.get());

  if (_reply->error() != QNetworkReply::NoError) {
    emit loaded(false, _reply->errorString());
    return;
  }

  const auto data = _reply->readAll();
  const auto jsonDoc = QJsonDocument::fromJson(data);

  if (!jsonDoc.isObject()) {
    emit loaded(false, "Invalid JSON format");
    return;
  }

  const auto jsonObj = jsonDoc.object();

  // The JSON is expected to look like this:
  // {
  //   "version": "x.y.z",
  //   "data": [
  //     {...},
  //     {...}
  //   ]
  // }

  // Verify API version.
  static constexpr auto API_VERSION = "2.0.0";
  const auto apiVersion = jsonObj["version"].toString();

  if (apiVersion.isEmpty()) {
    emit loaded(false, "Missing API version");
    return;
  }

  if (QVersionNumber::fromString(apiVersion) < QVersionNumber::fromString(API_VERSION)) {
    emit loaded(false, "Incompatible API version");
    return;
  }

  // Parse quest array.
  const auto dataArray = jsonObj["data"].toArray();
  beginResetModel();
  {
    _quests.clear();

    for (const auto& value : dataArray) {
      const auto questJsonObj = value.toObject();

      // Skip quests without version.
      const auto versionStr = questJsonObj["version"].toString();
      if (versionStr.isEmpty()) {
        continue;
      }

      // Parse quest info.
      auto info = RemoteQuestInfo{};
      info.id = questJsonObj["id"].toString();
      info.version = QVersionNumber::fromString(versionStr);
      info.downloadUrl = questJsonObj["download"].toString();
      info.downloadSize = questJsonObj["downloadSize"].toInt();
      info.title = questJsonObj["title"].toString();

      // Only add valid quests.
      if (info.isValid()) {
        _quests.append(info);
      }
    }
  }
  endResetModel();
  emit loaded(true, QString{});
}

const RemoteQuestInfo& RemoteQuestListModel::questInfo(const QString& id) const {
  static const RemoteQuestInfo invalid;
  for (const auto& quest : _quests) {
    if (quest.id == id) {
      return quest;
    }
  }
  return invalid;
}

const QList<RemoteQuestInfo>& RemoteQuestListModel::quests() const {
  return _quests;
}

int RemoteQuestListModel::rowCount(const QModelIndex& parent) const {
  if (parent.isValid()) {
    return 0;
  }
  return static_cast<int>(_quests.size());
}

QVariant RemoteQuestListModel::data(const QModelIndex& index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(_quests.size())) {
    return {};
  }

  const auto& quest = _quests.at(index.row());

  switch (role) {
    case Qt::DisplayRole:
      return quest.title;
    default:
      return {};
  }
}
} // namespace solarus::launcher
