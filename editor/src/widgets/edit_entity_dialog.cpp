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
#include "entities/destination.h"
#include "entities/entity_model.h"
#include "widgets/dialog_selector.h"
#include "widgets/edit_entity_dialog.h"
#include "widgets/enum_values_dialog.h"
#include "widgets/gui_tools.h"
#include "widgets/resource_selector.h"
#include "editor_style.h"
#include "map_model.h"
#include "quest.h"
#include "quest_database.h"
#include "tileset_model.h"
#include <oclero/qlementine/style/Delegates.hpp>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QMessageBox>
#include <QPair>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <functional>

namespace SolarusEditor {

namespace {

// Put field names in constants to avoid repeated identical literals.

const QString behavior_field_name = "behavior";
const QString breed_field_name = "breed";
const QString damage_on_enemies_field_name = "damage_on_enemies";
const QString destination_field_name = "destination";
const QString destination_map_field_name = "destination_map";
const QString destruction_sound_field_name = "destruction_sound";
const QString font_field_name = "font";
const QString ground_field_name = "ground";
const QString max_moves_field_name = "max_moves";
const QString maximum_moves_field_name = "maximum_moves";
const QString model_field_name = "model";
const QString openable_from_top_field_name = "openable_from_top";
const QString openable_from_bottom_field_name = "openable_from_bottom";
const QString openable_from_left_field_name = "openable_from_left";
const QString openable_from_right_field_name = "openable_from_right";
const QString opening_method_field_name = "opening_method";
const QString opening_condition_field_name = "opening_condition";
const QString opening_condition_consumed_field_name = "opening_condition_consumed";
const QString pattern_field_name = "pattern";
const QString rotation_field_name = "rotation";
const QString savegame_variable_field_name = "savegame_variable";
const QString sound_field_name = "sound";
const QString sound_id_field_name = "sound_id";
const QString sprite_field_name = "sprite";
const QString starting_location_mode_field_name = "starting_location_mode";
const QString tiled_field_name = "tiled";
const QString tileset_field_name = "tileset";
const QString transition_field_name = "transition";
const QString treasure_name_field_name = "treasure_name";
const QString treasure_variant_field_name = "treasure_variant";
const QString treasure_savegame_variable_field_name = "treasure_savegame_variable";
const QString weight_field_name = "weight";

// Columns of the user properties table.
constexpr int USER_PROPERTY_KEY_COLUMN = 0;
constexpr int USER_PROPERTY_TYPE_COLUMN = 1;
constexpr int USER_PROPERTY_VALUE_COLUMN = 2;

// Indexes in the type combo box of a user property row.
constexpr int USER_PROPERTY_TYPE_INDEX_STRING = 0;
constexpr int USER_PROPERTY_TYPE_INDEX_BOOLEAN = 1;
constexpr int USER_PROPERTY_TYPE_INDEX_NUMBER = 2;
constexpr int USER_PROPERTY_TYPE_INDEX_DIRECTION4 = 3;
constexpr int USER_PROPERTY_TYPE_INDEX_DIRECTION8 = 4;
constexpr int USER_PROPERTY_TYPE_INDEX_ENEMY = 5;
constexpr int USER_PROPERTY_TYPE_INDEX_ITEM = 6;
constexpr int USER_PROPERTY_TYPE_INDEX_SPRITE = 7;
constexpr int USER_PROPERTY_TYPE_INDEX_DIALOG = 8;
constexpr int USER_PROPERTY_TYPE_INDEX_ENUM = 9;

// Width of the type column, just enough for its combo box
// ("Direction8" plus the dropdown arrow) and the "..." button shown next
// to it for the Enum type. The button is actually sized to its own size
// hint (see setup_user_property_type_combo_box()); this is just a generous
// upper bound reserved for it in the column so it is never squeezed below
// that, since some styles just skip painting a toolbutton's label rather
// than eliding it when there isn't enough room.
constexpr int USER_PROPERTY_TYPE_COLUMN_WIDTH = 110;
constexpr int USER_PROPERTY_ENUM_VALUES_BUTTON_WIDTH = 56;
// Default width of the key column.
constexpr int USER_PROPERTY_KEY_COLUMN_WIDTH = 110;
// Minimum width of the value column, so it stays usable to type text in.
constexpr int USER_PROPERTY_VALUE_COLUMN_MIN_WIDTH = 120;
// Extra room for the tree indentation, frame and a possible vertical
// scrollbar, so the three columns above never need a horizontal scrollbar.
constexpr int USER_PROPERTY_TABLE_EXTRA_WIDTH = 30;

/**
 * @brief Item delegate for the key column of the user properties table.
 *
 * Behaves exactly like the default delegate, except that it calls back
 * right after a key edit is committed to the model, i.e. exactly once,
 * when the cell editor is validated by Qt itself (Enter/Tab pressed, or
 * focus lost). This is what lets the key be validated right when the
 * user leaves the field.
 *
 * This is more reliable than QTreeWidget::itemChanged() for that purpose:
 * itemChanged() also fires for the many programmatic setData() calls done
 * elsewhere in this dialog (setting up a new row, changing its type...),
 * which are unrelated to the user actually finishing editing the key and
 * must not be validated as if they were.
 */
class UserPropertyKeyDelegate : public QStyledItemDelegate {
public:

  UserPropertyKeyDelegate(std::function<void(const QModelIndex&)> on_committed, QObject* parent) :
    QStyledItemDelegate(parent),
    on_committed(std::move(on_committed)) {
  }

  void setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const override {
    QStyledItemDelegate::setModelData(editor, model, index);
    on_committed(index);
  }

private:

  std::function<void(const QModelIndex&)> on_committed;
};

/**
 * @brief Resource paths of the direction icons of a direction4 value combo
 * box, in index order.
 */
QStringList direction4_icon_paths() {
  return {
    ":/images/icon_arrow_right.svg",
    ":/images/icon_arrow_up.svg",
    ":/images/icon_arrow_left.svg",
    ":/images/icon_arrow_down.svg"
  };
}

/**
 * @brief Resource paths of the direction icons of a direction8 value combo
 * box, in index order.
 */
QStringList direction8_icon_paths() {
  return {
    ":/images/icon_arrow_right.svg",
    ":/images/icon_arrow_up_right.svg",
    ":/images/icon_arrow_up.svg",
    ":/images/icon_arrow_up_left.svg",
    ":/images/icon_arrow_left.svg",
    ":/images/icon_arrow_down_left.svg",
    ":/images/icon_arrow_down.svg",
    ":/images/icon_arrow_down_right.svg"
  };
}

/**
 * @brief Returns the color that direction icons should currently use in a
 * user property row of the given table.
 *
 * A direction4/direction8 value is shown as a combo box, which is a real
 * widget sitting on top of the row (see EditorStyle::buttonBackgroundColor())
 * rather than text painted by the row itself. Its icons must therefore be
 * recolored by hand to follow the selection, the same way
 * EditorStyle::comboBoxTextColor() recolors that combo box's text: white
 * while the row is the "active" selection (selected and the table has
 * focus), and the normal (unselected) color otherwise.
 *
 * @param table The user properties table.
 * @param item The row to get the icon color for.
 * @return The color to use for that row's direction icons.
 */
QColor get_user_property_row_icon_color(const QTreeWidget* table, const QTreeWidgetItem* item) {

  QColor color = GuiTools::get_themed_icon_color();
  const EditorStyle* style = qobject_cast<const EditorStyle*>(qApp->style());
  if (style == nullptr) {
    return color;
  }

  if (item != nullptr && item->isSelected() && table->hasFocus()) {
    // Same color as the combo box text when the row is actively selected.
    color = style->theme().primaryColorForeground;
  }
  return color;
}

/**
 * @brief Makes sure a direction4/direction8 value combo box's popup list
 * recolors its icons like it already recolors its text (e.g. white on a
 * hovered/highlighted option), instead of leaving them in whatever fixed
 * color they were baked with.
 *
 * Qlementine's popup delegate only does this when the AutoIconColor
 * property of the *combo box itself* is set, but that property is also
 * consulted for the closed combo box's own icon (see
 * EditorStyle::buttonBackgroundColor()), which we already color by hand to
 * match the selected row (see get_user_property_row_icon_color()). Setting
 * it on the combo box would fight with that, so instead this installs a
 * popup delegate bound to the popup view (combo_box->view()) instead, with
 * the property set there only.
 *
 * This has to be (re)tried on more than just creation: EditorStyle::polish()
 * (inherited from Qlementine) unconditionally installs its own default
 * popup delegate on every QComboBox, but only the first time Qt actually
 * polishes the widget -- normally lazily, right before it is first shown --
 * which happens after this combo box is created and would silently
 * overwrite a delegate installed any earlier. So this only takes effect
 * once Qt has polished the widget (QWidget::WA_WState_Polished), which is
 * guaranteed whenever it is called in reaction to the user having actually
 * interacted with this (necessarily visible) combo box, and does nothing
 * otherwise so a later call can retry.
 *
 * @param combo_box The value combo box to fix up.
 */
void ensure_direction_combo_box_popup_delegate(QComboBox* combo_box) {

  static const char* const installed_property = "solarus_direction_popup_delegate_installed";
  if (combo_box->property(installed_property).toBool()) {
    return;
  }
  if (!combo_box->testAttribute(Qt::WA_WState_Polished)) {
    return;
  }

  EditorStyle* style = qobject_cast<EditorStyle*>(qApp->style());
  if (style == nullptr) {
    return;
  }

  QAbstractItemView* popup_view = combo_box->view();
  EditorStyle::setAutoIconColor(popup_view, EditorStyle::AutoIconColor::TextColor);
  combo_box->setItemDelegate(new oclero::qlementine::ComboBoxDelegate(popup_view, *style));
  combo_box->setProperty(installed_property, true);
}

}  // Anonymous namespace.

/**
 * @brief Creates an edit entity dialog.
 * @param entity_before The entity to edit. It may or may not already be on the map.
 * @param parent The parent widget or nullptr.
 */
EditEntityDialog::EditEntityDialog(EntityModel& entity_before, QWidget* parent) :
  QDialog(parent),
  entity_before(entity_before),
  resize_mode(entity_before.get_resize_mode()) {

  ui.setupUi(this);

  EditorStyle::setAutoIconColor(ui.add_property_button, EditorStyle::AutoIconColor::ForegroundColor);
  EditorStyle::setAutoIconColor(ui.change_property_key_button, EditorStyle::AutoIconColor::ForegroundColor);
  EditorStyle::setAutoIconColor(ui.delete_property_button, EditorStyle::AutoIconColor::ForegroundColor);
  EditorStyle::setAutoIconColor(ui.move_property_down_button, EditorStyle::AutoIconColor::ForegroundColor);
  EditorStyle::setAutoIconColor(ui.move_property_up_button, EditorStyle::AutoIconColor::ForegroundColor);

  initialize();
}

/**
 * @brief Returns the quest the map belongs to.
 * @return The quest.
 */
Quest& EditEntityDialog::get_quest() const {
  return get_map().get_quest();
}

/**
 * @brief Returns the map the entity edited belongs to.
 * @return The map.
 */
MapModel& EditEntityDialog::get_map() const {
  return get_entity_before().get_map();
}

/**
 * @brief Returns the index of the entity being edited.
 * @return The entity index on the map before any change.
 */
EntityIndex EditEntityDialog::get_entity_index() const {
  return entity_before.get_index();
}

/**
 * @brief Returns the entity being edited, before any change.
 * @return The entity edited.
 */
EntityModel& EditEntityDialog::get_entity_before() const {
  return entity_before;
}

/**
 * @brief Creates and returns an entity representing the new input data.
 *
 * The created entity is not on the map.
 *
 * @return The new data.
 */
EntityModelPtr EditEntityDialog::get_entity_after() {

  entity_after = EntityModel::clone(get_map(), entity_before.get_index());
  apply();
  return std::move(entity_after);
}

/**
 * @brief Returns the enum property key renames the user confirmed to
 * propagate to all other entities of the quest.
 * @return The (old_key, new_key) pairs to propagate.
 */
const QList<QPair<QString, QString>>&
EditEntityDialog::get_user_property_enum_key_renames_to_propagate() const {

  return user_property_enum_key_renames_to_propagate;
}

/**
 * @brief Closes the dialog unless some user properties have an invalid key.
 * @param result Result code of the dialog.
 */
void EditEntityDialog::done(int result) {

  if (result == QDialog::Accepted && !validate_user_properties()) {
    return;
  }

  QDialog::done(result);
}

/**
 * @brief Slot called when the user changes the width value.
 * @param width The new width value.
 */
void EditEntityDialog::width_changed(int width) {

  ui.size_field->blockSignals(true);

  if (resize_mode == ResizeMode::SQUARE) {
    ui.size_field->set_second_value(width);
  }
  else if (resize_mode == ResizeMode::SINGLE_DIMENSION) {
    ui.size_field->set_second_value(entity_before.get_base_size().height());
  }

  ui.size_field->blockSignals(false);
}

/**
 * @brief Slot called when the user changes the height value.
 * @param width The new height value.
 */
void EditEntityDialog::height_changed(int height) {

  ui.size_field->blockSignals(true);

  if (resize_mode == ResizeMode::SQUARE) {
    ui.size_field->set_first_value(height);
  }
  else if (resize_mode == ResizeMode::SINGLE_DIMENSION) {
    ui.size_field->set_first_value(entity_before.get_base_size().width());
  }

  ui.size_field->blockSignals(false);
}

/**
 * @brief Slot called when the user changes the direction value.
 */
void EditEntityDialog::direction_changed() {

  entity_after = EntityModel::clone(get_map(), entity_before.get_index());
  apply_direction();

  resize_mode = entity_after->get_resize_mode();
  update_size_constraints();

  if (!entity_after->is_size_valid(ui.size_field->get_size())) {
    ui.size_field->set_size(entity_after->get_valid_size());
  }

  entity_after.reset();
}

/**
 * @brief Slot called when the user wants add a new user property.
 *
 * A new row is added directly to the table, with an empty key, the
 * default "String" type and an empty value. The user then fills the key
 * in place: it is checked for validity as soon as it loses focus,
 * @see user_property_key_committed(), and again when the entity dialog is
 * saved, @see validate_user_properties().
 *
 * Adding a new row is refused as long as an existing one still has an
 * invalid key, so that a key left untouched (and therefore never
 * committed) cannot be skipped this way.
 */
void EditEntityDialog::add_user_property_requested() {

  if (!validate_user_properties()) {
    return;
  }

  QTreeWidgetItem* item = create_user_property_item(QString());
  ui.user_properties_table->addTopLevelItem(item);
  setup_user_property_type_combo_box(item, QString());
  set_user_property_value_widget(item, QString());

  // Let the user type the key right away instead of requiring an extra
  // click or a double-click to start editing it.
  edit_user_property_key(item);
}

/**
 * @brief Slot called when the user wants change a user property key.
 */
void EditEntityDialog::change_user_property_key_requested() {

  QTreeWidgetItem* selected = ui.user_properties_table->currentItem();
  if (selected == nullptr) {
    return;
  }

  QString old_key = selected->data(USER_PROPERTY_KEY_COLUMN, 0).toString();
  bool ok;
  QString new_key = QInputDialog::getText(
        this, tr("Change user property key"),
        tr("Change the key of the property '%1':").arg(old_key),
        QLineEdit::Normal, old_key, &ok);

  if (!ok || new_key == old_key) {
    return;
  }

  if (new_key.isEmpty()) {
    GuiTools::error_dialog(tr("The property key cannot be empty"));
    return;
  }

  if (user_property_exists(new_key)) {
    GuiTools::error_dialog(
      tr("The property '%1' already exists").arg(new_key));
    return;
  }

  if (!entity_before.is_valid_user_property_key(new_key)) {
    GuiTools::error_dialog(
      tr("The key '%1' is invalid").arg(new_key));
    return;
  }

  selected->setData(USER_PROPERTY_KEY_COLUMN, 0, new_key);
  migrate_user_property_enum_key(selected, old_key);
  selected->setData(USER_PROPERTY_KEY_COLUMN, Qt::UserRole, new_key);

  // The key identifies which enum this row's values come from: re-evaluate
  // the "..." button and the value combo box under the new key.
  const QComboBox* type_combo_box = get_user_property_type_combo_box(selected);
  if (type_combo_box != nullptr) {
    update_user_property_enum_values_button(selected, type_combo_box->currentIndex());
  }
  refresh_user_property_enum_value_widget(selected);
}

/**
 * @brief Slot called when the user wants delete a user property.
 */
void EditEntityDialog::delete_user_property_requested() {

  QTreeWidgetItem* item = ui.user_properties_table->currentItem();
  if (item != nullptr) {
    delete item;
    update_user_property_buttons();
  }
}

/**
 * @brief Slot called when the user wants move up a user property.
 */
void EditEntityDialog::move_up_user_property_requested() {

  int index = ui.user_properties_table->currentIndex().row();
  if (index <= 0) {
    return;
  }

  QTreeWidgetItem* item = ui.user_properties_table->topLevelItem(index);
  QVariant value = get_user_property_value(item);

  // Item widgets do not survive being taken out of the tree: clear them
  // first so Qt properly deletes them, and recreate them after the move.
  ui.user_properties_table->setItemWidget(item, USER_PROPERTY_TYPE_COLUMN, nullptr);
  ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, nullptr);

