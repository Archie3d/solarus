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
#ifndef SOLARUSEDITOR_EDIT_ENTITY_DIALOG_H
#define SOLARUSEDITOR_EDIT_ENTITY_DIALOG_H

#include "ui_edit_entity_dialog.h"
#include "entities/entity_traits.h"

namespace SolarusEditor {

class MapModel;
enum class ResizeMode;

class EditEntityDialog : public QDialog {
  Q_OBJECT

public:

  explicit EditEntityDialog(EntityModel& entity_before, QWidget* parent = nullptr);

  Quest& get_quest() const;
  MapModel& get_map() const;
  EntityIndex get_entity_index() const;
  EntityModel& get_entity_before() const;
  EntityModelPtr get_entity_after();
  const QList<QPair<QString, QString>>& get_user_property_enum_key_renames_to_propagate() const;

public slots:

  virtual void done(int result) override;

private slots:

  void width_changed(int width);
  void height_changed(int height);
  void direction_changed();

  void add_user_property_requested();
  void change_user_property_key_requested();
  void delete_user_property_requested();
  void move_up_user_property_requested();
  void move_down_user_property_requested();

  void user_property_double_clicked(QTreeWidgetItem* item, int column);
  void user_property_type_changed(QTreeWidgetItem* item, int type_index);
  void user_property_value_changed(QTreeWidgetItem* item, int column);

  void update_user_property_buttons();
  void update_user_property_direction_icon_colors();

private:

  void initialize();
  void apply();
  void initialize_simple_booleans();
  void apply_simple_booleans();
  void initialize_simple_integers();
  void apply_simple_integers();
  void initialize_simple_strings();
  void apply_simple_strings();

  void initialize_behavior();
  void apply_behavior();
  void initialize_breed();
  void apply_breed();
  void initialize_damage_on_enemies();
  void apply_damage_on_enemies();
  void initialize_destination();
  void apply_destination();
  void initialize_destination_map();
  void apply_destination_map();
  void initialize_direction();
  void fill_direction_field(const EntityModel& entity, int selected_direction);
  void apply_direction();
  void initialize_enabled_at_start();
  void apply_enabled_at_start();
  void initialize_font();
  void apply_font();
  void initialize_ground();
  void apply_ground();
  void initialize_layer();
  void apply_layer();
  void initialize_max_moves();
  void apply_max_moves();
  void initialize_model();
  void apply_model();
  void initialize_name();
  void apply_name();
  void initialize_openable_sides();
  void apply_openable_sides();
  void initialize_opening_method();
  void apply_opening_method();
  void initialize_origin();
  void apply_origin();
  void initialize_pattern();
  void apply_pattern();
  void initialize_rotation();
  void apply_rotation();
  void initialize_savegame_variable();
  void apply_savegame_variable();
  void initialize_size();
  void apply_size();
  void initialize_sound();
  void apply_sound();
  void initialize_sprite();
  void apply_sprite();
  void initialize_starting_location_mode();
  void apply_starting_location_mode();
  void initialize_subtype();
  void apply_subtype();
  void update_switch_subtype_dependent_fields();
  void update_direction_choices();
  void initialize_tiled();
  void apply_tiled();
  void initialize_tileset();
  void apply_tileset();
  void update_pattern_chooser_tileset();
  void initialize_transition();
  void apply_transition();
  void initialize_treasure();
  void apply_treasure();
  void initialize_type();
  void apply_type();
  void initialize_weight();
  void apply_weight();
  void initialize_xy();
  void apply_xy();
  void initialize_user_properties();
  void apply_user_properties();
  QTreeWidgetItem* create_user_property_item(const QString& key);
  void setup_user_property_type_combo_box(QTreeWidgetItem* item, const QVariant& value);
  void set_user_property_value_widget(QTreeWidgetItem* item, const QVariant& value);
  QVariant get_user_property_value(QTreeWidgetItem* item) const;
  QComboBox* get_user_property_type_combo_box(QTreeWidgetItem* item) const;
  QToolButton* get_user_property_enum_values_button(QTreeWidgetItem* item) const;
  void update_user_property_enum_values_button(QTreeWidgetItem* item, int type_index);
  void edit_user_property_enum_values(QTreeWidgetItem* item);
  void refresh_user_property_enum_value_widget(QTreeWidgetItem* item);

  void initialize_possibly_optional_field(const QString& field_name,
                                          QLayout* label_layout,
                                          QWidget* label,
                                          QCheckBox* check_box,
                                          QWidget* field);
  void remove_field(QWidget* label, QWidget* field);

