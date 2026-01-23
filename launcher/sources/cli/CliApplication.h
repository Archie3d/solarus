// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QCoreApplication>

namespace solarus::launcher {
/**
 * @brief Configures the CLI application metadata and environment.
 * Must be done before creating the application instance.
 */
void configureCliApplication();

/**
 * @brief CLI application that handles argument parsing and controller execution.
 */
class CliApplication : public QCoreApplication {
  Q_OBJECT

public:
  explicit CliApplication(int argc, char* argv[]);
  virtual ~CliApplication();

  static bool acceptsCommand(const std::string& cmd);
};
} // namespace solarus::launcher