  ui.user_properties_table->takeTopLevelItem(index);
  ui.user_properties_table->insertTopLevelItem(index - 1, item);
  setup_user_property_type_combo_box(item, value);
  set_user_property_value_widget(item, value);

  ui.user_properties_table->setCurrentItem(item);
}

/**
 * @brief Slot called when the user wants move down a user property.
 */
void EditEntityDialog::move_down_user_property_requested() {

  int index = ui.user_properties_table->currentIndex().row();
  int count = ui.user_properties_table->topLevelItemCount();
  if (index >= count - 1) {
    return;
  }

  QTreeWidgetItem* item = ui.user_properties_table->topLevelItem(index);
  QVariant value = get_user_property_value(item);

  // Item widgets do not survive being taken out of the tree: clear them
  // first so Qt properly deletes them, and recreate them after the move.
  ui.user_properties_table->setItemWidget(item, USER_PROPERTY_TYPE_COLUMN, nullptr);
  ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, nullptr);

  ui.user_properties_table->takeTopLevelItem(index);
  ui.user_properties_table->insertTopLevelItem(index + 1, item);
  setup_user_property_type_combo_box(item, value);
  set_user_property_value_widget(item, value);

  ui.user_properties_table->setCurrentItem(item);
}

/**
 * @brief Slot called when the user double click on the user property table.
 */
void EditEntityDialog::user_property_double_clicked(
    QTreeWidgetItem* item, int column) {

  Qt::ItemFlags flags = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
  const bool is_text_value_cell =
      column == USER_PROPERTY_VALUE_COLUMN &&
      ui.user_properties_table->itemWidget(item, USER_PROPERTY_VALUE_COLUMN) == nullptr;
  if (is_text_value_cell || column == USER_PROPERTY_KEY_COLUMN) {
    // Boolean properties are edited with the checkbox widget in the cell,
    // only string and number properties are edited as inline text.
    // The key is always plain inline text.
    flags |= Qt::ItemIsEditable;
  }

  item->setFlags(flags);
}

/**
 * @brief Slot called when the selected user property changes.
 */
void EditEntityDialog::update_user_property_buttons() {

  QTreeWidgetItem* item = ui.user_properties_table->currentItem();
  int index = ui.user_properties_table->currentIndex().row();
  int count = ui.user_properties_table->topLevelItemCount();
  bool exists = item != nullptr;

  ui.change_property_key_button->setEnabled(exists);
  ui.delete_property_button->setEnabled(exists);

  ui.move_property_up_button->setEnabled(exists && index > 0);
  ui.move_property_down_button->setEnabled(exists && index < count - 1);
}

/**
 * @brief Creates a validator for entity name fields.
 * @return A validator that checks entity name inputs.
 */
QValidator* EditEntityDialog::create_name_validator() {

  // Accept everthing except quotes, double quotes, backslashes and whitespaces.
  QRegularExpression regexp("^[^\"'\\\\ \t]*$");
  return new QRegularExpressionValidator(regexp);
}

/**
 * @brief Creates a validator for dialog id fields.
 * @return A validator that checks dialog id inputs.
 */
QValidator* EditEntityDialog::create_dialog_id_validator() {

  // Empty string or only ascii letters, digits, underscores and dots.
  // The first character must be a letter.
  QRegularExpression regexp("^$|^[a-zA-Z_][a-zA-Z0-9_\\.]*$");
  return new QRegularExpressionValidator(regexp);
}

/**
 * @brief Creates a validator for savegame variable fields.
 * @return A validator that checks savegame variable inputs.
 */
QValidator* EditEntityDialog::create_savegame_variable_validator() {

  // Empty string or only ascii letters, digits and underscores.
  // The first character must be a letter.
  QRegularExpression regexp("^$|^[a-zA-Z_][a-zA-Z0-9_]*$");
  return new QRegularExpressionValidator(regexp);
}

/**
 * @brief Fills the fields from the existing entity.
 */
void EditEntityDialog::initialize() {

  initialize_simple_booleans();
  initialize_simple_integers();
  initialize_simple_strings();

  initialize_behavior();
  initialize_breed();
  initialize_damage_on_enemies();
  initialize_destination();
  initialize_destination_map();
  initialize_direction();
  initialize_enabled_at_start();
  initialize_font();
  initialize_ground();
  initialize_layer();
  initialize_max_moves();
  initialize_model();
  initialize_name();
  initialize_openable_sides();
  initialize_opening_method();
  initialize_origin();
  initialize_pattern();
  initialize_rotation();
  initialize_savegame_variable();
  initialize_size();
  initialize_sound();
  initialize_sprite();
  initialize_tiled();
  initialize_starting_location_mode();
  initialize_subtype();
  initialize_tileset();
  initialize_transition();
  initialize_treasure();
  initialize_type();
  initialize_weight();
  initialize_xy();
  initialize_user_properties();

  adjustSize();
}

/**
 * @brief Applies the data in the GUI to the entity.
 */
void EditEntityDialog::apply() {

  apply_simple_booleans();
  apply_simple_integers();
  apply_simple_strings();

  apply_behavior();
  apply_breed();
  apply_damage_on_enemies();
  apply_destination();
  apply_destination_map();
  apply_direction();
  apply_enabled_at_start();
  apply_font();
  apply_ground();
  apply_layer();
  apply_max_moves();
  apply_model();
  apply_name();
  apply_openable_sides();
  apply_opening_method();
  apply_origin();
  apply_pattern();  // Before applying the size.
  apply_rotation();
  apply_savegame_variable();
  apply_size();
  apply_sound();
  apply_sprite();
  apply_tiled();
  apply_starting_location_mode();
  apply_subtype();
  apply_tileset();
  apply_transition();
  apply_treasure();
  apply_type();
  apply_weight();
  apply_xy();
  apply_user_properties();
}

/**
 * @brief Sets up the behavior of a field with a check box or a label depending
 * on whether it is optional.
 * @param field_name The field to initialize.
 * @param label_layout Parent layout of the check box and label to handle
 * (one of them is removed). If nullptr, nothing is removed.
 * @param label A label to be used when the field is mandatory.
 * Can be nullptr.
 * @param check_box A check box to be used instead of the label when the field
 * is optional. Can be nullptr.
 * @param field The field widget to disable when the check box is disabled.
 * Can be nullptr.
 */
void EditEntityDialog::initialize_possibly_optional_field(const QString& field_name,
                                                          QLayout* label_layout,
                                                          QWidget* label,
                                                          QCheckBox* check_box,
                                                          QWidget* field) {

  if (!entity_before.is_field_optional(field_name)) {
    // Mandatory field: remove the check_box if any, keep the label.
    if (label_layout != nullptr && check_box != nullptr) {
      check_box->setChecked(true);  // Make it check even if hidden to simplify apply_xxx() functions.
      check_box->hide();
      label_layout->removeWidget(check_box);
    }
    return;
  }

  // Optional field: remove the label if any, keep the check box.
  if (label_layout != nullptr && label != nullptr) {
    label->hide();
    label_layout->removeWidget(label);
  }

  bool unset = entity_before.is_field_unset(field_name);

  if (unset) {
    if (field != nullptr) {
      field->setEnabled(false);
    }
  }
  else {
    if (check_box != nullptr) {
      check_box->setChecked(true);
    }
  }
  if (check_box != nullptr && field != nullptr) {
    connect(check_box, SIGNAL(toggled(bool)),
            field, SLOT(setEnabled(bool)));
  }
}

/**
 * @brief Removes a row of the form layout.
 * @param label Label of the row or nullptr if there is no label to remove.
 * @param field Field of the row or nullptr if there is no field to remove.
 */
void EditEntityDialog::remove_field(QWidget* label, QWidget* field) {

  if (label != nullptr) {
    label->hide();
    ui.form_layout->removeWidget(label);
  }
  if (field != nullptr) {
    field->hide();
    ui.form_layout->removeWidget(field);
  }
}

/**
 * @brief Initializes the simple boolean fields.
 */
void EditEntityDialog::initialize_simple_booleans() {

  simple_boolean_fields <<
    SimpleBooleanField("default", tr("Default"), tr("Set as the default destination")) <<
    SimpleBooleanField("can_be_cut", tr("Cutting the object"), tr("Can be cut"), ui.damage_on_enemies_layout) <<
    SimpleBooleanField("can_explode", tr("Exploding"), tr("Can explode"), ui.damage_on_enemies_layout) <<
    SimpleBooleanField("can_regenerate", tr("Regeneration"), tr("Can regenerate"), ui.damage_on_enemies_layout) <<
    SimpleBooleanField("pushable", tr("Interactions"), tr("Can be pushed"), ui.max_moves_layout) <<
    SimpleBooleanField("pullable", "", tr("Can be pulled"), ui.max_moves_layout) <<
    SimpleBooleanField("needs_block", tr("Activation"), tr("Requires a block to be activated"), ui.breed_label) <<
    SimpleBooleanField("deactivate_when_leaving", tr("Leaving the switch"), tr("Deactivate when leaving"), ui.breed_label) <<
    SimpleBooleanField("can_be_deactivated", tr("Deactivation"), tr("Can be deactivated"), ui.breed_label) <<
    SimpleBooleanField("stops_hero", tr("Hero"), tr("Obstacle for the hero")) <<
    SimpleBooleanField("stops_enemies", tr("Enemies"), tr("Obstacle for enemies")) <<
    SimpleBooleanField("stops_npcs", tr("NPCs"), tr("Obstacle for NPCs")) <<
    SimpleBooleanField("stops_blocks", tr("Blocks"), tr("Obstacle for blocks")) <<
    SimpleBooleanField("stops_projectiles", tr("Projectiles"), tr("Obstacle for projectiles")) <<
    SimpleBooleanField("allow_movement", tr("Movements"), tr("Allow to move")) <<
    SimpleBooleanField("allow_attack", tr("Sword"), tr("Allow to use the sword")) <<
    SimpleBooleanField("allow_item", tr("Items"), tr("Allow to use equipment items")) <<
    SimpleBooleanField("flip_x", tr("Flip"), tr("Horizontally")) <<
    SimpleBooleanField("flip_y", "", tr("Vertically")) <<
    SimpleBooleanField("looped", tr("Playback"), tr("Play in a loop"));

  for (SimpleBooleanField& field : simple_boolean_fields) {
    if (entity_before.has_field(field.field_name)) {
      QLabel* label = new QLabel(field.label_text, this);
      QCheckBox* check_box = new QCheckBox(field.check_box_text, this);
      check_box->setChecked(entity_before.get_field(field.field_name).toBool());
      field.check_box = check_box;
      int row = 0;
      QFormLayout::ItemRole role;
      if (field.before_widget != nullptr) {
        ui.form_layout->getWidgetPosition(field.before_widget, &row, &role);
      }
      else {
        ui.form_layout->getLayoutPosition(ui.custom_properties_layout, &row, &role);
      }
      if (row != -1) {
        ui.form_layout->insertRow(row, label, check_box);
      }
      else {
        // Widget not found.
        ui.form_layout->addRow(label, check_box);
      }
    }
  }
}

/**
 * @brief Updates the entity from the simple boolean fields.
 */
void EditEntityDialog::apply_simple_booleans() {

  for (const SimpleBooleanField& field : std::as_const(simple_boolean_fields)) {
    if (entity_before.has_field(field.field_name) && field.check_box != nullptr) {
      entity_after->set_field(field.field_name, field.check_box->isChecked());
    }
  }
}

/**
 * @brief Initializes the simple integer fields.
 */
