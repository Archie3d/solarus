// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QMap>

#include <remote/RemoteQuestInfo.h>

namespace solarus::launcher {
class QuestListModel;
class RemoteQuestListModel;
class QuestUpdater;
class Preferences;
class QuestUpdateCache;

/**
 * @brief Controller for CLI operations. Executes command then exits.
 */
class CliController : public QObject {
  Q_OBJECT

public:
  enum class Command {
    None,
    Update,
    Upgrade,
  };

  explicit CliController(QObject* parent = nullptr);
  virtual ~CliController();

  /**
   * @brief Execute the given command.
   * @param command The command to execute.
   */
  void doCommand(Command command);

signals:
  /**
   * @brief Emitted when the CLI operation is complete.
   * @param exitCode The exit code (0 = success, 1 = updates available, 2 = error).
   */
  void finished(int exitCode);

private:
  void checkBothLoaded();
  void doUpdate();
  void doUpgrade();
  void upgradeNext();
  void exitWithCodeAndMessage(int exitCode, const QString& message = QString());
  void printMessage(const QString& message);

  Command _command{ Command::None };
  bool _localLoaded{ false };
  bool _remoteLoaded{ false };
  Preferences* _preferences{ nullptr };
  QuestListModel* _questListModel{ nullptr };
  RemoteQuestListModel* _remoteQuestListModel{ nullptr };
  QuestUpdater* _questUpdater{ nullptr };
  QHash<QString, RemoteQuestInfo> _availableUpdates;
  QStringList _upgradeQueue;
  QStringList _upgradeSuccesses;
  QStringList _upgradeFailures;
  QString _currentUpgradePath;
};
} // namespace solarus::launcher
