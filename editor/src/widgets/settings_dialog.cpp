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
#include "widgets/settings_dialog.h"
#include "editor_settings.h"
#include "editor_style.h"
#include <QColorDialog>
#include <QFileDialog>
#include <QGuiApplication>
#include <QMessageBox>
#include <QPushButton>
#include <QFontDatabase>
#include <QLocale>
#include <QScreen>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

namespace SolarusEditor {

namespace {

/**
 * @brief Returns a copy of the given text with its first letter capitalized.
 *
 * QLocale::nativeLanguageName() returns some names all lowercase
 * (e.g. "français", "español"): capitalize them for display in the combo box.
 */
QString capitalize_first_letter(QString text) {

  if (!text.isEmpty()) {
    text[0] = text[0].toUpper();
  }
  return text;
}

/**
 * @brief Returns the fixed list of languages the editor can be translated to.
 *
 * Each entry is a (setting value, displayed name) pair. "auto" means
 * following the system locale, and "en" is the embedded source language
 * (there is no solarus_editor_en.ts/.qm, English strings are the ones
 * written directly in the code).
 */
const QList<QPair<QString, QString>>& available_languages() {

  static const QList<QPair<QString, QString>> languages = {
    { "auto", SettingsDialog::tr("System language") },
    { "en", QStringLiteral("English") },
    { "de", capitalize_first_letter(QLocale("de").nativeLanguageName()) },
    { "es", capitalize_first_letter(QLocale("es").nativeLanguageName()) },
    { "fr", capitalize_first_letter(QLocale("fr").nativeLanguageName()) },
    { "pt_BR", capitalize_first_letter(QLocale("pt_BR").nativeLanguageName()) },
    { "zh_CN", capitalize_first_letter(QLocale("zh_CN").nativeLanguageName()) },
    { "zh_TW", capitalize_first_letter(QLocale("zh_TW").nativeLanguageName()) },
  };
  return languages;
}

}

/**
 * @brief Creates a settings dialog.
 * @param parent Parent widget or nullptr.
 */
SettingsDialog::SettingsDialog(QWidget *parent) :
  QDialog(parent) {

  ui.setupUi(this);

  // Select system font.
  const QFont default_monospace_font = QFontDatabase::systemFont(QFontDatabase::SystemFont::FixedFont);
  ui.font_family_field->setCurrentFont(default_monospace_font);

  ui.quest_size_field->config("x", 0, 99999, 80);
  ui.map_grid_size_field->config("x", 8, 99999, 8);
  ui.sprite_grid_size_field->config("x", 8, 99999, 8);
  ui.tileset_grid_size_field->config("x", 8, 99999, 8);

  initialize_zoom_field(ui.map_main_zoom_field);
  initialize_zoom_field(ui.map_tileset_zoom_field);
  initialize_zoom_field(ui.sprite_main_zoom_field);
  initialize_zoom_field(ui.sprite_previewer_zoom_field);
  initialize_zoom_field(ui.tileset_zoom_field);

  reset();

  connect(ui.button_box->button(QDialogButtonBox::Reset), &QAbstractButton::clicked,
          this, &SettingsDialog::reset);
  connect(ui.button_box->button(QDialogButtonBox::RestoreDefaults),
          &QAbstractButton::clicked, this, &SettingsDialog::restore_default);
  connect(ui.button_box->button(QDialogButtonBox::Apply), &QAbstractButton::clicked,
          this, &SettingsDialog::apply);

  // General.
  connect(ui.theme_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_theme);
  connect(ui.language_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_language);
  connect(ui.language_restart_button, &QAbstractButton::clicked,
          this, &SettingsDialog::restart_now);
  connect(ui.working_directory_field, &QLineEdit::textChanged,
          this, &SettingsDialog::change_working_directory);
  connect(ui.working_directory_button, &QAbstractButton::clicked,
          this, &SettingsDialog::browse_working_directory);
  connect(ui.restore_last_files_field, &QAbstractButton::toggled,
          this, &SettingsDialog::change_restore_last_files);
  connect(ui.save_files_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_save_files);
  connect(ui.audio_field, &QAbstractButton::toggled,
          this, &SettingsDialog::change_audio);
  connect(ui.quest_size_check_box, &QAbstractButton::toggled,
          this, &SettingsDialog::change_quest_size);
  connect(ui.quest_size_field, &PairSpinBox::value_changed,
          this, &SettingsDialog::change_quest_size);
  connect(ui.force_software_rendering_field, &QAbstractButton::toggled,
          this, &SettingsDialog::change_force_software);
  connect(ui.suspend_unfocused_field, &QAbstractButton::toggled,
          this, &SettingsDialog::change_suspend_unfocused);

  // Text editor.
  connect(ui.font_family_field, &QComboBox::currentTextChanged,
          this, &SettingsDialog::change_font_family);
  connect(ui.font_size_field, qOverload<int>(&QSpinBox::valueChanged),
          this, &SettingsDialog::change_font_size);
  connect(ui.tab_length_field, qOverload<int>(&QSpinBox::valueChanged),
          this, &SettingsDialog::change_tab_length);
  connect(ui.replace_tab_by_spaces, &QAbstractButton::toggled,
          this, &SettingsDialog::change_replace_tab_by_spaces);
  connect(ui.show_indent_guides, &QAbstractButton::toggled,
          this, &SettingsDialog::change_show_indent_guides);
  connect(ui.editor_group_box,&QGroupBox::toggled,
          this, &SettingsDialog::change_external_editor_enabled);
  connect(ui.editor_cmd_field,&QLineEdit::textChanged,
          this, &SettingsDialog::change_external_editor_cmd);

  // Map editor.
  connect(ui.map_main_zoom_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_map_main_zoom);
  connect(ui.map_grid_show_at_opening_field, &QAbstractButton::clicked,
          this, &SettingsDialog::change_map_grid_show_at_opening);
  connect(ui.map_grid_size_field, &PairSpinBox::value_changed,
          this, &SettingsDialog::change_map_grid_size);
  connect(ui.map_grid_style_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_map_grid_style);
  connect(ui.map_grid_color_field, &ColorChooser::color_changed,
          this, &SettingsDialog::change_map_grid_color);
  connect(ui.map_tileset_zoom_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_map_tileset_zoom);
  connect(ui.editor_browse_button,&QPushButton::pressed, this, [&]{
     QString path = QFileDialog::getOpenFileName(
         this,
         tr("Select external editor"),
         QString(),
         QString(),
         nullptr,
#ifdef SOLARUSEDITOR_NO_NATIVE_DIALOGS
         QFileDialog::DontUseNativeDialog
#else
         QFileDialog::Options()
#endif
     );
     ui.editor_cmd_field->setText(path);
     emit ui.editor_cmd_field->textChanged(path);
  });

  // Sprite editor.
  connect(ui.sprite_main_zoom_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_sprite_main_zoom);
  connect(ui.sprite_grid_show_at_opening_field, &QAbstractButton::clicked,
          this, &SettingsDialog::change_sprite_grid_show_at_opening);
  connect(ui.sprite_grid_size_field, &PairSpinBox::value_changed,
          this, &SettingsDialog::change_sprite_grid_size);
  connect(ui.sprite_grid_style_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_sprite_grid_style);
  connect(ui.sprite_grid_color_field, &ColorChooser::color_changed,
          this, &SettingsDialog::change_sprite_grid_color);
  connect(ui.sprite_auto_detect_grid_field, &QAbstractButton::clicked,
          this, &SettingsDialog::change_sprite_auto_detect_grid);
  connect(ui.sprite_previewer_zoom_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_sprite_previewer_zoom);
  connect(ui.sprite_origin_show_at_opening_field, &QAbstractButton::clicked,
          this, &SettingsDialog::change_sprite_origin_show_at_opening);
  connect(ui.sprite_origin_color_field, &ColorChooser::color_changed,
          this, &SettingsDialog::change_sprite_origin_color);

  // Tileset editor.
  connect(ui.tileset_zoom_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_tileset_zoom);
  connect(ui.tileset_grid_show_at_opening_field, &QAbstractButton::clicked,
          this, &SettingsDialog::change_tileset_grid_show_at_opening);
  connect(ui.tileset_grid_size_field, &PairSpinBox::value_changed,
          this, &SettingsDialog::change_tileset_grid_size);
  connect(ui.tileset_grid_style_field, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SettingsDialog::change_tileset_grid_style);
  connect(ui.tileset_grid_color_field, &ColorChooser::color_changed,
          this, &SettingsDialog::change_tileset_grid_color);

  // Default styled fixed font for the command-line field.
  ui.editor_cmd_field->setFont(EditorStyle::get_fixed_font_or_fallback());
}

/**
 * @brief Shows the dialog, first adjusting its geometry to the screen.
 */
int SettingsDialog::exec() {

  // This cannot be done reliably in the constructor: this dialog is a
  // long-lived member of the main window and gets constructed very early
  // (before the main window is even shown), at which point neither the
  // dialog nor its parent are associated with their final screen yet, and
  // DPI-dependent values like sizeHint() are not trustworthy. By the time
  // exec() is called (each time the user opens the options), the main
  // window has long been visible and positioned, so its screen is reliable.
  adjust_geometry_to_screen();

  return QDialog::exec();
}

/**
 * @brief Resizes and moves the dialog to fit the screen it will appear on.
 *
 * The first time this runs, it also wraps the tab widget (the upper part
 * of the dialog) in a scroll area, so that it can shrink and scroll if
 * needed, while the button box at the bottom (Ok, Cancel, Apply...)
 * always stays visible and usable, instead of being pushed off-screen
 * (see issue #2058).
 */
void SettingsDialog::adjust_geometry_to_screen() {

  // Use the parent's screen (the main window, already visible and
  // positioned for a while) rather than this dialog's own, since the
  // dialog itself may not be associated with its final screen yet.
  const QWidget* reference_widget = parentWidget() != nullptr ? parentWidget() : this;
  QScreen* current_screen = reference_widget->screen();
  if (current_screen == nullptr) {
    current_screen = QGuiApplication::primaryScreen();
  }
  if (current_screen == nullptr) {
    return;
  }

  if (!wrapped_in_scroll_area) {
    QVBoxLayout* main_layout = qobject_cast<QVBoxLayout*>(layout());
    Q_ASSERT(main_layout != nullptr);
    main_layout->removeWidget(ui.tab_widget);
    QScrollArea* scroll_area = new QScrollArea(this);
    scroll_area->setWidget(ui.tab_widget);
    scroll_area->setWidgetResizable(true);
    scroll_area->setFrameShape(QFrame::NoFrame);
    // Never scroll horizontally: only the height is ever constrained.
    scroll_area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    main_layout->insertWidget(0, scroll_area);
    wrapped_in_scroll_area = true;
  }

  // The natural (unconstrained) size of the dialog content. Computed
  // directly from the tab widget and the button box rather than from this
  // dialog's own sizeHint(), because QScrollArea::sizeHint() does not
  // simply reflect its content widget's size (it applies its own bounds),
  // which would make the computed size unreliable once wrapped.
  const QVBoxLayout* main_layout = qobject_cast<QVBoxLayout*>(layout());
  Q_ASSERT(main_layout != nullptr);
  const QMargins margins = main_layout->contentsMargins();
  const QSize preferred_size(
    ui.tab_widget->sizeHint().width(),
    ui.tab_widget->sizeHint().height() + ui.button_box->sizeHint().height() +
      main_layout->spacing() + margins.top() + margins.bottom()
  );

  const int margin = 40;
  const QRect available_geometry = current_screen->availableGeometry();
  const int max_height = available_geometry.height() - margin;

  // Add some room for the vertical scrollbar the scroll area may show, so
  // it does not eat into the tab widget's own natural width and trigger
  // an (unwanted) horizontal scrollbar.
  const int scrollbar_width = style()->pixelMetric(QStyle::PM_ScrollBarExtent);
  const int target_width = preferred_size.width() + scrollbar_width;
  const int target_height = qMin(preferred_size.height(), max_height);
  resize(target_width, target_height);

  // Center the dialog over its parent, clamped so it always stays fully
  // within the screen's available area.
  QRect target_geometry(QPoint(0, 0), QSize(target_width, target_height));
  target_geometry.moveCenter(reference_widget->frameGeometry().center());
  if (target_geometry.right() > available_geometry.right()) {
    target_geometry.moveRight(available_geometry.right());
  }
  if (target_geometry.bottom() > available_geometry.bottom()) {
    target_geometry.moveBottom(available_geometry.bottom());
  }
  if (target_geometry.left() < available_geometry.left()) {
    target_geometry.moveLeft(available_geometry.left());
  }
  if (target_geometry.top() < available_geometry.top()) {
    target_geometry.moveTop(available_geometry.top());
  }
  move(target_geometry.topLeft());
}

/**
 * @brief Closes the dialog and apply changes.
 * @param result Result code of the dialog.
 */
void SettingsDialog::done(int result) {

  if (result == QDialog::Accepted) {
    apply();
  } else {
    reset();
  }

  QDialog::done(result);
}

/**
 * @brief Slot called when the user want to reset settings (reload from file).
 */
void SettingsDialog::reset() {

  update();
  edited_settings.clear();
  update_buttons();
}

/**
 * @brief Slot called when the user want to restore default settings.
 */
void SettingsDialog::restore_default() {

  int result = QMessageBox::question(
    this, tr("Restore default settings"),
    tr("Do you really want to restore default settings?"),
    QMessageBox::Ok | QMessageBox::Cancel);

  if (result == QMessageBox::Ok) {
    settings.restore_default();
    reset();
    emit settings_changed();
  }
}

/**
 * @brief Slot called when the user want to apply settings.
 */
void SettingsDialog::apply() {

  const QStringList& keys = edited_settings.keys();
  for (const QString& key : keys) {
    settings.set_value(key, edited_settings[key]);
  }
  reset();
  emit settings_changed();
}

/**
 * @brief Updates everything in the gui.
 */
void SettingsDialog::update() {

  // General.
  update_theme();
  update_language();
  update_working_directory();
  update_restore_last_files();
  update_save_files();
  update_audio();
  update_quest_size();
  update_force_software();
  update_suspend_unfocused();

  // Text editor.
  update_font_family();
  update_font_size();
  update_tab_length();
  update_replace_tab_by_spaces();
  update_show_indent_guides();
  update_external_editor_enabled();
  update_external_editor_cmd();

  // Map editor.
  update_map_main_zoom();
  update_map_grid_show_at_opening();
  update_map_grid_size();
  update_map_grid_style();
  update_map_grid_color();
  update_map_tileset_zoom();

  // Sprite editor.
  update_sprite_main_zoom();
  update_sprite_grid_show_at_opening();
  update_sprite_grid_size();
  update_sprite_grid_style();
  update_sprite_grid_color();
  update_sprite_auto_detect_grid();
  update_sprite_previewer_zoom();
  update_sprite_origin_show_at_opening();
  update_sprite_origin_color();

  // Tileset editor.
  update_tileset_zoom();
  update_tileset_grid_show_at_opening();
  update_tileset_grid_size();
  update_tileset_grid_style();
  update_tileset_grid_color();
}

/**
 * @brief Updates buttons state.
 */
void SettingsDialog::update_buttons() {

  // Check if values are changed.
  bool changed = false;
  const QStringList& keys = edited_settings.keys();
  for (const QString& key : keys) {

    QVariant value = edited_settings[key];
    if (value != settings.get_value(key)) {
      changed = true;
      break;
    }
  }

  // Get buttons to update & focused button.
  QPushButton* apply_button = ui.button_box->button(QDialogButtonBox::Apply);
  QPushButton* reset_button = ui.button_box->button(QDialogButtonBox::Reset);
  QWidget* focused = ui.button_box->focusWidget();

  // Check if the focus need to be changed.
  if (!changed && (focused == apply_button || focused == reset_button)) {
    ui.button_box->button(QDialogButtonBox::Ok)->setFocus();
  }

  // Update the state of buttons.
  apply_button->setEnabled(changed);
  reset_button->setEnabled(changed);
}

/**
 * @brief Updates the theme field.
 */
void SettingsDialog::update_theme() {

  const QString& value = settings.get_value_string(EditorSettings::theme);
  int index = 0;
  if (value == "automatic") {
    index = 0;
  }
  else if (value == "light") {
    index = 1;
  }
  else if (value == "dark") {
    index = 2;
  }
  ui.theme_field->setCurrentIndex(index);
}

/**
 * @brief Slot called when the user changes the theme combobox.
 */
void SettingsDialog::change_theme() {

  int index = ui.theme_field->currentIndex();
  const QStringList themes =
      { "automatic", "light", "dark" };
  Q_ASSERT(index >= 0 && index < themes.size());
  edited_settings[EditorSettings::theme] = themes[index];

  EditorStyle* style = qobject_cast<EditorStyle*>(qApp->style());
  if (style != nullptr) {
    style->set_mode(static_cast<Mode>(index));
  }
  update_buttons();
}

/**
 * @brief Updates the language field.
 */
void SettingsDialog::update_language() {

  if (ui.language_field->count() == 0) {
    for (const auto& language : available_languages()) {
      ui.language_field->addItem(language.second, language.first);
    }
  }

  const QString& value = settings.get_value_string(EditorSettings::language);
  ui.language_field->setCurrentIndex(ui.language_field->findData(value));

  ui.language_restart_notice_label->setVisible(false);
  ui.language_restart_button->setVisible(false);
}

/**
 * @brief Slot called when the user changes the language combobox.
 *
 * The editor has no live-retranslation support, so this only saves the
 * preference and shows a notice that a restart is needed.
 */
void SettingsDialog::change_language() {

  const QString value = ui.language_field->currentData().toString();
  edited_settings[EditorSettings::language] = value;

  const bool restart_needed = value != settings.get_value_string(EditorSettings::language);
  ui.language_restart_notice_label->setVisible(restart_needed);
  ui.language_restart_button->setVisible(restart_needed);

  update_buttons();
}

/**
 * @brief Slot called when the user clicks the "Restart now" button.
 */
void SettingsDialog::restart_now() {

  apply();
  emit restart_requested();
}

/**
 * @brief Updates the working directory field.
 */
void SettingsDialog::update_working_directory() {

  ui.working_directory_field->setText(
    settings.get_value_string(EditorSettings::working_directory));
}

/**
 * @brief Slot called when the user changes the working directory.
 */
void SettingsDialog::change_working_directory() {

  edited_settings[EditorSettings::working_directory] =
    ui.working_directory_field->text();
  update_buttons();
}

/**
 * @brief Slot called when the user click on the browse button.
 */
void SettingsDialog::browse_working_directory() {

  QString new_working_directory = QFileDialog::getExistingDirectory(
    this,
    tr("Working directory"),
    ui.working_directory_field->text(),
#ifdef SOLARUSEDITOR_NO_NATIVE_DIALOGS
    QFileDialog::ShowDirsOnly | QFileDialog::DontUseNativeDialog
#else
    QFileDialog::ShowDirsOnly
#endif
  );

  if (new_working_directory.isEmpty()) {
    return; // Canceled.
  }

  ui.working_directory_field->setText(new_working_directory);
  edited_settings[EditorSettings::working_directory] = new_working_directory;
  update_buttons();
}

/**
 * @brief Updates the restore last files field.
 */
void SettingsDialog::update_restore_last_files() {

  ui.restore_last_files_field->setChecked(settings.get_value_bool(EditorSettings::restore_last_files));
}

/**
 * @brief Slot called when the user changes the restore last files checkbox.
 */
void SettingsDialog::change_restore_last_files() {

  edited_settings[EditorSettings::restore_last_files] = ui.restore_last_files_field->isChecked();
  update_buttons();
}

/**
 * @brief Updates the save files before running field.
 */
void SettingsDialog::update_save_files() {

  const QString& value = settings.get_value_string(EditorSettings::save_files_before_running);
  int index = 0;
  if (value == "ask") {
    index = 0;
  }
  else if (value == "yes") {
    index = 1;
  }
  else if (value == "no") {
    index = 2;
  }
  ui.save_files_field->setCurrentIndex(index);
}

/**
 * @brief Slot called when the user changes the save files before running combobox.
 */
void SettingsDialog::change_save_files() {

  int index = ui.save_files_field->currentIndex();
  const QString values[] = { "ask", "yes", "no" };
  Q_ASSERT(index >= 0 && index < 3);
  edited_settings[EditorSettings::save_files_before_running] = values[index];
  update_buttons();
}

/**
 * @brief Updates the audio field.
 */
void SettingsDialog::update_audio() {

  ui.audio_field->setChecked(settings.get_value_bool(EditorSettings::audio));
}

/**
 * @brief Slot called when the user changes the audio.
 */
void SettingsDialog::change_audio() {

  edited_settings[EditorSettings::audio] = ui.audio_field->isChecked();
  update_buttons();
}

/**
 * @brief Updates the force software rendering fields
 */
void SettingsDialog::update_force_software() {
  ui.force_software_rendering_field->setChecked(settings.get_value_bool(EditorSettings::force_software_rendering));
}

/**
 * @brief Slot called when the user change the force software
 */
void SettingsDialog::change_force_software() {
  edited_settings[EditorSettings::force_software_rendering] = ui.force_software_rendering_field->isChecked();
  update_buttons();
}

/**
 * @brief Updates the suspend when unfocused field.
 */
void SettingsDialog::update_suspend_unfocused() {
  ui.suspend_unfocused_field->setChecked(settings.get_value_bool(EditorSettings::suspend_unfocused));
}

/**
 * @brief Slot called when the user change the suspend when unfocused field.
 */
void SettingsDialog::change_suspend_unfocused() {
  edited_settings[EditorSettings::suspend_unfocused] = ui.suspend_unfocused_field->isChecked();
  update_buttons();
}

/**
 * @brief Updates the quest size field.
 */
void SettingsDialog::update_quest_size() {

  QSize size = settings.get_value_size(EditorSettings::quest_size);
  bool enable = size.isValid();

  ui.quest_size_check_box->setChecked(enable);
  ui.quest_size_field->setEnabled(enable);

  if (!enable) {
    size = QSize(320, 240);
  }

  ui.quest_size_field->set_size(size);
}

/**
 * @brief Slot called when the user changes the quest size.
 */
void SettingsDialog::change_quest_size() {

  bool enable = ui.quest_size_check_box->isChecked();

  QSize new_size;
  if (enable) {
    new_size = ui.quest_size_field->get_size();
  }

  ui.quest_size_field->setEnabled(enable);

  edited_settings[EditorSettings::quest_size] = new_size;
  update_buttons();
}

/**
 * @brief Updates the font family field.
 */
void SettingsDialog::update_font_family() {

  const QString font_family = settings.get_value_string(EditorSettings::font_family);
  QFont font = QFont(font_family);
  ui.font_family_field->setCurrentFont(font);
}

/**
 * @brief Slot called when the user changes the font family.
 */
void SettingsDialog::change_font_family() {

  edited_settings[EditorSettings::font_family] = ui.font_family_field->currentFont().family();
  update_buttons();
}

/**
 * @brief Updates the font size field.
 */
void SettingsDialog::update_font_size() {

  ui.font_size_field->setValue(settings.get_value_int(EditorSettings::font_size));
}

/**
 * @brief Slot called when the user changes the font size.
 */
void SettingsDialog::change_font_size() {

  edited_settings[EditorSettings::font_size] = ui.font_size_field->value();
  update_buttons();
}

/**
 * @brief Updates the tab length field.
 */
void SettingsDialog::update_tab_length() {

  ui.tab_length_field->setValue(settings.get_value_int(EditorSettings::tab_length));
}

/**
 * @brief Slot called when the user changes the tab length.
 */
void SettingsDialog::change_tab_length() {

  edited_settings[EditorSettings::tab_length] = ui.tab_length_field->value();
  update_buttons();
}

/**
 * @brief Updates the replace tab by spaces field.
 */
void SettingsDialog::update_replace_tab_by_spaces() {

  ui.replace_tab_by_spaces->setChecked(
    settings.get_value_bool(EditorSettings::replace_tab_by_spaces));
}

/**
 * @brief Slot called when the user changes the replace tab by spaces.
 */
void SettingsDialog::change_replace_tab_by_spaces() {

  edited_settings[EditorSettings::replace_tab_by_spaces] =
    ui.replace_tab_by_spaces->isChecked();
}

/**
 * @brief Updates the show indent guides field.
 */
void SettingsDialog::update_show_indent_guides() {

  ui.show_indent_guides->setChecked(
    settings.get_value_bool(EditorSettings::show_indent_guides));
}

/**
 * @brief Slot called when the user changes the show indent guides option.
 */
void SettingsDialog::change_show_indent_guides() {

  edited_settings[EditorSettings::show_indent_guides] =
    ui.show_indent_guides->isChecked();
  update_buttons();
}

/**
 * @brief Updates the external editor checkbox
 */
void SettingsDialog::update_external_editor_enabled() {
  ui.editor_group_box->setChecked(
              settings.get_value_bool(EditorSettings::external_text_editor_enabled));
}

/**
 * @brief Slot called when the user enable/disable external text editor
 */
void SettingsDialog::change_external_editor_enabled() {
  edited_settings[EditorSettings::external_text_editor_enabled] =
          ui.editor_group_box->isChecked();
}

/**
 * @brief Updates the external editor command text field
 */
void SettingsDialog::update_external_editor_cmd() {
    ui.editor_cmd_field->setText(
                settings.get_value_string(EditorSettings::external_text_editor_cmd));
}

/**
 * @brief Slot called when user changes the external editor command
 */
void SettingsDialog::change_external_editor_cmd() {
    edited_settings[EditorSettings::external_text_editor_cmd] =
            ui.editor_cmd_field->text();
}

/**
 * @brief Updates the map main zoom field.
 */
void SettingsDialog::update_map_main_zoom() {

  ui.map_main_zoom_field->setCurrentIndex(ui.map_main_zoom_field->findData(
    settings.get_value_double(EditorSettings::map_main_zoom)));
}

/**
 * @brief Slot called when the user changes the map main zoom.
 */
void SettingsDialog::change_map_main_zoom() {

  edited_settings[EditorSettings::map_main_zoom] =
    ui.map_main_zoom_field->currentData().toDouble();
  update_buttons();
}

/**
 * @brief Updates the map grid show at opening field.
 */
void SettingsDialog::update_map_grid_show_at_opening() {

  ui.map_grid_show_at_opening_field->setChecked(
    settings.get_value_bool(EditorSettings::map_grid_show_at_opening));
}

/**
 * @brief Slot called when the user changes the map grid show at opening.
 */
void SettingsDialog::change_map_grid_show_at_opening() {

  edited_settings[EditorSettings::map_grid_show_at_opening] =
    ui.map_grid_show_at_opening_field->isChecked();
  update_buttons();
}

/**
 * @brief Updates the map grid size field.
 */
void SettingsDialog::update_map_grid_size() {

  ui.map_grid_size_field->set_size(
    settings.get_value_size(EditorSettings::map_grid_size));
}

/**
 * @brief Slot called when the user changes the map grid size.
 */
void SettingsDialog::change_map_grid_size() {

  edited_settings[EditorSettings::map_grid_size] = ui.map_grid_size_field->get_size();
  update_buttons();
}

/**
 * @brief Updates the map grid style field.
 */
void SettingsDialog::update_map_grid_style() {

  ui.map_grid_style_field->set_selected_value(static_cast<GridStyle>(
    settings.get_value_int(EditorSettings::map_grid_style)));
}

/**
 * @brief Slot called when the user changes the map grid style.
 */
void SettingsDialog::change_map_grid_style() {

  edited_settings[EditorSettings::map_grid_style] =
    static_cast<int>(ui.map_grid_style_field->get_selected_value());
  update_buttons();
}

/**
 * @brief Updates the map grid color field.
 */
void SettingsDialog::update_map_grid_color() {

  ui.map_grid_color_field->set_color(
    settings.get_value_color(EditorSettings::map_grid_color));
}

/**
 * @brief Slot called when the user changes the map grid color.
 */
void SettingsDialog::change_map_grid_color() {

  edited_settings[EditorSettings::map_grid_color] =
    ui.map_grid_color_field->get_color().name();
  update_buttons();
}

/**
 * @brief Updates the map tileset zoom field.
 */
void SettingsDialog::update_map_tileset_zoom() {

  ui.map_tileset_zoom_field->setCurrentIndex(
    ui.map_tileset_zoom_field->findData(
      settings.get_value_double(EditorSettings::map_tileset_zoom)));
}

/**
 * @brief Slot called when the user changes the map tileset zoom.
 */
void SettingsDialog::change_map_tileset_zoom() {

  edited_settings[EditorSettings::map_tileset_zoom] =
    ui.map_tileset_zoom_field->currentData().toDouble();
  update_buttons();
}

/**
 * @brief Updates the sprite main zoom field.
 */
void SettingsDialog::update_sprite_main_zoom() {

  ui.sprite_main_zoom_field->setCurrentIndex(
    ui.sprite_main_zoom_field->findData(
      settings.get_value_double(EditorSettings::sprite_main_zoom)));
}

/**
 * @brief Slot called when the user changes the sprite main zoom.
 */
void SettingsDialog::change_sprite_main_zoom() {

  edited_settings[EditorSettings::sprite_main_zoom] =
    ui.sprite_main_zoom_field->currentData().toDouble();
  update_buttons();
}

/**
 * @brief Updates the sprite grid show at opening field.
 */
void SettingsDialog::update_sprite_grid_show_at_opening() {

  ui.sprite_grid_show_at_opening_field->setChecked(
    settings.get_value_bool(EditorSettings::sprite_grid_show_at_opening));
}

/**
 * @brief Slot called when the user changes the sprite grid show at opening.
 */
void SettingsDialog::change_sprite_grid_show_at_opening() {

  edited_settings[EditorSettings::sprite_grid_show_at_opening] =
    ui.sprite_grid_show_at_opening_field->isChecked();
  update_buttons();
}

/**
 * @brief Updates the sprite grid size field.
 */
void SettingsDialog::update_sprite_grid_size() {

  ui.sprite_grid_size_field->set_size(
    settings.get_value_size(EditorSettings::sprite_grid_size));
}

/**
 * @brief Slot called when the user changes the sprite grid size.
 */
void SettingsDialog::change_sprite_grid_size() {

  edited_settings[EditorSettings::sprite_grid_size] =
    ui.sprite_grid_size_field->get_size();
  update_buttons();
}

/**
 * @brief Updates the sprite grid style field.
 */
void SettingsDialog::update_sprite_grid_style() {

  ui.sprite_grid_style_field->set_selected_value(static_cast<GridStyle>(
    settings.get_value_int(EditorSettings::sprite_grid_style)));
}

/**
 * @brief Slot called when the user changes the sprite grid style.
 */
void SettingsDialog::change_sprite_grid_style() {

  edited_settings[EditorSettings::sprite_grid_style] =
    static_cast<int>(ui.sprite_grid_style_field->get_selected_value());
  update_buttons();
}

/**
 * @brief Updates the sprite grid color field.
 */
void SettingsDialog::update_sprite_grid_color() {

  ui.sprite_grid_color_field->set_color(
    settings.get_value_color(EditorSettings::sprite_grid_color));
}

/**
 * @brief Slot called when the user changes the sprite grid color.
 */
void SettingsDialog::change_sprite_grid_color() {

  edited_settings[EditorSettings::sprite_grid_color] =
    ui.sprite_grid_color_field->get_color().name();
  update_buttons();
}

/**
 * @brief Updates the sprite auto detect grid field.
 */
void SettingsDialog::update_sprite_auto_detect_grid() {

  ui.sprite_auto_detect_grid_field->setChecked(
    settings.get_value_bool(EditorSettings::sprite_auto_detect_grid));
}

/**
 * @brief Slot called when the user changes the sprite auto detect grid.
 */
void SettingsDialog::change_sprite_auto_detect_grid() {

  edited_settings[EditorSettings::sprite_auto_detect_grid] =
    ui.sprite_auto_detect_grid_field->isChecked();
  update_buttons();
}

/**
 * @brief Updates the sprite previewer zoom field.
 */
void SettingsDialog::update_sprite_previewer_zoom() {

  ui.sprite_previewer_zoom_field->setCurrentIndex(
    ui.sprite_previewer_zoom_field->findData(
      settings.get_value_double(EditorSettings::sprite_previewer_zoom)));
}

/**
 * @brief Slot called when the user changes the sprite previewer zoom.
 */
void SettingsDialog::change_sprite_previewer_zoom() {

  edited_settings[EditorSettings::sprite_previewer_zoom] =
    ui.sprite_previewer_zoom_field->currentData().toDouble();
  update_buttons();
}

/**
 * @brief Updates the sprite origin show at opening field.
 */
void SettingsDialog::update_sprite_origin_show_at_opening() {

  ui.sprite_origin_show_at_opening_field->setChecked(
    settings.get_value_bool(EditorSettings::sprite_origin_show_at_opening));
}

/**
 * @brief Slot called when the user changes the sprite origin show at opening.
 */
void SettingsDialog::change_sprite_origin_show_at_opening() {

  edited_settings[EditorSettings::sprite_origin_show_at_opening] =
    ui.sprite_origin_show_at_opening_field->isChecked();
  update_buttons();
}

/**
 * @brief Updates the sprite origin color field.
 */
void SettingsDialog::update_sprite_origin_color() {

  ui.sprite_origin_color_field->set_color(
    settings.get_value_color(EditorSettings::sprite_origin_color));
}

/**
 * @brief Slot called when the user changes the sprite origin color.
 */
void SettingsDialog::change_sprite_origin_color() {

  edited_settings[EditorSettings::sprite_origin_color] =
    ui.sprite_origin_color_field->get_color().name();
  update_buttons();
}

/**
 * @brief Updates the tileset zoom field.
 */
void SettingsDialog::update_tileset_zoom() {

  ui.tileset_zoom_field->setCurrentIndex(ui.tileset_zoom_field->findData(
    settings.get_value_double(EditorSettings::tileset_zoom)));
}

/**
 * @brief Slot called when the user changes the tileset zoom.
 */
void SettingsDialog::change_tileset_zoom() {

  edited_settings[EditorSettings::tileset_zoom] =
    ui.tileset_zoom_field->currentData().toDouble();
  update_buttons();
}

/**
 * @brief Updates the tileset grid show at opening field.
 */
void SettingsDialog::update_tileset_grid_show_at_opening() {

  ui.tileset_grid_show_at_opening_field->setChecked(
    settings.get_value_bool(EditorSettings::tileset_grid_show_at_opening));
}

/**
 * @brief Slot called when the user changes the tileset grid show at opening.
 */
void SettingsDialog::change_tileset_grid_show_at_opening() {

  edited_settings[EditorSettings::tileset_grid_show_at_opening] =
    ui.tileset_grid_show_at_opening_field->isChecked();
  update_buttons();
}

/**
 * @brief Updates the tileset grid size field.
 */
void SettingsDialog::update_tileset_grid_size() {

  ui.tileset_grid_size_field->set_size(
    settings.get_value_size(EditorSettings::tileset_grid_size));
}

/**
 * @brief Slot called when the user changes the tileset grid size.
 */
void SettingsDialog::change_tileset_grid_size() {

  edited_settings[EditorSettings::tileset_grid_size] =
    ui.tileset_grid_size_field->get_size();
  update_buttons();
}

/**
 * @brief Updates the tileset grid style field.
 */
void SettingsDialog::update_tileset_grid_style() {

  ui.tileset_grid_style_field->set_selected_value(static_cast<GridStyle>(
    settings.get_value_int(EditorSettings::tileset_grid_style)));
}

/**
 * @brief Slot called when the user changes the tileset grid style.
 */
void SettingsDialog::change_tileset_grid_style() {

  edited_settings[EditorSettings::tileset_grid_style] =
    static_cast<int>(ui.tileset_grid_style_field->get_selected_value());
  update_buttons();
}

/**
 * @brief Updates the tileset grid color field.
 */
void SettingsDialog::update_tileset_grid_color() {

  ui.tileset_grid_color_field->set_color(
    settings.get_value_color(EditorSettings::tileset_grid_color));
}

/**
 * @brief Slot called when the user changes the tileset grid color.
 */
void SettingsDialog::change_tileset_grid_color() {

  edited_settings[EditorSettings::tileset_grid_color] =
    ui.tileset_grid_color_field->get_color().name();
  update_buttons();
}

/**
 * @brief Initialize a zoom field.
 * @param zoom_field Zoom field to initialize.
 */
void SettingsDialog::initialize_zoom_field(QComboBox* zoom_field) {

  zoom_field->addItem(tr("25 %"), 0.25);
  zoom_field->addItem(tr("50 %"), 0.5);
  zoom_field->addItem(tr("100 %"), 1.0);
  zoom_field->addItem(tr("200 %"), 2.0);
  zoom_field->addItem(tr("400 %"), 4.0);
}

}
