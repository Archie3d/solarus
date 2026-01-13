// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QPointer>

#include <remote/RemoteQuestInfo.h>

class QNetworkAccessManager;
class QNetworkReply;

namespace solarus::launcher {
/**
 * @brief Model for quests available on the remote server.
 */
class RemoteQuestListModel : public QAbstractListModel {
  Q_OBJECT

public:
  explicit RemoteQuestListModel(QObject* parent = nullptr);
  virtual ~RemoteQuestListModel() = default;

  /**
   * @brief Loads the quest list from the remote server.
   */
  void load();

  /**
   * @brief Finds a remote quest by ID.
   * @param id The quest ID.
   * @return The remote quest info, or an invalid one if not found.
   */
  const RemoteQuestInfo& questInfo(const QString& id) const;

  /**
   * @brief Gets all remote quests.
   */
  const QList<RemoteQuestInfo>& quests() const;

  int rowCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

signals:
  /**
   * @brief Emitted when the remote quest list has been loaded.
   */
  void loaded(bool success, const QString& errorMsg);

private:
  void onReplyFinished();

  QNetworkAccessManager* _networkManager{ nullptr };
  QPointer<QNetworkReply> _reply{ nullptr };
  QList<RemoteQuestInfo> _quests;
};
} // namespace solarus::launcher
