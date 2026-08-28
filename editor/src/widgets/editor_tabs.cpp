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
#include "widgets/dialogs_editor.h"
#include "widgets/editor_tabs.h"
#include "widgets/gui_tools.h"
#include "widgets/image_editor.h"
#include "widgets/map_editor.h"
#include "widgets/shader_editor.h"
#include "widgets/sprite_editor.h"
#include "widgets/quest_properties_editor.h"
#include "widgets/strings_editor.h"
#include "widgets/text_editor.h"
#include "widgets/tileset_editor.h"
#include "widgets/welcome_editor.h"
#include "editor_exception.h"
#include "editor_settings.h"
#include "editor_style.h"
#include "quest.h"
#include <QApplication>
#include <QDataStream>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QSet>
#include <QUndoGroup>
#include <QUndoStack>
#include <QProcess>
#include <QStringList>
#include <QTabBar>

namespace SolarusEditor {

namespace {

/**
 * @brief MIME type used to drag a tab from one EditorTabs pane to another.
 *
 * The payload is a source EditorTabs pointer and a tab index (see
 * PaneTabBar), valid only for the lifetime of the drag: this is purely an
 * in-process mechanism, never meant to leave the application.
 */
const char* const TAB_DRAG_MIME_TYPE = "application/x-solarus-editor-tab";

/**
 * @brief Tab bar that supports dragging one of its tabs to reorder it or
 * to move it onto another pane.
 *
 * Both are handled entirely through a real QDrag, not through QTabBar's
 * own movable-tabs feature: mixing the two fought with the app's custom
 * Qlementine style, which keeps its own hover/press animation state for
 * each tab outside of what QTabBar's public API knows about, and had no
 * way to be told a drag it was mid-animating had been taken over. That
 * left the tab being dragged (and, when grabbed as a live snapshot, the
 * drag image too) visually corrupted. So this bar is never movable, and
 * a tab drag is entirely our own: dropped either back onto this bar to
 * reorder (see dropEvent()) or onto another pane's (see
 * EditorTabs::move_editor_to()).
 */
class PaneTabBar : public QTabBar {

public:

  explicit PaneTabBar(EditorTabs& pane) :
    pane(pane) {
    setTabsClosable(true);
    setAcceptDrops(true);
  }

protected:

  void mousePressEvent(QMouseEvent* event) override {

    if (event->button() == Qt::LeftButton) {
      drag_start_index = tabAt(event->pos());
      press_pos = event->pos();
      if (drag_start_index != -1) {
        // Where within the tab it was grabbed, so the drag snapshot can
        // be kept under the cursor at that same spot. This has to be
        // captured now, while the cursor is still inside the tab's own
        // rectangle: using a later, possibly far-away position instead
        // would place the snapshot way off from the cursor.
        drag_start_offset = event->pos() - tabRect(drag_start_index).topLeft();
      }
    }
    QTabBar::mousePressEvent(event);
  }

  void mouseMoveEvent(QMouseEvent* event) override {

    if (drag_start_index != -1 &&
        (event->buttons() & Qt::LeftButton) &&
        (event->pos() - press_pos).manhattanLength() >= QApplication::startDragDistance()
    ) {
      const int index = drag_start_index;
      drag_start_index = -1;
      start_drag(index);
      return;
    }
    QTabBar::mouseMoveEvent(event);
  }

  void mouseReleaseEvent(QMouseEvent* event) override {

    drag_start_index = -1;
    QTabBar::mouseReleaseEvent(event);
  }

  void dragEnterEvent(QDragEnterEvent* event) override {

    const QMimeData* mime_data = event->mimeData();
    if (mime_data->hasFormat(TAB_DRAG_MIME_TYPE) ||
        mime_data->hasFormat(EditorTabs::FILE_DRAG_MIME_TYPE)) {
      event->acceptProposedAction();
    }
  }

  void dragMoveEvent(QDragMoveEvent* event) override {

    const QMimeData* mime_data = event->mimeData();
    if (mime_data->hasFormat(TAB_DRAG_MIME_TYPE) ||
        mime_data->hasFormat(EditorTabs::FILE_DRAG_MIME_TYPE)) {
      event->acceptProposedAction();
    }
  }

  void dropEvent(QDropEvent* event) override {

    const QMimeData* mime_data = event->mimeData();

    if (mime_data->hasFormat(EditorTabs::FILE_DRAG_MIME_TYPE)) {
      pane.open_files_from_mime_data(*mime_data);
      event->acceptProposedAction();
      return;
    }

    if (!mime_data->hasFormat(TAB_DRAG_MIME_TYPE)) {
      return;
    }

    QByteArray encoded = mime_data->data(TAB_DRAG_MIME_TYPE);
    QDataStream stream(&encoded, QIODevice::ReadOnly);
    quintptr source_pane_value = 0;
    int index = -1;
    stream >> source_pane_value >> index;

    EditorTabs* source_pane = reinterpret_cast<EditorTabs*>(source_pane_value);
    if (source_pane == nullptr) {
      return;
    }

    if (source_pane == &pane) {
      // Dropped back onto its own bar: reorder to the dropped position.
      int target_index = tabAt(event->position().toPoint());
      if (target_index == -1) {
        target_index = count() - 1;
      }
      if (target_index != index) {
        moveTab(index, target_index);
      }
    }
    else {
      source_pane->move_editor_to(pane, index);
    }
    event->acceptProposedAction();
  }

private:

