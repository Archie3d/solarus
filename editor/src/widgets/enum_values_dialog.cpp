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
#include "widgets/enum_values_dialog.h"
#include "widgets/gui_tools.h"
#include <QListWidgetItem>
#include <QSet>

namespace SolarusEditor {

/**
 * @brief Creates an enum values dialog.
 * @param key The custom property key this list of values belongs to.
 * @param initial_values The current values, in order.
 * @param parent Parent object or nullptr.
 */
EnumValuesDialog::EnumValuesDialog(
    const QString& key, const QStringList& initial_values, QWidget* parent) :
  QDialog(parent) {

  ui.setupUi(this);

  setWindowTitle(tr("Enum values for '%1'").arg(key));
  ui.title_label->setText(tr("Values of the property '%1':").arg(key));

  for (const QString& value : initial_values) {
    ui.values_list->addItem(value);
  }
  for (int i = 0; i < ui.values_list->count(); ++i) {
    ui.values_list->item(i)->setFlags(
          ui.values_list->item(i)->flags() | Qt::ItemIsEditable);
  }

  connect(ui.add_button, &QPushButton::clicked,
          this, &EnumValuesDialog::add_value_requested);
  connect(ui.remove_button, &QPushButton::clicked,
          this, &EnumValuesDialog::remove_value_requested);
  connect(ui.values_list, &QListWidget::itemSelectionChanged,
          this, &EnumValuesDialog::update_remove_button);

  update_remove_button();
}

/**
 * @brief Returns the values currently in the list, in order.
 * @return The values.
 */
QStringList EnumValuesDialog::get_values() const {

  QStringList values;
  for (int i = 0; i < ui.values_list->count(); ++i) {
    values << ui.values_list->item(i)->text();
  }
  return values;
}

/**
 * @brief Slot called when the user wants to add a new value.
 *
 * Appends a new empty item and immediately opens it for inline editing.
 */
void EnumValuesDialog::add_value_requested() {

  QListWidgetItem* item = new QListWidgetItem();
  item->setFlags(item->flags() | Qt::ItemIsEditable);
  ui.values_list->addItem(item);
  ui.values_list->setCurrentItem(item);
  ui.values_list->editItem(item);
}

/**
 * @brief Slot called when the user wants to remove the selected value(s).
 */
void EnumValuesDialog::remove_value_requested() {

  qDeleteAll(ui.values_list->selectedItems());
}

/**
 * @brief Slot called when the selection changes, to enable/disable the
 * remove button accordingly.
 */
void EnumValuesDialog::update_remove_button() {

  ui.remove_button->setEnabled(!ui.values_list->selectedItems().isEmpty());
}

/**
 * @brief Closes the dialog unless the user tries to set invalid data.
 * @param result Result code of the dialog.
 */
void EnumValuesDialog::done(int result) {

  if (result == QDialog::Accepted) {

    QSet<QString> seen;
    for (const QString& value : get_values()) {
      if (value.isEmpty()) {
        GuiTools::error_dialog(tr("Enum values cannot be empty"));
        return;
      }
      if (seen.contains(value)) {
        GuiTools::error_dialog(tr("Duplicate enum value: '%1'").arg(value));
        return;
      }
      seen.insert(value);
    }
  }

  QDialog::done(result);
}

}
