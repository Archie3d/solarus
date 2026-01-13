// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QHash>
#include <QList>

#include <quests/QuestData.h>
#include <remote/RemoteQuestInfo.h>

namespace oclero::qtupdater {
class Downloader;
} // namespace oclero::qtupdater

namespace solarus::launcher {
/**
 * @brief Service class that checks and installs quest updates.
 */
class QuestUpdater : public QObject {
  Q_OBJECT

public:
  explicit QuestUpdater(QObject* parent = nullptr);
  virtual ~QuestUpdater();

  /**
   * @brief Compares local and remote quests to find available updates.
   * @param localQuests The list of local quests.
   * @param remoteQuests The list of remote quests.
   * @return Map of quest paths to RemoteQuestInfo for quests that have updates available.
   */
  QHash<QString, RemoteQuestInfo> compareVersions(
    const QList<QuestData>& localQuests, const QList<RemoteQuestInfo>& remoteQuests) const;

  /**
   * @brief Downloads and installs a quest update.
   * @param questPath The path to the local quest file.
   * @param remote The remote quest information.
   */
  void downloadAndInstall(const QString& questPath, const RemoteQuestInfo& remote);

signals:
  /**
   * @brief Emitted during download progress.
   * @param questTitle The quest title.
   * @param questId The quest ID.
   * @param percentage The download percentage (0-100).
   */
  void downloadProgress(const QString& questTitle, const QString& questId, int percentage);

  /**
   * @brief Emitted when a quest upgrade is complete.
   * @param path The quest path.
   * @param success Whether the upgrade succeeded.
   * @param errorMsg The error message if it failed.
   */
  void questUpgraded(const QString& path, bool success, const QString& errorMsg);

private slots:
  void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);
  void onDownloadFinished();

private:
  bool installQuest(const QString& tempFile, const QString& targetPath, QString& errorMsg);

  oclero::qtupdater::Downloader* _downloader{ nullptr };
  struct {
    QString path;
    QString title;
    QString id;
    qint64 downloadSize{ 0 };
  } _currentQuest;
  int _lastReportedPercentage{ -1 };
};
} // namespace solarus::launcher