  /**
   * @brief Starts dragging the tab at the given index.
   * @param index Index of the tab to drag.
   */
  void start_drag(int index) {

    QByteArray encoded;
    QDataStream stream(&encoded, QIODevice::WriteOnly);
    stream << reinterpret_cast<quintptr>(&pane) << index;

    QMimeData* mime_data = new QMimeData();
    mime_data->setData(TAB_DRAG_MIME_TYPE, encoded);

    QDrag* drag = new QDrag(this);
    drag->setMimeData(mime_data);

    const QPixmap pixmap = make_drag_pixmap(index);
    drag->setPixmap(pixmap);
    drag->setHotSpot(QPoint(
        qBound(0, drag_start_offset.x(), pixmap.width() - 1),
        qBound(0, drag_start_offset.y(), pixmap.height() - 1)
    ));

    drag->exec(Qt::MoveAction);
  }

  /**
   * @brief Builds a translucent snapshot of a tab to show while dragging it.
   *
   * This is drawn from scratch (icon and text) rather than grabbed from
   * the live tab bar: grabbing the actual rendering was unreliable,
   * showing up empty or cut off depending on the custom style's own
   * hover/press animation state at the exact moment of the grab.
   *
   * @param index Index of the tab to represent.
   * @return The snapshot pixmap.
   */
  QPixmap make_drag_pixmap(int index) const {

    const QIcon icon = tabIcon(index);
    const QString text = tabText(index);
    const QFontMetrics metrics(font());
    const int icon_size = 16;
    const int padding = 6;
    const int spacing = icon.isNull() ? 0 : 6;
    const int width = padding + (icon.isNull() ? 0 : icon_size) + spacing +
        metrics.horizontalAdvance(text) + padding;
    const int height = qMax(icon_size, metrics.height()) + 2 * padding;

    QPixmap pixmap(qMax(width, 1), height);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(0.85);

    QColor background = palette().color(QPalette::Window);
    background.setAlphaF(0.9);
    painter.setPen(Qt::NoPen);
    painter.setBrush(background);
    painter.drawRoundedRect(pixmap.rect().adjusted(0, 0, -1, -1), 4, 4);

    int x = padding;
    if (!icon.isNull()) {
      icon.paint(&painter, QRect(x, (height - icon_size) / 2, icon_size, icon_size));
      x += icon_size + spacing;
    }
    painter.setPen(palette().color(QPalette::WindowText));
    painter.drawText(QRect(x, 0, width - x - padding, height), Qt::AlignVCenter | Qt::AlignLeft, text);
    painter.end();

    return pixmap;
  }

