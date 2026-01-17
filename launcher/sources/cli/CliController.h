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
    List,
    Update,
    Upgrade,
    Add,
    Remove,
  };

  explicit CliController(QObject* parent = nullptr);
  virtual ~CliController();

  /**
   * @brief Execute the given command.
   * @param command The command to execute.
   * @param args Additional arguments for the command.
   */
  void doCommand(Command comman, const QStringList& args = {});

  void exitWithCodeAndMessage(int exitCode, const QString& message = QString());

signals:
  /**
   * @brief Emitted when the CLI operation is complete.
   * @param exitCode The exit code (0 = success, 1 = updates available, 2 = error).
   */
  void finished(int exitCode);

private:
  void initForUpdateOrUpgrade(Command command);
  void initForLocalQuests();
  void checkBothLoaded();
  void doUpdate(const QStringList& args);
  void doUpgrade(const QStringList& args);
  void doList();
  void doAdd(const QStringList& args);
  void doRemove(const QStringList& args);
  void extracted(QString& failed_message);
  void upgradeNext();
  void printMessage(const QString& message);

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
