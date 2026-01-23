// SPDX-License-Identifier: GPL-3.0-or-later
#include <remote/QuestUpdater.h>

#include <oclero/qtupdater/Downloader.h>

#include <QFile>
#include <QFileInfo>
#include <QDir>

namespace solarus::launcher {
namespace {
// Performs an atomic installation of a quest file.
// Returns a tuple of (success, error message).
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

  // Copy new file to target location, with target name.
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

// Generate a unique file name in the given directory by appending a counter if needed.
static QString uniqueFileNameInDirectory(const QString& directory, const QString& fileName) {
  const auto fileInfo = QFileInfo{ fileName };
  const auto baseName = fileInfo.completeBaseName();
  const auto extension = fileInfo.suffix().isEmpty() ? QString{} : QString{ ".%1" }.arg(fileInfo.suffix());
  const auto dir = QDir(directory);
  auto filePath = dir.filePath(fileName);
  auto counter = 1;

  auto result = QString{ fileName };
  while (QFile::exists(filePath)) {
    result = QString{ "%1_%2%3" }.arg(baseName).arg(counter).arg(extension);
    filePath = dir.filePath(result);
    ++counter;
  }

  return result;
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

  // Emit initial progress
  emit downloadProgress(_currentQuest.title, _currentQuest.id, 0);

  // Download to temp location
  const auto tempDir = QDir::tempPath();
  _downloader->downloadFile(
    QUrl{ remote.downloadUrl }, tempDir,
    [this](oclero::qtupdater::DownloaderError const error, const QString& path) {
      if (error == oclero::qtupdater::DownloaderError::NoError) {
        // Install the downloaded quest.
        // Rename to final file name based only on quest ID (no version number).
        const auto finalFileName = QString{ "%1.solarus" }.arg(_currentQuest.id);
        const auto currentPath = _currentQuest.path;
        _currentQuest = {};
        installQuest(path, currentPath, finalFileName);
      } else {
        const auto errorMsg = QString{ "Download failed: %1" }.arg(static_cast<int>(error));
        _currentQuest = {};
        emit questUpgraded(_currentQuest.path, _currentQuest.path, false, errorMsg);
      }
    },
    [this](int percentage) {
      emit downloadProgress(_currentQuest.title, _currentQuest.id, percentage);
    });
}

void QuestUpdater::installQuest(const QString& tempFile, const QString& targetPath, const QString& finalFileName) {
  // Replace the installed quest by the downloaded one.
  auto [success, errorMsg] = atomicInstallation(tempFile, targetPath);

  // Remove temp file.
  QFile::remove(tempFile);

  // Rename the file to the final file name if needed.
  // Remark: two quests can have the same id, but different file names.
  // So we need to ensure the final file name, which is based on the quest id,
  // is unique.
  auto questPath = targetPath;
  if (success && !finalFileName.isEmpty()) {
    const auto targetDir = QFileInfo(targetPath).absoluteDir().absolutePath();
    const auto uniqueFileName = uniqueFileNameInDirectory(targetDir, finalFileName);
    const auto finalPath = QDir(targetDir).filePath(uniqueFileName);
    success = QFile::rename(targetPath, finalPath);
    if (success) {
      questPath = finalPath;
    } else {
      errorMsg = QString{ "Failed to rename installed quest to final name: %1" }.arg(finalPath);
    }
  }

  if (success) {
    emit questUpgraded(targetPath, questPath, true, QString{});
  } else {
    emit questUpgraded(targetPath, questPath, false, errorMsg);
  }
}
} // namespace solarus::launcher
