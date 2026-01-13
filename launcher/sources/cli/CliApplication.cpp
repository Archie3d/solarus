// SPDX-License-Identifier: GPL-3.0-or-later
#include <cli/CliApplication.h>
#include <cli/CliController.h>

#include <SolarusLauncherConfig.h>

#include <QString>
#include <QStringList>
#include <QTimer>
#include <QDebug>

#include <iostream>

namespace solarus::launcher {
void configureQCoreApplication() {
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
    if (args.contains("--update")) {
      controller->doCommand(CliController::Command::Update);
    } else if (args.contains("--upgrade")) {
      controller->doCommand(CliController::Command::Upgrade);
    } else {
      std::cerr << "Error: Unknown command\n";
      QCoreApplication::exit(2);
      return;
    }
  });
}

CliApplication::~CliApplication() = default;
} // namespace solarus::launcher