void EditEntityDialog::initialize_simple_integers() {

  simple_integer_fields <<
    SimpleIntegerField("price", tr("Price"), 0, 10, ui.font_field) <<
    SimpleIntegerField("jump_length", tr("Jump length"), 16, 8) <<
    SimpleIntegerField("speed", tr("Speed"), 0, 8) <<
    SimpleIntegerField("inner_radius", tr("Inner radius"), 0, 8) <<
    SimpleIntegerField("outer_radius", tr("Outer radius"), 0, 8) <<
    SimpleIntegerField("gain", tr("Gain (%)"), 0, 5, nullptr, 100) <<
    SimpleIntegerField("required_push_ability", tr("Required push ability"), 1, 1);

  for (SimpleIntegerField& field : simple_integer_fields) {
    if (entity_before.has_field(field.field_name)) {
      QLabel* label = new QLabel(field.label_text, this);
      QSpinBox* spinbox = new QSpinBox(this);
      spinbox->setMinimum(field.minimum);
      spinbox->setMaximum(field.maximum);
      spinbox->setValue(entity_before.get_field(field.field_name).toInt());
      spinbox->setSingleStep(field.step);
      spinbox->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
      field.spinbox = spinbox;
      int row = 0;
      QFormLayout::ItemRole role;
      if (field.before_widget != nullptr) {
        ui.form_layout->getWidgetPosition(field.before_widget, &row, &role);
      }
      else {
        ui.form_layout->getLayoutPosition(ui.custom_properties_layout, &row, &role);
      }
      if (row != -1) {
        ui.form_layout->insertRow(row, label, spinbox);
      }
      else {
        // Widget not found.
        ui.form_layout->addRow(label, spinbox);
      }
    }
  }
}

/**
 * @brief Updates the entity from the simple integer fields.
 */
void EditEntityDialog::apply_simple_integers() {

  for (const SimpleIntegerField& field : std::as_const(simple_integer_fields)) {
    if (entity_before.has_field(field.field_name) && field.spinbox != nullptr) {
      entity_after->set_field(field.field_name, field.spinbox->value());
    }
  }
}

/**
 * @brief Initializes the simple string fields.
 */
void EditEntityDialog::initialize_simple_strings() {

  simple_string_fields <<
    SimpleStringField("cannot_open_dialog", tr("Show a dialog if fails to open"), create_dialog_id_validator(), ui.enabled_at_start_label) <<
    SimpleStringField("dialog", tr("Description dialog id"), create_dialog_id_validator());

  for (SimpleStringField& field : simple_string_fields) {
    if (!entity_before.has_field(field.field_name)) {
      continue;
    }

    QWidget* left_widget = nullptr;
    QLineEdit* line_edit = new QLineEdit(this);
    line_edit->setText(entity_before.get_field(field.field_name).toString());
    if (field.validator != nullptr) {
      line_edit->setValidator(field.validator);
    }
    field.line_edit = line_edit;
    if (!entity_before.is_field_optional(field.field_name)) {
      left_widget = new QLabel(field.label_text, this);
    }
    else {
      field.check_box = new QCheckBox(field.label_text, this);
      initialize_possibly_optional_field(
            field.field_name,
            nullptr,
            nullptr,
            field.check_box,
            line_edit);
      left_widget = field.check_box;
    }

    if (field.before_widget != nullptr) {
      int row = 0;
      QFormLayout::ItemRole role;
      ui.form_layout->getWidgetPosition(field.before_widget, &row, &role);
      if (row != -1) {
        ui.form_layout->insertRow(row, left_widget, line_edit);
      }
      else {
        // Widget not found.
        ui.form_layout->addRow(left_widget, line_edit);
      }
    }
    else {
      ui.form_layout->addRow(left_widget, line_edit);
    }
  }
}

/**
 * @brief Updates the entity from the simple string fields.
 */
void EditEntityDialog::apply_simple_strings() {

  for (const SimpleStringField& field : std::as_const(simple_string_fields)) {
    if (entity_before.has_field(field.field_name) && field.line_edit != nullptr) {
      QString value;
      if (field.check_box == nullptr || field.check_box->isChecked()) {
        value = field.line_edit->text();
      }
      entity_after->set_field(field.field_name, value);
    }
  }
}

/**
 * @brief Initializes the behavior fields.
 */
void EditEntityDialog::initialize_behavior() {

  if (!entity_before.has_field(behavior_field_name)) {
    remove_field(ui.behavior_label, ui.behavior_layout);
    return;
  }

  ui.behavior_item_field->set_quest(get_quest());
  ui.behavior_item_field->set_resource_type(ResourceType::ITEM);

  ui.behavior_dialog_field->setEnabled(false);
  connect(ui.behavior_dialog_radio, SIGNAL(toggled(bool)),
          ui.behavior_dialog_field, SLOT(setEnabled(bool)));
  ui.behavior_item_field->setEnabled(false);
  connect(ui.behavior_item_radio, SIGNAL(toggled(bool)),
          ui.behavior_item_field, SLOT(setEnabled(bool)));

  QString behavior = entity_before.get_field(behavior_field_name).toString();
  // behavior can be one of:
  // - "map",
  // - "dialog#xxx" where xxx is a dialog id,
  // - "item#xxx" where xxx is an item id.

  QStringList parts = behavior.split('#');
  if (parts.size() == 2) {
    QString first = parts.at(0);
    if (first == "dialog") {
      // Show a dialog.
      QString dialog_id = parts.at(1);
      ui.behavior_dialog_radio->setChecked(true);
      ui.behavior_dialog_field->setText(dialog_id);
      ui.behavior_dialog_field->setEnabled(true);
    }
    else if (first == "item") {
      // Call an item script.
      QString item_id = parts.at(1);
      ui.behavior_item_radio->setChecked(true);
      ui.behavior_item_field->set_selected_id(item_id);
      ui.behavior_item_field->setEnabled(true);
    }
    else {
      // The field is invalid: initialize the dialog with "map".
      behavior = "map";
    }
  }
  else if (behavior != "map") {
    // The field is invalid: initialize the dialog with "map".
    behavior = "map";
  }

  if (behavior == "map") {
    // Call the map script.
    ui.behavior_map_radio->setChecked(true);
  }
}

/**
 * @brief Updates the entity from the behavior fields.
 */
void EditEntityDialog::apply_behavior() {

  if (!entity_before.has_field(behavior_field_name)) {
    return;
  }

  QString behavior = "map";
  if (ui.behavior_dialog_radio->isChecked()) {
    QString dialog_id = ui.behavior_dialog_field->text();
    // TODO check that dialog_id is valid
    behavior = QString("dialog#") + dialog_id;
  }
  else if (ui.behavior_item_radio->isChecked()) {
    QString item_id = ui.behavior_item_field->get_selected_id();
    behavior = QString("item#") + item_id;
  }
  entity_after->set_field(behavior_field_name, behavior);
}

/**
 * @brief Initializes the breed field.
 */
void EditEntityDialog::initialize_breed() {

  if (!entity_before.has_field(breed_field_name)) {
    remove_field(ui.breed_label, ui.breed_field);
    return;
  }

  ui.breed_field->set_resource_type(ResourceType::ENEMY);
  ui.breed_field->set_quest(get_quest());
  ui.breed_field->set_tileset_id(get_map().get_tileset_id());
  QString breed = entity_before.get_field(breed_field_name).toString();
  ui.breed_field->set_selected_id(breed);
}

/**
 * @brief Updates the entity from the breed field.
 */
void EditEntityDialog::apply_breed() {

  if (entity_after->has_field(breed_field_name)) {
    entity_after->set_field(breed_field_name, ui.breed_field->get_selected_id());
  }
}

/**
 * @brief Initializes the damage on enemies field.
 */
void EditEntityDialog::initialize_damage_on_enemies() {

  if (!entity_before.has_field(damage_on_enemies_field_name)) {
    remove_field(ui.damage_on_enemies_check_box, ui.damage_on_enemies_layout);
    return;
  }

  int damage_on_enemies = entity_before.get_field(damage_on_enemies_field_name).toInt();
  ui.damage_on_enemies_field->setValue(damage_on_enemies);

  if (damage_on_enemies == 0) {
    ui.damage_on_enemies_layout->setEnabled(false);
  }
  else {
    ui.damage_on_enemies_check_box->setChecked(true);
  }
  connect(ui.damage_on_enemies_check_box, SIGNAL(toggled(bool)),
          ui.damage_on_enemies_layout, SLOT(setEnabled(bool)));
}

/**
 * @brief Updates the entity from the damage on enemies field.
 */
void EditEntityDialog::apply_damage_on_enemies() {

  if (entity_after->has_field(damage_on_enemies_field_name)) {
    entity_after->set_field(damage_on_enemies_field_name, ui.damage_on_enemies_check_box->isChecked() ?
                              ui.damage_on_enemies_field->value() : 0);
  }
}

/**
 * @brief Initializes the destination field.
 */
void EditEntityDialog::initialize_destination() {

  if (!entity_before.has_field(destination_field_name)) {
    remove_field(ui.destination_label, ui.destination_field);
    return;
  }

  QString destination_map_id = entity_before.get_field(destination_map_field_name).toString();
  ui.destination_field->set_map_id(get_quest(), destination_map_id);
  ui.destination_field->set_filtered_by_entity_type(true);
  ui.destination_field->set_entity_type_filter(EntityType::DESTINATION);
  ui.destination_field->add_special_value("", tr("(Default destination)"));
  ui.destination_field->add_special_value("_same", tr("(Same point)"));
  ui.destination_field->add_special_value("_side", tr("(Side of the map)"));
  ui.destination_field->build();
  ui.destination_field->set_selected_name(entity_before.get_field(destination_field_name).toString());
}

/**
 * @brief Updates the entity from the destination field.
 */
void EditEntityDialog::apply_destination() {

  if (entity_before.has_field(destination_field_name)) {
    entity_after->set_field(destination_field_name, ui.destination_field->get_selected_name());
  }
}

/**
 * @brief Initializes the destination map field.
 */
void EditEntityDialog::initialize_destination_map() {

  if (!entity_before.has_field(destination_map_field_name)) {
    remove_field(ui.destination_map_label, ui.destination_map_field);
    return;
  }

  ui.destination_map_field->set_quest(get_quest());
  ui.destination_map_field->set_resource_type(ResourceType::MAP);
  ui.destination_map_field->set_selected_id(entity_before.get_field(destination_map_field_name).toString());

  connect(ui.destination_map_field, &QComboBox::currentTextChanged, this, [this](const QString&) {
    QString map_id = ui.destination_map_field->currentData().toString();
    ui.destination_field->set_map_id(get_quest(), map_id);
    ui.destination_field->build();
  });
}

/**
 * @brief Updates the entity from the destination map field.
 */
void EditEntityDialog::apply_destination_map() {

  if (entity_before.has_field(destination_map_field_name)) {
    entity_after->set_field(destination_map_field_name, ui.destination_map_field->get_selected_id());
  }
}

/**
 * @brief Initializes the direction field.
 */
void EditEntityDialog::initialize_direction() {

  if (!entity_before.has_direction_field()) {
    remove_field(ui.direction_label, ui.direction_layout);
    return;
  }

  fill_direction_field(entity_before, entity_before.get_direction());

  connect(ui.direction_field, SIGNAL(currentIndexChanged(int)),
          this, SLOT(direction_changed()));
}

/**
 * @brief Fills the direction field with the directions allowed by an entity.
 * @param entity The entity whose direction rules to use.
 * @param selected_direction The direction to select if it is allowed.
 * Otherwise, the first choice is selected.
 */
void EditEntityDialog::fill_direction_field(const EntityModel& entity, int selected_direction) {

  ui.direction_field->clear();
  int num_directions = entity.get_num_directions();
  if (entity.is_no_direction_allowed()) {
    ui.direction_field->addItem(entity.get_no_direction_text(), -1);
  }

  QStringList texts;
  if (num_directions == 4) {
    texts = QStringList{
      tr("Right"),
      tr("Up"),
      tr("Left"),
      tr("Down")
    };
  }
  else if (num_directions == 8) {
    texts = QStringList{
      tr("Right"),
      tr("Right-up"),
      tr("Up"),
      tr("Left-up"),
      tr("Left"),
      tr("Left-down"),
      tr("Down"),
      tr("Right-down"),
    };
  }
  else {
    for (int i = 0; i < num_directions; ++num_directions) {
      texts.append(QString::number(i));
    }
  }
  for (int i : entity.get_allowed_directions()) {
    ui.direction_field->addItem(texts[i], i);
  }

  int index = ui.direction_field->findData(selected_direction);
  ui.direction_field->setCurrentIndex(qMax(index, 0));
}

/**
 * @brief Updates the entity from the direction field.
 */
void EditEntityDialog::apply_direction() {

  if (entity_after->has_direction_field()) {
    entity_after->set_direction(ui.direction_field->currentData().toInt());
  }
}

/**
 * @brief Initializes the enabled at start field.
 */
void EditEntityDialog::initialize_enabled_at_start() {

  if (!entity_before.is_dynamic()) {
    remove_field(ui.enabled_at_start_label, ui.enabled_at_start_field);
    return;
  }

  ui.enabled_at_start_field->setChecked(entity_before.is_enabled_at_start());
}

/**
 * @brief Updates the entity from the enabled at start field.
 */
void EditEntityDialog::apply_enabled_at_start() {

  if (!entity_before.is_dynamic()) {
    return;
  }

  entity_after->set_enabled_at_start(ui.enabled_at_start_field->isChecked());
}

/**
 * @brief Initializes the font field.
 */
void EditEntityDialog::initialize_font() {

  if (!entity_before.has_field(font_field_name)) {
    remove_field(ui.font_label, ui.font_field);
    return;
  }

  ui.font_field->set_quest(get_quest());
  ui.font_field->set_resource_type(ResourceType::FONT);
  ui.font_field->add_special_value("", tr("(Default)"), 0);
  QString font = entity_before.get_field(font_field_name).toString();
  ui.font_field->set_selected_id(font);
}

/**
 * @brief Updates the entity from the font field.
 */
void EditEntityDialog::apply_font() {

  if (entity_after->has_field(font_field_name)) {
    entity_after->set_field(font_field_name, ui.font_field->get_selected_id());
  }
}

/**
 * @brief Initializes the ground field.
 */
void EditEntityDialog::initialize_ground() {

  if (!entity_before.has_field(ground_field_name)) {
    remove_field(ui.ground_check_box, ui.ground_field);
    return;
  }

  initialize_possibly_optional_field(
        ground_field_name,
        nullptr,
        nullptr,
        ui.ground_check_box,
        ui.ground_field);

  QString ground_name = entity_before.get_field(ground_field_name).toString();
  ui.ground_field->set_selected_value(GroundTraits::get_by_lua_name(ground_name));
}

/**
 * @brief Updates the entity from the ground field.
 */
void EditEntityDialog::apply_ground() {

  if (entity_after->has_field(ground_field_name)) {
    Ground ground = ui.ground_check_box->isChecked() ? ui.ground_field->get_selected_value() : Ground::WALL;
    entity_after->set_field(ground_field_name, GroundTraits::get_lua_name(ground));
  }
}

/**
 * @brief Initializes the layer field.
 */
