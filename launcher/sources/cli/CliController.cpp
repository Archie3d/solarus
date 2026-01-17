// SPDX-License-Identifier: GPL-3.0-or-later
#include <cli/CliController.h>

#include <common/Preferences.h>
#include <common/Utils.h>
#include <remote/QuestUpdateCache.h>
#include <quests/QuestListModel.h>
#include <remote/RemoteQuestListModel.h>
#include <remote/QuestUpdater.h>

#include <QTextStream>
#include <QSet>

namespace solarus::launcher {

namespace {
static QString questDataToString(const QuestData& questData) {
  auto infoList = QStringList{};
  infoList << QString{ "Title: %1" }.arg(questData.title.isEmpty() ? "unknown" : questData.title);
  infoList << QString{ "ID: %1" }.arg(questData.id.isEmpty() ? "unknown" : questData.id);
  infoList << QString{ "Version: %1" }.arg(questData.version.isNull() ? "unknown" : questData.version.toString());
  infoList << QString{ "Path: %1" }.arg(questData.path);
  return infoList.join("\n");
}
} // namespace

CliController::CliController(QObject* parent)
  : QObject(parent) {
  _preferences = new Preferences(this);
}

CliController::~CliController() = default;

void CliController::initForUpdateOrUpgrade(Command command, const std::function<void()>& onLoaded) {
  // Initialize components.
  _questListModel = new QuestListModel(this);
  _questListModel->setQuestThumbnailsEnabled(false);
  _remoteQuestListModel = new RemoteQuestListModel(this);
  _questUpdater = new QuestUpdater(this);

  // Connect signals.
  QObject::connect(_questListModel, &QuestListModel::questListChanged, this, [this, onLoaded]() {
    _localLoaded = true;
    checkBothLoaded(onLoaded);
  });
  QObject::connect(
    _remoteQuestListModel, &RemoteQuestListModel::loaded, this, [this, onLoaded](bool success, const QString& errorMsg) {
      if (success) {
        _remoteLoaded = true;
        checkBothLoaded(onLoaded);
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

void CliController::checkBothLoaded(const std::function<void()>& onLoaded) {
  if (!_localLoaded || !_remoteLoaded) {
    return;
  }

  // Both loaded, compare versions and get available updates.
  const auto& localQuests = _questListModel->quests();
  _availableUpdates = _questUpdater->compareVersions(localQuests, _remoteQuestListModel->quests());

  if (onLoaded){
    onLoaded();
  }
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
      initForUpdateOrUpgrade(command, [this, args](){
        doUpdate(args);
      });
      break;
    case Command::Upgrade:
      initForUpdateOrUpgrade(command, [this, args](){
        doUpgrade(args);
      });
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
    case Command::Info:
      initForLocalQuests();
      doInfo(args);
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
  auto message = QString{ "Updates available:\n\n" };
  for (auto it = _availableUpdates.constBegin(); it != _availableUpdates.constEnd(); ++it) {
    const auto& remote = it.value();
    const auto& localQuest = _questListModel->questData(it.key());
    message += remote.title + " (" + remote.id + ") " + localQuest.version.toString() + " → "
               + remote.version.toString() + "\n";
  }

  exitWithCodeAndMessage(EXIT_SUCCESS, message);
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
  auto localQuests = _questListModel->quests();

  // Sort by title.
  std::sort(localQuests.begin(), localQuests.end(), [](const QuestData& a, const QuestData& b) {
    return a.title.toLower() < b.title.toLower();
  });

  auto message = QString{ "Quest(s) in library: %1\n\n" }.arg(localQuests.size());

  // Add all quests info.
  for (const auto& questData : localQuests) {
    message += questDataToString(questData) + "\n\n";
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
  auto message = QString{ "Added quest(s): %1\n\n" }.arg(addedPaths.size());
  for (const auto& path : std::as_const(addedPaths)) {
    const auto& questData = _questListModel->questData(path);
    message += questDataToString(questData) + "\n\n";
  }
  if (!alreadyInList.isEmpty()) {
    message += QString{ "\nAlready in library:\n" };
    for (const auto& path : std::as_const(alreadyInList)) {
      message += QString{ "  %1\n" }.arg(path);
    }
  }
  if (!errors.isEmpty()) {
    message += QString{ "\nInvalid path or not a Solarus quest:\n" };
    for (const auto& path : std::as_const(errors)) {
      message += QString{ "  %1\n" }.arg(path);
    }
  }

  // Exit.
  exitWithCodeAndMessage(EXIT_SUCCESS, message);
}

void CliController::doRemove(const QStringList& args) {
  if (args.isEmpty()) {
    exitWithCodeAndMessage(EXIT_FAILURE, "Error: No quest path(s) provided to remove");
    return;
  }

  // Collect quest(s) to remove.
  const auto processedArgs = questsToProcess(args);
  const auto& toBeRemoved = processedArgs.validPaths;
  const auto& nonExistentPaths = processedArgs.invalidPaths;

  // Remove quest(s).
  for (const auto& path : std::as_const(toBeRemoved)) {
    _questListModel->removeQuest(path);
  }

  // Update preferences.
  _preferences->setQuestList(_questListModel->questPathList());

  // Print summary.
  auto message = QString{ "Removed quest(s): %1\n\n" }.arg(toBeRemoved.size());
  message += toBeRemoved.join("\n") + "\n";

  if (!nonExistentPaths.isEmpty()) {
    message += QString{ "\nThe following quest(s) were not found in the library:\n\n" };
    message += nonExistentPaths.join("\n") + "\n";
  }

  // Exit.
  exitWithCodeAndMessage(EXIT_SUCCESS, message);
}

void CliController::doInfo(const QStringList& args) {
  if (args.isEmpty()) {
    exitWithCodeAndMessage(EXIT_FAILURE, "Error: No quest path(s) provided to get info");
    return;
  }

  const auto processedArgs = questsToProcess(args);
  const auto& validPaths = processedArgs.validPaths;
  const auto& invalidPaths = processedArgs.invalidPaths;

  auto message = QString{};

  // Add info for valid quests.
  for (const auto& path : std::as_const(validPaths)) {
    const auto& questData = _questListModel->questData(path);
    message += questDataToString(questData) + "\n\n";
  }

  if (!invalidPaths.isEmpty()) {
    message += QString{ "\nThe following quest(s) were not found in the library:\n\n" };
    message += invalidPaths.join("\n") + "\n";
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

CliController::QuestsToProcessResult CliController::questsToProcess(const QStringList& args) const {
  auto validPaths = QSet<QString>{};
  auto invalidPaths = QSet<QString>{};

  for (const auto& path : args) {
    // Check if quest exists in model. Try with path first.
    const auto row = _questListModel->questRow(path);
    if (row != -1) {
      const auto& questData = _questListModel->questDataAt(row);
      validPaths.insert(questData.path);
    } else {
      // Try with quest ID.
      const auto rows = _questListModel->questRowsById(path);
      if (!rows.isEmpty()) {
        for (const auto& questRow : rows) {
          const auto& questData = _questListModel->questDataAt(questRow);
          validPaths.insert(questData.path);
        }
      } else {
        // Not found by path or ID.
        invalidPaths.insert(path);
      }
    }
  }

  return {
    validPaths.values(),
    invalidPaths.values(),
  };
}
} // namespace solarus::launcher
