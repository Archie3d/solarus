// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QApplication>

#include <oclero/QtAppInstanceManager.hpp>
#include <gui/widgets/MainWindow.h>

#include <memory>

namespace oclero::qlementine {
class QlementineStyle;
}

namespace solarus::launcher {
class Controller;

/**
 * @brief Configures the QApplication metadata.
 * Must be done before creating the QApplication instance.
 */
void configureGuiApplication();

/**
 * @brief The Solarus Launcher application.
 * Wraps the QApplication instance and manages the main window.
 */
class GuiApplication : public QApplication {
  Q_OBJECT

public:
  GuiApplication(int& argc, char** argv);
  ~GuiApplication() = default;

protected:
  bool event(QEvent* event) override;

private:
  oclero::QtAppInstanceManager _instanceManager{};
  oclero::qlementine::QlementineStyle* _style{ nullptr };
  Controller* _controller{ nullptr };
  std::unique_ptr<MainWindow> _mainWindow{ nullptr };
};
} // namespace solarus::launcher