void EditEntityDialog::initialize_layer() {

  ui.layer_field->setMinimum(entity_before.get_map().get_min_layer());
  ui.layer_field->setMaximum(entity_before.get_map().get_max_layer());
  ui.layer_field->setValue(entity_before.get_layer());
}

/**
 * @brief Updates the entity from the layer field.
 */
void EditEntityDialog::apply_layer() {

  entity_after->set_layer(ui.layer_field->value());
}

/**
 * @brief Initializes the maximum moves field.
 */
void EditEntityDialog::initialize_max_moves() {

  if (!entity_before.has_field(max_moves_field_name) &&
      !entity_before.has_field(maximum_moves_field_name)) {
    remove_field(nullptr, ui.max_moves_layout);
    return;
  }

  int max_moves = entity_before.get_field(max_moves_field_name).toInt();
  int maximum_moves = entity_before.get_field(maximum_moves_field_name).toInt();

  if (max_moves == -1 && maximum_moves != -1) {
    // The legacy maximum_moves value was set.
    if (maximum_moves == 2) {
      max_moves = -1;  // Unlimited.
    }
    else {
      max_moves = maximum_moves;
    }
  }

  if (max_moves == -1) {
    ui.max_moves_check_box->setChecked(false);
    ui.max_moves_field->setEnabled(false);
  }
  else {
    ui.max_moves_check_box->setChecked(true);
    ui.max_moves_field->setEnabled(true);
    ui.max_moves_field->setValue(max_moves);
  }

  connect(ui.max_moves_check_box, SIGNAL(toggled(bool)),
          ui.max_moves_field, SLOT(setEnabled(bool)));
}

/**
 * @brief Updates the entity from the maximum moves field.
 */
void EditEntityDialog::apply_max_moves() {

  if (entity_after->has_field(max_moves_field_name) ||
      entity_after->has_field(maximum_moves_field_name)) {
    entity_after->set_field(max_moves_field_name, ui.max_moves_check_box->isChecked() ?
                              ui.max_moves_field->value() : -1);
    entity_after->set_field(maximum_moves_field_name, -1);  // Make sure maximum_moves is always unset.
  }
}

/**
 * @brief Initializes the model field.
 */
void EditEntityDialog::initialize_model() {

  if (!entity_before.has_field(model_field_name)) {
    remove_field(ui.model_check_box, ui.model_field);
    return;
  }

  initialize_possibly_optional_field(
        model_field_name,
        nullptr,
        nullptr,
        ui.model_check_box,
        ui.model_field);
  ui.model_field->set_quest(get_quest());
  ui.model_field->set_resource_type(ResourceType::ENTITY);
  QString model = entity_before.get_field(model_field_name).toString();
  ui.model_field->set_selected_id(model);
}

/**
 * @brief Updates the entity from the model field.
 */
void EditEntityDialog::apply_model() {

  if (entity_after->has_field(model_field_name)) {
    entity_after->set_field(model_field_name, ui.model_check_box->isChecked() ?
                              ui.model_field->get_selected_id() : "");
  }
}

/**
 * @brief Initializes the name field.
 */
void EditEntityDialog::initialize_name() {

  if (entity_before.get_type() != EntityType::DESTINATION) {
    ui.name_update_teletransporters_check_box->setVisible(false);
  }

  if (!entity_before.is_dynamic()) {
    remove_field(ui.name_label, ui.name_field);
    return;
  }

  ui.name_field->setText(entity_before.get_name());
  ui.name_field->setValidator(create_name_validator());
}

/**
 * @brief Updates the entity from the name field.
 */
void EditEntityDialog::apply_name() {

  entity_after->set_name(ui.name_field->text());

  if (entity_after->get_type() == EntityType::DESTINATION) {
    const bool update_teletransporters = ui.name_update_teletransporters_check_box->isChecked();
    static_cast<Destination&>(entity_before).set_update_teletransporters(update_teletransporters);
  }
}

/**
 * @brief Initializes the "openable from" side checkboxes.
 */
void EditEntityDialog::initialize_openable_sides() {

  if (!entity_before.has_field(openable_from_top_field_name) ||
      !entity_before.has_field(openable_from_bottom_field_name) ||
      !entity_before.has_field(openable_from_left_field_name) ||
      !entity_before.has_field(openable_from_right_field_name)) {
    return;
  }

  QLabel* label = new QLabel(tr("Openable from"), this);
  QWidget* widget = new QWidget(this);
  QHBoxLayout* layout = new QHBoxLayout(widget);
  layout->setContentsMargins(0, 0, 0, 0);

  openable_from_top_check_box = new QCheckBox(tr("Top"), widget);
  openable_from_top_check_box->setChecked(entity_before.get_field(openable_from_top_field_name).toBool());
  layout->addWidget(openable_from_top_check_box);

  openable_from_left_check_box = new QCheckBox(tr("Left"), widget);
  openable_from_left_check_box->setChecked(entity_before.get_field(openable_from_left_field_name).toBool());
  layout->addWidget(openable_from_left_check_box);

  openable_from_right_check_box = new QCheckBox(tr("Right"), widget);
  openable_from_right_check_box->setChecked(entity_before.get_field(openable_from_right_field_name).toBool());
  layout->addWidget(openable_from_right_check_box);

  openable_from_bottom_check_box = new QCheckBox(tr("Bottom"), widget);
  openable_from_bottom_check_box->setChecked(entity_before.get_field(openable_from_bottom_field_name).toBool());
  layout->addWidget(openable_from_bottom_check_box);

  // Insert right before the "Initial state" field.
  int row = 0;
  QFormLayout::ItemRole role;
  ui.form_layout->getWidgetPosition(ui.enabled_at_start_label, &row, &role);
  if (row != -1) {
    ui.form_layout->insertRow(row, label, widget);
  }
  else {
    // Widget not found.
    ui.form_layout->addRow(label, widget);
  }
}

/**
 * @brief Updates the entity from the "openable from" side checkboxes.
 */
void EditEntityDialog::apply_openable_sides() {

  if (openable_from_top_check_box == nullptr) {
    return;
  }

  entity_after->set_field(openable_from_top_field_name, openable_from_top_check_box->isChecked());
  entity_after->set_field(openable_from_bottom_field_name, openable_from_bottom_check_box->isChecked());
  entity_after->set_field(openable_from_left_field_name, openable_from_left_check_box->isChecked());
  entity_after->set_field(openable_from_right_field_name, openable_from_right_check_box->isChecked());
}

/**
 * @brief Removes the widgets of opening methods that do not exist for this entity type.
 */
void EditEntityDialog::hide_unexisting_opening_methods() {

  // All opening methods are not available for all types of entities.
  QMap<EntityType, QSet<QString>> opening_methods_by_type = {
    { EntityType::DOOR, { "none", "interaction", "interaction_if_savegame_variable", "interaction_if_item", "explosion" } },
    { EntityType::CHEST, { "interaction", "interaction_if_savegame_variable", "interaction_if_item" } }
  };

  const QSet<QString>& opening_methods = opening_methods_by_type.value(entity_before.get_type());
  if (!opening_methods.contains("none")) {
    ui.opening_method_layout->layout()->removeWidget(ui.opening_method_none_radio);
    ui.opening_method_none_radio->hide();
  }
  if (!opening_methods.contains("interaction")) {
    ui.opening_method_layout->layout()->removeWidget(ui.opening_method_interaction_radio);
    ui.opening_method_interaction_radio->hide();
  }
  if (!opening_methods.contains("interaction_if_savegame_variable")) {
    ui.opening_method_layout->layout()->removeItem(ui.opening_condition_savegame_variable_layout);
    ui.opening_method_layout->layout()->removeItem(ui.opening_condition_savegame_variable_consumed_layout);
  }
  if (!opening_methods.contains("interaction_if_item")) {
    ui.opening_method_layout->layout()->removeItem(ui.opening_condition_item_layout);
    ui.opening_method_layout->layout()->removeItem(ui.opening_condition_item_consumed_layout);
  }
  if (!opening_methods.contains("explosion")) {
    ui.opening_method_layout->layout()->removeWidget(ui.opening_method_explosion_radio);
    ui.opening_method_explosion_radio->hide();
  }
}

/**
 * @brief Returns the radio button associated to each opening method value.
 * @return The opening method radio buttons.
 */
QMap<QString, QRadioButton*> EditEntityDialog::get_opening_method_radio_buttons() {

  const QMap<QString, QRadioButton*> buttons = {
    { "none", ui.opening_method_none_radio },
    { "interaction", ui.opening_method_interaction_radio },
    { "interaction_if_savegame_variable", ui.opening_method_savegame_variable_radio },
    { "interaction_if_item", ui.opening_method_item_radio },
    { "explosion", ui.opening_method_explosion_radio }
  };
  return buttons;
}

/**
 * @brief Returns the radio button associated to an opening method value.
 * @param opening_method An opening method.
 * @return The corresponding radio button or nullptr if the opening method is invalid.
 */
QRadioButton* EditEntityDialog::get_opening_method_radio_button(const QString& opening_method) {

  return get_opening_method_radio_buttons().value(opening_method);
}

/**
 * @brief Returns the opening method corresponding to the selected radio button.
 * @return The current opening method or an empty string if no radio button
 * is checked.
 */
QString EditEntityDialog::get_selected_opening_method() {

  const QMap<QString, QRadioButton*>& buttons = get_opening_method_radio_buttons();
  for (auto it = buttons.begin(); it != buttons.end(); ++it) {
    if (it.value()->isChecked()) {
      return it.key();
    }
  }
  return QString();
}

/**
 * @brief Initializes the opening method fields.
 */
void EditEntityDialog::initialize_opening_method() {

  if (!entity_before.has_field(opening_method_field_name) ||
      !entity_before.has_field(opening_condition_field_name) ||
      !entity_before.has_field(opening_condition_consumed_field_name)) {
    remove_field(ui.opening_method_label, ui.opening_method_layout);
    return;
  }

  // Some entity types don't have all values: remove such fields.
  hide_unexisting_opening_methods();

  // Initialize the item selector.
  ui.opening_condition_item_field->set_resource_type(ResourceType::ITEM);
  ui.opening_condition_item_field->set_quest(get_quest());

  // Put the current values into the widgets.
  // opening_method is how to open the chest or door,
  // opening_condition is the required savegame variable or item id depending on the method.
  QString opening_method = entity_before.get_field(opening_method_field_name).toString();
  QString opening_condition = entity_before.get_field(opening_condition_field_name).toString();
  bool opening_condition_consumed = entity_before.get_field(opening_condition_consumed_field_name).toBool();

  // Check the correct radio button.
  const QMap<QString, QRadioButton*>& radios = get_opening_method_radio_buttons();
  QRadioButton* radio = radios.value(opening_method);
  if (radio != nullptr) {
    radio->setChecked(true);
  }
  else {
    // Check a default radio button if the current value is invalid.
    ui.opening_method_interaction_radio->setChecked(true);
  }

  // Prepare the savegame variable fields.
  if (radio == ui.opening_method_savegame_variable_radio) {
    ui.opening_condition_savegame_variable_field->setText(opening_condition);
    ui.opening_condition_savegame_variable_consumed_check_box->setChecked(opening_condition_consumed);
  }
  else {
    ui.opening_condition_savegame_variable_field->setEnabled(false);
    ui.opening_condition_savegame_variable_consumed_check_box->setEnabled(false);
  }
  connect(ui.opening_method_savegame_variable_radio, SIGNAL(toggled(bool)),
          ui.opening_condition_savegame_variable_field, SLOT(setEnabled(bool)));
  connect(ui.opening_method_savegame_variable_radio, SIGNAL(toggled(bool)),
          ui.opening_condition_savegame_variable_consumed_check_box, SLOT(setEnabled(bool)));

  // Prepare the item fields.
  if (radio == ui.opening_method_item_radio) {
    ui.opening_condition_item_field->set_selected_id(opening_condition);
    ui.opening_condition_item_consumed_check_box->setChecked(opening_condition_consumed);
  }
  else {
    ui.opening_condition_item_field->setEnabled(false);
    ui.opening_condition_item_consumed_check_box->setEnabled(false);
  }
  connect(ui.opening_method_item_radio, SIGNAL(toggled(bool)),
          ui.opening_condition_item_field, SLOT(setEnabled(bool)));
  connect(ui.opening_method_item_radio, SIGNAL(toggled(bool)),
          ui.opening_condition_item_consumed_check_box, SLOT(setEnabled(bool)));
}

/**
 * @brief Updates the entity from the opening method fields.
 */
void EditEntityDialog::apply_opening_method() {

  if (!entity_before.has_field(opening_method_field_name) ||
      !entity_before.has_field(opening_condition_field_name) ||
      !entity_before.has_field(opening_condition_consumed_field_name)) {
    remove_field(ui.opening_method_label, ui.opening_method_layout);
    return;
  }

  entity_after->set_field(opening_method_field_name, get_selected_opening_method());

  if (ui.opening_method_savegame_variable_radio->isChecked()) {
    entity_after->set_field(opening_condition_field_name, ui.opening_condition_savegame_variable_field->text());
    entity_after->set_field(opening_condition_consumed_field_name, ui.opening_condition_savegame_variable_consumed_check_box->isChecked());
  }
  else if (ui.opening_method_item_radio->isChecked()) {
    entity_after->set_field(opening_condition_field_name, ui.opening_condition_item_field->get_selected_id());
    entity_after->set_field(opening_condition_consumed_field_name, ui.opening_condition_item_consumed_check_box->isChecked());
  }
}

/**
 * @brief Initializes the origin fields.
 */
void EditEntityDialog::initialize_origin() {

  if (!entity_before.has_origin_fields()) {
    remove_field(ui.origin_label, ui.origin_field);
    return;
  }

  // Initialize spinboxes.
  ui.origin_field->config("x", -999999, 999999);

  // Show the current value in the spinboxes.
  ui.origin_field->set_point(entity_before.get_origin());
}

/**
 * @brief Updates the entity from the origin fields.
 */
void EditEntityDialog::apply_origin() {

  if (entity_after->has_origin_fields()) {
    QPoint origin = ui.origin_field->get_point();
    QPoint old_top_left = entity_after->get_top_left();
    entity_after->set_origin(origin);
    entity_after->set_top_left(old_top_left);
  }
}

/**
 * @brief Initializes the pattern field.
 */
void EditEntityDialog::initialize_pattern() {

  if (!entity_before.has_field(pattern_field_name)) {
    remove_field(ui.pattern_label, ui.pattern_field);
    return;
  }

  // Show the initial value.
  QString value = entity_before.get_field(pattern_field_name).toString();
  ui.pattern_field->set_pattern_id(value);
}

