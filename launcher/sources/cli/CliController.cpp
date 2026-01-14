// SPDX-License-Identifier: GPL-3.0-or-later
#include <cli/CliController.h>

#include <common/Preferences.h>
#include <common/Utils.h>
#include <remote/QuestUpdateCache.h>
#include <quests/QuestListModel.h>
#include <remote/RemoteQuestListModel.h>
#include <remote/QuestUpdater.h>

#include <QTextStream>

namespace solarus::launcher {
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
  QObject::connect(
    _remoteQuestListModel, &RemoteQuestListModel::loaded, this, [this](bool success, const QString& errorMsg) {
      if (success) {
        _remoteLoaded = true;
        checkBothLoaded();
      } else {
        exitWithCodeAndMessage(EXIT_FAILURE, "Error loading remote quest list: " + errorMsg);
      }
    });
  QObject::connect(_questUpdater, &QuestUpdater::downloadProgress, this,
    [this](const QString& questTitle, const QString& questId, int percentage) {
      printMessage(QString{ "%1%" }.arg(percentage));
    });
  QObject::connect(_questUpdater, &QuestUpdater::questUpgraded, this,
    [this](const QString& path, bool success, const QString& errorMsg) {
      if (success) {
        _upgradeSuccesses.append(path);
      } else {
        _upgradeFailures.append(path);
        printMessage(QString{ "Error: %1" }.arg(errorMsg));
      }

      // Process next quest.
      upgradeNext();
    });

  // Load local quests from preferences.
  const auto questPaths = _preferences->questList();
  _questListModel->setQuestPathList(questPaths);
  if (questPaths.isEmpty()) {
    exitWithCodeAndMessage(EXIT_SUCCESS, "No quests found in library");
    return;
  }

  // For upgrade command, check if we can use cache.
  if (_command == Command::Upgrade && QuestUpdateCache::isValid()) {
    _localLoaded = true;
    _remoteLoaded = true;
    _availableUpdates = QuestUpdateCache::read();

    if (_availableUpdates.isEmpty()) {
      exitWithCodeAndMessage(EXIT_SUCCESS, "No updates available (from cache)");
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
  const auto count = _questListModel->rowCount({});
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
  if (_availableUpdates.isEmpty()) {
    exitWithCodeAndMessage(EXIT_SUCCESS, "No updates available");
    return;
  }

  // Write cache.
  QuestUpdateCache::write(_availableUpdates);

  // Print available updates.
  auto message = QString{ "Updates available:\n" };
  for (auto it = _availableUpdates.constBegin(); it != _availableUpdates.constEnd(); ++it) {
    const auto& remote = it.value();
    const auto& localQuest = _questListModel->questData(it.key());
    message += "  " + remote.title + " (" + remote.id + ") " + localQuest.version.toString() + " → "
               + remote.version.toString() + "\n";
  }

  exitWithCodeAndMessage(EXIT_FAILURE, message);
}

void CliController::doUpgrade() {
  if (_availableUpdates.isEmpty()) {
    exitWithCodeAndMessage(EXIT_SUCCESS, "No updates to install");
    return;
  }

  // Build upgrade queue.
  _upgradeQueue = _availableUpdates.keys();
  _upgradeSuccesses.clear();
  _upgradeFailures.clear();

  printMessage(QString("Installing %1 update(s)...").arg(_upgradeQueue.size()));
  upgradeNext();
}

void CliController::upgradeNext() {
  if (!_upgradeQueue.isEmpty()) {
    // Get next quest to upgrade.
    _currentUpgradePath = _upgradeQueue.takeFirst();
    const auto& remote = _availableUpdates[_currentUpgradePath];
    printMessage(QString{ "  %1 (%2) - %3" }.arg(remote.title, remote.id, formatSize(remote.downloadSize)));
    _questUpdater->downloadAndInstall(_currentUpgradePath, remote);
  } else {
    // All upgrades processed, print summary.
    auto message = QString{ "\nUpgrade complete:\n" };
    message += QString{ "  Succeeded: %1\n" }.arg(_upgradeSuccesses.size());
    message += QString{ "  Failed: %1\n" }.arg(_upgradeFailures.size());
    printMessage(message);

    if (!_upgradeFailures.isEmpty()) {
      auto failed_message = QString{ "\nFailed quests:\n" };
      for (const auto& path : _upgradeFailures) {
        failed_message += QString{ "  %1\n" }.arg(path);
      }
      exitWithCodeAndMessage(EXIT_FAILURE, failed_message);
    } else {
      exitWithCodeAndMessage(EXIT_SUCCESS);
    }
  }
}

void CliController::exitWithCodeAndMessage(int exitCode, const QString& message) {
  if (!message.isEmpty()) {
    QTextStream out(exitCode == EXIT_SUCCESS ? stdout : stderr);
    out << message << "\n";
    out.flush();
  }
  emit finished(exitCode);
}

void CliController::printMessage(const QString& message) {
  if (!message.isEmpty()) {
    QTextStream out(stdout);
    out << message << "\n";
    out.flush();
  }
}
} // namespace solarus::launcher
