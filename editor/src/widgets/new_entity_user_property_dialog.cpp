/*
 * Copyright (C) 2014-2018 Christopho, Solarus - http://www.solarus-games.org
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
#include "widgets/new_entity_user_property_dialog.h"
#include "widgets/gui_tools.h"
#include "entities/entity_model.h"

namespace SolarusEditor {

namespace {

constexpr int TYPE_INDEX_STRING = 0;
constexpr int TYPE_INDEX_BOOLEAN = 1;

}

/**
 * @brief Creates a new entity user property dialog.
 * @param key Initial key of the new property.
 * @param value Initial value of the new property (a string or a bool).
 * @param parent Parent object or nullptr.
 */
NewEntityUserPropertyDialog::NewEntityUserPropertyDialog (
  const QString& key, const QVariant& value, QWidget *parent) :
  QDialog(parent) {

  ui.setupUi(this);

  connect(ui.property_type_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &NewEntityUserPropertyDialog::type_changed);

  set_property(QPair<QString, QVariant>(key, value));

  adjustSize();
}

/**
 * @brief Returns the property key and value entered by the user.
 * @return The property.
 */
QPair<QString, QVariant> NewEntityUserPropertyDialog::get_property() const {

  QVariant value;
  if (ui.property_type_field->currentIndex() == TYPE_INDEX_BOOLEAN) {
    value = ui.property_value_check_box->isChecked();
  } else {
    value = ui.property_value_field->text();
  }

  return QPair<QString, QVariant>(ui.property_key_field->text(), value);
}

/**
 * @brief Sets the property displayed in the dialog.
 * @param property The property to set.
 */
void NewEntityUserPropertyDialog::set_property(
    const QPair<QString, QVariant>& property) {

  ui.property_key_field->setText(property.first);

  const bool is_boolean = property.second.typeId() == QMetaType::Bool;
  ui.property_type_field->setCurrentIndex(
        is_boolean ? TYPE_INDEX_BOOLEAN : TYPE_INDEX_STRING);
  ui.property_value_check_box->setChecked(is_boolean && property.second.toBool());
  ui.property_value_field->setText(is_boolean ? "" : property.second.toString());
  type_changed(ui.property_type_field->currentIndex());
}

/**
 * @brief Slot called when the user changes the type of the new property.
 * @param type_index Index of the newly selected type in the combo box.
 */
void NewEntityUserPropertyDialog::type_changed(int type_index) {

  ui.property_value_stack->setCurrentIndex(
        type_index == TYPE_INDEX_BOOLEAN ? 1 : 0);
}

/**
 * @brief Closes the dialog unless the user tries to set invalid data.
 * @param result Result code of the dialog.
 */
void NewEntityUserPropertyDialog::done(int result) {

  if (result == QDialog::Accepted) {

    QString key = ui.property_key_field->text();

    if (!EntityModel::is_valid_user_property_key(key)) {
      GuiTools::error_dialog("Invalid user property key");
      return;
    }
  }

  QDialog::done(result);
}

}