/**
 * @brief Updates the entity from the pattern field.
 */
void EditEntityDialog::apply_pattern() {

  if (!entity_before.has_field(pattern_field_name)) {
    return;
  }

  QString value = ui.pattern_field->get_pattern_id();
  entity_after->set_field(pattern_field_name, value);
}

/**
 * @brief Initializes the rotation field.
 *
 * Placed right after the flip checkboxes (initialize_simple_booleans()),
 * so the field order in the dialog matches the order flip and rotation are
 * actually applied when drawing (flip first, then rotate).
 *
 * Unlike the "Rotate 90°"/"Rotate -90°" context menu actions, changing this
 * combo box does not automatically swap the width/height fields: like the
 * pattern field above, adjust the size field yourself if needed.
 */
void EditEntityDialog::initialize_rotation() {

  if (!entity_before.has_field(rotation_field_name)) {
    return;
  }

  QLabel* label = new QLabel(tr("Rotation"), this);
  QComboBox* combo_box = new QComboBox(this);
  combo_box->addItem(tr("0°"), 0);
  combo_box->addItem(tr("90°"), 90);
  combo_box->addItem(tr("180°"), 180);
  combo_box->addItem(tr("270°"), 270);
  int index = combo_box->findData(entity_before.get_field(rotation_field_name).toInt());
  combo_box->setCurrentIndex(qMax(index, 0));
  rotation_field = combo_box;

  // Same insertion point as the flip checkboxes (initialize_simple_booleans()
  // with no explicit before_widget): right before the custom properties
  // block. Since flip_x/flip_y are initialized first and land there too,
  // this places rotation directly after them.
  int row = 0;
  QFormLayout::ItemRole role;
  ui.form_layout->getLayoutPosition(ui.custom_properties_layout, &row, &role);
  if (row != -1) {
    ui.form_layout->insertRow(row, label, combo_box);
  }
  else {
    // Widget not found.
    ui.form_layout->addRow(label, combo_box);
  }
}

/**
 * @brief Updates the entity from the rotation field.
 */
void EditEntityDialog::apply_rotation() {

  if (entity_after->has_field(rotation_field_name) && rotation_field != nullptr) {
    entity_after->set_field(rotation_field_name, rotation_field->currentData().toInt());
  }
}

/**
 * @brief Initializes the savegame variable field.
 */
void EditEntityDialog::initialize_savegame_variable() {

  if (!entity_before.has_field(savegame_variable_field_name)) {
    remove_field(ui.savegame_variable_check_box, ui.savegame_variable_layout);
    return;
  }

  // Specific check box text for some types of entities.
  const QMap<EntityType, QString> check_box_texts = {
    { EntityType::ENEMY, tr("Save the enemy state") },
    { EntityType::DOOR, tr("Save the door state") }
  };
  QString check_box_text = check_box_texts.value(entity_before.get_type());
  if (!check_box_text.isEmpty()) {
    ui.savegame_variable_check_box->setText(check_box_text);
  }

  // Connect the check box to the field.
  initialize_possibly_optional_field(
        savegame_variable_field_name,
        nullptr,
        nullptr,
        ui.savegame_variable_check_box,
        ui.savegame_variable_layout);

  // Only accept valid identifiers as savegame variable names.
  ui.savegame_variable_field->setValidator(create_savegame_variable_validator());

  // Show the initial value.
  QString value = entity_before.get_field(savegame_variable_field_name).toString();
  ui.savegame_variable_field->setText(value);
}

/**
 * @brief Updates the entity from the savegame variable field.
 */
void EditEntityDialog::apply_savegame_variable() {

  if (entity_before.has_field(savegame_variable_field_name)) {
    QString value = ui.savegame_variable_check_box->isChecked() ?
          ui.savegame_variable_field->text() : "";
    entity_after->set_field(savegame_variable_field_name, value);
  }
}

/**
 * @brief Initializes the size fields.
 */
void EditEntityDialog::initialize_size() {

  if (!entity_before.has_size_fields()) {
    remove_field(ui.size_label, ui.size_field);
    return;
  }

  // Initialize spinboxes.
  ui.size_field->config("x", 8, 999999);

  // Show the current size in the spinboxes.
  ui.size_field->set_size(entity_before.get_size());

  // Tell spinboxes to only make multiples of the base size.
  const QSize& base_size = entity_before.get_base_size();
  ui.size_field->set_first_step(base_size.width());
  ui.size_field->set_first_min(base_size.width());
  ui.size_field->set_second_step(base_size.height());
  ui.size_field->set_second_min(base_size.height());

  // Apply the resize mode contraints.
  update_size_constraints();

  connect(ui.size_field, &PairSpinBox::first_value_changed,
          this, &EditEntityDialog::width_changed);
  connect(ui.size_field, &PairSpinBox::second_value_changed,
          this, &EditEntityDialog::height_changed);
}

/**
 * @brief Updates the entity from the size fields.
 */
void EditEntityDialog::apply_size() {

  if (entity_after->has_size_fields()) {
    QSize size = ui.size_field->get_size();

    // Round the size.
    size = entity_after->get_closest_valid_size(size);
    entity_after->set_size(size);
  }
}

/**
 * @brief Initializes the sound field.
 */
void EditEntityDialog::initialize_sound() {

  QString field_name;
  if (entity_before.has_field(sound_field_name)) {
    field_name = sound_field_name;
  }
  else if (entity_before.has_field(destruction_sound_field_name)) {
    ui.sound_check_box->setText(tr("Play a sound when destroyed"));
    field_name = destruction_sound_field_name;
  }
  else if (entity_before.has_field(sound_id_field_name)) {
    field_name = sound_id_field_name;
  }
  else {
    remove_field(ui.sound_check_box, ui.sound_field);
    return;
  }

  ui.sound_field->set_quest(get_quest());
  initialize_possibly_optional_field(
        field_name,
        nullptr,
        nullptr,
        ui.sound_check_box,
        ui.sound_field);
  QString sound = entity_before.get_field(field_name).toString();
  ui.sound_field->set_selected_id(sound);
}

/**
 * @brief Updates the entity from the sound field.
 */
void EditEntityDialog::apply_sound() {

  QString field_name;
  if (entity_before.has_field(sound_field_name)) {
    field_name = sound_field_name;
  }
  else if (entity_before.has_field(destruction_sound_field_name)) {
    field_name = destruction_sound_field_name;
  }
  else if (entity_before.has_field(sound_id_field_name)) {
    field_name = sound_id_field_name;
  }
  else {
    return;
  }

  entity_after->set_field(field_name, ui.sound_check_box->isChecked() ?
                            ui.sound_field->get_selected_id() : "");
}

/**
 * @brief Initializes the sprite field.
 */
void EditEntityDialog::initialize_sprite() {

  if (!entity_before.has_field(sprite_field_name)) {
    remove_field(ui.sprite_label_check_box, ui.sprite_field);
    return;
  }

  ui.sprite_label_check_box->layout()->setAlignment(ui.sprite_label, Qt::AlignTop);
  ui.sprite_label_check_box->layout()->setAlignment(ui.sprite_check_box, Qt::AlignTop);
  initialize_possibly_optional_field(
        sprite_field_name,
        ui.sprite_label_check_box->layout(),
        ui.sprite_label,
        ui.sprite_check_box,
        ui.sprite_field);
  ui.sprite_field->set_resource_type(ResourceType::SPRITE);
  ui.sprite_field->set_quest(get_quest());
  ui.sprite_field->set_tileset_id(get_map().get_tileset_id());
  QString sprite = entity_before.get_field(sprite_field_name).toString();
  ui.sprite_field->set_selected_id(sprite);

  connect(ui.sprite_check_box, &QCheckBox::clicked,
          ui.tiled_field, &QCheckBox::setEnabled);
}

/**
 * @brief Updates the entity from the sprite field.
 */
void EditEntityDialog::apply_sprite() {

  if (entity_after->has_field(sprite_field_name)) {
    entity_after->set_field(sprite_field_name, ui.sprite_check_box->isChecked() ?
                              ui.sprite_field->get_selected_id() : "");
  }
}

/**
 * @brief Initializes the starting location mode field.
 */
void EditEntityDialog::initialize_starting_location_mode() {

  if (!entity_before.has_field(starting_location_mode_field_name)) {
    remove_field(ui.starting_location_mode_label, ui.starting_location_mode_field);
    return;
  }

  QString starting_location_mode_name = entity_before.get_field(starting_location_mode_field_name).toString();
  ui.starting_location_mode_field->set_selected_value(StartingLocationModeTraits::get_by_lua_name(starting_location_mode_name));
}

/**
 * @brief Updates the entity from the starting location mode field.
 */
void EditEntityDialog::apply_starting_location_mode() {

  if (entity_after->has_field(starting_location_mode_field_name)) {
    entity_after->set_field(
          starting_location_mode_field_name,
          StartingLocationModeTraits::get_lua_name(ui.starting_location_mode_field->get_selected_value())
    );
  }
}

/**
 * @brief Initializes the subtype field.
 */
void EditEntityDialog::initialize_subtype() {

  if (!entity_before.has_subtype_field()) {
    remove_field(ui.subtype_label, ui.subtype_field);
    return;
  }

  int i = 0;
  const SubtypeList& subtypes = entity_before.get_existing_subtypes();
  for (const QPair<QString, QString>& subtype : subtypes) {
    ui.subtype_field->addItem(subtype.second, subtype.first);

    if (entity_before.get_subtype() == subtype.first) {
      ui.subtype_field->setCurrentIndex(i);
    }
    ++i;
  }

  if (entity_before.get_type() == EntityType::SWITCH) {
    connect(ui.subtype_field, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &EditEntityDialog::update_switch_subtype_dependent_fields);
    update_switch_subtype_dependent_fields();
  }

  if (entity_before.has_direction_field()) {
    connect(ui.subtype_field, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &EditEntityDialog::update_direction_choices);
  }
}

/**
 * @brief Refreshes the allowed directions after the subtype was changed.
 *
 * The directions allowed by some entities depend on their subtype.
 */
void EditEntityDialog::update_direction_choices() {

  EntityModelPtr entity =
      EntityModel::clone(get_map(), entity_before.get_index());
  entity->set_subtype(ui.subtype_field->currentData().toString());

  ui.direction_field->blockSignals(true);
  fill_direction_field(*entity, ui.direction_field->currentData().toInt());
  ui.direction_field->blockSignals(false);

  direction_changed();
}

/**
 * @brief Enables or disables the switch fields that only make sense for
 * some subtypes of switches.
 *
 * "Requires a block" and "Inactive when leaving" only apply to walkable
 * switches, while "Can be deactivated" only applies to arrow_target and
 * solid switches.
 */
void EditEntityDialog::update_switch_subtype_dependent_fields() {

  const QString subtype = ui.subtype_field->currentData().toString();
  const bool walkable = subtype == "walkable";
  const bool arrow_or_solid = subtype == "arrow_target" || subtype == "solid";

  for (SimpleBooleanField& field : simple_boolean_fields) {
    if (field.check_box == nullptr) {
      continue;
    }
    if (field.field_name == "needs_block" ||
        field.field_name == "deactivate_when_leaving") {
      field.check_box->setEnabled(walkable);
    }
    else if (field.field_name == "can_be_deactivated") {
      field.check_box->setEnabled(arrow_or_solid);
    }
  }
}

/**
 * @brief Updates the entity from the subtype field.
 */
void EditEntityDialog::apply_subtype() {

  if (entity_after->has_subtype_field()) {
    entity_after->set_subtype(ui.subtype_field->currentData().toString());
  }
}

/**
 * @brief Initializes the tiled field.
 */
void EditEntityDialog::initialize_tiled() {

  if (!entity_before.has_field(tiled_field_name)) {
    remove_field(nullptr, ui.tiled_field);
    return;
  }

  if (!ui.sprite_check_box->isChecked()) {
    ui.tiled_field->setEnabled(false);
  }
  else {
    ui.tiled_field->setEnabled(true);
  }
  ui.tiled_field->setChecked(entity_before.get_field(tiled_field_name).toBool());
}

/**
 * @brief Updates the entity from the tiled field.
 */
void EditEntityDialog::apply_tiled() {

  if (entity_after->has_field(tiled_field_name)) {
    entity_after->set_field(tiled_field_name, ui.tiled_field->isChecked());
  }
}

/**
 * @brief Initializes the tileset field.
 */
void EditEntityDialog::initialize_tileset() {

  if (!entity_before.has_field(tileset_field_name)) {
    remove_field(ui.tileset_label, ui.tileset_layout);
    return;
  }

  ui.tileset_field->set_quest(get_quest());
  ui.tileset_field->set_resource_type(ResourceType::TILESET);

  QString tileset_id = entity_before.get_field(tileset_field_name).toString();
  if (tileset_id.isEmpty()) {
    ui.tileset_from_map_radio->setChecked(true);
    ui.tileset_field->setEnabled(false);
  }
  else {
    ui.tileset_other_radio->setChecked(true);
    ui.tileset_field->set_selected_id(tileset_id);
  }

  connect(ui.tileset_from_map_radio, &QRadioButton::clicked, this, [this]() {
    ui.tileset_field->setEnabled(false);
    update_pattern_chooser_tileset();
  });
  connect(ui.tileset_other_radio, &QRadioButton::clicked, this, [this]() {
    ui.tileset_field->setEnabled(true);
    update_pattern_chooser_tileset();
  });

  connect(ui.tileset_field, &QComboBox::currentTextChanged,
          this, &EditEntityDialog::update_pattern_chooser_tileset);

  update_pattern_chooser_tileset();
}

/**
 * @brief Updates the entity from the tileset field.
 */
void EditEntityDialog::apply_tileset() {

  if (entity_before.has_field(tileset_field_name)) {
    QString tileset_id;
    if (ui.tileset_other_radio->isChecked()) {
      tileset_id = ui.tileset_field->get_selected_id();
    }
    entity_after->set_field(tileset_field_name, tileset_id);
  }
}

/**
 * @brief Sets the tileset of the pattern chooser.
 */
void EditEntityDialog::update_pattern_chooser_tileset() {

  QString tileset_id;
  if (ui.tileset_other_radio->isChecked()) {
    tileset_id = ui.tileset_field->get_selected_id();
    if (!tileset_id.isEmpty()) {
      TilesetModel* tileset = get_quest().get_tileset(tileset_id);
      ui.pattern_field->set_tileset(tileset);
      return;
    }
  }

  // Use the tileset of the map otherwise.
  ui.pattern_field->set_tileset(get_map().get_tileset_model());
}

/**
 * @brief Initializes the transition field.
 */
