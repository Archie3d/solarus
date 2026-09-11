/*
 * Copyright (C) 2006-2019 Christopho, Solarus - http://www.solarus-games.org
 *
 * Solarus Quest Editor is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Solarus Quest Editor is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef SOLARUSEDITOR_ENUM_VALUES_DIALOG_H
#define SOLARUSEDITOR_ENUM_VALUES_DIALOG_H

#include "ui_enum_values_dialog.h"
#include <QDialog>

namespace SolarusEditor {

/**
 * @brief A dialog to add and remove the values of a custom property enum.
 *
 * This edits the quest-wide list of values declared for a given custom
 * property key: the caller is responsible for persisting the result to
 * project_db.dat.
 */
class EnumValuesDialog : public QDialog {
  Q_OBJECT

public:

  EnumValuesDialog(
      const QString& key, const QStringList& initial_values, QWidget* parent = nullptr);

  QStringList get_values() const;

public slots:

  virtual void done(int result) override;

private slots:

  void add_value_requested();
  void remove_value_requested();
  void update_remove_button();

private:

  Ui::EnumValuesDialog ui;   /**< The widgets. */

};

}

#endif