  void hide_unexisting_opening_methods();
  QRadioButton* get_opening_method_radio_button(const QString& opening_method);
  QMap<QString, QRadioButton*> get_opening_method_radio_buttons();
  QString get_selected_opening_method();

  QValidator* create_name_validator();
  QValidator* create_dialog_id_validator();
  QValidator* create_savegame_variable_validator();

  void update_size_constraints();

  bool user_property_exists(const QString &key) const;
  QString get_user_property_key_error(QTreeWidgetItem* item) const;
  void edit_user_property_key(QTreeWidgetItem* item);
  void user_property_key_committed(QTreeWidgetItem* item);
  void migrate_user_property_enum_key(QTreeWidgetItem* item, const QString& old_key);
  bool validate_user_properties();
  const QStringList& get_dialog_ids();
  void update_user_property_dialog_selector_widths();

  Ui::EditEntityDialog ui;             /**< The widgets. */
  EntityModel& entity_before;          /**< The entity to edit (remains unchanged). */
  EntityModelPtr entity_after;         /**< A copy of the entity with the modified data. */
  ResizeMode resize_mode;              /**< The current resize mode. */

  /**
   * @brief Info about basic boolean fields represented by a check box.
   *
   * This is used for fields that do not need special code.
   */
  struct SimpleBooleanField {

    SimpleBooleanField(
        const QString& field_name,
        const QString& label_text,
        const QString& check_box_text,
        QWidget* before_widget = nullptr) :
      field_name(field_name),
      label_text(label_text),
      check_box_text(check_box_text),
      check_box(nullptr),
      before_widget(before_widget) {
    }

    QString field_name;
    QString label_text;
    QString check_box_text;
    QCheckBox* check_box;
    QWidget* before_widget;
  };

  /**
   * @brief Info about basic integer fields represented by a spinbox.
   *
   * This is used for integer fields that do not need special code.
   */
  struct SimpleIntegerField {

    SimpleIntegerField(
        const QString& field_name,
        const QString& label_text,
        int minimum,
        int step,
        QWidget* before_widget = nullptr,
        int maximum = 999999) :
      field_name(field_name),
      label_text(label_text),
      minimum(minimum),
      maximum(maximum),
      step(step),
      spinbox(nullptr),
      before_widget(before_widget) {
    }

    QString field_name;
    QString label_text;
    int minimum;
    int maximum;
    int step;
    const QSpinBox* spinbox;
    QWidget* before_widget;
  };

  /**
   * @brief Info about basic string fields represented by a lineedit.
   *
   * This is used for string fields that do not need special code.
   */
  struct SimpleStringField {

    SimpleStringField(
        const QString& field_name,
        const QString& label_text,
        QValidator* validator,
        QWidget* before_widget = nullptr) :
      field_name(field_name),
      label_text(label_text),
      check_box(nullptr),
      line_edit(nullptr),
      validator(validator),
      before_widget(before_widget) {
    }

    QString field_name;
    QString label_text;
    QCheckBox* check_box;
    const QLineEdit* line_edit;
    QValidator* validator;
    QWidget* before_widget;
  };

  QList<SimpleBooleanField> simple_boolean_fields;
  QList<SimpleIntegerField> simple_integer_fields;
  QList<SimpleStringField> simple_string_fields;

  QComboBox* rotation_field = nullptr;  /**< Dynamically created combo box for the
                                         * "rotation" field, or nullptr if the entity
                                         * has no such field. */

  QCheckBox* openable_from_top_check_box = nullptr;     /**< Dynamically created checkboxes for the
                                                          * "openable_from_*" fields, or nullptr if the
                                                          * entity has no such fields. */
  QCheckBox* openable_from_bottom_check_box = nullptr;
  QCheckBox* openable_from_left_check_box = nullptr;
  QCheckBox* openable_from_right_check_box = nullptr;

  QStringList dialog_ids;                       /**< Ids of all dialogs of the quest,
                                                  * loaded on demand. */
  bool dialog_ids_loaded = false;               /**< Whether dialog_ids is loaded. */
  QList<QPair<QString, QString>>
      user_property_enum_key_renames_to_propagate;  /**< (old_key, new_key) pairs the
                                                      * user confirmed to also rename in
                                                      * all other entities of the quest
                                                      * using them as an Enum property. */

};

}

#endif