void EditEntityDialog::initialize_transition() {

  if (!entity_before.has_field(transition_field_name)) {
    remove_field(ui.transition_label, ui.transition_field);
    return;
  }

  QString transition_name = entity_before.get_field(transition_field_name).toString();
  ui.transition_field->set_selected_value(TransitionTraits::get_by_lua_name(transition_name));
}

/**
 * @brief Updates the entity from the transition field.
 */
void EditEntityDialog::apply_transition() {

  if (entity_after->has_field(transition_field_name)) {
    entity_after->set_field(transition_field_name, TransitionTraits::get_lua_name(ui.transition_field->get_selected_value()));
  }
}

/**
 * @brief Initializes the treasure field.
 */
void EditEntityDialog::initialize_treasure() {

  if (!entity_before.has_field(treasure_name_field_name) ||
      !entity_before.has_field(treasure_variant_field_name) ||
      !entity_before.has_field(treasure_savegame_variable_field_name)
  ) {
    remove_field(ui.treasure_label, ui.treasure_layout);
    return;
  }

  ui.treasure_name_field->set_resource_type(ResourceType::ITEM);
  ui.treasure_name_field->set_quest(get_quest());
  ui.treasure_name_field->set_tileset_id(get_map().get_tileset_id());
  ui.treasure_name_field->add_special_value("", tr("(None)"), 0);  // Add the special value "None".

  // Only accept valid identifiers as savegame variable names.
  ui.treasure_savegame_variable_field->setValidator(create_savegame_variable_validator());

  QString treasure_name = entity_before.get_field(treasure_name_field_name).toString();
  ui.treasure_name_field->set_selected_id(treasure_name);
  ui.treasure_variant_field->setValue(entity_before.get_field(treasure_variant_field_name).toInt());
  QString treasure_savegame_variable = entity_before.get_field(treasure_savegame_variable_field_name).toString();
  if (treasure_savegame_variable.isEmpty()) {
    ui.treasure_savegame_variable_label->setEnabled(false);
    ui.treasure_savegame_variable_field->setEnabled(false);
  }
  else {
    ui.treasure_savegame_variable_field->setText(treasure_savegame_variable);
    ui.save_treasure_check_box->setChecked(true);
  }
  connect(ui.save_treasure_check_box, SIGNAL(toggled(bool)),
          ui.treasure_savegame_variable_label, SLOT(setEnabled(bool)));
  connect(ui.save_treasure_check_box, SIGNAL(toggled(bool)),
          ui.treasure_savegame_variable_field, SLOT(setEnabled(bool)));
}

/**
 * @brief Updates the entity from the tresaure fields.
 */
void EditEntityDialog::apply_treasure() {

  if (!entity_after->has_field(treasure_name_field_name) ||
      !entity_after->has_field(treasure_variant_field_name) ||
      !entity_after->has_field(treasure_savegame_variable_field_name)) {
    return;
  }

  entity_after->set_field(treasure_name_field_name, ui.treasure_name_field->get_selected_id());
  entity_after->set_field(treasure_variant_field_name, ui.treasure_variant_field->value());
  entity_after->set_field(treasure_savegame_variable_field_name, ui.save_treasure_check_box->isChecked() ?
                            ui.treasure_savegame_variable_field->text() : "");
}

/**
 * @brief Initializes the type field.
 */
void EditEntityDialog::initialize_type() {

  ui.type_field->setText(EntityTraits::get_friendly_name(entity_before.get_type()));
}

/**
 * @brief Updates the entity from the type field.
 */
void EditEntityDialog::apply_type() {

  // Nothing to do: the type is a read-only field.
  Q_ASSERT(EntityTraits::get_friendly_name(entity_after->get_type()) == ui.type_field->text());
}

/**
 * @brief Initializes the weight field.
 */
void EditEntityDialog::initialize_weight() {

  if (!entity_before.has_field(weight_field_name)) {
    remove_field(ui.weight_check_box, ui.weight_layout);
    return;
  }

  int weight = entity_before.get_field(weight_field_name).toInt();
  if (weight == -1) {
    ui.weight_layout->setEnabled(false);
    ui.weight_check_box->setChecked(false);
  }
  else {
    ui.weight_layout->setEnabled(true);
    ui.weight_check_box->setChecked(true);
    ui.weight_field->setValue(weight);
  }

  connect(ui.weight_check_box, SIGNAL(toggled(bool)),
          ui.weight_layout, SLOT(setEnabled(bool)));
}

/**
 * @brief Updates the entity from the wight field.
 */
void EditEntityDialog::apply_weight() {

  if (entity_after->has_field(weight_field_name)) {
    entity_after->set_field(weight_field_name, ui.weight_check_box->isChecked() ?
                              ui.weight_field->value() : -1);
  }
}

/**
 * @brief Initializes the position field.
 */
void EditEntityDialog::initialize_xy() {

  ui.xy_field->config(",", -99999, 999999, 8);
  ui.xy_field->set_point(entity_before.get_xy());
}

/**
 * @brief Updates the entity from the position fields.
 */
void EditEntityDialog::apply_xy() {

  // The origin might have changed as well.
  entity_after->set_top_left(ui.xy_field->get_point() - entity_before.get_origin());
}

/**
 * @brief Initializes the user properties table.
 */
void EditEntityDialog::initialize_user_properties() {

  connect(ui.add_property_button, &QPushButton::clicked,
          this, &EditEntityDialog::add_user_property_requested);
  connect(ui.change_property_key_button, &QPushButton::clicked,
          this, &EditEntityDialog::change_user_property_key_requested);
  connect(ui.delete_property_button, &QPushButton::clicked,
          this, &EditEntityDialog::delete_user_property_requested);
  connect(ui.move_property_up_button, &QPushButton::clicked,
          this, &EditEntityDialog::move_up_user_property_requested);
  connect(ui.move_property_down_button, &QPushButton::clicked,
          this, &EditEntityDialog::move_down_user_property_requested);

  connect(ui.user_properties_table, &QTreeWidget::itemDoubleClicked,
          this, &EditEntityDialog::user_property_double_clicked);
  connect(ui.user_properties_table, &QTreeWidget::itemChanged,
          this, &EditEntityDialog::user_property_value_changed);

  // Validate the key exactly when Qt considers its inline edit finished
  // (Enter/Tab pressed, or the cell losing focus), rather than reacting to
  // itemChanged() which also fires for unrelated programmatic changes.
  ui.user_properties_table->setItemDelegateForColumn(
        USER_PROPERTY_KEY_COLUMN,
        new UserPropertyKeyDelegate(
          [this](const QModelIndex& index) {
            QTreeWidgetItem* item = ui.user_properties_table->itemFromIndex(index);
            if (item != nullptr) {
              user_property_key_committed(item);
            }
          },
          ui.user_properties_table));

  connect(ui.user_properties_table->selectionModel(), &QItemSelectionModel::selectionChanged,
          this, &EditEntityDialog::update_user_property_buttons);
  connect(ui.user_properties_table->selectionModel(), &QItemSelectionModel::selectionChanged,
          this, &EditEntityDialog::update_user_property_direction_icon_colors);

  // Direction icons are recolored to match the row selection (see
  // get_user_property_row_icon_color()), which also depends on whether the
  // table itself has focus (e.g. it loses it when a value combo box is
  // opened). There is no per-widget focus signal, so watch focus changes
  // application-wide.
  connect(qApp, &QApplication::focusChanged,
          this, &EditEntityDialog::update_user_property_direction_icon_colors);

  // Direction icons are baked pixmaps: they also need to be regenerated
  // whenever the user switches the editor between the light and dark theme.
  const EditorStyle* style = qobject_cast<const EditorStyle*>(qApp->style());
  if (style != nullptr) {
    connect(style, &EditorStyle::actual_mode_changed,
            this, &EditEntityDialog::update_user_property_direction_icon_colors);
  }

  // Keep the type column just wide enough for its combo box and the "..."
  // button shown next to it for the Enum type, and let the value column use
  // the remaining space (it is the last column, which QTreeWidget stretches
  // by default).
  const int type_column_width = USER_PROPERTY_TYPE_COLUMN_WIDTH + USER_PROPERTY_ENUM_VALUES_BUTTON_WIDTH;
  ui.user_properties_table->setColumnWidth(USER_PROPERTY_KEY_COLUMN, USER_PROPERTY_KEY_COLUMN_WIDTH);
  ui.user_properties_table->header()->setSectionResizeMode(
        USER_PROPERTY_TYPE_COLUMN, QHeaderView::Fixed);
  ui.user_properties_table->setColumnWidth(USER_PROPERTY_TYPE_COLUMN, type_column_width);

  // Dialog selectors only take half of the value column.
  connect(ui.user_properties_table->header(), &QHeaderView::sectionResized,
          this, &EditEntityDialog::update_user_property_dialog_selector_widths);
  connect(ui.user_properties_table->header(), &QHeaderView::geometriesChanged,
          this, &EditEntityDialog::update_user_property_dialog_selector_widths);

  // Some entity types have few enough other fields that this dialog would
  // otherwise shrink narrower than the three columns above, forcing a
  // horizontal scrollbar on the table.
  ui.user_properties_table->setMinimumWidth(
        USER_PROPERTY_KEY_COLUMN_WIDTH + type_column_width +
        USER_PROPERTY_VALUE_COLUMN_MIN_WIDTH + USER_PROPERTY_TABLE_EXTRA_WIDTH);

  int count = entity_before.get_user_property_count();
  for (int i = 0; i < count; i++) {
    QPair<QString, QVariant> property = entity_before.get_user_property(i);
    QTreeWidgetItem* item = create_user_property_item(property.first);
    ui.user_properties_table->addTopLevelItem(item);
    setup_user_property_type_combo_box(item, property.second);
    set_user_property_value_widget(item, property.second);
  }
}

/**
 * @brief Updates the entity from the user properties table.
 */
void EditEntityDialog::apply_user_properties() {

  int entity_count = entity_after->get_user_property_count();
  for (int i = 0; i < entity_count; ++i) {
    entity_after->remove_user_property(0);
  }

  int table_count = ui.user_properties_table->topLevelItemCount();
  for (int i = 0; i < table_count; ++i) {
    QTreeWidgetItem* item = ui.user_properties_table->topLevelItem(i);
    QPair<QString, QVariant> property = qMakePair(
      item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString(),
      get_user_property_value(item)
    );
    entity_after->add_user_property(property);
  }
}

/**
 * @brief Creates a bare user property row with only its key set.
 *
 * The item must be added to the tree before setting up its widgets,
 * @see setup_user_property_type_combo_box(), @see set_user_property_value_widget().
 *
 * @param key The key of the property.
 * @return The new item, not added to the tree yet.
 */
QTreeWidgetItem* EditEntityDialog::create_user_property_item(const QString& key) {

  QTreeWidgetItem* item = new QTreeWidgetItem();
  item->setData(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole, key);
  // Kept in sync with the key on every successful rename (see
  // migrate_user_property_enum_key()), to always know the key a rename
  // started from.
  item->setData(USER_PROPERTY_KEY_COLUMN, Qt::UserRole, key);
  item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
  return item;
}

/**
 * @brief Creates and embeds the type combo box of a user property row.
 *
 * The item must already be added to the tree.
 *
 * @param item The row to set up.
 * @param value The current value of the property, used to select the
 * initial type.
 */
void EditEntityDialog::setup_user_property_type_combo_box(
    QTreeWidgetItem* item, const QVariant& value) {

  QComboBox* type_combo_box = new QComboBox();
  type_combo_box->addItem(tr("String"));
  type_combo_box->addItem(tr("Boolean"));
  type_combo_box->addItem(tr("Number"));
  type_combo_box->addItem(tr("Direction4"));
  type_combo_box->addItem(tr("Direction8"));
  type_combo_box->addItem(tr("Enemy"));
  type_combo_box->addItem(tr("Item"));
  type_combo_box->addItem(tr("Sprite"));
  type_combo_box->addItem(tr("Dialog"));
  type_combo_box->addItem(tr("Enum"));
  // Never let the combo box ask for more than the (fixed-width) type column:
  // its natural size hint can otherwise overflow into the value column.
  type_combo_box->setMaximumWidth(USER_PROPERTY_TYPE_COLUMN_WIDTH);

  int type_index = USER_PROPERTY_TYPE_INDEX_STRING;
  if (value.typeId() == QMetaType::Bool) {
    type_index = USER_PROPERTY_TYPE_INDEX_BOOLEAN;
  } else if (value.typeId() == QMetaType::Double) {
    type_index = USER_PROPERTY_TYPE_INDEX_NUMBER;
  } else if (value.canConvert<UserPropertyDirection4Value>()) {
    type_index = USER_PROPERTY_TYPE_INDEX_DIRECTION4;
  } else if (value.canConvert<UserPropertyDirection8Value>()) {
    type_index = USER_PROPERTY_TYPE_INDEX_DIRECTION8;
  } else if (value.canConvert<UserPropertyEnemyValue>()) {
    type_index = USER_PROPERTY_TYPE_INDEX_ENEMY;
  } else if (value.canConvert<UserPropertyItemValue>()) {
    type_index = USER_PROPERTY_TYPE_INDEX_ITEM;
  } else if (value.canConvert<UserPropertySpriteValue>()) {
    type_index = USER_PROPERTY_TYPE_INDEX_SPRITE;
  } else if (value.canConvert<UserPropertyDialogValue>()) {
    type_index = USER_PROPERTY_TYPE_INDEX_DIALOG;
  } else if (value.canConvert<UserPropertyEnumValue>()) {
    type_index = USER_PROPERTY_TYPE_INDEX_ENUM;
  }
  type_combo_box->setCurrentIndex(type_index);

  connect(type_combo_box, qOverload<int>(&QComboBox::currentIndexChanged),
          this, [this, item](int type_index) {
    user_property_type_changed(item, type_index);
  });

  // The "..." button is only shown for the Enum type, to edit the list of
  // values allowed for the row's current key (see
  // update_user_property_enum_values_button()).
  QToolButton* enum_values_button = new QToolButton();
  enum_values_button->setText(tr("..."));
  // QToolButton defaults to icon-only display: without this, a text-only
  // button like this one renders empty.
  enum_values_button->setToolButtonStyle(Qt::ToolButtonTextOnly);
  // Size to content instead of the generous width some styles otherwise
  // give a toolbutton: capping it any smaller than its own size hint would
  // leave no room to actually paint the text (some styles then just skip
  // drawing it instead of eliding, i.e. an empty-looking button).
  enum_values_button->setMaximumWidth(enum_values_button->sizeHint().width());
  enum_values_button->setToolTip(tr("Edit the values of this enum property"));
  connect(enum_values_button, &QToolButton::clicked, this, [this, item]() {
    edit_user_property_enum_values(item);
  });

  QWidget* container = new QWidget();
  QHBoxLayout* container_layout = new QHBoxLayout(container);
  container_layout->setContentsMargins(0, 0, 0, 0);
  container_layout->setSpacing(0);
  container_layout->addWidget(type_combo_box);
  container_layout->addWidget(enum_values_button);

  ui.user_properties_table->setItemWidget(item, USER_PROPERTY_TYPE_COLUMN, container);

  update_user_property_enum_values_button(item, type_index);
}

