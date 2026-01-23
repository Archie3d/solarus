// SPDX-License-Identifier: GPL-3.0-or-later
#include <cli/CliApplication.h>
#include <cli/CliController.h>

#include <SolarusLauncherConfig.h>

#include <QString>
#include <QStringList>
#include <QTimer>
#include <QDebug>
#include <QHash>

namespace solarus::launcher {
namespace {
static const auto commandMapping = QHash<QString, CliController::Command>{
  { "--add", CliController::Command::Add },
  { "--info", CliController::Command::Info },
  { "--list", CliController::Command::List },
  { "--remove", CliController::Command::Remove },
  { "--update", CliController::Command::Update },
  { "--upgrade", CliController::Command::Upgrade },
};
} // namespace

void configureCliApplication() {
  // QCoreApplication metadata.
  QCoreApplication::setApplicationName(SOLARUSLAUNCHER_DISPLAY_NAME);
  QCoreApplication::setOrganizationName(SOLARUSLAUNCHER_ORGANISATION);
  QCoreApplication::setOrganizationDomain(SOLARUSLAUNCHER_ORGANISATION_DOMAIN);
  QCoreApplication::setApplicationVersion(SOLARUSLAUNCHER_VERSION);
}

CliApplication::CliApplication(int argc, char* argv[])
  : QCoreApplication(argc, argv) {
  // Convert argv to QStringList.
  QStringList args;
  for (int i = 0; i < argc; ++i) {
    args.append(QString::fromLocal8Bit(argv[i]));
  }

  // Create CLI controller.
  auto* controller = new CliController(this);
  QObject::connect(controller, &CliController::finished, this, [this](int exitCode) {
    QCoreApplication::exit(exitCode);
  });

  // Parse command and start controller after event loop begins.
  QTimer::singleShot(0, this, [controller, args]() {
    const auto firstArg = args.size() > 1 ? args[1] : QString();
    const auto otherArgs = args.mid(2);
    const auto it = commandMapping.find(firstArg);
    if (it != commandMapping.end()) {
      controller->doCommand(it.value(), otherArgs);
    } else {
      controller->exitWithCodeAndMessage(EXIT_FAILURE, "Error: Unknown command");
    }
  });
}

CliApplication::~CliApplication() = default;

bool CliApplication::acceptsCommand(const std::string& cmd) {
  return commandMapping.contains(QString::fromStdString(cmd));
}
} // namespace solarus::launcher