  EditorTabs& pane;              /**< The pane this tab bar belongs to. */
  int drag_start_index = -1;     /**< Tab index the current left button
                                  * press started on, or -1. */
  QPoint press_pos;              /**< Position of that left button press,
                                  * to measure the drag distance. */
  QPoint drag_start_offset;      /**< Where within that tab's rectangle it
                                  * was grabbed (see mousePressEvent()). */
};

}

/**
 * @brief Creates an editor tab widget.
 * @param parent The parent object or nullptr.
 */
EditorTabs::EditorTabs(QWidget* parent):
  QTabWidget(parent) {

  PaneTabBar* tab_bar = new PaneTabBar(*this);

  setTabBar(tab_bar);
  setDocumentMode(true);

  // Not setMovable(true): PaneTabBar handles both reordering and moving
  // a tab to another pane itself, entirely through drag and drop (see
  // its class comment for why).
  setFocusPolicy(Qt::StrongFocus);
  setAcceptDrops(true);

  connect(tab_bar, &QTabBar::tabCloseRequested,
          this, &EditorTabs::close_file_requested);
  connect(tab_bar, &QTabBar::currentChanged,
          this, &EditorTabs::current_editor_changed);

  connect(tab_bar, &QTabBar::customContextMenuRequested, this, &EditorTabs::show_tabbar_context_menu);
}

/**
 * @brief Destructor.
 */
EditorTabs::~EditorTabs() {
  disconnect(tabBar(), &QTabBar::currentChanged,
             nullptr, nullptr);
}

/**
 * @brief Sets the undo/redo group to use for the editors of this pane.
 *
 * This must be called once, right after construction, before opening any
 * editor. When the application has several panes (split layout), they must
 * all be given the *same* group: a QUndoStack can only belong to one
 * QUndoGroup at a time, and a file open in two panes shares a single
 * QUndoStack, so a per-pane group would silently steal it from the other
 * pane.
 *
 * @param undo_group The undo/redo group to use.
 */
void EditorTabs::set_undo_group(QUndoGroup& undo_group) {
  this->undo_group = &undo_group;
}

/**
 * @brief Returns the undo/redo group of all open files.
 * @return The undo/redo group of all open files.
 */
QUndoGroup& EditorTabs::get_undo_group() {
  return *undo_group;
}

/**
 * @brief Returns this pane's position in MainWindow's pane list.
 * @return The pane index (0 for the primary pane, 1-3 for extra panes
 * depending on the current split layout).
 */
int EditorTabs::get_pane_index() const {
  return pane_index;
}

/**
 * @brief Sets this pane's position in MainWindow's pane list.
 * @param index The new pane index.
 */
void EditorTabs::set_pane_index(int index) {
  pane_index = index;
}

/**
 * @brief Shows a tab to edit the specified resource element.
 * @param quest A Solarus quest.
 * @param resource_type A type of resource.
 * @param id Id of the resource element to open in this quest.
 */
void EditorTabs::open_resource(
    Quest& quest, ResourceType resource_type, const QString& id) {

  switch (resource_type) {

  case ResourceType::MAP:
    // Open the map data file.
    open_map_editor(quest, quest.get_map_data_file_path(id));
    break;

  case ResourceType::TILESET:
    // Open the tileset data file.
    open_tileset_editor(quest, quest.get_tileset_data_file_path(id));
    break;

  case ResourceType::LANGUAGE:
    // Open the dialogs file.
    open_dialogs_editor(quest, id);
    break;

  case ResourceType::SPRITE:
    // Open the sprite file.
    open_sprite_editor(quest, quest.get_sprite_path(id));
    break;

  case ResourceType::ITEM:
    // Open the item script.
    open_text_editor(quest, quest.get_item_script_path(id));
    break;

  case ResourceType::ENEMY:
    // Open the enemy script.
    open_text_editor(quest, quest.get_enemy_script_path(id));
    break;

  case ResourceType::ENTITY:
    // Open the custom entity model script.
    open_text_editor(quest, quest.get_entity_script_path(id));
    break;

  case ResourceType::SHADER:
    // Open the shader file.
    open_shader_editor(quest, quest.get_shader_data_file_path(id));
    break;

  case ResourceType::MUSIC:
  case ResourceType::SOUND:
  case ResourceType::FONT:
    // These resource types cannot be edited.
    break;
  }
}

/**
 * @brief Shows a tab to edit the quest properties.
 * @param quest A Solarus quest.
 */
void EditorTabs::open_quest_properties_editor(Quest& quest) {

  // Find the existing tab if any.
  int index = find_editor(quest.get_properties_path());
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new QuestPropertiesEditor(quest)));
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Opens a file with an image editor.
 *
 * The file should be a PNG image.
 *
 * @param quest A Solarus quest.
 * @param path Path of the PNG file to open.
 */
void EditorTabs::open_image_editor(
    Quest& quest, const QString& path) {

  if (!quest.is_in_root_path(path)) {
    // Not a file of this quest.
    return;
  }

  // Find the existing tab if any.
  int index = find_editor(path);
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new ImageEditor(quest, path)));
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Opens a file with a text editor.
 *
 * The file may be a Lua script.
 *
 * @param quest A Solarus quest.
 * @param path Path of the Lua file to open.
 */
void EditorTabs::open_text_editor(
    Quest& quest, const QString& path) {

  if (!quest.is_in_root_path(path)) {
    // Not a file of this quest.
    return;
  }

  EditorSettings settings;

  if (settings.get_value_bool(EditorSettings::external_text_editor_enabled)) {
      //Should open the external editor instead
      QString project_path = quest.get_root_path();
      QString cmd_str = settings.get_value_string(EditorSettings::external_text_editor_cmd);
#ifdef Q_OS_WIN
      // For Windows, use startDetached with the full command string
      cmd_str.replace("%f",path).replace("%p",project_path);
      if(QProcess::startDetached(cmd_str)) {
          return;
      }
#else
      // For Linux/Mac, replace placeholders in each argument after splitting
      QStringList cmd_args = cmd_str.split(' ', Qt::SkipEmptyParts);
      for (QString &arg : cmd_args) {
          arg.replace("%f", path);
          arg.replace("%p", project_path);
      }
      if (!cmd_args.isEmpty()) {
          QString cmd_prog = cmd_args.takeFirst();
          if (QProcess::startDetached(cmd_prog, cmd_args)) {
              return;
          }
      }
#endif
  }

  // Find the existing tab if any.
  int index = find_editor(path);
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new TextEditor(quest, path)));
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Opens a file with a map editor.
 * @param quest A Solarus quest.
 * @param path Path of the map data file to open.
 */
void EditorTabs::open_map_editor(
    Quest& quest, const QString& path) {

  if (!quest.is_in_root_path(path)) {
    // Not a file of this quest.
    return;
  }

  // Find the existing tab if any.
  int index = find_editor(path);
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new MapEditor(quest, path)));
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Opens a file with a tileset editor.
 * @param quest A Solarus quest.
 * @param path Path of the tileset data file to open.
 */
void EditorTabs::open_tileset_editor(
    Quest& quest, const QString& path) {

  if (!quest.is_in_root_path(path)) {
    // Not a file of this quest.
    return;
  }

  // Find the existing tab if any.
  int index = find_editor(path);
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new TilesetEditor(quest, path)));
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Opens a file with a sprite editor.
 * @param quest A Solarus quest.
 * @param path Path of the sprite data file to open.
 */