/**
 * @brief Returns the type combo box of a user property row.
 * @param item The row to get the combo box of.
 * @return The combo box, or nullptr if the row has no such widget yet.
 */
QComboBox* EditEntityDialog::get_user_property_type_combo_box(QTreeWidgetItem* item) const {

  QWidget* container = ui.user_properties_table->itemWidget(item, USER_PROPERTY_TYPE_COLUMN);
  if (container == nullptr) {
    return nullptr;
  }
  return container->findChild<QComboBox*>();
}

/**
 * @brief Returns the "..." button of a user property row, that opens the
 * enum values dialog.
 * @param item The row to get the button of.
 * @return The button, or nullptr if the row has no such widget yet.
 */
QToolButton* EditEntityDialog::get_user_property_enum_values_button(QTreeWidgetItem* item) const {

  QWidget* container = ui.user_properties_table->itemWidget(item, USER_PROPERTY_TYPE_COLUMN);
  if (container == nullptr) {
    return nullptr;
  }
  return container->findChild<QToolButton*>();
}

/**
 * @brief Shows or hides the "..." button of a user property row depending
 * on its type, and enables it only when the row's key is currently valid
 * (an enum needs a valid key to be identified by).
 *
 * The type combo box is widened to fill the whole column when the button is
 * hidden, instead of leaving the space it would have taken empty.
 *
 * @param item The row to update.
 * @param type_index The row's currently selected type.
 */
void EditEntityDialog::update_user_property_enum_values_button(QTreeWidgetItem* item, int type_index) {

  QToolButton* button = get_user_property_enum_values_button(item);
  if (button == nullptr) {
    return;
  }

  const bool is_enum = type_index == USER_PROPERTY_TYPE_INDEX_ENUM;
  button->setVisible(is_enum);

  QComboBox* type_combo_box = get_user_property_type_combo_box(item);
  if (type_combo_box != nullptr) {
    type_combo_box->setMaximumWidth(is_enum ?
        USER_PROPERTY_TYPE_COLUMN_WIDTH :
        USER_PROPERTY_TYPE_COLUMN_WIDTH + USER_PROPERTY_ENUM_VALUES_BUTTON_WIDTH);
  }

  if (!is_enum) {
    return;
  }

  const QString key = item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString();
  button->setEnabled(EntityModel::is_valid_user_property_key(key));
}

/**
 * @brief Opens the dialog to add/remove the values of an enum property, and
 * persists the result to the quest database.
 * @param item The row whose key identifies the enum to edit.
 */
void EditEntityDialog::edit_user_property_enum_values(QTreeWidgetItem* item) {

  const QString key = item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString();
  if (!EntityModel::is_valid_user_property_key(key)) {
    return;
  }

  QuestDatabase& database = get_quest().get_database();
  EnumValuesDialog dialog(key, database.get_enum_values(key), this);
  if (dialog.exec() != QDialog::Accepted) {
    return;
  }

  database.set_enum_values(key, dialog.get_values());
  database.save();

  refresh_user_property_enum_value_widget(item);
}

/**
 * @brief Rebuilds the value widget of a user property row from the current
 * enum values of its key, if the row is currently of type Enum.
 * @param item The row to refresh.
 */
void EditEntityDialog::refresh_user_property_enum_value_widget(QTreeWidgetItem* item) {

  const QComboBox* type_combo_box = get_user_property_type_combo_box(item);
  if (type_combo_box == nullptr || type_combo_box->currentIndex() != USER_PROPERTY_TYPE_INDEX_ENUM) {
    return;
  }

  set_user_property_value_widget(item, get_user_property_value(item));
}

/**
 * @brief If a user property row is currently of type Enum, moves its
 * declared list of values in the quest database from its old key to its
 * new one, and persists the change.
 *
 * Left alone (no-op) if the target key already has its own declared
 * values: those take priority over silently overwriting them, since a
 * value like this can also be shared quest-wide by several properties of
 * the same key.
 *
 * @param item The row whose key changed. Its key column must already
 * reflect the new key.
 * @param old_key The key this row had before the change.
 */
void EditEntityDialog::migrate_user_property_enum_key(QTreeWidgetItem* item, const QString& old_key) {

  const QString new_key = item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString();
  if (new_key == old_key) {
    return;
  }

  const QComboBox* type_combo_box = get_user_property_type_combo_box(item);
  const bool is_enum = type_combo_box != nullptr &&
      type_combo_box->currentIndex() == USER_PROPERTY_TYPE_INDEX_ENUM;
  if (!is_enum) {
    return;
  }

  QuestDatabase& database = get_quest().get_database();
  if (database.rename_enum(old_key, new_key)) {
    database.save();
  }

  // Offer to also rename this property in every other entity of the quest
  // that uses the old key as an Enum property. This only takes effect once
  // this dialog is accepted (see get_user_property_enum_key_renames_to_propagate()).
  const QMessageBox::StandardButton answer = QMessageBox::question(
        this,
        tr("Rename in other entities?"),
        tr("Do you want to rename the property '%1' to '%2' in all other "
           "entities of the quest that use '%1' as an Enum property?").arg(old_key, new_key),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
  if (answer == QMessageBox::Yes) {
    user_property_enum_key_renames_to_propagate << qMakePair(old_key, new_key);
  }
}

/**
 * @brief Slot called when the user changes the type of a property in the
 * type combo box of the table.
 *
 * The value of the property is reset to the default value of the new type.
 *
 * @param item The row whose type changed.
 * @param type_index The newly selected type.
 */
void EditEntityDialog::user_property_type_changed(QTreeWidgetItem* item, int type_index) {

  QVariant value;
  if (type_index == USER_PROPERTY_TYPE_INDEX_BOOLEAN) {
    value = false;
  } else if (type_index == USER_PROPERTY_TYPE_INDEX_NUMBER) {
    value = 0.0;
  } else if (type_index == USER_PROPERTY_TYPE_INDEX_DIRECTION4) {
    value = QVariant::fromValue(UserPropertyDirection4Value());
  } else if (type_index == USER_PROPERTY_TYPE_INDEX_DIRECTION8) {
    value = QVariant::fromValue(UserPropertyDirection8Value());
  } else if (type_index == USER_PROPERTY_TYPE_INDEX_ENEMY) {
    value = QVariant::fromValue(UserPropertyEnemyValue());
  } else if (type_index == USER_PROPERTY_TYPE_INDEX_ITEM) {
    value = QVariant::fromValue(UserPropertyItemValue());
  } else if (type_index == USER_PROPERTY_TYPE_INDEX_SPRITE) {
    value = QVariant::fromValue(UserPropertySpriteValue());
  } else if (type_index == USER_PROPERTY_TYPE_INDEX_DIALOG) {
    value = QVariant::fromValue(UserPropertyDialogValue());
  } else if (type_index == USER_PROPERTY_TYPE_INDEX_ENUM) {
    value = QVariant::fromValue(UserPropertyEnumValue());
  } else {
    value = QString();
  }
  set_user_property_value_widget(item, value);
  update_user_property_enum_values_button(item, type_index);

  if (type_index == USER_PROPERTY_TYPE_INDEX_ENUM) {
    const QString key = item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString();
    if (EntityModel::is_valid_user_property_key(key) &&
        get_quest().get_database().get_enum_values(key).isEmpty()) {
      // First use of this key as an enum: there is nothing to pick from
      // yet, so open the values dialog right away instead of leaving a
      // dead-empty combo box.
      edit_user_property_enum_values(item);
    }
  }
}

/**
 * @brief Sets the value widget of a user property row according to the
 * type of the given value.
 *
 * A boolean value is shown as a checkbox, a direction4 or direction8 value
 * is shown as a combo box of the possible directions, and a string or
 * number value is shown as plain text that becomes editable when
 * double-clicked.
 *
 * The item must already be added to the tree.
 *
 * @param item The row to update.
 * @param value The new value.
 */
void EditEntityDialog::set_user_property_value_widget(
    QTreeWidgetItem* item, const QVariant& value) {

  if (value.typeId() == QMetaType::Bool) {
    QCheckBox* check_box = new QCheckBox();
    check_box->setChecked(value.toBool());
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, check_box);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, QVariant());
  } else if (value.canConvert<UserPropertyDirection4Value>()) {
    const QStringList svg_paths = direction4_icon_paths();
    const QList<QString> texts = {
      tr("Right (0)"), tr("Up (1)"), tr("Left (2)"), tr("Down (3)")
    };
    const QColor icon_color = get_user_property_row_icon_color(ui.user_properties_table, item);
    QComboBox* combo_box = new QComboBox();
    for (int i = 0; i < svg_paths.size(); ++i) {
      combo_box->addItem(GuiTools::make_themed_icon(svg_paths[i], icon_color), texts[i]);
    }
    combo_box->setCurrentIndex(value.value<UserPropertyDirection4Value>().value);
    combo_box->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    combo_box->setMaximumWidth(combo_box->sizeHint().width());
    // Usually a no-op this early (see the function's doc), retried from
    // update_user_property_direction_icon_colors() once it can take effect.
    ensure_direction_combo_box_popup_delegate(combo_box);
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, combo_box);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, QVariant());
  } else if (value.canConvert<UserPropertyDirection8Value>()) {
    const QStringList svg_paths = direction8_icon_paths();
    const QList<QString> texts = {
      tr("Right (0)"), tr("Right-up (1)"), tr("Up (2)"), tr("Left-up (3)"),
      tr("Left (4)"), tr("Left-down (5)"), tr("Down (6)"), tr("Right-down (7)")
    };
    const QColor icon_color = get_user_property_row_icon_color(ui.user_properties_table, item);
    QComboBox* combo_box = new QComboBox();
    for (int i = 0; i < svg_paths.size(); ++i) {
      combo_box->addItem(GuiTools::make_themed_icon(svg_paths[i], icon_color), texts[i]);
    }
    combo_box->setCurrentIndex(value.value<UserPropertyDirection8Value>().value);
    combo_box->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    combo_box->setMaximumWidth(combo_box->sizeHint().width());
    // Usually a no-op this early (see the function's doc), retried from
    // update_user_property_direction_icon_colors() once it can take effect.
    ensure_direction_combo_box_popup_delegate(combo_box);
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, combo_box);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, QVariant());
  } else if (value.canConvert<UserPropertyEnemyValue>()) {
    const QString& breed = value.value<UserPropertyEnemyValue>().value;
    ResourceSelector* combo_box = new ResourceSelector();
    combo_box->set_resource_type(ResourceType::ENEMY);
    combo_box->set_quest(get_quest());
    combo_box->set_selected_id(breed);
    if (!breed.isEmpty() && combo_box->get_selected_id() != breed) {
      // The stored breed no longer matches any enemy resource (renamed or
      // deleted): show it as a placeholder instead of silently selecting a
      // different one and corrupting the property when the dialog is accepted.
      combo_box->add_special_value(breed, tr("%1 (missing)").arg(breed), 0);
      combo_box->set_selected_id(breed);
    }
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, combo_box);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, QVariant());
  } else if (value.canConvert<UserPropertyItemValue>()) {
    const QString& item_name = value.value<UserPropertyItemValue>().value;
    ResourceSelector* combo_box = new ResourceSelector();
    combo_box->set_resource_type(ResourceType::ITEM);
    combo_box->set_quest(get_quest());
    combo_box->set_selected_id(item_name);
    if (!item_name.isEmpty() && combo_box->get_selected_id() != item_name) {
      // The stored item name no longer matches any item resource (renamed
      // or deleted): show it as a placeholder instead of silently selecting
      // a different one and corrupting the property when the dialog is
      // accepted.
      combo_box->add_special_value(item_name, tr("%1 (missing)").arg(item_name), 0);
      combo_box->set_selected_id(item_name);
    }
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, combo_box);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, QVariant());
  } else if (value.canConvert<UserPropertySpriteValue>()) {
    const QString& sprite_id = value.value<UserPropertySpriteValue>().value;
    ResourceSelector* combo_box = new ResourceSelector();
    combo_box->set_resource_type(ResourceType::SPRITE);
    combo_box->set_quest(get_quest());
    combo_box->set_selected_id(sprite_id);
    if (!sprite_id.isEmpty() && combo_box->get_selected_id() != sprite_id) {
      // The stored sprite id no longer matches any sprite resource (renamed
      // or deleted): show it as a placeholder instead of silently selecting
      // a different one and corrupting the property when the dialog is
      // accepted.
      combo_box->add_special_value(sprite_id, tr("%1 (missing)").arg(sprite_id), 0);
      combo_box->set_selected_id(sprite_id);
    }
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, combo_box);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, QVariant());
  } else if (value.canConvert<UserPropertyDialogValue>()) {
    const QString& dialog_id = value.value<UserPropertyDialogValue>().value;
    DialogSelector* combo_box = new DialogSelector();
    combo_box->set_dialog_ids(get_dialog_ids());
    combo_box->set_selected_id(dialog_id);
    if (!dialog_id.isEmpty() && combo_box->get_selected_id() != dialog_id) {
      // The stored dialog id does not exist in any language (renamed or
      // deleted): show it as a placeholder instead of silently dropping it
      // when the dialog is accepted.
      combo_box->add_missing_value(dialog_id, tr("%1 (missing)").arg(dialog_id));
      combo_box->set_selected_id(dialog_id);
    }
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, combo_box);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, QVariant());
    update_user_property_dialog_selector_widths();
  } else if (value.canConvert<UserPropertyEnumValue>()) {
    const QString key = item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString();
    const QString& current_value = value.value<UserPropertyEnumValue>().value;
    const QStringList values = get_quest().get_database().get_enum_values(key);
    QComboBox* combo_box = new QComboBox();
    // Each item's underlying data is the real value: for the "(missing)"
    // placeholder below, the displayed text differs from it.
    for (const QString& enum_value : values) {
      combo_box->addItem(enum_value, enum_value);
    }
    int index = values.indexOf(current_value);
    if (index < 0 && !current_value.isEmpty()) {
      // The stored value no longer belongs to the declared list (removed,
      // or the property was renamed to a key with a different list): show
      // it as a placeholder instead of silently selecting a different one
      // and corrupting the property when the dialog is accepted.
      combo_box->addItem(tr("%1 (missing)").arg(current_value), current_value);
      index = combo_box->count() - 1;
    }
    combo_box->setCurrentIndex(index);
    // Size to content instead of stretching to fill the (last, stretched)
    // value column: a plain flat list of strings has no reason to be as
    // wide as the column.
    combo_box->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    combo_box->setMaximumWidth(combo_box->sizeHint().width());
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, combo_box);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, QVariant());
  } else if (value.typeId() == QMetaType::Double) {
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, nullptr);
    // Use enough digits to round-trip any double exactly.
    const QString text = QString::number(value.toDouble(), 'g', 17);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, text);
    // Remember the last known valid text, to restore it if the user later
    // types something that is not a number.
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::UserRole, text);
  } else {
    ui.user_properties_table->setItemWidget(item, USER_PROPERTY_VALUE_COLUMN, nullptr);
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, value.toString());
  }

  // The cell starts non-editable again: string and number values only
  // become editable text after a new double-click.
  item->setFlags(item->flags() & ~Qt::ItemIsEditable);
}

