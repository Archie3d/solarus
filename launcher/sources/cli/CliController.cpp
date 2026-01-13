// SPDX-License-Identifier: GPL-3.0-or-later
#include <cli/CliController.h>

#include <common/Preferences.h>
#include <remote/QuestUpdateCache.h>
#include <quests/QuestListModel.h>
#include <remote/RemoteQuestListModel.h>
#include <remote/QuestUpdater.h>

#include <QTextStream>

namespace solarus::launcher {
namespace {
/**
 * @brief Format a size in bytes to a human-readable string.
 * @param bytes The size in bytes.
 * @return The formatted size string.
 */
static QString formatSize(const qint64 bytes) {
  constexpr auto KB = 1024.0;
  constexpr auto MB = KB * 1024.0;
  constexpr auto GB = MB * 1024.0;

  if (bytes >= GB) {
    return QString::number(bytes / GB, 'f', 1) + " GB";
  } else if (bytes >= MB) {
    return QString::number(bytes / MB, 'f', 1) + " MB";
  } else if (bytes >= KB) {
    return QString::number(bytes / KB, 'f', 1) + " KB";
  } else {
    return QString::number(bytes) + " bytes";
  }
}
} // namespace

CliController::CliController(QObject* parent)
  : QObject(parent) {}

CliController::~CliController() = default;

void CliController::doCommand(Command command) {
  _command = command;

  // Initialize components.
  _preferences = new Preferences(this);
  _questListModel = new QuestListModel(this);
  _remoteQuestListModel = new RemoteQuestListModel(this);
  _questUpdater = new QuestUpdater(this);

  // Connect signals.
  QObject::connect(_questListModel, &QuestListModel::questListChanged, this, [this]() {
    _localLoaded = true;
    checkBothLoaded();
  });
  QObject::connect(_remoteQuestListModel, &RemoteQuestListModel::loaded, this, [this]() {
    _remoteLoaded = true;
    checkBothLoaded();
  });
  QObject::connect(_remoteQuestListModel, &RemoteQuestListModel::loadFailed, this, [this](const QString& error) {
    QTextStream err(stderr);
    err << "Error loading remote quest list: " << error << "\n";
    emit finished(EXIT_FAILURE);
  });
  QObject::connect(_questUpdater, &QuestUpdater::downloadProgress, this,
    [this](const QString& questTitle, const QString& questId, int percentage) {
      QTextStream out(stdout);
      out << percentage << "%\n";
      out.flush();
    });
  QObject::connect(_questUpdater, &QuestUpdater::questUpgraded, this,
    [this](const QString& path, bool success, const QString& errorMsg) {
      if (success) {
        _upgradeSuccesses.append(path);
      } else {
        _upgradeFailures.append(path);
        QTextStream err(stderr);
        err << "Error: " << errorMsg << "\n";
      }

      // Process next quest.
      upgradeNext();
    });

  // Load local quests from preferences.
  const auto questPaths = _preferences->questPathList();
  _questListModel->setQuestPathList(questPaths);
  if (questPaths.isEmpty()) {
    QTextStream out(stdout);
    out << "No quests found in library\n";
    emit finished(EXIT_SUCCESS);
    return;
  }

  // For upgrade command, check if we can use cache.
  if (_command == Command::Upgrade && QuestUpdateCache::isValid()) {
    _localLoaded = true;
    _remoteLoaded = true;
    _availableUpdates = QuestUpdateCache::read();

    if (_availableUpdates.isEmpty()) {
      QTextStream out(stdout);
      out << "No updates available (from cache)\n";
      emit finished(EXIT_SUCCESS);
      return;
    }

    doUpgrade();
  } else {
    // Load remote quests for both update and upgrade commands
    _remoteQuestListModel->load();
  }
}

void CliController::checkBothLoaded() {
  if (!_localLoaded || !_remoteLoaded) {
    return;
  }

  // Both loaded, compare versions.
  auto localQuests = QList<QuestData>{};
  const auto count = _questListModel->rowCount();
  for (int i = 0; i < count; ++i) {
    const auto path = _questListModel->data(_questListModel->index(i), QuestListModel::DataRole::QuestPath).toString();
    localQuests.append(_questListModel->questData(path));
  }

  _availableUpdates = _questUpdater->compareVersions(localQuests, _remoteQuestListModel->quests());

  if (_command == Command::Update) {
    doUpdate();
  } else if (_command == Command::Upgrade) {
    doUpgrade();
  }
}

void CliController::doUpdate() {
  QTextStream out(stdout);

  if (_availableUpdates.isEmpty()) {
    out << "No updates available\n";
    emit finished(EXIT_SUCCESS);
    return;
  }

  // Write cache.
  QuestUpdateCache::write(_availableUpdates);

  // Print available updates.
  out << "Updates available:\n";
  for (auto it = _availableUpdates.constBegin(); it != _availableUpdates.constEnd(); ++it) {
    const auto& remote = it.value();
    const auto& localQuest = _questListModel->questData(it.key());

    out << "  " << remote.title << " (" << remote.id << ") " << localQuest.version.toString() << " → "
        << remote.version.toString() << "\n";
  }

  emit finished(EXIT_FAILURE);
}

void CliController::doUpgrade() {
  QTextStream out(stdout);

  if (_availableUpdates.isEmpty()) {
    out << "No updates to install\n";
    emit finished(EXIT_SUCCESS);
    return;
  }

  // Build upgrade queue.
  _upgradeQueue = _availableUpdates.keys();
  _upgradeSuccesses.clear();
  _upgradeFailures.clear();

  out << "Installing " << _upgradeQueue.size() << " update(s)...\n";

  upgradeNext();
}

void CliController::upgradeNext() {
  if (_upgradeQueue.isEmpty()) {
    // All upgrades processed, print summary
    QTextStream out(stdout);
    out << "\nUpgrade complete:\n";
    out << "  Succeeded: " << _upgradeSuccesses.size() << "\n";
    out << "  Failed: " << _upgradeFailures.size() << "\n";

    if (!_upgradeFailures.isEmpty()) {
      QTextStream err(stderr);
      err << "\nFailed quests:\n";
      for (const auto& path : _upgradeFailures) {
        err << "  " << path << "\n";
      }
      emit finished(EXIT_FAILURE);
    } else {
      emit finished(EXIT_SUCCESS);
    }
    return;
  }

  // Get next quest to upgrade
  _currentUpgradePath = _upgradeQueue.takeFirst();
  const auto& remote = _availableUpdates[_currentUpgradePath];

  QTextStream out(stdout);
  out << remote.title << " (" << remote.id << ") - " << formatSize(remote.downloadSize) << "\n";

  _questUpdater->downloadAndInstall(_currentUpgradePath, remote);
}
} // namespace solarus::launcher