void EditorTabs::open_sprite_editor(
    Quest& quest, const QString& path) {

  if (!quest.is_in_root_path(path)) {
    // Not a file of this quest.
    return;
  }

  // Find the existing tab if any.
  int index = find_editor(path);
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new SpriteEditor(quest, path)));
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Opens a file with a shader editor.
 * @param quest A Solarus quest.
 * @param path Path of the shader data file to open.
 */
void EditorTabs::open_shader_editor(
    Quest& quest, const QString& path) {

  if (!quest.is_in_root_path(path)) {
    // Not a file of this quest.
    return;
  }

  // Find the existing tab if any.
  int index = find_editor(path);
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new ShaderEditor(quest, path)));
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Opens a file with a language dialogs editor.
 * @param quest A Solarus quest.
 * @param path Path of the dialogs file to open.
 */
void EditorTabs::open_dialogs_editor(Quest& quest, const QString& language_id) {

  // Get the strings file path.
  QString path = quest.get_dialogs_path(language_id);

  if (!quest.is_in_root_path(path)) {
    // Not a file of this quest.
    return;
  }

  // Find the existing tab if any.
  int index = find_editor(path);
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new DialogsEditor(quest, language_id)));
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Opens a file with a language strings list editor.
 * @param quest A Solarus quest.
 * @param language_id Language id of the strings file to open.
 */
void EditorTabs::open_strings_editor(
    Quest& quest, const QString& language_id) {

  // Get the strings file path.
  QString path = quest.get_strings_path(language_id);

  if (!quest.is_in_root_path(path)) {
    // Not a file of this quest.
    return;
  }

  // Find the existing tab if any.
  int index = find_editor(path);
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new StringsEditor(quest, language_id)));
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Opens the welcome editor.
 * @param quest Unused but mandatory quest parameter to fit the Editor Tabs API.
 * @param path Path of the welcome editor to open.
 */
