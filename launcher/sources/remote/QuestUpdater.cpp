// SPDX-License-Identifier: GPL-3.0-or-later
#include <remote/QuestUpdater.h>

#include <oclero/qtupdater/Downloader.h>

#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace solarus::launcher {
namespace {
static std::tuple<bool, QString> atomicInstallation(const QString& tempFile, const QString& targetPath) {
  // Atomic installation:
  // 1. Rename old file to .bak.
  // 2. Rename new file to target.
  // 3. Remove .bak on success.

  const auto backupPath = targetPath + ".bak";

  // Remove old backup if it exists.
  if (QFile::exists(backupPath)) {
    if (!QFile::remove(backupPath)) {
      return { false, QString{ "Failed to remove old backup: %1" }.arg(backupPath) };
    }
  }

  // Rename current file to backup.
  if (QFile::exists(targetPath)) {
    if (!QFile::rename(targetPath, backupPath)) {
      return { false, QString{ "Failed to create backup: %1" }.arg(backupPath) };
    }
  }

  // Copy new file to target location.
  if (!QFile::copy(tempFile, targetPath)) {
    // Restore backup on failure.
    if (QFile::exists(backupPath)) {
      QFile::rename(backupPath, targetPath);
    }
    return { false, QString{ "Failed to install quest: %1" }.arg(targetPath) };
  }

  // Remove backup on success.
  if (QFile::exists(backupPath)) {
    QFile::remove(backupPath);
  }

  return { true, QString{} };
}
} // namespace

QuestUpdater::QuestUpdater(QObject* parent)
  : QObject(parent) {
  _downloader = new oclero::qtupdater::Downloader(this);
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
  _downloader->downloadFile(
    QUrl{remote.downloadUrl}, tempDir,
    [this](oclero::qtupdater::DownloaderError const error, const QString& path) {
      if (error == oclero::qtupdater::DownloaderError::NoError) {
        installQuest(path, _currentQuest.path);
      } else {
        const auto errorMsg = QString("Download failed: %1").arg(static_cast<int>(error));
        emit questUpgraded(_currentQuest.path, false, errorMsg);
      }
    },
    [this](int percentage) {
        // Only emit at specific thresholds: 0%, 25%, 50%, 75%, 100%
        static const auto thresholds = QList<int>{ 0, 25, 50, 75, 100 };
        for (const auto threshold : thresholds) {
          if (percentage >= threshold && _lastReportedPercentage < threshold) {
            _lastReportedPercentage = threshold;
            emit downloadProgress(_currentQuest.title, _currentQuest.id, threshold);
            break;
          }
        }
    });
}

void QuestUpdater::installQuest(const QString& tempFile, const QString& targetPath) {
  // Replace the insalled quest by the downloaded one.
  const auto [success, errorMsg] = atomicInstallation(tempFile, targetPath);

  // Remove temp file.
  QFile::remove(tempFile);

  if (success) {
    emit questUpgraded(targetPath, true, QString{});
  } else {
    emit questUpgraded(targetPath, false, errorMsg);
    return;
  }
}
} // namespace solarus::launcher
