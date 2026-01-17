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
  : QObject(parent) {
  _preferences = new Preferences(this);
}

CliController::~CliController() = default;

void CliController::initForUpdateOrUpgrade(Command command) {
  // Initialize components.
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
  if (command == Command::Upgrade && QuestUpdateCache::isValid()) {
    _localLoaded = true;
    _remoteLoaded = true;
    _availableUpdates = QuestUpdateCache::read();

    if (_availableUpdates.isEmpty()) {
      exitWithCodeAndMessage(EXIT_SUCCESS, "No updates available (from cache)");
      return;
    }
  } else {
    // Load remote quests for both update and upgrade commands.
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
}

void CliController::initForLocalQuests() {
  // Initialize components.
  _questListModel = new QuestListModel(this);
  _questListModel->setQuestThumbnailsEnabled(false);

  // Load local quests from preferences.
  const auto questPaths = _preferences->questList();
  _questListModel->setQuestPathList(questPaths);
}

void CliController::doCommand(Command command, const QStringList& args) {
  switch (command) {
    case Command::Update:
      initForUpdateOrUpgrade(command);
      doUpdate(args);
      break;
    case Command::Upgrade:
      initForUpdateOrUpgrade(command);
      doUpgrade(args);
      break;
    case Command::List:
      initForLocalQuests();
      doList();
      break;
    case Command::Add:
      initForLocalQuests();
      doAdd(args);
      break;
    case Command::Remove:
      initForLocalQuests();
      doRemove(args);
      break;
    default:
      break;
  }
}

void CliController::doUpdate(const QStringList&) {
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

void CliController::doUpgrade(const QStringList&) {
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
      for (const auto& path : std::as_const(_upgradeFailures)) {
        failed_message += QString{ "  %1\n" }.arg(path);
      }
      exitWithCodeAndMessage(EXIT_FAILURE, failed_message);
    } else {
      exitWithCodeAndMessage(EXIT_SUCCESS);
    }
  }
}

void CliController::doList() {
  const auto count = _questListModel->rowCount({});
  auto message = QString{ "Quests in library: %1\n" }.arg(count);
  for (int i = 0; i < count; ++i) {
    const auto path = _questListModel->data(_questListModel->index(i), QuestListModel::DataRole::QuestPath).toString();
    const auto& questData = _questListModel->questData(path);
    message += QString{ "  %1 - %2 (version %3)\n" }.arg(questData.title, path, questData.version.toString());
  }

  exitWithCodeAndMessage(EXIT_SUCCESS, message);
}

void CliController::doAdd(const QStringList& args) {
  if (args.isEmpty()) {
    exitWithCodeAndMessage(EXIT_FAILURE, "Error: No quest path(s) provided to add");
    return;
  }

  // Add quest(s).
  auto addedPaths = QStringList{};
  auto alreadyInList = QStringList{};
  auto errors = QStringList{};
  for (const auto& path : args) {
    const auto result = _questListModel->addQuest(path);
    switch (result) {
      case QuestListModel::QuestAddResult::Added:
        addedPaths.append(path);
        break;
      case QuestListModel::QuestAddResult::Updated:
        alreadyInList.append(path);
        break;
      case QuestListModel::QuestAddResult::Error:
        errors.append(path);
        break;
      default:
        break;
    }

    if (result == QuestListModel::QuestAddResult::Added) {
      addedPaths.append(path);
    }
  }

  // Update preferences.
  _preferences->setQuestList(_questListModel->questPathList());

  // Print summary.
  auto message = QString{ "Added quest(s): %1\n" }.arg(addedPaths.size());
  for (const auto& path : std::as_const(addedPaths)) {
    message += QString{ "  %1\n" }.arg(path);
  }
  if (!alreadyInList.isEmpty()) {
    message += QString{ "\nAlready in library:\n" };
    for (const auto& path : std::as_const(alreadyInList)) {
      message += QString{ "  %1\n" }.arg(path);
    }
  }
  if (!errors.isEmpty()) {
    message += QString{ "\nThe following quest(s) could not be added (invalid path or not a Solarus quest):\n" };
    for (const auto& path : std::as_const(errors)) {
      message += QString{ "  %1\n" }.arg(path);
    }
  }

  exitWithCodeAndMessage(EXIT_SUCCESS, message);
}

void CliController::doRemove(const QStringList& args) {
  if (args.isEmpty()) {
    exitWithCodeAndMessage(EXIT_FAILURE, "Error: No quest path(s) provided to remove");
    return;
  }

  // Remove quest(s).
  auto removedPaths = QStringList{};
  auto nonExistentPaths = QStringList{};
  for (const auto& path : args) {
    // Check if quest exists in model. Try with path and quest id.
    const auto row = _questListModel->questRow(path);
    if (row == -1) {
      const auto rows = _questListModel->questRowsById(path);
      if (rows.isEmpty()) {
        nonExistentPaths.append(path);
        continue;
      }
    }
    _questListModel->removeQuest(path);
    removedPaths.append(path);
  }

  // Update preferences.
  _preferences->setQuestList(_questListModel->questPathList());

  // Print summary.
  auto message = QString{ "Removed quest(s):\n" };
  for (const auto& path : std::as_const(removedPaths)) {
    message += QString{ "  %1\n" }.arg(path);
  }
  if (!nonExistentPaths.isEmpty()) {
    message += QString{ "\nThe following quest(s) were not found in the library:\n" };
    for (const auto& path : std::as_const(nonExistentPaths)) {
      message += QString{ "  %1\n" }.arg(path);
    }
  }

  exitWithCodeAndMessage(EXIT_SUCCESS, message);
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
