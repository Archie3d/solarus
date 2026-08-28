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
#ifndef SOLARUSEDITOR_EDITOR_TABS_H
#define SOLARUSEDITOR_EDITOR_TABS_H

#include "quest_database.h"
#include "tool.h"
#include <QMap>
#include <QPointer>
#include <QTabWidget>
#include <memory>

template<typename T> class QSet;
class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QMimeData;
class QUndoGroup;

namespace SolarusEditor {

class Editor;
class Quest;
class Refactoring;

/**
 * \brief The main tab widget with all editors currently open.
 */
class EditorTabs : public QTabWidget {
  Q_OBJECT

public:

  explicit EditorTabs(QWidget* parent = nullptr);
  ~EditorTabs() override;

  /**
   * @brief Protocol for internal URLs handled by the editor.
   */
  static constexpr auto INTERNAL_URL_PROTOCOL = "solaruseditor://";

  /**
   * @brief MIME type used to drag one or several files from the quest tree
   * view onto a pane, to open them there.
   *
   * The payload is a source Quest pointer and a list of file paths, valid
   * only for the lifetime of the drag: this is purely an in-process
   * mechanism, never meant to leave the application.
   */
  static constexpr auto FILE_DRAG_MIME_TYPE = "application/x-solarus-editor-file";

  void set_undo_group(QUndoGroup& undo_group);
  QUndoGroup& get_undo_group();

  int get_pane_index() const;
  void set_pane_index(int index);

  void open_resource(
      Quest& quest, ResourceType resource_type, const QString& id);
  void open_quest_properties_editor(Quest& quest);
  void open_map_editor(
      Quest& quest, const QString& path);
  void open_tileset_editor(
      Quest& quest, const QString& path);
  void open_sprite_editor(
      Quest& quest, const QString& path);
  void open_shader_editor(
      Quest& quest, const QString& path);
  void open_image_editor(
      Quest& quest, const QString& path);
  void open_text_editor(
      Quest& quest, const QString& path);
  void open_dialogs_editor(
      Quest& quest, const QString& language_id);
  void open_strings_editor(
      Quest& quest, const QString& language_id);
  void open_welcome_editor(
      Quest& quest, const QString& path);
  QString get_last_closed_file() const;
  void reopen_last_closed_editor(Quest& quest);

  int find_editor(const QString& path);
  bool show_editor(const QString& path);

  Editor* get_editor(int index);
  Editor* get_editor();

  void move_editor_to(EditorTabs& destination, int index);
  void open_files_from_mime_data(const QMimeData& mime_data);

  bool confirm_before_closing();
  bool has_unsaved_files();
  bool has_unsaved_files_other_than(const QSet<QString>& ignored_paths);
  QStringList get_unsaved_files();
  void close_without_confirmation();
  void save_open_files_list(const QString& files_key, const QString& current_file_key);

  void reload_settings();

signals:

  void can_cut_changed(bool can_cut);
  void can_copy_changed(bool can_copy);
  void can_paste_changed(bool can_paste);
  void can_group_ungroup_changed();
  void refactoring_requested(const Refactoring& refactoring);
  void run_map_requested(const QString& map_id);
  void clear_console();
  void log_message_to_console(const QString& log_level, const QString& message);
  void new_quest_requested();
  void open_quest_requested();
  void documentation_requested();
  void website_requested();
  void change_tool_requested(Tool tool);

public slots:

  bool save_file_requested(int index);
  bool save_all_files_requested();
  bool close_file_requested(int index);
  void close_all_files_requested();
  void open_file_requested(Quest& quest, const QString& path);
  void reload_file_requested(int index);
  void file_renamed(const QString& old_path, const QString& new_path);
  void file_deleted(const QString& path);
  void open_welcome_editor_requested(Quest& quest);

  bool handle_internal_link(Quest& quest, const QString& link);

protected:

  void keyPressEvent(QKeyEvent* event) override;
  void dragEnterEvent(QDragEnterEvent* event) override;
  void dragMoveEvent(QDragMoveEvent* event) override;
  void dropEvent(QDropEvent* event) override;

private slots:

  void current_editor_changed(int index);
  void current_editor_modification_state_changed(bool clean);
  void modification_state_changed(int index, bool clean);
  void show_tabbar_context_menu(const QPoint& mouse_position);

private:

  void add_editor(std::unique_ptr<Editor> editor);
  void insert_editor(std::unique_ptr<Editor> editor, int index);
  void remove_editor(int index);

  std::map<QString, std::unique_ptr<Editor>> editors;      /**< All editors currently open,
                                                            * indexed by their file path. */
  QUndoGroup* undo_group = nullptr;                        /**< Undo/redo stacks of open files.
                                                            * Not owned by this EditorTabs: when there
                                                            * are several panes, they all share the
                                                            * same group (see set_undo_group()), since
                                                            * a QUndoStack can only belong to one
                                                            * QUndoGroup at a time. */
  QString last_closed_file;                                /**< Path to the file from the last closed tab. */
  int pane_index = 0;                                      /**< This pane's position in MainWindow's
                                                             * pane list, i.e. its visual slot in the
                                                             * current split layout (see
                                                             * MainWindow::rebuild_pane_splitters()). */
};

}

#endif