void EditorTabs::open_welcome_editor(Quest& quest, const QString& path) {
  // Find the existing tab if any.
  const int index = find_editor(path);
  if (index != -1) {
    // Already open.
    setCurrentIndex(index);
    return;
  }

  try {
    add_editor(std::unique_ptr<Editor>(new WelcomeEditor(quest, path)));
  }
  catch (const EditorException &ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Returns the path to the file of the last closed tab.
 */
QString EditorTabs::get_last_closed_file() const {
  return last_closed_file;
}

/**
 * @brief Reopens the last closed tab.
 * @param quest The quest.
 */
void EditorTabs::reopen_last_closed_editor(Quest& quest) {

  if (!last_closed_file.isEmpty()) {
    const QString file_path = last_closed_file;
    last_closed_file.clear();
    open_file_requested(quest, file_path);
  }
}

/**
 * @brief Creates a new tab and shows it.
 * @param editor The editor to put in the new tab.
 */
void EditorTabs::add_editor(std::unique_ptr<Editor> editor) {
  insert_editor(std::move(editor), count());
  setCurrentIndex(count() - 1);
}

/**
 * @brief Creates a new tab.
 * @param editor The editor to put in the new tab.
 * @param index Index of the tab to add.
 */
void EditorTabs::insert_editor(std::unique_ptr<Editor> editor, int index) {

  QUndoStack* undo_stack = &editor->get_undo_stack();
  undo_group->addStack(undo_stack);

  QString path = editor->get_file_path();
  insertTab(index, editor.get(), editor->get_icon(), editor->get_title());
  setTabToolTip(index, editor->get_file_path());

  // Show an asterisk in tab title when a file is modified.
  connect(undo_stack, &QUndoStack::cleanChanged,
          this, &EditorTabs::current_editor_modification_state_changed);

  connect(editor.get(), &Editor::can_cut_changed,
          this, &EditorTabs::can_cut_changed);
  connect(editor.get(), &Editor::can_copy_changed,
          this, &EditorTabs::can_copy_changed);
  connect(editor.get(), &Editor::can_paste_changed,
          this, &EditorTabs::can_paste_changed);
  connect(editor.get(), &Editor::can_group_ungroup_changed,
          this, &EditorTabs::can_group_ungroup_changed);
  connect(editor.get(), &Editor::clear_console,
          this, &EditorTabs::clear_console);
  connect(editor.get(), &Editor::log_message_to_console,
          this, &EditorTabs::log_message_to_console);
  connect(editor.get(), &Editor::open_file_requested,
          this, &EditorTabs::open_file_requested);
  connect(editor.get(), &Editor::refactoring_requested,
          this, &EditorTabs::refactoring_requested);
  connect(editor.get(), &Editor::run_map_requested,
          this, &EditorTabs::run_map_requested);
  connect(editor.get(), &Editor::new_quest_requested,
          this, &EditorTabs::new_quest_requested);
  connect(editor.get(), &Editor::open_quest_requested,
          this, &EditorTabs::open_quest_requested);
  connect(editor.get(), &Editor::documentation_requested,
          this, &EditorTabs::documentation_requested);
  connect(editor.get(), &Editor::website_requested,
          this, &EditorTabs::website_requested);
  connect(editor.get(), &Editor::change_tool_requested,
          this, &EditorTabs::change_tool_requested);

  editors.emplace(path, std::move(editor));
}

/**
 * @brief Closes the editor at the specified index without confirmation.
 * @param index An editor index.
 */
void EditorTabs::remove_editor(int index) {

  Editor* editor = get_editor(index);
  QUndoStack& undo_stack = editor->get_undo_stack();

  // Stop reacting to modification state changes of this view specifically.
  // The undo stack itself may still be in use by another view of the same
  // file in another pane, so only this pane's own connection is removed.
  disconnect(&undo_stack, &QUndoStack::cleanChanged,
             this, &EditorTabs::current_editor_modification_state_changed);

  editor->about_to_be_closed();
  QString path = editor->get_file_path();

  if (editor->is_last_view()) {
    // No other view shares this undo stack: it is about to be destroyed,
    // so untrack it from the shared group first.
    undo_group->removeStack(&undo_stack);
  }

  removeTab(index);
  editors.erase(path);
}

/**
 * @brief Moves one of this pane's tabs to another pane (drag and drop
 * between panes of a split layout).
 *
 * Unlike closing a tab, this keeps the editor alive: it is simply
 * detached from this pane's bookkeeping and re-attached to the
 * destination's, so its undo history (possibly shared with yet another
 * view of the same file, see MapDocument) is left untouched throughout.
 *
 * @param destination The pane to move the tab to. If this pane itself,
 * nothing happens: dropping a tab back onto its own bar is a no-op, not
 * a close-then-reopen.
 * @param index Index of the tab to move, in this pane.
 */
void EditorTabs::move_editor_to(EditorTabs& destination, int index) {

  if (&destination == this) {
    return;
  }

  Editor* editor = get_editor(index);
  if (editor == nullptr) {
    return;
  }

  const QString path = editor->get_file_path();
  if (destination.find_editor(path) != -1) {
    // Already open in the destination pane: just focus it there instead
    // of ending up with two tabs pointing to the same Editor instance.
    destination.show_editor(path);
    return;
  }

  disconnect(&editor->get_undo_stack(), &QUndoStack::cleanChanged,
             this, &EditorTabs::current_editor_modification_state_changed);

  auto it = editors.find(path);
  Q_ASSERT(it != editors.end());
  std::unique_ptr<Editor> owned_editor = std::move(it->second);

  removeTab(index);
  editors.erase(it);

  destination.insert_editor(std::move(owned_editor), destination.count());
  destination.setCurrentIndex(destination.count() - 1);
}

/**
 * @brief Returns the editor at the specified index.
 * @param index An editor index.
 * @return The editor at this index in the tab bar or nullptr.
 */
Editor* EditorTabs::get_editor(int index) {

  if (index == -1 || index >= count()) {
    return nullptr;
  }

  return static_cast<Editor*>(widget(index));
}

/**
 * @brief Returns the editor currently open if any
 * @return The current editor.
 * Returns nullptr if there is no tab.
 */
Editor* EditorTabs::get_editor() {

  int index = currentIndex();
  if (index == -1) {
    return nullptr;
  }

  return get_editor(index);
}

/**
 * @brief Returns the index of an editor in the tabs.
 * @param path Path of a file to find the editor of.
 * @return The index of the editor or -1 if the file is not open.
 */
int EditorTabs::find_editor(const QString& path) {

  auto it = editors.find(path);
  if (it == editors.end()) {
    return -1;
  }

  Editor* editor = it->second.get();
  return indexOf(editor);
}

/**
 * @brief If the specified file is open in a tab, sets it as the current tab.
 * @param path Path of a file to show the editor of.
 * @return @c true if the file is open in an editor.
 */
bool EditorTabs::show_editor(const QString& path) {

  auto it = editors.find(path);
  if (it == editors.end()) {
    return -1;
  }

  Editor* editor = it->second.get();
  setCurrentWidget(editor);
  return true;
}

/**
 * @brief Slot called when the user attempts to save a file.
 * @param index Index of the tab to save.
 * @return @c true in case of success.
 */
bool EditorTabs::save_file_requested(int index) {

  Editor* editor = get_editor(index);
  if (editor == nullptr) {
    return false;
  }

  try {
    editor->save();
    editor->get_undo_stack().setClean();
    modification_state_changed(index, true);
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
    return false;
  }

  return true;
}

/**
 * @brief Slot called when the user attempts to save all tabs.
 * @return @c true in case of success.
 */
bool EditorTabs::save_all_files_requested() {

  bool success = true;
  for (int i = 0; i < count(); ++i) {
    success = success && save_file_requested(i);
  }
  return success;
}

/**
 * @brief Slot called when the user attempts to open a file.
 * @param quest The quest that holds this file.
 * @param path Path of the file to open.
 */
void EditorTabs::open_file_requested(Quest& quest, const QString& path) {

  if (path.isEmpty()) {
    return;
  }

  // Handle internal links first.
  if (path.startsWith(INTERNAL_URL_PROTOCOL)) {
    if (handle_internal_link(quest, path)) {
      return;
    }
  }

  QFileInfo file_info(path);
  QString canonical_path = file_info.canonicalFilePath();
  if (!quest.is_in_root_path(canonical_path)) {
    // Not a file of this quest.
    return;
  }

  ResourceType resource_type;
  QString element_id;
  if (quest.is_resource_element(canonical_path, resource_type, element_id)) {
    // A resource element declared in the quest.
    // Possibly a map data file, an enemy Lua script,
    // a language directory, etc.
    open_resource(quest, resource_type, element_id);
  }
  else if (quest.is_dialogs_file(canonical_path, element_id)) {
    open_dialogs_editor(quest, element_id);
  }
  else if (quest.is_strings_file(canonical_path, element_id)) {
    open_strings_editor(quest, element_id);
  }
  else if (quest.is_image(canonical_path)) {
    // A PNG image.
    open_image_editor(quest, canonical_path);
  }
  else if (quest.is_script(canonical_path)) {
    // A Lua script that is not a resource element.
    open_text_editor(quest, canonical_path);
  }
  else if (quest.is_shader_code_file(canonical_path)) {
    // A GLSL file.
    open_text_editor(quest, canonical_path);
  }
  else if (quest.is_properties_path(canonical_path)) {
    // Opening quest.dat directly.
    open_quest_properties_editor(quest);
  }
  else if (quest.is_data_path(canonical_path)) {
    // Opening the quest root also opens quest.dat.
    open_quest_properties_editor(quest);
  }
}

/**
 * @brief Handles an internal link.
 *
 * Internal links start with the "solaruseditor://" protocol.
 *
 * @param quest Unused but mandatory quest parameter to fit the Editor Tabs API.
 * @param link The link to handle.
 * @return @c true if the link was handled.
 */
bool EditorTabs::handle_internal_link(Quest& quest, const QString& link) {
  QString trimmed_link = link.mid(strlen(INTERNAL_URL_PROTOCOL));
  if (trimmed_link == "welcome") {
    // solaruseditor://welcome : Open the welcome editor.
    open_welcome_editor(quest, link);
    return true;
  }

  return false;
}

/**
 * @brief Slot called when the user attempts to close a tab.
 * @param index Index of the tab to close.
 * @return @c true if the tab was closed.
 */
bool EditorTabs::close_file_requested(int index) {

  Editor* editor = get_editor(index);
  if (editor != nullptr && editor->confirm_before_closing()) {
    last_closed_file = editor->get_file_path();
    remove_editor(index);
    return true;
  }
  return false;
}

/**
 * @brief Slot called when the user attempts to close all tabs.
 */
void EditorTabs::close_all_files_requested() {

  if (confirm_before_closing()) {
    close_without_confirmation();
  }
}

/**
 * @brief Slot called when the user wants to reload the file of a tab.
 * @param index Index of the tab to reload.
 */
void EditorTabs::reload_file_requested(int index) {

  int active_editor_index = currentIndex();

  Editor* editor = get_editor(index);
  if (editor == nullptr) {
    return;
  }
  Quest& quest = editor->get_quest();
  QString path = editor->get_file_path();

  close_file_requested(index);
  open_file_requested(quest, path);

  editor = get_editor(count() - 1);

  removeTab(count() - 1);
  insertTab(index, editor, editor->get_icon(), editor->get_title());
  setTabToolTip(index, editor->get_file_path());

  setCurrentIndex(active_editor_index);
}

/**
 * @brief Slot called when a quest file of has been renamed.
 *
 * The corresponding tab is closed if any.
 *
 * @param old_path Old path of the file.
 * @param new_path New path after renaming.
 */
void EditorTabs::file_renamed(const QString& old_path, const QString& new_path) {

  Q_UNUSED(new_path);

  if (get_editor() == nullptr) {
    return;
  }

  Quest& quest = get_editor()->get_quest();
  ResourceType resource_type;
  QString language_id;

  QString path = old_path;
  if (quest.is_potential_resource_element(path, resource_type, language_id) &&
      resource_type == ResourceType::LANGUAGE) {

    int index = find_editor(quest.get_strings_path(language_id));
    if (index != -1) {
      remove_editor(index);
    }
    path = quest.get_dialogs_path(language_id);
  }

  int index = find_editor(path);
  if (index != -1) {
    remove_editor(index);
  }
}

/**
 * @brief Slot called when a quest file of has been deleted.
 *
 * The corresponding tab is closed if any.
 *
 * @param path Path of the deleted file.
 */
void EditorTabs::file_deleted(const QString& path) {

  int index = find_editor(path);
  if (index != -1) {
    remove_editor(index);
  }
}

/**
 * @brief Slot called when the user wants to open the welcome editor.
 * 
 * @param quest Unused but mandatory quest parameter to fit the Editor Tabs API.
 */
void EditorTabs::open_welcome_editor_requested(Quest& quest) {
  open_file_requested(
      quest,
      QString(INTERNAL_URL_PROTOCOL) + "welcome");
}

/**
 * @brief Function called when the user wants to close all editors.
 *
 * This function does not close any editor, it only lets the user save them.
 *
 * @return @c false to cancel the closing operation.
 */
bool EditorTabs::confirm_before_closing() {

  for (int i = 0; i < count(); ++i) {

    Editor* editor = get_editor(i);
    if (!editor->confirm_before_closing()) {
      return false;
    }
  }

  return true;
}

/**
 * @brief Returns whether at least one editor has unsaved modifications.
 * @return @c true if there are unsaved tabs.
 */
bool EditorTabs::has_unsaved_files() {

  return has_unsaved_files_other_than(QSet<QString>());
}

/**
 * @brief Returns whether at least one editor has unsaved modifications
 * and is not in the given list.
 * @param ignored_paths File paths to ignore in this check.
 * @return @c true if at least an open file not in the list is unsaved.
 */
bool EditorTabs::has_unsaved_files_other_than(const QSet<QString>& ignored_paths) {

  for (int i = 0; i < count(); ++i) {
    const Editor* editor = get_editor(i);
    if (ignored_paths.contains(editor->get_file_path())) {
      continue;
    }
    if (!editor->get_undo_stack().isClean()) {
      return true;
    }
  }

  return false;
}

/**
 * @brief Returns the paths of unsaved files in open editors.
 * @return The unsaved file paths.
 */
QStringList EditorTabs::get_unsaved_files() {

  QStringList unsaved_paths;
  for (int i = 0; i < count(); ++i) {
    const Editor* editor = get_editor(i);
    if (!editor->get_undo_stack().isClean()) {
      unsaved_paths << editor->get_file_path();
    }
  }

  return unsaved_paths;
}

/**
 * @brief Closes all editors without confirmation.
 */
void EditorTabs::close_without_confirmation() {

  for (int i = count() - 1; i >= 0; --i) {
    remove_editor(i);
  }
}

/**
 * @brief Reloads settings of all editors.
 */
void EditorTabs::reload_settings() {

  for (int i = 0; i < count(); ++i) {
    get_editor(i)->reload_settings();
  }
}

/**
 * @brief Slot called when the current tab changes.
 *
 * This does not touch the shared undo/redo group: with several panes,
 * only the pane that is actually active should be allowed to make its
 * current editor the active undo stack, and only MainWindow knows which
 * pane that is (see MainWindow::current_editor_changed()).
 *
 * @param index Index of the new current tab.
 */
void EditorTabs::current_editor_changed(int index) {

  Q_UNUSED(index);

  Editor* editor = get_editor();
  if (editor == nullptr) {
    emit can_cut_changed(false);
    emit can_copy_changed(false);
    emit can_paste_changed(false);
    emit can_group_ungroup_changed();
  }
  else {
    emit can_cut_changed(editor->can_cut());
    emit can_copy_changed(editor->can_copy());
    emit can_paste_changed(editor->can_paste());
    emit can_group_ungroup_changed();
    editor->setFocus();
  }
}

/**
 * @brief Saves the list of open tabs.
 *
 * Used both for the primary pane (with EditorSettings::last_files and
 * EditorSettings::last_file) and, when the view is split, for the second
 * pane (with EditorSettings::split_view_last_files and
 * EditorSettings::split_view_last_file) - see MainWindow::closeEvent()
 * and MainWindow::restore_split_view().
 *
 * @param files_key Settings key to store the list of open files under.
 * @param current_file_key Settings key to store the active file under.
 */
void EditorTabs::save_open_files_list(const QString& files_key, const QString& current_file_key) {

  EditorSettings settings;
  QStringList last_files;
  for (int i = 0; i < count(); ++i) {

    Editor* editor = get_editor(i);
    last_files << editor->get_file_path();
  }

  settings.set_value(files_key, last_files);

  Editor* editor = get_editor();
  QString file_path = (editor == nullptr) ? QString() : editor->get_file_path();
  settings.set_value(current_file_key, file_path);
}

/**
 * @brief Slot called when the is-modified state of the current tab has changed.
 * @param clean @c true if the file is now clean, @c false if it is now
 * modified.
 */
void EditorTabs::current_editor_modification_state_changed(bool clean) {

  modification_state_changed(currentIndex(), clean);
}

/**
 * @brief Slot called when the is-modified state of a tab has changed.
 * @param index Index of a tab.
 * @param clean @c true if the file is now clean, @c false if it is now
 * modified.
 */
void EditorTabs::modification_state_changed(int index, bool clean) {

  Editor* editor = get_editor(index);
  if (editor == nullptr) {
    return;
  }

  QString title = editor->get_title();
  if (!clean) {
    title += '*';
  }
  setTabText(index, title);
}

/**
 * @brief Slot called when the context menu of the QTabBar needs to be displayed.
 * @param mouse_position The mouse position relative to the QTabBar.
 */
void EditorTabs::show_tabbar_context_menu(const QPoint& mouse_position) {
  QTabBar* tab_bar = tabBar();
  const int index = tab_bar->tabAt(mouse_position);
  if (index != -1) {
    QMenu menu(this);

    EditorStyle::setAutoIconColor(&menu, EditorStyle::AutoIconColor::TextColor);

    QAction *action_close = new QAction(
        QIcon(":/images/icon_close_tab.svg"),
        tr("Close"), &menu);
    // action_close->setShortcut({QKeySequence::StandardKey::Close});
    connect(action_close, &QAction::triggered, this, [this, index]() {
      emit close_file_requested(index);
    });

    QAction *action_close_all = new QAction(
        QIcon(":/images/icon_close_all_tabs.svg"),
        "Close All", &menu);
    action_close_all->setShortcut(QKeyCombination{Qt::ControlModifier | Qt::ShiftModifier, Qt::Key_W});
    connect(action_close_all, &QAction::triggered, this, &EditorTabs::close_all_files_requested);

    menu.addAction(action_close);
    menu.addAction(action_close_all);
    menu.exec(tab_bar->mapToGlobal(mouse_position));
  }
}

/**
 * @brief Receives a key press event.
 *
 * Reimplemented to switch tabs with Ctrl+Tab and Ctrl+PageUp or
 * Ctrl+Shift+Tab and Ctrl+PageDown.
 *
 * @param event The event to handle.
 */
void EditorTabs::keyPressEvent(QKeyEvent* event) {

  const bool control = event->modifiers() & Qt::ControlModifier;
  const bool shift = event->modifiers() & Qt::ShiftModifier;
  const int key = event->key();

  if (count() > 1) {
    if ((control && key == Qt::Key_PageDown) ||
        (control && key == Qt::Key_Tab)) {
      setCurrentIndex((currentIndex() + 1) % count());
      return;
    }

    if ((control && key == Qt::Key_PageUp) ||
      (control && shift && key == Qt::Key_Tab)) {
      setCurrentIndex((currentIndex() + count() - 1) % count());
      return;
    }
  }

  QTabWidget::keyPressEvent(event);
}

/**
 * @brief Receives a drag entering this pane.
 *
 * Reimplemented to accept a tab dragged from another pane (see
 * PaneTabBar and move_editor_to()).
 *
 * @param event The event to handle.
 */
void EditorTabs::dragEnterEvent(QDragEnterEvent* event) {

  const QMimeData* mime_data = event->mimeData();
  if (mime_data->hasFormat(TAB_DRAG_MIME_TYPE) ||
      mime_data->hasFormat(FILE_DRAG_MIME_TYPE)) {
    event->acceptProposedAction();
  }
}

/**
 * @brief Receives a drag moving over this pane.
 * @param event The event to handle.
 */
void EditorTabs::dragMoveEvent(QDragMoveEvent* event) {

  const QMimeData* mime_data = event->mimeData();
  if (mime_data->hasFormat(TAB_DRAG_MIME_TYPE) ||
      mime_data->hasFormat(FILE_DRAG_MIME_TYPE)) {
    event->acceptProposedAction();
  }
}

/**
 * @brief Receives a drop on this pane.
 *
 * Either moves a dragged tab from its original pane to this one, appending
 * it after the existing tabs, or opens files dragged from the quest tree
 * view.
 *
 * @param event The event to handle.
 */
void EditorTabs::dropEvent(QDropEvent* event) {

  const QMimeData* mime_data = event->mimeData();

  if (mime_data->hasFormat(FILE_DRAG_MIME_TYPE)) {
    open_files_from_mime_data(*mime_data);
    event->acceptProposedAction();
    return;
  }

  if (!mime_data->hasFormat(TAB_DRAG_MIME_TYPE)) {
    return;
  }

  QByteArray encoded = mime_data->data(TAB_DRAG_MIME_TYPE);
  QDataStream stream(&encoded, QIODevice::ReadOnly);
  quintptr source_pane_value = 0;
  int index = -1;
  stream >> source_pane_value >> index;

  EditorTabs* source_pane = reinterpret_cast<EditorTabs*>(source_pane_value);
  if (source_pane != nullptr) {
    source_pane->move_editor_to(*this, index);
    // A drop delivers drag-specific events, not a normal mouse press, so
    // MainWindow's focus- and click-based pane tracking never sees it:
    // claim focus explicitly so this pane becomes the active one, like
    // it would if the user had simply clicked into it.
    setFocus(Qt::MouseFocusReason);
  }
  event->acceptProposedAction();
}

/**
 * @brief Opens the files described by a file drag's mime data in this pane.
 *
 * The mime data is expected to be in FILE_DRAG_MIME_TYPE format, as
 * produced when dragging files from the quest tree view.
 *
 * @param mime_data The mime data of the drop.
 */
void EditorTabs::open_files_from_mime_data(const QMimeData& mime_data) {

  QByteArray encoded = mime_data.data(FILE_DRAG_MIME_TYPE);
  QDataStream stream(&encoded, QIODevice::ReadOnly);
  quintptr quest_value = 0;
  QStringList paths;
  stream >> quest_value >> paths;

  Quest* quest = reinterpret_cast<Quest*>(quest_value);
  if (quest == nullptr) {
    return;
  }

  for (const QString& path : paths) {
    open_file_requested(*quest, path);
  }
  // A drop delivers drag-specific events, not a normal mouse press, so
  // MainWindow's focus- and click-based pane tracking never sees it:
  // claim focus explicitly so this pane becomes the active one, like
  // it would if the user had simply clicked into it.
  setFocus(Qt::MouseFocusReason);
}

}
