// SPDX-License-Identifier: GPL-3.0-or-later
#include <remote/QuestUpdater.h>

#include <oclero/qtupdater/Downloader.hpp>

#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace solarus::launcher {
QuestUpdater::QuestUpdater(QObject* parent)
  : QObject(parent) {
  _downloader = new oclero::qtupdater::Downloader(this);

  QObject::connect(
    _downloader, &oclero::qtupdater::Downloader::downloadProgressChanged, this, &QuestUpdater::onDownloadProgress);
  QObject::connect(
    _downloader, &oclero::qtupdater::Downloader::downloadFinished, this, &QuestUpdater::onDownloadFinished);
}

QuestUpdater::~QuestUpdater() = default;

QHash<QString, RemoteQuestInfo> QuestUpdater::compareVersions(
  const QList<QuestData>& localQuests, const QList<RemoteQuestInfo>& remoteQuests) const {
  auto result = QHash<QString, RemoteQuestInfo>{};

  for (const auto& localQuest : localQuests) {
    // Skip invalid local quests or those without an ID.
    if (!localQuest.isValid || localQuest.id.isEmpty()) {
      continue;
    }

    // Find matching remote quest by ID.
    auto remoteQuest = RemoteQuestInfo{};
    for (const auto& remote : remoteQuests) {
      if (remote.id == localQuest.id) {
        remoteQuest = remote;
        break;
      }
    }

    // If no remote quest found, skip.
    if (!remoteQuest.isValid()) {
      continue;
    }

    // Compare versions - update available if remote version is greater.
    if (remoteQuest.version > localQuest.version) {
      result[localQuest.path] = remoteQuest;
    }
  }

  return result;
}

void QuestUpdater::downloadAndInstall(const QString& questPath, const RemoteQuestInfo& remote) {
  if (_currentQuest.path.isEmpty() == false) {
    // Already downloading a quest.
    return;
  }

  _currentQuest = {
    questPath,
    remote.title,
    remote.id,
    remote.downloadSize,
  };
  _lastReportedPercentage = -1;

  // Emit initial progress
  emit downloadProgress(_currentQuest.title, _currentQuest.id, 0);

  // Download to temp location
  const auto tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
  const auto tempFileName = QString("%1/%2.solarus").arg(tempDir, _currentQuest.id);
  _downloader->download(QUrl(remote.downloadUrl), tempFileName);
}

void QuestUpdater::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal) {
  if (bytesTotal <= 0) {
    return;
  }

  const auto percentage = static_cast<int>((bytesReceived * 100) / bytesTotal);

  // Only emit at specific thresholds: 0%, 25%, 50%, 75%, 100%
  const auto thresholds = QList<int>{ 0, 25, 50, 75, 100 };
  for (const auto threshold : thresholds) {
    if (percentage >= threshold && _lastReportedPercentage < threshold) {
      _lastReportedPercentage = threshold;
      emit downloadProgress(_currentQuest.title, _currentQuest.id, threshold);
      break;
    }
  }
}

void QuestUpdater::onDownloadFinished() {
  const auto success = _downloader->hasSucceeded();
  auto errorMsg = QString{};

  if (!success) {
    errorMsg = "Download failed";
    emit questUpgraded(_currentQuest.path, false, errorMsg);
    return;
  }

  const auto downloadedFile = _downloader->downloadedFilePath();

  // Verify file size.
  const auto fileInfo = QFileInfo{ downloadedFile };
  if (_currentQuest.downloadSize > 0 && fileInfo.size() != _currentQuest.downloadSize) {
    errorMsg =
      QString("Size mismatch: expected %1 bytes, got %2 bytes").arg(_currentQuest.downloadSize).arg(fileInfo.size());
    emit questUpgraded(_currentQuest.path, false, errorMsg);
    return;
  }

  // Install the quest.
  if (!installQuest(downloadedFile, _currentQuest.path, errorMsg)) {
    QFile::remove(downloadedFile);
    emit questUpgraded(_currentQuest.path, false, errorMsg);
    return;
  }

  // Clean up temp file.
  QFile::remove(downloadedFile);
  emit questUpgraded(_currentQuest.path, true, QString());
}

bool QuestUpdater::installQuest(const QString& tempFile, const QString& targetPath, QString& errorMsg) {
  // Atomic installation:
  // 1. Rename old file to .bak.
  // 2. Rename new file to target.
  // 3. Remove .bak on success.

  const auto backupPath = targetPath + ".bak";

  // Remove old backup if it exists.
  if (QFile::exists(backupPath)) {
    if (!QFile::remove(backupPath)) {
      errorMsg = QString("Failed to remove old backup: %1").arg(backupPath);
      return false;
    }
  }

  // Rename current file to backup.
  if (QFile::exists(targetPath)) {
    if (!QFile::rename(targetPath, backupPath)) {
      errorMsg = QString("Failed to create backup: %1").arg(backupPath);
      return false;
    }
  }

  // Copy new file to target location.
  if (!QFile::copy(tempFile, targetPath)) {
    errorMsg = QString("Failed to install quest: %1").arg(targetPath);

    // Restore backup on failure
    if (QFile::exists(backupPath)) {
      QFile::rename(backupPath, targetPath);
    }
    return false;
  }

  // Remove backup on success.
  if (QFile::exists(backupPath)) {
    QFile::remove(backupPath);
  }

  return true;
}
} // namespace solarus::launcher