/**
 * @brief Refreshes the color of direction icons in the user properties
 * table so it keeps following the row selection.
 *
 * Direction4/direction8 value combo boxes are real widgets sitting on top
 * of their row, so unlike the row's own content, they do not get repainted
 * automatically when the selection changes. Their text already reacts to
 * this through EditorStyle::comboBoxTextColor(); their icons, which are
 * plain baked-color pixmaps, have to be regenerated by hand here to match.
 *
 * Called whenever the row selection or the table's focus may have changed,
 * since both affect whether a row counts as "actively" selected (see
 * get_user_property_row_icon_color()).
 */
void EditEntityDialog::update_user_property_direction_icon_colors() {

  const int count = ui.user_properties_table->topLevelItemCount();
  for (int i = 0; i < count; ++i) {
    QTreeWidgetItem* item = ui.user_properties_table->topLevelItem(i);
    QComboBox* value_combo_box = qobject_cast<QComboBox*>(
          ui.user_properties_table->itemWidget(item, USER_PROPERTY_VALUE_COLUMN));
    const QComboBox* type_combo_box = get_user_property_type_combo_box(item);
    if (value_combo_box == nullptr || type_combo_box == nullptr) {
      continue;
    }

    QStringList svg_paths;
    if (type_combo_box->currentIndex() == USER_PROPERTY_TYPE_INDEX_DIRECTION4) {
      svg_paths = direction4_icon_paths();
    } else if (type_combo_box->currentIndex() == USER_PROPERTY_TYPE_INDEX_DIRECTION8) {
      svg_paths = direction8_icon_paths();
    } else {
      continue;
    }

    // Retried here (rather than only once at creation) because it can only
    // take effect once the combo box has actually been shown; see the
    // function's doc.
    ensure_direction_combo_box_popup_delegate(value_combo_box);

    const QColor icon_color = get_user_property_row_icon_color(ui.user_properties_table, item);
    for (int j = 0; j < svg_paths.size(); ++j) {
      value_combo_box->setItemIcon(j, GuiTools::make_themed_icon(svg_paths[j], icon_color));
    }
  }
}

/**
 * @brief Returns the current value of a user property row.
 * @param item The row to read.
 * @return The corresponding value (a QString, a bool, a double, a
 * UserPropertyDirection4Value, a UserPropertyDirection8Value, a
 * UserPropertyEnemyValue, a UserPropertyItemValue, a UserPropertySpriteValue,
 * a UserPropertyDialogValue or a UserPropertyEnumValue).
 */
QVariant EditEntityDialog::get_user_property_value(QTreeWidgetItem* item) const {

  QCheckBox* check_box = qobject_cast<QCheckBox*>(
        ui.user_properties_table->itemWidget(item, USER_PROPERTY_VALUE_COLUMN));
  if (check_box != nullptr) {
    return check_box->isChecked();
  }

  const QComboBox* type_combo_box = get_user_property_type_combo_box(item);
  const int type_index = type_combo_box != nullptr ?
        type_combo_box->currentIndex() : USER_PROPERTY_TYPE_INDEX_STRING;

  if (type_index == USER_PROPERTY_TYPE_INDEX_DIRECTION4 ||
      type_index == USER_PROPERTY_TYPE_INDEX_DIRECTION8) {
    const QComboBox* value_combo_box = qobject_cast<const QComboBox*>(
          ui.user_properties_table->itemWidget(item, USER_PROPERTY_VALUE_COLUMN));
    const int direction = value_combo_box != nullptr ? value_combo_box->currentIndex() : 0;
    if (type_index == USER_PROPERTY_TYPE_INDEX_DIRECTION4) {
      return QVariant::fromValue(UserPropertyDirection4Value{ direction });
    }
    return QVariant::fromValue(UserPropertyDirection8Value{ direction });
  }

  if (type_index == USER_PROPERTY_TYPE_INDEX_ENEMY) {
    const ResourceSelector* value_widget = qobject_cast<const ResourceSelector*>(
          ui.user_properties_table->itemWidget(item, USER_PROPERTY_VALUE_COLUMN));
    const QString breed = value_widget != nullptr ? value_widget->get_selected_id() : QString();
    return QVariant::fromValue(UserPropertyEnemyValue{ breed });
  }

  if (type_index == USER_PROPERTY_TYPE_INDEX_ITEM) {
    const ResourceSelector* value_widget = qobject_cast<const ResourceSelector*>(
          ui.user_properties_table->itemWidget(item, USER_PROPERTY_VALUE_COLUMN));
    const QString item_name = value_widget != nullptr ? value_widget->get_selected_id() : QString();
    return QVariant::fromValue(UserPropertyItemValue{ item_name });
  }

  if (type_index == USER_PROPERTY_TYPE_INDEX_SPRITE) {
    const ResourceSelector* value_widget = qobject_cast<const ResourceSelector*>(
          ui.user_properties_table->itemWidget(item, USER_PROPERTY_VALUE_COLUMN));
    const QString sprite_id = value_widget != nullptr ? value_widget->get_selected_id() : QString();
    return QVariant::fromValue(UserPropertySpriteValue{ sprite_id });
  }

  if (type_index == USER_PROPERTY_TYPE_INDEX_DIALOG) {
    const DialogSelector* value_widget = qobject_cast<const DialogSelector*>(
          ui.user_properties_table->itemWidget(item, USER_PROPERTY_VALUE_COLUMN));
    const QString dialog_id = value_widget != nullptr ? value_widget->get_selected_id() : QString();
    return QVariant::fromValue(UserPropertyDialogValue{ dialog_id });
  }

  if (type_index == USER_PROPERTY_TYPE_INDEX_ENUM) {
    const QComboBox* value_combo_box = qobject_cast<const QComboBox*>(
          ui.user_properties_table->itemWidget(item, USER_PROPERTY_VALUE_COLUMN));
    QString enum_value;
    if (value_combo_box != nullptr && value_combo_box->currentIndex() >= 0) {
      enum_value = value_combo_box->currentData().toString();
    }
    return QVariant::fromValue(UserPropertyEnumValue{ enum_value });
  }

  const QString text = item->data(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole).toString();
  if (type_index == USER_PROPERTY_TYPE_INDEX_NUMBER) {
    return text.toDouble();
  }

  return text;
}

/**
 * @brief Slot called when the text of a user property cell changes.
 *
 * Only used to validate number values typed inline in the table: an
 * invalid number is rejected with an error dialog and reverted to the
 * last known valid text.
 *
 * @param item The row whose cell changed.
 * @param column The column that changed.
 */
void EditEntityDialog::user_property_value_changed(QTreeWidgetItem* item, int column) {

  if (column != USER_PROPERTY_VALUE_COLUMN) {
    return;
  }

  const QComboBox* type_combo_box = qobject_cast<const QComboBox*>(
        ui.user_properties_table->itemWidget(item, USER_PROPERTY_TYPE_COLUMN));
  if (type_combo_box == nullptr ||
      type_combo_box->currentIndex() != USER_PROPERTY_TYPE_INDEX_NUMBER) {
    // Not a number cell: nothing to validate.
    return;
  }

  const QString text = item->data(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole).toString();
  bool ok = false;
  text.toDouble(&ok);

  // Block signals while writing back: setData() would otherwise re-trigger
  // this very slot recursively.
  ui.user_properties_table->blockSignals(true);
  if (ok) {
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::UserRole, text);
  } else {
    const QString previous_text =
        item->data(USER_PROPERTY_VALUE_COLUMN, Qt::UserRole).toString();
    item->setData(USER_PROPERTY_VALUE_COLUMN, Qt::DisplayRole, previous_text);
  }
  ui.user_properties_table->blockSignals(false);

  if (!ok) {
    GuiTools::error_dialog(tr("Invalid number value"));
  }
}

/**
 * @brief Called by the key column delegate right after a key edit is
 * committed to the model, i.e. when the user is done editing it (Enter or
 * Tab pressed, or the cell losing focus).
 *
 * An empty, invalid or already used key is rejected with an error dialog;
 * the row is only selected, not put back into edit mode, since this runs
 * from within Qt's own editor-closing sequence and reopening an editor
 * from there would re-trigger the same commit endlessly.
 *
 * @param item The row whose key was just edited.
 */
void EditEntityDialog::user_property_key_committed(QTreeWidgetItem* item) {

  const QString error = get_user_property_key_error(item);
  if (error.isEmpty()) {
    const QString old_key = item->data(USER_PROPERTY_KEY_COLUMN, Qt::UserRole).toString();
    migrate_user_property_enum_key(item, old_key);
    item->setData(USER_PROPERTY_KEY_COLUMN, Qt::UserRole,
                   item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole));

    // The key identifies which enum this row's values come from:
    // re-evaluate the "..." button and the value combo box under the new key.
    const QComboBox* type_combo_box = get_user_property_type_combo_box(item);
    if (type_combo_box != nullptr) {
      update_user_property_enum_values_button(item, type_combo_box->currentIndex());
    }
    refresh_user_property_enum_value_widget(item);
    return;
  }

  ui.user_properties_table->setCurrentItem(item);
  GuiTools::error_dialog(error);
}

/**
 * @brief Updates the size constraints with the current resize mode.
 */
void EditEntityDialog::update_size_constraints() {

  ui.size_field->set_first_enabled(
    resize_mode != ResizeMode::NONE &&
    resize_mode != ResizeMode::VERTICAL_ONLY);

  ui.size_field->set_second_enabled(
    resize_mode != ResizeMode::NONE &&
    resize_mode != ResizeMode::HORIZONTAL_ONLY);
}

/**
 * @brief Check if an user property with a given key exists.
 * @param key The key of the user property.
 * @return true if the user property exists, false otherwise.
 */
bool EditEntityDialog::user_property_exists(const QString &key) const {

  int count = ui.user_properties_table->topLevelItemCount();
  for (int i = 0; i < count; i++) {
    QTreeWidgetItem* item = ui.user_properties_table->topLevelItem(i);
    if (item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString() == key) {
      return true;
    }
  }

  return false;
}

/**
 * @brief Returns the error message for a user property key, if invalid.
 * @param item The row whose key to check.
 * @return The error message, or an empty string if the key is valid and
 * not already used by another property in the table.
 */
QString EditEntityDialog::get_user_property_key_error(QTreeWidgetItem* item) const {

  const QString key = item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString();

  if (!EntityModel::is_valid_user_property_key(key)) {
    return tr("The key '%1' is invalid").arg(key);
  }

  int count = ui.user_properties_table->topLevelItemCount();
  for (int i = 0; i < count; i++) {
    QTreeWidgetItem* other = ui.user_properties_table->topLevelItem(i);
    if (other != item &&
        other->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString() == key) {
      return tr("The property '%1' already exists").arg(key);
    }
  }

  return QString();
}

/**
 * @brief Selects a user property row and opens its key cell for editing.
 * @param item The row to edit.
 */
void EditEntityDialog::edit_user_property_key(QTreeWidgetItem* item) {

  ui.user_properties_table->setCurrentItem(item);
  item->setFlags(item->flags() | Qt::ItemIsEditable);
  ui.user_properties_table->editItem(item, USER_PROPERTY_KEY_COLUMN);
}

/**
 * @brief Checks that every user property in the table has a valid,
 * unique key, and that dialog properties have a dialog.
 *
 * The offending row is selected and an error dialog is shown if not.
 *
 * @return @c true if all user properties are valid.
 */
bool EditEntityDialog::validate_user_properties() {

  int count = ui.user_properties_table->topLevelItemCount();
  for (int i = 0; i < count; i++) {
    QTreeWidgetItem* item = ui.user_properties_table->topLevelItem(i);
    const QString error = get_user_property_key_error(item);
    if (!error.isEmpty()) {
      GuiTools::error_dialog(error);
      edit_user_property_key(item);
      return false;
    }

    const QVariant value = get_user_property_value(item);
    if (value.canConvert<UserPropertyDialogValue>() &&
        value.value<UserPropertyDialogValue>().value.isEmpty()) {
      const QString key = item->data(USER_PROPERTY_KEY_COLUMN, Qt::DisplayRole).toString();
      ui.user_properties_table->setCurrentItem(item);
      GuiTools::error_dialog(tr("The property '%1' must have a dialog").arg(key));
      return false;
    }
  }

  return true;
}

/**
 * @brief Limits the width of the dialog selectors of the user properties.
 *
 * A dialog selector fills its cell by default, which is much wider than
 * what is needed to read a dialog id. It takes half of the value column
 * (but never less than the minimum width of this column, unless the column
 * itself is narrower).
 */
void EditEntityDialog::update_user_property_dialog_selector_widths() {

  const int column_width = ui.user_properties_table->header()->sectionSize(USER_PROPERTY_VALUE_COLUMN);
  const int max_width = qMin(column_width, qMax(column_width / 2, USER_PROPERTY_VALUE_COLUMN_MIN_WIDTH));

  const int count = ui.user_properties_table->topLevelItemCount();
  for (int i = 0; i < count; i++) {
    QWidget* widget = ui.user_properties_table->itemWidget(
          ui.user_properties_table->topLevelItem(i), USER_PROPERTY_VALUE_COLUMN);
    if (qobject_cast<DialogSelector*>(widget) != nullptr) {
      widget->setMaximumWidth(max_width);
    }
  }
}

/**
 * @brief Returns the ids of all dialogs of the quest, in all languages.
 *
 * The dialog files are read only the first time this function is called, so
 * dialogs created but not saved yet in a dialogs editor are not included.
 *
 * @return The dialog ids.
 */
const QStringList& EditEntityDialog::get_dialog_ids() {

  if (!dialog_ids_loaded) {
    dialog_ids = DialogSelector::load_dialog_ids(get_quest());
    dialog_ids_loaded = true;
  }
  return dialog_ids;
}

}
