/*
 * Copyright (C) 2014-2021 Christopho, Solarus - http://www.solarus-games.org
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
#include "entities/entity_traits.h"
#include "widgets/change_resource_id_dialog.h"
#include "widgets/editor.h"
#include "widgets/enum_menus.h"
#include "widgets/external_script_dialog.h"
#include "widgets/gui_tools.h"
#include "widgets/import_dialog.h"
#include "widgets/input_dialog_with_check_box.h"
#include "widgets/main_window.h"
#include "widgets/new_quest_dialog.h"
#include "widgets/package_dialog.h"
#include "widgets/pair_spin_box.h"
#include "audio.h"
#include "config.h"
#include "editor_restart.h"
#include "editor_style.h"
#include "file_tools.h"
#include "map_model.h"
#include "new_quest_builder.h"
#include "obsolete_editor_exception.h"
#include "obsolete_quest_exception.h"
#include "quest.h"
#include "refactoring.h"
#include "version.h"
#include "quest_runner.h"
#include "widgets/editor_tabs.h"
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QOpenGLWidget>
#include <QSplitter>
#include <QTimer>
#include <QToolButton>
#include <QUndoGroup>
#include <QStandardPaths>

#include <oclero/qlementine/widgets/AboutDialog.hpp>

namespace SolarusEditor {

using EntityType = Solarus::EntityType;

namespace {

/**
 * @brief Gives every child of a splitter an equal share of its length.
 *
 * Right after reparenting children into a splitter (as
 * rebuild_pane_splitters() does), its own width()/height() can still be
 * 0 or otherwise stale until Qt actually gets around to laying it out -
 * particularly for a splitter's *height*, it turns out, deeply nested
 * vertical splitters like this window's seem to need an extra layout
 * pass before that settles, even though width() was fine right away.
 * Computing shares from a stale total leaves every child but the first
 * starved down near its minimum size instead of split evenly. So this
 * asks again on the next event loop iteration, once layout has actually
 * happened; the QTimer::singleShot context binding to splitter means
 * the call is automatically dropped if the splitter no longer exists by
 * then (e.g. the user switched layout again before it got a chance to run).
 *
 * @param splitter A splitter, already populated with its final children.
 */
void give_equal_sizes(QSplitter* splitter) {

  if (splitter->count() <= 0) {
    return;
  }

  QTimer::singleShot(0, splitter, [splitter]() {
    const int count = splitter->count();
    if (count <= 0) {
      return;
    }
    const int total = (splitter->orientation() == Qt::Horizontal) ?
        splitter->width() : splitter->height();
    QList<int> sizes;
    for (int i = 0; i < count; ++i) {
      sizes << total / count;
    }
    splitter->setSizes(sizes);
  });
}

/**
 * @brief Returns the sizes of a splitter's children as strings, ready to
 * be persisted with EditorSettings.
 * @param splitter A splitter.
 * @return Its children's sizes.
 */
QStringList sizes_to_string_list(QSplitter* splitter) {

  QStringList result;
  for (int size : splitter->sizes()) {
    result << QString::number(size);
  }
  return result;
}

/**
 * @brief Parses two persisted splitter sizes and applies them to a
 * 2-child splitter, once Qt has actually laid it out.
 *
 * Deferred like give_equal_sizes(), and for the same reason: it must
 * also be queued *after* any pending give_equal_sizes() call for the
 * same splitter (rebuild_pane_splitters() always schedules one, via
 * set_pane_layout(), before this is called) so it overrides the default
 * 50/50 split instead of being overridden by it.
 *
 * @param splitter A 2-child splitter to size.
 * @param sizes_str Two saved sizes as strings, e.g. from EditorSettings.
 * Sizes that do not parse as two positive numbers are ignored, leaving
 * the splitter with whatever equal split it already has.
 */
void restore_two_way_sizes(QSplitter* splitter, const QStringList& sizes_str) {

  if (sizes_str.size() != 2) {
    return;
  }
  bool size_1_ok = false;
  bool size_2_ok = false;
  const int size_1 = sizes_str.at(0).toInt(&size_1_ok);
  const int size_2 = sizes_str.at(1).toInt(&size_2_ok);
  if (!size_1_ok || !size_2_ok || size_1 <= 0 || size_2 <= 0) {
    return;
  }

  QTimer::singleShot(0, splitter, [splitter, size_1, size_2]() {
    splitter->setSizes({ size_1, size_2 });
  });
}

/**
 * @brief Returns the settings key identifying a pane layout, for
 * EditorSettings::split_view_layout.
 */
QString pane_layout_to_string(PaneLayout layout) {

  switch (layout) {
  case PaneLayout::SINGLE:
    return "single";
  case PaneLayout::SIDE_BY_SIDE:
    return "side_by_side";
  case PaneLayout::STACKED:
    return "stacked";
  case PaneLayout::GRID_2X2:
    return "grid_2x2";
  }
  return "single";
}

/**
 * @brief Returns the pane layout identified by a settings key,
 * the reverse of pane_layout_to_string().
 *
 * Falls back to PaneLayout::SINGLE for an empty or unrecognized value,
 * so a fresh or corrupted settings file just starts unsplit.
 */
PaneLayout pane_layout_from_string(const QString& value) {

  if (value == "side_by_side") {
    return PaneLayout::SIDE_BY_SIDE;
  }
  if (value == "stacked") {
    return PaneLayout::STACKED;
  }
  if (value == "grid_2x2") {
    return PaneLayout::GRID_2X2;
  }
  return PaneLayout::SINGLE;
}

/**
 * @brief Settings keys used to persist the open tabs of one pane.
 */
struct PaneSettingsKeys {
  QString files_key;
  QString file_key;
};

/**
 * @brief Returns the settings keys used to persist the tabs of one of
 * the extra panes (pane index 1, 2 or 3 - pane index 0, ui.tab_widget,
 * always uses EditorSettings::last_files/last_file instead, the same
 * as when the view is not split).
 * @param pane_index Index of the pane in MainWindow::panes, from 1 to 3.
 */
PaneSettingsKeys get_extra_pane_settings_keys(int pane_index) {

  switch (pane_index) {
  case 1:
    return { EditorSettings::split_view_last_files, EditorSettings::split_view_last_file };
  case 2:
    return { EditorSettings::split_view_pane2_last_files, EditorSettings::split_view_pane2_last_file };
  case 3:
    return { EditorSettings::split_view_pane3_last_files, EditorSettings::split_view_pane3_last_file };
  default:
    Q_UNREACHABLE();
    return {};
  }
}

}

/**
 * @brief Creates a main window.
 * @param parent The parent widget or nullptr.
 */
MainWindow::MainWindow(QWidget* parent) :
  QMainWindow(parent),
  settings_dialog(this) {

  // Set up widgets.
  ui.setupUi(this);

  // Since Qt 6.4, dynamically parenting the first QOpenGLWidget to a
  // widget hierarchy whose top-level window is already shown on screen
  // forces that window's native handle to be destroyed and recreated
  // (its surface type changes from RasterSurface to OpenGLSurface). The
  // shader editor's preview (ShaderPreviewer) is the only QOpenGLWidget
  // in the application and is created lazily, the first time a shader
  // is opened, long after this window is shown. On X11 (most visible
  // under virtualized OpenGL drivers, e.g. inside a VirtualBox VM) that
  // recreation shows up as the whole window flickering closed and
  // reopened, with a stale first frame in the preview. Parenting a
  // hidden, zero-sized placeholder QOpenGLWidget here, before this
  // window is ever shown, makes its native window an OpenGLSurface
  // right from its first creation, so no such recreation is needed
  // later when a real QOpenGLWidget is created.
  QOpenGLWidget* opengl_surface_warmup = new QOpenGLWidget(this);
  opengl_surface_warmup->setFixedSize(0, 0);

  // Title.
  update_title();

  // Get layout settings
  EditorSettings settings;

  // Quest tree splitter.
  const bool quest_tree_visible = settings.get_value_bool(EditorSettings::quest_tree_visible);
  const int quest_tree_width = quest_tree_visible
    ? settings.get_value_int(EditorSettings::quest_tree_width)
    : 0;
  ui.quest_tree_splitter->setSizes({ quest_tree_width, width() - quest_tree_width });
  ui.quest_tree_splitter->setStretchFactor(0, 0);  // Don't expand the left panel
  ui.quest_tree_splitter->setStretchFactor(1, 1);  // but only the map view.
  ui.quest_tree_view->setVisible(quest_tree_visible);

  // Console splitter.
  const int console_height = settings.get_value_int(EditorSettings::console_height);
  ui.console_splitter->setSizes({ height() - console_height, console_height });
  ui.console_widget->setVisible(false);
  ui.console_widget->set_quest_runner(quest_runner);

  // Wrap the (only, for now) editor tabs pane in a splitter, so that more
  // panes can be added later in various arrangements (see PaneLayout and
  // rebuild_pane_splitters()).
  editor_panes_splitter = new QSplitter(Qt::Horizontal, ui.console_splitter);
  const int tab_widget_index = ui.console_splitter->indexOf(ui.tab_widget);
  editor_panes_splitter->addWidget(ui.tab_widget);
  ui.console_splitter->insertWidget(tab_widget_index, editor_panes_splitter);
  panes << ui.tab_widget;

  // Undo/redo group shared by all panes (see EditorTabs::set_undo_group).
  undo_group = new QUndoGroup(this);
  ui.tab_widget->set_undo_group(*undo_group);
  active_tabs = ui.tab_widget;
  connect(qApp, &QApplication::focusChanged,
          this, &MainWindow::pane_focus_changed);

  // Menu and toolbar actions.
  recent_quests_menu = new QMenu(tr("Recent quests"));
  update_recent_quests_menu();
  const QList<QAction*> actions = ui.menu_quest->actions();
  ui.menu_quest->insertMenu(actions[3], recent_quests_menu);
  ui.action_import->setEnabled(false);
  ui.action_package_quest->setEnabled(false);
  ui.action_open_quest_properties->setEnabled(false);

  QActionGroup* tool_group = new QActionGroup(this);
  tool_group->addAction(ui.action_selection_tool);
  tool_group->addAction(ui.action_brush_tool);
  ui.action_selection_tool->setChecked(true);

  QAction* undo_action = undo_group->createUndoAction(this);
  undo_action->setIcon(QIcon(":/images/icon_undo.svg"));
  QAction* redo_action = undo_group->createRedoAction(this);
  redo_action->setIcon(QIcon(":/images/icon_redo.svg"));
  ui.menu_edit->insertAction(ui.action_cut, undo_action);
  ui.menu_edit->insertAction(ui.action_cut, redo_action);
  ui.menu_edit->insertSeparator(ui.action_cut);
  ui.tool_bar->insertAction(ui.action_run_quest, undo_action);
  ui.tool_bar->insertAction(ui.action_run_quest, redo_action);
  ui.tool_bar->insertSeparator(ui.action_run_quest);
  addAction(ui.action_run_quest);
  ui.action_run_quest->setEnabled(false);
  addAction(ui.action_run_map);
  ui.action_run_map->setEnabled(false);
  update_music_actions();

  zoom_button = new QToolButton();
  zoom_button->setIcon(QIcon(":/images/icon_zoom.svg"));
  zoom_button->setToolTip(tr("Zoom"));
  create_zoom_menu();
  zoom_button->setMenu(zoom_menu);
  zoom_button->setPopupMode(QToolButton::InstantPopup);
  ui.tool_bar->insertWidget(ui.action_show_grid, zoom_button);
  ui.menu_view->insertMenu(ui.action_show_grid, zoom_menu);

  grid_size = new PairSpinBox();
  grid_size->config("x", 8, 99999, 8);
  grid_size->setSizePolicy(QSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed));

  ui.tool_bar->insertWidget(ui.action_show_layer_0, grid_size);
  ui.tool_bar->insertSeparator(ui.action_show_layer_0);

  ui.action_show_quest_files->setChecked(quest_tree_visible);
  ui.action_show_layer_0->setShortcutContext(Qt::WidgetShortcut);
  ui.action_show_layer_1->setShortcutContext(Qt::WidgetShortcut);
  ui.action_show_layer_2->setShortcutContext(Qt::WidgetShortcut);
  show_layers_button = new QToolButton();
  show_layers_button->setIcon(QIcon(":/images/icon_layer_more.svg"));
  show_layers_button->setToolTip(show_layers_button->text());
  show_layers_menu = new QMenu(tr("Show/hide more layers"));
  show_layers_button->setMenu(show_layers_menu);
  show_layers_button->setPopupMode(QToolButton::InstantPopup);
  show_layers_action = ui.tool_bar->insertWidget(ui.action_show_traversables, show_layers_button);
  lock_layers_menu = new QMenu(tr("Lock/unlock layers"));
  update_grouping_actions();
  update_select_similar_tiles_action();
  ui.tool_bar->insertSeparator(ui.action_show_traversables);
  ui.menu_view->insertMenu(ui.action_show_traversables, show_layers_menu);
  ui.menu_view->insertMenu(ui.action_show_traversables, lock_layers_menu);
  ui.menu_view->insertSeparator(ui.action_show_traversables);

  show_entities_button = new QToolButton();
  show_entities_button->setIcon(QIcon(":/images/icon_glasses.svg"));
  show_entities_button->setToolTip(tr("Show/hide entity types"));
  show_entities_menu = create_show_entities_menu();
  show_entities_button->setMenu(show_entities_menu);
  show_entities_button->setPopupMode(QToolButton::InstantPopup);
  ui.tool_bar->insertWidget(ui.action_export_to_image, show_entities_button);
  ui.menu_view->addMenu(show_entities_menu);

  // Created before the menu, so that create_pane_layout_menu()'s call to
  // update_pane_layout_actions() can already set its icon to match the
  // current layout, instead of a hardcoded one that would only happen
  // to be right for whichever layout was first in the list.
  layout_button = new QToolButton();
  layout_button->setToolTip(tr("Split the view into several panes"));
  layout_button->setPopupMode(QToolButton::InstantPopup);
  QMenu* layout_menu = create_pane_layout_menu();
  layout_button->setMenu(layout_menu);
  ui.tool_bar->addSeparator();
  ui.tool_bar->addWidget(layout_button);
  ui.menu_view->addMenu(layout_menu);

  // The layout icons are baked pixmaps: they also need to be regenerated
  // whenever the user switches the editor between the light and dark theme.
  if (const EditorStyle* style = qobject_cast<const EditorStyle*>(qApp->style())) {
    connect(style, &EditorStyle::actual_mode_changed,
            this, &MainWindow::update_pane_layout_icons);
  }

  common_actions["cut"] = ui.action_cut;
  common_actions["copy"] = ui.action_copy;
  common_actions["paste"] = ui.action_paste;
  common_actions["undo"] = undo_action;
  common_actions["redo"] = redo_action;
  common_actions["group"] = ui.action_group;
  common_actions["ungroup"] = ui.action_ungroup;
  common_actions["select_similar_tiles"] = ui.action_select_similar_tiles;

  // Set standard keyboard shortcuts.
  ui.action_new_quest->setShortcut(QKeySequence::New);
  // QKeySequence::Close does not include Ctrl+W on Windows (only Ctrl+F4),
  // even though it does on macOS (Cmd+W) and Linux (Ctrl+W).
  // Add it explicitly so "close tab" is consistent on all platforms.
  QList<QKeySequence> close_shortcuts = QKeySequence::keyBindings(QKeySequence::Close);
  const QKeySequence ctrl_w(Qt::CTRL | Qt::Key_W);
  if (!close_shortcuts.contains(ctrl_w)) {
    close_shortcuts.append(ctrl_w);
  }
  ui.action_close->setShortcuts(close_shortcuts);
  ui.action_save->setShortcut(QKeySequence::Save);
  ui.action_exit->setShortcut(QKeySequence::Quit);
  undo_action->setShortcut(QKeySequence::Undo);
  redo_action->setShortcut(QKeySequence::Redo);
  ui.action_cut->setShortcut(QKeySequence::Cut);
  ui.action_copy->setShortcut(QKeySequence::Copy);
  ui.action_paste->setShortcut(QKeySequence::Paste);
  ui.action_select_all->setShortcut(QKeySequence::SelectAll);
  ui.action_unselect_all->setShortcut(QKeySequence::Deselect);
  ui.action_find->setShortcut(QKeySequence::Find);

  // Workaround for broken window shortcuts with appmenu-qt on Ubuntu.
  addAction(ui.action_new_quest);
  addAction(ui.action_load_quest);
  addAction(ui.action_close_quest);
  addAction(ui.action_exit);
  addAction(ui.action_close);
  addAction(ui.action_save);
  addAction(ui.action_import);
  addAction(ui.action_selection_tool);
  addAction(ui.action_brush_tool);
  addAction(ui.action_cut);
  addAction(ui.action_copy);
  addAction(ui.action_paste);
  addAction(ui.action_select_all);
  addAction(ui.action_unselect_all);
  addAction(ui.action_select_similar_tiles);
  addAction(ui.action_find);
  addAction(ui.action_save_all);
  addAction(ui.action_close_all);
  addAction(ui.action_open_quest_properties);
  addAction(ui.action_package_quest);
  addAction(ui.action_stop_music);
  addAction(ui.action_pause_music);
  addAction(ui.action_show_quest_files);
  addAction(ui.action_show_console);
  addAction(ui.action_show_grid);
  addAction(ui.action_show_layer_0);
  addAction(ui.action_show_layer_1);
  addAction(ui.action_show_layer_2);
  addAction(ui.action_export_to_image);
  addAction(ui.action_settings);
  addAction(ui.action_doc);
  addAction(ui.action_website);
  addAction(ui.action_about);

  // Connect children.
  connect(ui.quest_tree_view, &QuestTreeView::open_file_requested,
          this, &MainWindow::open_file);
  connect(ui.quest_tree_view, &QuestTreeView::rename_file_requested,
          this, &MainWindow::rename_file_requested);
  connect(ui.quest_tree_view, &QuestTreeView::selected_path_changed,
          this, &MainWindow::selected_path_changed);

  connect_pane(ui.tab_widget);

  connect(grid_size, &PairSpinBox::value_changed,
          this, &MainWindow::change_grid_size);
  connect(ui.action_selection_tool, &QAction::triggered,
          this, [this]() { set_tool(Tool::RECTANGLE); });
  connect(ui.action_brush_tool, &QAction::triggered,
          this, [this]() { set_tool(Tool::BRUSH); });

  connect(&quest_runner, &SolarusEditor::QuestRunner::running,
          this, &MainWindow::quest_running);
  connect(&quest_runner, &SolarusEditor::QuestRunner::finished,
          this, &MainWindow::quest_finished);

  connect(&quest, &Quest::current_music_changed,
          this, &MainWindow::current_music_changed);

  connect(&settings_dialog, &SettingsDialog::settings_changed,
          this, &MainWindow::reload_settings);
  connect(&settings_dialog, &SettingsDialog::restart_requested,
          this, &MainWindow::restart_application);

  connect(ui.quest_tree_splitter, &QSplitter::splitterMoved,
          this, &MainWindow::quest_tree_resized);

  connect(ui.console_splitter, &QSplitter::splitterMoved,
          this, &MainWindow::console_resized);

  // No editor initially.
  current_editor_changed(-1);

  // Check that we can find the assets directory.
  FileTools::initialize_assets();
  if (FileTools::get_assets_path().isEmpty()) {
    GuiTools::warning_dialog(tr("Could not locate the assets directory.\n"
                              "Some features like creating a new quest will not be available.\n"
                              "Please make sure that Solarus Editor is correctly installed."));
  }

  // Exceptions for automatic icon coloring.
  for (QWidget* widget : std::vector<QWidget*>{
           ui.tool_bar,
           ui.menu_bar,
           ui.menu_tools,
           ui.menuAudio,
           ui.menu_help,
           ui.menu_edit,
           ui.menu_run,
           ui.menu_view,
           ui.menu_quest,
       }) {
    EditorStyle::setAutoIconColor(widget, EditorStyle::AutoIconColor::ForegroundColor);
  }

  // Prevent Qt's default toolbar context menu that allows to hide the QToolBar.
  // It should NOT be able to hide.
  ui.tool_bar->installEventFilter(this);

  // Detect clicks into a pane to make it active, even an empty one: an
  // empty EditorTabs has nothing focusable in its page area (the internal
  // stacked widget has no current widget to delegate focus to), so
  // clicking it never triggers QApplication::focusChanged (see
  // pane_focus_changed()). Watching raw mouse presses application-wide
  // catches that case too, since it does not depend on the click actually
  // moving the keyboard focus.
  qApp->installEventFilter(this);
}

/**
 * @brief Destructor of main window.
 */
MainWindow::~MainWindow() {

}

/**
 * @brief Returns the editor of the current tab, if any.
 * @return The current editor or nullptr.
 */
Editor* MainWindow::get_current_editor() {

  EditorTabs* tabs = get_active_tabs();
  return tabs != nullptr ? tabs->get_editor() : nullptr;
}

/**
 * @brief Returns every editor tabs pane currently shown.
 *
 * There is always at least one (ui.tab_widget, always panes[0]); how many
 * more depends on the current pane layout (see PaneLayout).
 *
 * @return All panes, in the order they appear in the layout.
 */
QList<EditorTabs*> MainWindow::get_all_panes() const {

  return panes;
}

/**
 * @brief Returns the pane that should receive newly opened files and
 * drive the toolbar/menu actions.
 *
 * This is whichever pane had the focus last, or ui.tab_widget if the
 * view is not split or nothing was focused yet.
 *
 * @return The active pane. Never nullptr.
 */
EditorTabs* MainWindow::get_active_tabs() const {

  if (active_tabs != nullptr) {
    return active_tabs;
  }
  return ui.tab_widget;
}

/**
 * @brief Sets the pane that should receive newly opened files and drive
 * the toolbar/menu actions, and refreshes them accordingly.
 * @param tabs The pane to make active.
 */
void MainWindow::set_active_tabs(EditorTabs* tabs) {

  if (tabs == nullptr || tabs == active_tabs) {
    return;
  }

  active_tabs = tabs;
  current_editor_changed(-1);
}

/**
 * @brief Slot called whenever the focused widget changes anywhere in the
 * application.
 *
 * Used to detect which pane the user is currently working in when the
 * view is split, since simply clicking into a pane that already shows
 * its current tab does not trigger any tab-related signal.
 *
 * @param old_focus The widget that lost the focus, if any.
 * @param new_focus The widget that got the focus, if any.
 */
void MainWindow::pane_focus_changed(QWidget* old_focus, QWidget* new_focus) {

  Q_UNUSED(old_focus);

  if (new_focus == nullptr) {
    return;
  }

  for (EditorTabs* tabs : get_all_panes()) {
    if (tabs == new_focus || tabs->isAncestorOf(new_focus)) {
      set_active_tabs(tabs);
      return;
    }
  }
}

/**
 * @brief Builds or rebuilds the recent quests menu.
 *
 * Disables it if there is no recent quest.
 */
void MainWindow::update_recent_quests_menu() {

  if (recent_quests_menu == nullptr) {
    return;
  }

  // Get the recent quest list.
  EditorSettings settings;
  const QStringList& last_quests = settings.get_value_string_list(EditorSettings::last_quests);

  // Clear previous actions.
  const QList<QAction*> old_actions = recent_quests_menu->actions();
  for (QAction* action : old_actions) {
    // Let enough time to properly delete FlashActionHelper.
    action->deleteLater();
  }
  recent_quests_menu->clear();

  // Disable if there is no recent quest.
  recent_quests_menu->setEnabled(!last_quests.isEmpty());

  // Create new actions.
  for (const QString& quest_path : last_quests) {

    QAction* action = new QAction(quest_path, this);
    connect(action, &QAction::triggered, this, [this, quest_path]() {

      // Close the previous quest and open the new one.
      if (confirm_before_closing()) {
        close_quest();
        open_quest(quest_path);
      }

      ui.menu_quest->close();
    });

    recent_quests_menu->addAction(action);
  }
}

/**
 * @brief Updates selection and brush tool actions depending on the keyboard state.
 */
void MainWindow::update_tool_actions() {

  Editor* editor = get_current_editor();
  const bool has_editor = (editor != nullptr);

  const bool selection_tool_supported = has_editor && editor->is_selection_tool_supported();
  ui.action_selection_tool->setEnabled(selection_tool_supported);
  const bool brush_tool_supported = has_editor && editor->is_brush_tool_supported();
  ui.action_brush_tool->setEnabled(brush_tool_supported);

  if (selection_tool_supported && brush_tool_supported) {
    // If Shift is on, the brush tool is selected.
    const bool brush_tool = QApplication::queryKeyboardModifiers().testFlag(Qt::ShiftModifier);
    set_tool(brush_tool ? Tool::BRUSH : Tool::RECTANGLE);
  }
}

/**
 * @brief Sets the current tool used in the editor.
 * @param tool The new tool.
 */
void MainWindow::set_tool(Tool tool) {

  switch (tool) {
    case Tool::RECTANGLE:
      if (!ui.action_selection_tool->isChecked()) {
        ui.action_selection_tool->setChecked(true);
      }
      break;
    case Tool::BRUSH:
      if (!ui.action_brush_tool->isChecked()) {
        ui.action_brush_tool->setChecked(true);
      }
      break;
  }

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->tool_changed(tool);
  }
}

/**
 * @brief Creates a menu with zoom actions.
 */
void MainWindow::create_zoom_menu() {

  zoom_menu = new QMenu(tr("Zoom"));

  zoom_in_action = new QAction("Zoom in");
  zoom_in_action->setIcon(QIcon(":/images/icon_zoom_in.svg"));
  zoom_in_action->setShortcut(tr("Ctrl++"));
  connect(zoom_in_action, &QAction::triggered, this, [this](){
    Editor* editor = get_current_editor();
    if (editor != nullptr) {
      editor->get_view_settings().zoom_in();
    }
  });
  zoom_menu->addAction(zoom_in_action);

  zoom_out_action = new QAction("Zoom out");
  zoom_out_action->setIcon(QIcon(":/images/icon_zoom_out.svg"));
  zoom_out_action->setShortcut(tr("Ctrl+-"));
  connect(zoom_out_action, &QAction::triggered, this, [this](){
    Editor* editor = get_current_editor();
    if (editor != nullptr) {
      editor->get_view_settings().zoom_out();
    }
  });
  zoom_menu->addAction(zoom_out_action);

  std::vector<std::pair<QString, double>> zooms = {
    { tr("25 %"), 0.25 },
    { tr("50 %"), 0.5 },
    { tr("100 %"), 1.0 },
    { tr("200 %"), 2.0 },
    { tr("400 %"), 4.0 }
  };
  QActionGroup* action_group = new QActionGroup(zoom_menu);
  for (const std::pair<QString, double>& zoom : zooms) {
    QAction* action = new QAction(zoom.first, action_group);
    zoom_actions[zoom.second] = action;
    action->setCheckable(true);
    connect(action, &QAction::triggered, this, [this, zoom]() {
      Editor* editor = get_current_editor();
      if (editor != nullptr) {
        editor->get_view_settings().set_zoom(zoom.second);
      }
    });
    zoom_menu->addAction(action);
  }
}

/**
 * @brief Updates the show layers menu to match the current range of layers.
 */
void MainWindow::update_show_layers_menu() {

  if (show_layers_menu == nullptr) {
    return;
  }

  // Clear previous actions.
  const QList<QAction*>& actions = show_layers_menu->actions();
  for (QAction* action : actions) {
    delete action;
  }
  show_layers_menu->clear();

  // Add special actions Show all and Hide all.
  QAction* show_all_action = new QAction(tr("Show all layers"), this);
  show_layers_subactions["action_show_all"] = show_all_action;
  show_layers_menu->addAction(show_all_action);
  connect(show_all_action, &QAction::triggered, this, [this]() {
    Editor* editor = get_current_editor();
    if (editor != nullptr) {
      editor->get_view_settings().show_all_layers();
    }
  });

  QAction* hide_all_action = new QAction(tr("Hide all layers"), this);
  show_layers_subactions["action_hide_all"] = hide_all_action;
  show_layers_menu->addAction(hide_all_action);
  connect(hide_all_action, &QAction::triggered, this, [this]() {
    Editor* editor = get_current_editor();
    if (editor != nullptr) {
      editor->get_view_settings().hide_all_layers();
    }
  });

  show_layers_menu->addSeparator();

  // Add an action for each layer.
  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    int min_layer = 0;
    int max_layer = 0;
    editor->get_layers_supported(min_layer, max_layer);
    for (int i = min_layer; i <= max_layer; ++i) {
      QAction* action = new QAction(tr("Show layer %1").arg(i), this);
      if (i >= 0 && i < 3) {
        // Layers 0, 1 and 2 have an icon.
        QString file_name = QString(":/images/icon_layer_%1.svg").arg(i);
        action->setIcon(QIcon(file_name));
      }
      // Layers -4 to 5 have a shortcut.
      if (i >= -4 && i <= 5) {
        const int digit = (i >= 0) ? i : (10 + i);
        action->setShortcut(QString::number(digit));
        addAction(action);
      }
      action->setCheckable(true);
      action->setChecked(true);
      show_layers_menu->addAction(action);
      connect(action, &QAction::triggered, this, [this, action, i]() {
        Editor* editor = get_current_editor();
        if (editor != nullptr) {
          const bool visible = action->isChecked();
          editor->get_view_settings().set_layer_visible(i, visible);
        }
      });
    }
  }

  // set_menu_bar_menu_icons_visibility(show_layers_menu, !menuBar()->isNativeMenuBar());
}

/**
 * @brief Updates the lock layers menu to match the current range of layers.
 */
void MainWindow::update_lock_layers_menu() {

  if (lock_layers_menu == nullptr) {
    return;
  }

  // Clear previous actions.
  const QList<QAction*>& actions = lock_layers_menu->actions();
  for (QAction* action : actions) {
    delete action;
  }
  lock_layers_menu->clear();

  // TODO add an "Unlock all layers" action.

  // Add an action for each layer.
  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    int min_layer = 0;
    int max_layer = 0;
    editor->get_layers_supported(min_layer, max_layer);
    for (int i = min_layer; i <= max_layer; ++i) {
      QAction* action = new QAction(tr("Lock layer %1").arg(i), this);
      // TODO add an icon.
      if (i >= -4 && i <= 5) {
        const int digit = (i >= 0) ? i : (10 + i);
        // Layers -4 to 5 have a shortcut.
        action->setShortcut(tr("Ctrl+%1").arg(QString::number(digit)));
        addAction(action);
      }
      action->setCheckable(true);
      action->setChecked(false);
      lock_layers_menu->addAction(action);
      connect(action, &QAction::triggered, this, [this, action, i]() {
        Editor* editor = get_current_editor();
        if (editor != nullptr) {
          const bool locked = action->isChecked();
          editor->get_view_settings().set_layer_locked(i, locked);
        }
      });
    }
  }

  // set_menu_bar_menu_icons_visibility(lock_layers_menu, !menuBar()->isNativeMenuBar());
}

/**
 * @brief Creates a menu with actions to show or hide each entity type.
 * @return The created menu. It has no parent initially.
 */
QMenu* MainWindow::create_show_entities_menu() {

  QMenu* menu = new QMenu(tr("Show/hide entity types"));

  // Add show entity types actions to the menu.
  const QList<QAction*>& entity_actions = EnumMenus<EntityType>::create_actions(
        *menu,
        EnumMenuCheckableOption::CHECKABLE,
        [this](EntityType type) {
    Editor* editor = get_current_editor();
    if (editor != nullptr) {
      QString type_name = EntityTraits::get_lua_name(type);
      const bool visible = show_entities_subactions[type_name]->isChecked();
      editor->get_view_settings().set_entity_type_visible(type, visible);
    }
  });

  for (QAction* action : entity_actions) {
    EntityType type = static_cast<EntityType>(action->data().toInt());
    if (!EntityTraits::can_be_stored_in_map_file(type)) {
      // Only show the ones that can exist in map files.
      menu->removeAction(action);
      continue;
    }
    const QString& shortcut = EntityTraits::get_show_hide_shortcut(type);
    action->setShortcut(shortcut);
    QString type_name = EntityTraits::get_lua_name(type);
    show_entities_subactions[type_name] = action;
  }

  // Add special actions Show all and Hide all.
  QAction* show_all_action = new QAction(
      tr("Show all entities"), this);
  show_entities_subactions["action_show_all"] = show_all_action;
  menu->insertAction(entity_actions.first(), show_all_action);
  connect(show_all_action, &QAction::triggered, this, [this]() {
    Editor* editor = get_current_editor();
    if (editor != nullptr) {
      editor->get_view_settings().show_all_entity_types();
    }
  });

  QAction* hide_all_action = new QAction(
      tr("Hide all entities"), this);
  show_entities_subactions["action_hide_all"] = hide_all_action;
  menu->insertAction(entity_actions.first(), hide_all_action);
  connect(hide_all_action, &QAction::triggered, this, [this]() {
    Editor* editor = get_current_editor();
    if (editor != nullptr) {
      editor->get_view_settings().hide_all_entity_types();
    }
  });

  menu->insertSeparator(entity_actions.first());

  return menu;
}

/**
 * @brief Sets an appropriate size and centers the window on the screen having
 * the mouse.
 */
void MainWindow::initialize_geometry_on_screen() {

  // Get the screen where the cursor is currently located.
  QScreen* screen = QGuiApplication::screenAt(QCursor::pos());
  if (screen == nullptr) {
    // Fallback to the primary screen if no screen is found.
    screen = QGuiApplication::primaryScreen();
  }

  QRect screen_geometry = screen->geometry();


  // Choose a comfortable initial size depending on the screen resolution.
  // The ui is designed to work well with a window size of 1280x680 and above.
  int width = 1270;
  int height = 680;
  if (screen_geometry.width() >= 1920) {
    width = 1500;
  }
  if (screen_geometry.height() >= 1024) {
    height = 980;
  }
  setGeometry(0, 0, qMin(width, screen_geometry.width()), qMin(height, screen_geometry.height()));

  // And center the window on the screen where the mouse is currently.
  int x = screen_geometry.width() / 2 - frameGeometry().width() / 2 + screen_geometry.left() - 2;
  int y = screen_geometry.height() / 2 - frameGeometry().height() / 2 + screen_geometry.top() - 10;

  move(qMax(0, x), qMax(0, y));
}

/**
 * @brief Returns the current quest open in the window.
 * @return The current quest, or an invalid quest if no quest is open.
 */
Quest& MainWindow::get_quest() {
  return quest;
}

/**
 * @brief Connects the signals of an editor tabs pane to this window.
 *
 * Called once for every pane, whenever it is created (ui.tab_widget at
 * construction time, any other one from create_pane()): all panes drive
 * the same toolbar and menu actions, but only the active one is allowed
 * to, hence the checks against get_active_tabs() in some of the lambdas.
 *
 * @param tabs The pane to connect.
 */
void MainWindow::connect_pane(EditorTabs* tabs) {

  connect(tabs, &EditorTabs::currentChanged,
          this, [this, tabs](int index) {
    if (tabs == get_active_tabs()) {
      current_editor_changed(index);
    }
  });
  connect(tabs, &EditorTabs::can_cut_changed,
          this, [this, tabs](bool can_cut) {
    if (tabs == get_active_tabs()) {
      ui.action_cut->setEnabled(can_cut);
    }
  });
  connect(tabs, &EditorTabs::can_copy_changed,
          this, [this, tabs](bool can_copy) {
    if (tabs == get_active_tabs()) {
      ui.action_copy->setEnabled(can_copy);
    }
  });
  connect(tabs, &EditorTabs::can_paste_changed,
          this, [this, tabs](bool can_paste) {
    if (tabs == get_active_tabs()) {
      ui.action_paste->setEnabled(can_paste);
    }
  });
  connect(tabs, &EditorTabs::can_group_ungroup_changed,
          this, [this, tabs]() {
    if (tabs == get_active_tabs()) {
      update_grouping_actions();
      update_select_similar_tiles_action();
    }
  });
  connect(tabs, &EditorTabs::refactoring_requested,
          this, &MainWindow::refactoring_requested);
  connect(tabs, &EditorTabs::clear_console,
          ui.console_widget, &SolarusEditor::Console::clear);
  connect(tabs, &EditorTabs::log_message_to_console,
          this, &MainWindow::log_message_to_console);
  connect(tabs, &EditorTabs::run_map_requested,
          this, &MainWindow::run_quest);
  connect(tabs, &EditorTabs::new_quest_requested,
          ui.action_new_quest, &QAction::trigger);
  connect(tabs, &EditorTabs::open_quest_requested,
          ui.action_load_quest, &QAction::trigger);
  connect(tabs, &EditorTabs::documentation_requested,
          ui.action_doc, &QAction::trigger);
  connect(tabs, &EditorTabs::website_requested,
          ui.action_website, &QAction::trigger);
  connect(tabs, &EditorTabs::change_tool_requested,
          this, &MainWindow::set_tool);
}

/**
 * @brief Creates and wires up a new editor tabs pane.
 *
 * The pane is not placed anywhere yet: rebuild_pane_splitters() does that,
 * based on the current layout and the order of the panes list.
 *
 * @return The new pane.
 */
EditorTabs* MainWindow::create_pane() {

  EditorTabs* tabs = new EditorTabs(editor_panes_splitter);
  tabs->set_undo_group(*undo_group);
  connect_pane(tabs);

  if (quest.exists()) {
    connect(&quest, &Quest::file_renamed,
            tabs, &EditorTabs::file_renamed);
    connect(&quest, &Quest::file_deleted,
            tabs, &EditorTabs::file_deleted);
  }

  return tabs;
}

/**
 * @brief Switches to another pane layout, creating or closing panes as
 * needed.
 *
 * If the new layout has fewer panes than the current one, tabs open in the
 * panes that would disappear are first moved to one of the remaining panes
 * (asking to save unsaved files first, like closing the quest would, in
 * case a tab cannot be moved because the same file is already open there);
 * if the user cancels that, the layout is left unchanged.
 *
 * @param layout The layout to switch to.
 * @return @c false if the user cancelled: the layout is left unchanged.
 */
bool MainWindow::set_pane_layout(PaneLayout layout) {

  const int needed = get_pane_count(layout);

  if (needed < panes.size()) {
    // Shrinking: ask to save unsaved files in the panes about to close.
    for (int i = panes.size() - 1; i >= needed; --i) {
      if (!panes[i]->confirm_before_closing()) {
        update_pane_layout_actions();
        return false;
      }
    }
    for (int i = panes.size() - 1; i >= needed; --i) {
      EditorTabs* tabs = panes.takeAt(i);
      // Move its tabs to a remaining pane instead of losing them.
      // Use i % needed so that, e.g. in a 2x2 grid, panes stacked in the
      // same column move to the same side when shrinking to two panes.
      EditorTabs* destination = panes[i % needed];
      for (int j = tabs->count() - 1; j >= 0; --j) {
        tabs->move_editor_to(*destination, j);
      }
      // Close any tab that could not be moved (e.g. the same file was
      // already open in the destination pane): unsaved changes were
      // already dealt with above, so this is safe to do silently.
      tabs->close_without_confirmation();
      if (tabs == active_tabs) {
        active_tabs = nullptr;
      }
      // Hide and clear focus explicitly before detaching: otherwise a
      // repaint or hover/focus animation still in flight for this pane's
      // tab bar (see PaneTabBar) can run right as its parent chain is
      // severed below, and try to map coordinates to its old top-level
      // window, which logs "QWidget::mapTo(): parent must be in parent
      // hierarchy".
      tabs->clearFocus();
      tabs->hide();
      // Detach it from its splitter right away, instead of leaving it
      // to the deferred deletion below: otherwise it would still
      // visually be part of the old layout until that runs.
      tabs->setParent(nullptr);
      tabs->deleteLater();
    }
  }
  else if (needed > panes.size()) {
    // Growing: create the missing panes.
    while (panes.size() < needed) {
      panes << create_pane();
    }
  }

  current_layout = layout;
  rebuild_pane_splitters();
  update_pane_layout_actions();

  if (active_tabs == nullptr) {
    set_active_tabs(panes.first());
  }

  return true;
}

/**
 * @brief Rearranges editor_panes_splitter (and, for PaneLayout::GRID_2X2,
 * grid_row_splitters) to match current_layout, placing every pane in
 * the panes list.
 *
 * Assumes panes already has exactly get_pane_count(current_layout)
 * elements (see set_pane_layout()).
 */
void MainWindow::rebuild_pane_splitters() {

  // Get rid of the row splitters used by GRID_2X2, if any: their pane
  // children are reparented directly into the new structure below
  // before this deferred deletion actually runs, so they are not
  // affected by it.
  for (QSplitter*& row : grid_row_splitters) {
    if (row != nullptr) {
      row->deleteLater();
      row = nullptr;
    }
  }

  switch (current_layout) {

  case PaneLayout::SINGLE: {
    editor_panes_splitter->setOrientation(Qt::Horizontal);
    editor_panes_splitter->addWidget(panes[0]);
    break;
  }

  case PaneLayout::SIDE_BY_SIDE: {
    editor_panes_splitter->setOrientation(Qt::Horizontal);
    editor_panes_splitter->addWidget(panes[0]);
    editor_panes_splitter->addWidget(panes[1]);
    give_equal_sizes(editor_panes_splitter);
    break;
  }

  case PaneLayout::STACKED: {
    editor_panes_splitter->setOrientation(Qt::Vertical);
    editor_panes_splitter->addWidget(panes[0]);
    editor_panes_splitter->addWidget(panes[1]);
    give_equal_sizes(editor_panes_splitter);
    break;
  }

  case PaneLayout::GRID_2X2: {
    editor_panes_splitter->setOrientation(Qt::Vertical);
    grid_row_splitters[0] = new QSplitter(Qt::Horizontal);
    grid_row_splitters[1] = new QSplitter(Qt::Horizontal);
    grid_row_splitters[0]->addWidget(panes[0]);
    grid_row_splitters[0]->addWidget(panes[1]);
    grid_row_splitters[1]->addWidget(panes[2]);
    grid_row_splitters[1]->addWidget(panes[3]);
    give_equal_sizes(grid_row_splitters[0]);
    give_equal_sizes(grid_row_splitters[1]);

    // The row splitters' own vertical divider (between their two panes)
    // would otherwise be resizable independently of one another, since
    // they are really two separate splitters that just happen to be
    // stacked - meaning the two rows' dividers could end up at different
    // x positions, unlike in a real grid. Keep them at the same position
    // instead: whichever row's divider is dragged, copy its resulting
    // widths onto the other row. QSignalBlocker prevents that
    // programmatic copy from bouncing straight back as its own
    // splitterMoved signal.
    QSplitter* row_0 = grid_row_splitters[0];
    QSplitter* row_1 = grid_row_splitters[1];
    connect(row_0, &QSplitter::splitterMoved, row_1, [row_0, row_1](int, int) {
      const QSignalBlocker blocker(row_1);
      row_1->setSizes(row_0->sizes());
    });
    connect(row_1, &QSplitter::splitterMoved, row_0, [row_0, row_1](int, int) {
      const QSignalBlocker blocker(row_0);
      row_0->setSizes(row_1->sizes());
    });

    editor_panes_splitter->addWidget(grid_row_splitters[0]);
    editor_panes_splitter->addWidget(grid_row_splitters[1]);
    give_equal_sizes(editor_panes_splitter);
    break;
  }

  }

  for (int i = 0; i < panes.size(); ++i) {
    panes[i]->set_pane_index(i);
  }
}

/**
 * @brief Creates the menu proposing every pane layout.
 *
 * Used both as a dropdown from the toolbar button and as a submenu of
 * the View menu.
 *
 * @return The created menu. It has no parent initially.
 */
QMenu* MainWindow::create_pane_layout_menu() {

  QMenu* menu = new QMenu(tr("Layout"));
  QActionGroup* group = new QActionGroup(menu);

  // This menu has no parent widget (see this function's doc), so it cannot
  // inherit the "exceptions for automatic icon coloring" set up on
  // ui.tool_bar/ui.menu_view in the constructor: without this, its items'
  // icons would stay in their baked color even when hovered, instead of
  // turning readable against the highlight background like their text does.
  EditorStyle::setAutoIconColor(menu, EditorStyle::AutoIconColor::ForegroundColor);

  struct LayoutOption {
    PaneLayout layout;
    QString text;
    QString icon_path;
  };
  const std::vector<LayoutOption> options = {
    { PaneLayout::SINGLE, tr("Single view"), ":/images/icon_layout_single.svg" },
    { PaneLayout::SIDE_BY_SIDE, tr("Split left/right"), ":/images/icon_layout_side_by_side.svg" },
    { PaneLayout::STACKED, tr("Split top/bottom"), ":/images/icon_layout_stacked.svg" },
    { PaneLayout::GRID_2X2, tr("2×2 grid"), ":/images/icon_layout_grid.svg" },
  };

  for (const LayoutOption& option : options) {
    QAction* action = new QAction(
          GuiTools::make_themed_icon(option.icon_path, GuiTools::get_themed_icon_color()), option.text, menu);
    action->setProperty("icon_path", option.icon_path);
    action->setCheckable(true);
    action->setActionGroup(group);
    const PaneLayout layout = option.layout;
    connect(action, &QAction::triggered, this, [this, layout]() {
      if (!set_pane_layout(layout)) {
        // Cancelled (unsaved files): put the checkmark back on the
        // layout that is actually still in effect.
        update_pane_layout_actions();
      }
    });
    menu->addAction(action);
    layout_actions[static_cast<int>(layout)] = action;
  }

  update_pane_layout_actions();

  return menu;
}

/**
 * @brief Checks the layout menu entry matching current_layout.
 */
void MainWindow::update_pane_layout_actions() {

  QAction* action = layout_actions[static_cast<int>(current_layout)];
  if (action != nullptr) {
    action->setChecked(true);
  }

  // Also reflect the current layout on the toolbar button itself, not
  // just the checkmark inside its dropdown menu: otherwise it always
  // keeps showing whichever icon it was constructed with.
  if (layout_button != nullptr && action != nullptr) {
    layout_button->setIcon(action->icon());
  }
}

/**
 * @brief Regenerates the pane layout icons so they follow a live theme
 * change (they are baked pixmaps, so switching between the light and dark
 * theme does not repaint them on its own).
 */
void MainWindow::update_pane_layout_icons() {

  const QColor color = GuiTools::get_themed_icon_color();
  for (QAction* action : layout_actions) {
    if (action == nullptr) {
      continue;
    }
    const QString icon_path = action->property("icon_path").toString();
    action->setIcon(GuiTools::make_themed_icon(icon_path, color));
  }

  update_pane_layout_actions();
}

/**
 * @brief Saves whether the view is split and the tabs open in each pane,
 * so they can be restored the next time the editor starts.
 * @see restore_split_view()
 */
void MainWindow::save_split_layout() {

  ui.tab_widget->save_open_files_list(EditorSettings::last_files, EditorSettings::last_file);

  EditorSettings settings;
  settings.set_value(EditorSettings::split_view_layout, pane_layout_to_string(current_layout));
  settings.set_value(EditorSettings::split_view_active_pane, panes.indexOf(get_active_tabs()));

  for (int i = 1; i < panes.size(); ++i) {
    const PaneSettingsKeys keys = get_extra_pane_settings_keys(i);
    panes[i]->save_open_files_list(keys.files_key, keys.file_key);
  }

  if (current_layout != PaneLayout::SINGLE) {
    // editor_panes_splitter always has exactly 2 children outside of
    // SINGLE: the 2 panes themselves for SIDE_BY_SIDE/STACKED, or the 2
    // row splitters for GRID_2X2 (their row heights).
    settings.set_value(EditorSettings::split_view_pane_sizes, sizes_to_string_list(editor_panes_splitter));
  }

  if (current_layout == PaneLayout::GRID_2X2) {
    // The grid's column widths, kept identical between both rows (see
    // rebuild_pane_splitters()), so either row's sizes represent both.
    settings.set_value(EditorSettings::split_view_grid_column_sizes,
                        sizes_to_string_list(grid_row_splitters[0]));
  }
}

/**
 * @brief Restores a previously saved pane layout and the tabs of its
 * extra panes, if one was saved and the "restore last files" setting is
 * on.
 *
 * Must be called after the quest and the primary pane's own tabs have
 * already been restored (see main.cpp), since it needs an open quest to
 * open files into the extra panes.
 *
 * @see save_split_layout()
 */
void MainWindow::restore_split_view() {

  EditorSettings settings;
  if (!settings.get_value_bool(EditorSettings::restore_last_files)) {
    return;
  }

  const PaneLayout layout = pane_layout_from_string(
      settings.get_value_string(EditorSettings::split_view_layout));
  if (layout == PaneLayout::SINGLE) {
    return;
  }

  if (!set_pane_layout(layout)) {
    // Unexpected (nothing should need saving yet at startup), but be safe.
    return;
  }

  for (int i = 1; i < panes.size(); ++i) {
    const PaneSettingsKeys keys = get_extra_pane_settings_keys(i);

    const QStringList file_paths = settings.get_value_string_list(keys.files_key);
    for (const QString& file_path : file_paths) {
      panes[i]->open_file_requested(quest, file_path);
    }

    const QString active_file_path = settings.get_value_string(keys.file_key);
    if (!active_file_path.isEmpty()) {
      // Restore the active tab of that pane.
      panes[i]->open_file_requested(quest, active_file_path);
    }
  }

  const int active_pane_index = settings.get_value_int(EditorSettings::split_view_active_pane);
  if (active_pane_index >= 0 && active_pane_index < panes.size()) {
    set_active_tabs(panes[active_pane_index]);
  }

  restore_two_way_sizes(editor_panes_splitter,
                         settings.get_value_string_list(EditorSettings::split_view_pane_sizes));

  if (layout == PaneLayout::GRID_2X2) {
    const QStringList column_sizes = settings.get_value_string_list(EditorSettings::split_view_grid_column_sizes);
    restore_two_way_sizes(grid_row_splitters[0], column_sizes);
    restore_two_way_sizes(grid_row_splitters[1], column_sizes);
  }
}

/**
 * @brief Returns whether at least one editor has unsaved modifications,
 * in any pane.
 */
bool MainWindow::has_unsaved_files_any_pane() const {

  for (EditorTabs* tabs : get_all_panes()) {
    if (tabs->has_unsaved_files()) {
      return true;
    }
  }
  return false;
}

/**
 * @brief Saves all open files in every pane.
 * @return @c true if all files were successfully saved.
 */
bool MainWindow::save_all_files_any_pane() {

  bool success = true;
  for (EditorTabs* tabs : get_all_panes()) {
    success = tabs->save_all_files_requested() && success;
  }
  return success;
}

/**
 * @brief Closes the current quest if any and without confirmation.
 */
void MainWindow::close_quest() {

  for (EditorTabs* tabs : get_all_panes()) {
    tabs->close_without_confirmation();
  }

  if (quest.exists()) {
    for (EditorTabs* tabs : get_all_panes()) {
      disconnect(&quest, &Quest::file_renamed,
                 tabs, &EditorTabs::file_renamed);
      disconnect(&quest, &Quest::file_deleted,
                 tabs, &EditorTabs::file_deleted);
    }
  }

  quest.set_root_path("");
  update_title();
  ui.action_import->setEnabled(false);
  ui.action_package_quest->setEnabled(false);
  ui.action_open_quest_properties->setEnabled(false);
  ui.action_run_quest->setEnabled(false);
  ui.action_run_map->setEnabled(false);
  ui.quest_tree_view->set_quest(quest);
  ui.console_widget->clear();

  EditorSettings settings;
  settings.set_value(EditorSettings::current_quest, "");
}

/**
 * @brief Opens a quest.
 *
 * Shows an error dialog if the quest could not be opened.
 *
 * @param quest_path Path of the quest to open.
 * @return @c true if the quest was successfully opened.
 */
bool MainWindow::open_quest(const QString& quest_path) {

  bool success = false;

  try {
    // Load the requested quest.
    quest.set_root_path(quest_path);

    if (!quest.exists()) {
      throw EditorException(tr("No quest was found in directory\n'%1'").arg(quest_path));
    }
    quest.check_version();

    // Make sure all resource directories exist.
    for (ResourceType resource_type : Solarus::EnumInfo<ResourceType>::enums()) {
      if (QFileInfo(quest.get_data_path()).isWritable()) {
        quest.create_dir_if_not_exists(quest.get_resource_path(resource_type));
      }
    }

    for (EditorTabs* tabs : get_all_panes()) {
      connect(&quest, &Quest::file_renamed,
              tabs, &EditorTabs::file_renamed);
      connect(&quest, &Quest::file_deleted,
              tabs, &EditorTabs::file_deleted);
    }

    ui.action_import->setEnabled(true);
    ui.action_package_quest->setEnabled(true);
    ui.action_open_quest_properties->setEnabled(true);
    ui.action_run_quest->setEnabled(true);

    add_quest_to_recent_list();
    EditorSettings settings;
    settings.set_value(EditorSettings::current_quest, quest_path);

    success = true;
  }
  catch (const ObsoleteEditorException& ex) {
    ex.show_dialog();
  }
  catch (const ObsoleteQuestException& ex) {
    // Quest data files are obsolete: upgrade them and try again.
    if (confirm_upgrade_quest(ex.get_quest_format())) {
      try {
        upgrade_quest();
        // Reload the quest after upgrade.
        quest.set_root_path("");
        quest.set_root_path(quest_path);
        quest.check_version();
        ui.action_import->setEnabled(true);
        ui.action_package_quest->setEnabled(true);
        ui.action_open_quest_properties->setEnabled(true);
        ui.action_run_quest->setEnabled(true);
        success = true;
      }
      catch (const EditorException& ex) {
        // Upgrade failed.
        ex.show_dialog();
      }
    }
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }

  if (!success) {
    quest.set_root_path("");
  }

  update_title();
  ui.quest_tree_view->set_quest(quest);

  return success;
}

/**
 * @brief Check if the user wants to upgrade an obsolete quest.
 * @param old_format The quest format to upgrade from.
 * @return @c true if the quest should be upgraded, @c false otherwise.
 */
bool MainWindow::confirm_upgrade_quest(const QString& old_format) {
  QMessageBox dialog(
      QMessageBox::Question,
      tr("Obsolete quest"),
      tr("The format of this quest (%1) is outdated.\n"
         "Your data files will be automatically updated to Solarus %2.\n"
         "Would you like to update this quest?").
         arg(old_format, SOLARUS_VERSION_WITHOUT_PATCH),
      QMessageBox::Ok | QMessageBox::Cancel,
      this);
  dialog.setDefaultButton(QMessageBox::Ok);
  dialog.button(QMessageBox::Ok)->setText(tr("Update"));

  int result = dialog.exec();

  return (QMessageBox::Ok == result);
}

/**
 * @brief Attempts to upgrade the quest to the latest version and shows the
 * result in a dialog.
 */
void MainWindow::upgrade_quest() {

  // First backup the files.
  QString quest_version = quest.get_properties().get_solarus_version_without_patch();
  QString root_path = quest.get_root_path();
  QString backup_dir_name = "data." + quest_version + ".bak";
  QString backup_path = root_path + "/" + backup_dir_name;

  FileTools::delete_recursive(backup_path);  // Remove any previous backup.
  FileTools::copy_recursive(quest.get_data_path(), backup_path);

  // Upgrade data files.
  ExternalScriptDialog dialog(
        tr("Upgrading quest data files"),
        ":/quest_converter/update_quest",
        root_path);

  dialog.exec();
  bool upgrade_success = dialog.is_successful();

  if (!upgrade_success) {
    // The upgrade failed.
    // Restore the backuped version.
    QDir root_dir(root_path);
    FileTools::delete_recursive(root_path + "/data.err");
    root_dir.rename("data", "data.err");
    FileTools::delete_recursive(root_path + "/data");
    root_dir.rename(backup_dir_name, "data");

    throw EditorException(
          tr("An error occurred while upgrading the quest.\n"
             "Your quest was kept unchanged in format %1.").arg(quest_version));
  }
}

/**
 * @brief Adds the quest path to the list of recent quests.
 *
 * Moves it to the beginning of the list if it is already presents.
 * Keeps the number of recent quests in the list limited.
 */
void MainWindow::add_quest_to_recent_list() {

  EditorSettings settings;
  QStringList last_quests = settings.get_value_string_list(EditorSettings::last_quests);
  QString quest_path = get_quest().get_root_path();

  if (!last_quests.isEmpty() && last_quests.first() == quest_path) {
    // Nothing to do.
    return;
  }

  // Remove if already present.
  if (last_quests.contains(quest_path)) {
    last_quests.removeAll(quest_path);
  }

  // Add to the beginning of the list.
  last_quests.prepend(quest_path);

  // Keep the list limited to 10 quests.
  constexpr int max = 10;
  while (last_quests.size() > max) {
    last_quests.removeLast();
  }

  settings.set_value(EditorSettings::last_quests, last_quests);

  // Rebuild the recent quest menu.
  update_recent_quests_menu();
}

/**
 * @brief Slot called when the user triggers the "New quest" action.
 */
void MainWindow::on_action_new_quest_triggered() {

  if (FileTools::get_assets_path().isEmpty()) {
    GuiTools::error_dialog(tr("Could not find the assets directory.\nMake sure that Solarus Editor is properly installed."));
    return;
  }

  // Check unsaved files but don't close them yet
  // in case the user cancels.
  if (!confirm_before_closing()) {
    return;
  }

  // Decide the default directory to create the quest in.
  QString default_path = quest.get_root_path();
  QDir default_dir(default_path);
  if (!default_path.isEmpty() && default_dir.cdUp()) {
    default_path = default_dir.absolutePath();
  } else {
    EditorSettings settings;
    default_path = settings.get_value_string(EditorSettings::working_directory);
  }

  // Fallback to the user's Documents folder.
  if (default_path.isEmpty()) {
    default_path = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
  }

  // Open the new quest dialog and then get its results.
  NewQuestDialog new_quest_dialog(default_path, this);
  if (QDialog::Rejected == new_quest_dialog.exec()) {
    return;
  }

  close_quest();

  try {
    // Create the quest directory and its contents.
    const NewQuestBuilder::NewQuestConfig& config = new_quest_dialog.get_new_quest_config();
    NewQuestBuilder::create_initial_quest_files(config);
    if (open_quest(config.quest_path)) {
      // Open the quest properties editor initially.
      open_file(quest, quest.get_data_path());

      // Save the working directory.
      const QString quest_dir = QFileInfo(config.quest_path).absoluteDir().absolutePath();
      EditorSettings settings;
      settings.set_value(EditorSettings::working_directory, quest_dir);
    }
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Slot called when the user triggers the "Load quest" action.
 */
void MainWindow::on_action_load_quest_triggered() {

  // Check unsaved files but don't close them yet
  // in case the user cancels.
  if (!confirm_before_closing()) {
    return;
  }

  // Ask the quest path.
  EditorSettings settings;
  QString quest_path = QFileDialog::getExistingDirectory(
        this,
        tr("Select quest directory"),
        settings.get_value_string(EditorSettings::working_directory),
#ifdef SOLARUSEDITOR_NO_NATIVE_DIALOGS
        {QFileDialog::ShowDirsOnly | QFileDialog::DontUseNativeDialog}
#else
        {QFileDialog::ShowDirsOnly}
#endif
  );

  if (quest_path.isEmpty()) {
    // Canceled.
    return;
  }

  close_quest();
  open_quest(quest_path);
}

/**
 * @brief Slot called when the user triggers the "Close quest" action.
 */
void MainWindow::on_action_close_quest_triggered() {

  // Check unsaved files.
  if (!confirm_before_closing()) {
    return;
  }

  close_quest();
}

/**
 * @brief Slot called when the user triggers the "Re-open closed tab" action.
 */
void MainWindow::on_action_reopen_closed_tab_triggered() {

  get_active_tabs()->reopen_last_closed_editor(get_quest());
}

/**
 * @brief Slot called when the user triggers the "Save" action.
 */
void MainWindow::on_action_save_triggered() {

  EditorTabs* tabs = get_active_tabs();
  int index = tabs->currentIndex();
  if (index == -1) {
    return;
  }
  tabs->save_file_requested(index);
}

/**
 * @brief Slot called when the user triggers the "Save all" action.
 *
 * This saves every unsaved file, in every pane.
 */
void MainWindow::on_action_save_all_triggered() {

  save_all_files_any_pane();
}

/**
 * @brief Slot called when the user triggers the "Close" action.
 */
void MainWindow::on_action_close_triggered() {

  EditorTabs* tabs = get_active_tabs();
  int index = tabs->currentIndex();
  if (index == -1) {
    return;
  }

  tabs->close_file_requested(index);
}

/**
 * @brief Slot called when the user triggers the "Close all" action.
 *
 * This only closes the tabs of the active pane, not the whole split view.
 */
void MainWindow::on_action_close_all_triggered() {

  get_active_tabs()->close_all_files_requested();
}

/**
 * @brief Slot called when the user triggers the "Import" action.
 */
void MainWindow::on_action_import_triggered() {

  Quest& quest = get_quest();
  if (!quest.exists()) {
    // No valid quest is currently open.
    return;
  }

  ImportDialog import_dialog(quest);

  // If the user wants to rename something from the dialog's quest tree,
  // we need to handle it from here in order to check open files
  // and perform refactoring if necessary.
  connect(&import_dialog, &ImportDialog::destination_quest_rename_file_requested,
          this, &MainWindow::rename_file_requested);

  import_dialog.exec();
}

/**
 * @brief Slot called when the user triggers the "Quest properties" action.
 */
void MainWindow::on_action_open_quest_properties_triggered() {

  get_active_tabs()->open_quest_properties_editor(quest);
}

/**
 * @brief Slot called when user triggers the "Package Quest" action.
 */
void MainWindow::on_action_package_quest_triggered() {

  PackageDialog package(quest, this);
  package.exec();
}

/**
 * @brief Slot called when the user triggers the "Exit" action.
 */
void MainWindow::on_action_exit_triggered() {

  // Go through close()/closeEvent() instead of duplicating its logic here,
  // so both quit paths (window close button and this "Exit" action) always
  // behave identically, notably regarding settings sync (see closeEvent()).
  close();
}

/**
 * @brief Slot called when the user triggers the "Cut" action.
 */
void MainWindow::on_action_cut_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->cut();
  }
}

/**
 * @brief Slot called when the user triggers the "Copy" action.
 */
void MainWindow::on_action_copy_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->copy();
  }
}

/**
 * @brief Slot called when the user triggers the "Paste" action.
 */
void MainWindow::on_action_paste_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->paste();
  }
}

/**
 * @brief Called when the user triggers the "Group" action.
 */
void MainWindow::on_action_group_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->group();
  }
}

/**
 * @brief Called when the user triggers the "Ungroup" action.
 */
void MainWindow::on_action_ungroup_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->ungroup();
  }
}

/**
 * @brief Slot called when the user triggers the "Select all" action.
 */
void MainWindow::on_action_select_all_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->select_all();
  }
}

/**
 * @brief Slot called when the user triggers the "Unselect all" action.
 */
void MainWindow::on_action_unselect_all_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->unselect_all();
  }
}

/**
 * @brief Slot called when the user triggers the "Select all similar tiles" action.
 */
void MainWindow::on_action_select_similar_tiles_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->select_similar_tiles();
  }
}

/**
 * @brief Slot called when the user triggers the "Find" action.
 */
void MainWindow::on_action_find_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->find();
  }
}

/**
 * @brief Slot called when the user triggers the "Run quest" action.
 */
void MainWindow::on_action_run_quest_triggered() {
  run_quest("");
}

/**
 * @brief Slot called when the user triggers the "Run current map" action.
 */
void MainWindow::on_action_run_map_triggered() {
  Editor* editor = get_current_editor();
  if (editor != nullptr) {
    editor->run_map();
  }
}

/**
 * @brief Runs the quest, possibly on a specific map.
 * @param map_id A map to run, or an empty string to run the quest normally.
 */
void MainWindow::run_quest(const QString& map_id) {

  if (!quest_runner.is_started()) {

    if (has_unsaved_files_any_pane()) {

      EditorSettings settings;
      const QString& save_files = settings.get_value_string(EditorSettings::save_files_before_running);

      QMessageBox::StandardButton answer = QMessageBox::Yes;
      if (save_files == "yes") {
        answer = QMessageBox::Yes;
      }
      else if (save_files == "no") {
        answer = QMessageBox::No;
      }
      else {
        answer = QMessageBox::warning(
              this,
              tr("Files are modified"),
              tr("Do you want to save modifications before running the quest?"),
              QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
              QMessageBox::Yes
              );
      }
      if (answer == QMessageBox::Cancel) {
        return;
      }

      if (answer == QMessageBox::Yes) {
        save_all_files_any_pane();
      }
    }

    quest_runner.start(quest.get_root_path(), map_id);

    // Automatically show the console when the quest starts.
    set_console_visible(true);
    ui.action_show_console->setChecked(true);
  }
  else {
    quest_runner.stop();
  }
  update_run_quest();
}

/**
 * @brief Slot called when the user triggers the "Play music"
 * or "Stop music" action.
 */
void MainWindow::on_action_stop_music_triggered() {

  Quest& quest = get_quest();
  if (Audio::is_playing_music(quest)) {
    // A music is playing: stop it.
    Audio::stop_music(quest);
  }
  else {
    // No music is playing: play the selected one if any.
    const QString& selected_path = ui.quest_tree_view->get_selected_path();
    ResourceType resource_type;
    QString element_id;
    if (!selected_path.isEmpty() &&
        get_quest().is_potential_resource_element(selected_path, resource_type, element_id) &&
        resource_type == ResourceType::MUSIC &&
        get_quest().exists(selected_path)) {
      Audio::play_music(quest, element_id);
    }
  }
}

/**
 * @brief Slot called when the user triggers the "Show grid" action.
 */
void MainWindow::on_action_show_grid_triggered() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  editor->get_view_settings().set_grid_visible(ui.action_show_grid->isChecked());
}

/**
 * @brief Slot called when the user triggers the "Show quest files" action.
 */
void MainWindow::on_action_show_quest_files_triggered() {

  // Show or hide the quest file tree
  const bool show_quest_files = ui.action_show_quest_files->isChecked();
  set_quest_files_visible(show_quest_files);
}

/**
 * @brief Slot called when the user triggers the "Show console" action.
 */
void MainWindow::on_action_show_console_triggered() {

  // Show or hide the console.
  const bool show_console = ui.action_show_console->isChecked();
  set_console_visible(show_console);
}

/**
 * @brief Returns whether the quest file tree is shown.
 * @return @c true if the quest file tree is visible.
 */
bool MainWindow::is_quest_files_visible() const {

  return ui.quest_tree_view->isVisible();
}

/**
 * @brief Shows or hide the quest file tree.
 * @param quest_files_visible @c true to show the file tree.
 */
void MainWindow::set_quest_files_visible(bool visible) {

  EditorSettings settings;
  const int tree_width = settings.get_value_int(EditorSettings::quest_tree_width);

  if (!visible) {
    ui.quest_tree_splitter->setSizes({ 0, width() });
  } else {
    ui.quest_tree_splitter->setSizes({ tree_width, width() - tree_width });
  }

  ui.quest_tree_view->setVisible(visible);
  settings.set_value(EditorSettings::quest_tree_visible, visible);
}

/**
 * @brief Returns whether the execution console is shown.
 * @return @c true if the execution console is visible.
 */
bool MainWindow::is_console_visible() const {

  return ui.console_widget->isVisible();
}

/**
 * @brief Shows or hide the execution console.
 * @param console_visible @c true to show the console.
 */
void MainWindow::set_console_visible(bool console_visible) {

  if (console_visible && !ui.console_widget->isVisible()) {
    // Showing the console: give it a reasonable height instead of
    // whatever the splitter was left with while it was hidden (which
    // can be way off, e.g. right after the window was just created, or
    // after the pane layout was rebuilt).
    EditorSettings settings;
    const int console_height = settings.get_value_int(EditorSettings::console_height);
    ui.console_splitter->setSizes({ height() - console_height, console_height });
  }

  ui.console_widget->setVisible(console_visible);
}

/**
 * @brief Adds a message to the console and shows it.
 * @param log_level Log level of the message.
 * @param message The message to log.
 */
void MainWindow::log_message_to_console(const QString& log_level, const QString& message) {

  set_console_visible(true);
  ui.console_widget->add_message(log_level, message);
}

/**
 * @brief Slot called when the user changes the grid size.
 */
void MainWindow::change_grid_size() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  editor->get_view_settings().set_grid_size(grid_size->get_size());
}

/**
 * @brief Slot called when the user triggers the "Show low layer" action.
 */
void MainWindow::on_action_show_layer_0_triggered() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  editor->get_view_settings().set_layer_visible(0, ui.action_show_layer_0->isChecked());
}

/**
 * @brief Slot called when the user triggers the "Show intermediate layer" action.
 */
void MainWindow::on_action_show_layer_1_triggered() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  editor->get_view_settings().set_layer_visible(1, ui.action_show_layer_1->isChecked());
}

/**
 * @brief Slot called when the user triggers the "Show high layer" action.
 */
void MainWindow::on_action_show_layer_2_triggered() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  editor->get_view_settings().set_layer_visible(2, ui.action_show_layer_2->isChecked());
}

/**
 * @brief Slot called when the user triggers the "Show traversable entities" action.
 */
void MainWindow::on_action_show_traversables_triggered() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  editor->get_view_settings().set_traversables_visible(ui.action_show_traversables->isChecked());
}

/**
 * @brief Slot called when the user triggers the "Show obstacle entities" action.
 */
void MainWindow::on_action_show_obstacles_triggered() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  editor->get_view_settings().set_obstacles_visible(ui.action_show_obstacles->isChecked());
}

/**
 * @brief Slot called when the user triggers the "Export to image" action.
 */
void MainWindow::on_action_export_to_image_triggered() {

  Editor* editor = get_current_editor();
  if (editor != nullptr && editor->is_export_to_image_supported()) {
    editor->export_to_image();
  }
}
/**
 * @brief Slot called when the user triggers the "Settings" action.
 */
void MainWindow::on_action_settings_triggered() {

  settings_dialog.exec();
}

/**
 * @brief Slot called when the user triggers the "Website" action.
 */
void MainWindow::on_action_website_triggered() {

  QDesktopServices::openUrl(QUrl("http://www.solarus-games.org/"));
}

/**
 * @brief Slot called when the user triggers the "Welcome" action.
 */
void MainWindow::on_action_welcome_triggered() {

  get_active_tabs()->open_welcome_editor_requested(get_quest());
}


/**
 * @brief Slot called when the user triggers the "Website" action.
 */
void MainWindow::on_action_about_triggered() {

  auto* dialog = new oclero::qlementine::AboutDialog(qApp->activeWindow());
  dialog->setIcon(QIcon(":/app_icon/solarus-editor-1024.png"));
  dialog->setWindowTitle(QApplication::translate("SolarusEditor::AboutDialog",
     "About %0").arg(QApplication::applicationDisplayName()));
  dialog->setWebsiteUrl(SOLARUSEDITOR_WEBSITE);
  dialog->setDescription(QApplication::translate("SolarusEditor::AboutDialog",
     "Integrated development environment for Solarus, a free and open-source ARPG 2D game engine."));
  dialog->setLicense("GPL-3.0 and CC-BY-SA-4.0");
  dialog->setCopyright(QString("%1 %2").arg(SOLARUSEDITOR_COPYRIGHT, tr("All rights reserved.")));

  EditorStyle::setAutoIconColor(dialog, EditorStyle::AutoIconColor::ForegroundColor);

  for (const auto& [tooltip, url, icon] : {
         std::make_tuple("X", "https://x.com/solarusgames", ":/images/icon_x.svg"),
         std::make_tuple("Mastodon", "https://mastodon.gamedev.place/@solarus", ":/images/icon_mastodon.svg"),
         std::make_tuple("YouTube", "https://www.youtube.com/c/ChristophoZS", ":/images/icon_youtube.svg"),
         std::make_tuple("GitLab", "https://gitlab.com/solarus-games", ":/images/icon_gitlab.svg"),
       }) {
    QIcon q_icon(icon);
    dialog->addSocialMediaLink(tooltip, url, q_icon);
  }
  dialog->show();
}

/**
 * @brief Helper that offers to go online for documentation.
 */
static void offer_online_docs(MainWindow *parent) {

  QMessageBox::StandardButton answer = QMessageBox::question(
      parent,
      MainWindow::tr("Local documentation not found"),
      MainWindow::tr(
          "The local copy of Solarus Documentation could not be found. "
          "Would you like to try going online to find the documentation?"),
      QMessageBox::Ok | QMessageBox::Cancel,
      QMessageBox::Ok
  );

  if (QMessageBox::Ok == answer) {
    QDesktopServices::openUrl(QUrl("https://docs.solarus-games.org"));
  }
}

/**
 * @brief Slot called when the user triggers the "Documentation" action.
 */
void MainWindow::on_action_doc_triggered() {

  const QString& assets_path = FileTools::get_assets_path();
  const QString& doc_path = assets_path + "/doc/index.html";
  if (!assets_path.isEmpty() && QFile::exists(doc_path)) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(doc_path));
  } else {
    offer_online_docs(this);
  }
}

/**
 * @brief Slot called when the current editor changes.
 * @param index Index of the new current editor, or -1 if no editor is active.
 */
void MainWindow::current_editor_changed(int index) {

  // Whether a background pane's own tab change should be ignored (it does
  // not affect the toolbar/menu, which always reflect the active pane) is
  // decided by the caller: see the per-pane connection in connect_pane(),
  // and set_active_tabs() for the direct calls that must always go through.
  Q_UNUSED(index);

  Editor* editor = get_current_editor();
  const bool has_editor = editor != nullptr;

  undo_group->setActiveStack(has_editor ? &editor->get_undo_stack() : nullptr);

  // Set up toolbar buttons for this editor.
  ui.action_cut->setEnabled(has_editor);
  ui.action_copy->setEnabled(has_editor);
  ui.action_paste->setEnabled(has_editor);
  ui.action_reopen_closed_tab->setEnabled(!get_active_tabs()->get_last_closed_file().isEmpty());
  ui.action_close->setEnabled(has_editor);
  ui.action_close_all->setEnabled(has_editor);
  ui.action_save->setEnabled(has_editor);
  ui.action_save_all->setEnabled(has_editor);

  const bool export_to_image_supported = has_editor && editor->is_export_to_image_supported();
  ui.action_export_to_image->setEnabled(export_to_image_supported);

  const bool save_supported = has_editor && editor->is_save_supported();
  ui.action_save->setEnabled(save_supported);

  update_tool_actions();

  const bool select_all_supported = has_editor && editor->is_select_all_supported();
  ui.action_select_all->setEnabled(select_all_supported);
  update_select_similar_tiles_action();

  update_run_quest();

  const bool find_supported = has_editor && editor->is_find_supported();
  ui.action_find->setEnabled(find_supported);

  const bool zoom_supported = has_editor && editor->is_zoom_supported();
  zoom_menu->setEnabled(zoom_supported);
  zoom_button->setEnabled(zoom_supported);

  const bool grid_supported = has_editor && editor->is_grid_supported();
  ui.action_show_grid->setEnabled(grid_supported);
  if (!grid_supported) {
    ui.action_show_grid->setChecked(false);
  }
  grid_size->setEnabled(ui.action_show_grid->isChecked());

  update_layer_range();

  const bool traversables_visibility_supported =
      has_editor && editor->is_traversables_visibility_supported();
  ui.action_show_traversables->setEnabled(traversables_visibility_supported);
  if (!traversables_visibility_supported) {
    ui.action_show_traversables->setChecked(false);
  }
  const bool obstacles_visibility_supported =
      has_editor && editor->is_obstacles_visibility_supported();
  ui.action_show_obstacles->setEnabled(obstacles_visibility_supported);
  if (!obstacles_visibility_supported) {
    ui.action_show_obstacles->setChecked(false);
  }

  bool entity_type_visibility_supported =
      has_editor && editor->is_entity_type_visibility_supported();
  show_entities_menu->setEnabled(entity_type_visibility_supported);
  show_entities_button->setEnabled(entity_type_visibility_supported);

  if (has_editor) {
    ViewSettings& view_settings = editor->get_view_settings();

    connect(&view_settings, &ViewSettings::zoom_changed,
            this, &MainWindow::update_zoom);
    update_zoom();

    connect(&view_settings, &ViewSettings::grid_visibility_changed,
            this, &MainWindow::update_grid_visibility);
    update_grid_visibility();
    connect(&view_settings, &ViewSettings::grid_size_changed,
            this, &MainWindow::update_grid_size);
    update_grid_size();

    connect(&view_settings, &ViewSettings::layer_range_changed,
            this, &MainWindow::update_layer_range);
    connect(&view_settings, &ViewSettings::layer_visibility_changed,
            this, &MainWindow::update_layer_visibility);
    connect(&view_settings, &ViewSettings::layer_locking_changed,
            this, &MainWindow::update_layer_locking);
    update_layers_visibility();
    update_layers_locking();

    connect(&view_settings, &ViewSettings::traversables_visibility_changed,
            this, &MainWindow::update_traversables_visibility);
    update_traversables_visibility();
    connect(&view_settings, &ViewSettings::obstacles_visibility_changed,
            this, &MainWindow::update_obstacles_visibility);
    update_obstacles_visibility();
    connect(&view_settings, &ViewSettings::entity_type_visibility_changed,
            this, &MainWindow::update_entity_type_visibility);
    update_entity_types_visibility();

    editor->set_common_actions(common_actions);

    ui.quest_tree_view->set_selected_path(editor->get_file_path());
  }
}

/**
 * @brief Slot called when the zoom of the current editor changes.
 */
void MainWindow::update_zoom() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  double zoom = editor->get_view_settings().get_zoom();

  if (zoom_actions.contains(zoom)) {
    zoom_actions[zoom]->setChecked(true);
  }

  zoom_in_action->setEnabled(zoom < 4);
  zoom_out_action->setEnabled(zoom > 0.25);
}

/**
 * @brief Slot called when the grid of the current editor was just shown or hidden.
 */
void MainWindow::update_grid_visibility() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  bool visible = editor->get_view_settings().is_grid_visible();

  ui.action_show_grid->setChecked(visible);
  grid_size->setEnabled(visible);
}

/**
 * @brief Slot called when the grid size of the current editor has just changed.
 */
void MainWindow::update_grid_size() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  grid_size->set_size(editor->get_view_settings().get_grid_size());
}

/**
 * @brief Updates the number of layer visibility buttons.
 *
 * This function is called when the range of layers of the current editor changes.
 */
void MainWindow::update_layer_range() {

  Editor* editor = get_current_editor();
  const bool has_editor = editor != nullptr;

  int min_layer = 0;
  int max_layer = -1;

  if (has_editor) {
    editor->get_layers_supported(min_layer, max_layer);
    ViewSettings& view_settings = editor->get_view_settings();
    view_settings.set_layer_range(min_layer, max_layer);
  }

  ui.action_show_layer_0->setVisible(max_layer >= 0);
  ui.action_show_layer_1->setVisible(max_layer >= 1);
  ui.action_show_layer_2->setVisible(max_layer >= 2);
  show_layers_action->setVisible(min_layer < 0 || max_layer >= 3);
  show_layers_menu->setEnabled(min_layer < 0 || max_layer >= 3);
  update_show_layers_menu();
  update_lock_layers_menu();
}

/**
 * @brief Slot called when a layer of the current editor was just locked or unlocked.
 * @param layer The layer whose locking state has just changed.
 */
void MainWindow::update_layer_locking(int layer) {

  const Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }
  const ViewSettings& view_settings = editor->get_view_settings();
  const bool locked = view_settings.is_layer_locked(layer);

  int min_layer = 0;
  int max_layer = 0;
  editor->get_layers_supported(min_layer, max_layer);

  // Update the show layer menu.
  const int index = layer - min_layer;
  QAction* action = lock_layers_menu->actions().value(index);
  if (action == nullptr) {
    qCritical() << "Missing lock layer action for layer " << layer << ": " << index;
    return;
  }
  action->setChecked(locked);
}

/**
 * @brief Slot called when the locking state of all layers should be updated to the GUI.
 */
void MainWindow::update_layers_locking() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  int min_layer = 0;
  int max_layer = 0;
  editor->get_layers_supported(min_layer, max_layer);

  const ViewSettings& view_settings = editor->get_view_settings();

  const QList<QAction*>& actions = lock_layers_menu->actions();
  for (int i = min_layer; i <= max_layer; ++i) {
    QAction* action = actions.value(i - min_layer);
    if (action != nullptr) {
      action->setChecked(view_settings.is_layer_locked(i));
    }
  }
}

/**
 * @brief Slot called when a layer of the current editor was just shown or hidden.
 * @param layer The layer whose visibility has just changed.
 */
void MainWindow::update_layer_visibility(int layer) {

  const Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }
  const ViewSettings& view_settings = editor->get_view_settings();
  const bool visible = view_settings.is_layer_visible(layer);

  int min_layer = 0;
  int max_layer = 0;
  editor->get_layers_supported(min_layer, max_layer);

  switch (layer) {

  case 0:
    ui.action_show_layer_0->setChecked(visible);
    break;

  case 1:
    ui.action_show_layer_1->setChecked(visible);
    break;

  case 2:
    ui.action_show_layer_2->setChecked(visible);
    break;

  default:
    break;
  }

  // Update the show layer menu.
  const int index = layer + 3 - min_layer;  // Skip "Show all", "Hide all" and the separator.
  QAction* action = show_layers_menu->actions().value(index);
  if (action == nullptr) {
    qCritical() << "Missing show layer action for layer " << layer << ": " << index;
    return;
  }
  action->setChecked(visible);
}

/**
 * @brief Slot called when the visibility of all layers should be updated to the GUI.
 */
void MainWindow::update_layers_visibility() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  int min_layer = 0;
  int max_layer = 0;
  editor->get_layers_supported(min_layer, max_layer);

  const ViewSettings& view_settings = editor->get_view_settings();
  ui.action_show_layer_0->setChecked(view_settings.is_layer_visible(0));
  ui.action_show_layer_1->setChecked(max_layer >= 1 && view_settings.is_layer_visible(1));
  ui.action_show_layer_2->setChecked(max_layer >= 2 && view_settings.is_layer_visible(2));

  const QList<QAction*>& actions = show_layers_menu->actions();
  for (int i = min_layer; i <= max_layer; ++i) {
    QAction* action = actions.value(i - min_layer);
    if (action != nullptr) {
      action->setChecked(view_settings.is_layer_visible(i));
    }
  }
}

/**
 * @brief Slot called when the traversables of the current editor were just
 * shown or hidden.
 */
void MainWindow::update_traversables_visibility() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  bool visible = editor->get_view_settings().are_traversables_visible();

  ui.action_show_traversables->setChecked(visible);
}

/**
 * @brief Slot called when the obstacles of the current editor were just
 * shown or hidden.
 */
void MainWindow::update_obstacles_visibility() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  bool visible = editor->get_view_settings().are_obstacles_visible();

  ui.action_show_obstacles->setChecked(visible);
}

/**
 * @brief Slot called when a entity type of the current editor was just shown or hidden.
 * @param entity_type The entity type whose visibility has just changed.
 */
void MainWindow::update_entity_type_visibility(EntityType entity_type) {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }
  ViewSettings& view_settings = editor->get_view_settings();
  bool visible = view_settings.is_entity_type_visible(entity_type);

  QString type_name = EntityTraits::get_lua_name(entity_type);
  const auto& it = show_entities_subactions.find(type_name);
  if (it == show_entities_subactions.end() || it.value() == nullptr) {
    // This type of entity is not present in the menu.
    // This might be a type that cannot be used in the editor but only by the engine.
    return;
  }

  QAction* action = it.value();
  action->setChecked(visible);
}

/**
 * @brief Slot called when the visibility of all entity types should be updated to the GUI.
 */
void MainWindow::update_entity_types_visibility() {

  Editor* editor = get_current_editor();
  if (editor == nullptr) {
    return;
  }

  ViewSettings& view_settings = editor->get_view_settings();
  for (QAction* action : std::as_const(show_entities_subactions)) {
    if (action == nullptr) {
      qCritical() << tr("Missing show entity type action");
      return;
    }
    if (action->data().isValid()) {  // Skip special actions.
      EntityType entity_type = static_cast<EntityType>(action->data().toInt());
      action->setChecked(view_settings.is_entity_type_visible(entity_type));
    }
  }
}

/**
 * @brief Updates the state of the grouping actions.
 */
void MainWindow::update_grouping_actions() {

  Editor* editor = get_current_editor();
  if (editor == nullptr || !editor->is_grouping_supported()) {
    ui.action_group->setVisible(false);
    ui.action_ungroup->setVisible(false);
    return;
  }

  ui.action_group->setVisible(true);
  ui.action_ungroup->setVisible(true);
  ui.action_group->setEnabled(editor->can_group());
  ui.action_ungroup->setEnabled(editor->can_ungroup());
}

/**
 * @brief Updates the state of the "Select all similar tiles" action.
 */
void MainWindow::update_select_similar_tiles_action() {

  Editor* editor = get_current_editor();
  ui.action_select_similar_tiles->setEnabled(editor != nullptr && editor->can_select_similar_tiles());
}

/**
 * @brief Updates the run quest and run map actions.
 */
void MainWindow::update_run_quest() {

  if (quest_runner.is_started()) {
    ui.action_run_quest->setIcon(QIcon(":/images/icon_stop.svg"));
    ui.action_run_quest->setToolTip(tr("Stop quest"));
    ui.action_run_map->setEnabled(false);
  } else {
    ui.action_run_quest->setIcon(QIcon(":/images/icon_start.svg"));
    ui.action_run_quest->setToolTip(tr("Run quest"));
    const Editor* editor = get_current_editor();
    ui.action_run_map->setEnabled(editor != nullptr && editor->is_run_map_supported());
  }
}

/**
 * @brief Slot called when the quest execution begins.
 */
void MainWindow::quest_running() {

  // Update the run quest action.
  update_run_quest();
}

/**
 * @brief Slot called when the quest execution is finished.
 */
void MainWindow::quest_finished() {

  // Update the run quest action.
  update_run_quest();
}

/**
 * @brief Slot called when a music is started or stopped.
 * @param music_id Id of the music currently playing
 * or an empty string.
 */
void MainWindow::current_music_changed(const QString& music_id) {

  Q_UNUSED(music_id);
  update_music_actions();
}

/**
 * @brief Sets ups the play/stop and pause/continue actions.
 *
 * This depends on the current music and on the selection in the quest tree.
 */
void MainWindow::update_music_actions() {

  const Quest& quest = get_quest();
  const QString& music_id = Audio::get_current_music_id(quest);
  if (!music_id.isEmpty()) {
    // A music is being played.
    ui.action_stop_music->setEnabled(true);
    ui.action_stop_music->setText(tr("Stop music"));
    ui.action_stop_music->setIcon(QIcon(":/images/icon_stop_music.svg"));

    ui.action_pause_music->setEnabled(true);
    ui.action_pause_music->setText(tr("Pause music"));
    ui.action_pause_music->setIcon(QIcon(":/images/icon_pause_music.svg"));
  }
  else {
    ui.action_stop_music->setText(tr("Play selected music"));
    ui.action_stop_music->setIcon(QIcon(":/images/icon_start_music.svg"));
    ui.action_pause_music->setEnabled(false);
    ui.action_pause_music->setText(tr("Pause music"));
    const QString& selected_path = ui.quest_tree_view->get_selected_path();
    ResourceType resource_type;
    QString element_id;
    if (!selected_path.isEmpty() &&
        quest.is_potential_resource_element(selected_path, resource_type, element_id) &&
        resource_type == ResourceType::MUSIC &&
        quest.exists(selected_path)) {
      // A music is selected: allow to play it.
      ui.action_stop_music->setEnabled(true);
    }
    else {
      // No music is selected.
      ui.action_stop_music->setEnabled(false);
    }
  }
}

/**
 * @brief Reloads settings.
 */
void MainWindow::reload_settings() {

  for (EditorTabs* tabs : get_all_panes()) {
    tabs->reload_settings();
  }
  ui.console_widget->reload_settings();
}

/**
 * @brief Slot called when the user asks to restart the editor
 * (e.g. after changing the language).
 */
void MainWindow::restart_application() {

  // Go through close()/closeEvent(), so the usual "save unsaved changes?"
  // prompt applies, and the restart is aborted if the user cancels it.
  if (close()) {
    request_application_restart();
  }
}

/**
 * @brief Updates the title of the window from the current quest.
 */
void MainWindow::update_title() {

  setWindowTitle(quest.get_name());
}

/**
 * @brief Opens a file of a quest if it exists.
 * @param quest A quest.
 * @param path The file to open.
 */
void MainWindow::open_file(Quest& quest, const QString& path) {

  get_active_tabs()->open_file_requested(quest, path);
}

/**
 * @brief Opens the welcome page.
 */
void MainWindow::open_welcome() {
  get_active_tabs()->open_welcome_editor_requested(quest);
}

/**
 * @brief Receives a key press event.
 * @param event The event to handle.
 */
void MainWindow::keyPressEvent(QKeyEvent* event) {
  if (event->key() == Qt::Key_Shift) {
    update_tool_actions();
  }
}

/**
 * @brief Receives a key release event.
 * @param event The event to handle.
 */
void MainWindow::keyReleaseEvent(QKeyEvent* event) {
  if (event->key() == Qt::Key_Shift) {
    update_tool_actions();
  }
}

/**
 * @brief Receives a window close event.
 * @param event The event to handle.
 */
void MainWindow::closeEvent(QCloseEvent* event) {

  if (confirm_before_closing()) {
    save_split_layout();
    for (EditorTabs* tabs : get_all_panes()) {
      tabs->close_without_confirmation();
    }

    // Force settings written during this session (e.g. by editors, like
    // the shader preview source) to actually reach permanent storage
    // before the process exits. On Linux/Unix, QSettings only flushes to
    // disk periodically otherwise, so recent changes could be lost.
    EditorSettings().sync();

    event->accept();
  }
  else {
    event->ignore();
  }
}

/**
 * @brief
 * @param target
 * @param evt
 * @return
 */
bool MainWindow::eventFilter(QObject* target, QEvent* evt) {

  if (evt->type() == QEvent::MouseButtonPress) {
    // Make the pane the user just clicked into the active one, even if
    // the click lands on a non-focusable part of it (see the comment
    // where this filter is installed).
    QWidget* widget = qobject_cast<QWidget*>(target);
    if (widget != nullptr) {
      for (EditorTabs* tabs : get_all_panes()) {
        if (tabs == widget || tabs->isAncestorOf(widget)) {
          set_active_tabs(tabs);
          break;
        }
      }
    }
  }

  if (target == ui.tool_bar) {
    const QEvent::Type event_type = evt->type();

    // Prevent right-click.
    if (event_type == QEvent::Type::ContextMenu) {
      return true;
    }
  }

  return QMainWindow::eventFilter(target, evt);
}

/**
 * @brief Function called when the user wants to exit the program.
 *
 * The user can save files if necessary.
 *
 * @return @c false to cancel the closing operation.
 */
bool MainWindow::confirm_before_closing() {

  for (EditorTabs* tabs : get_all_panes()) {
    if (!tabs->confirm_before_closing()) {
      return false;
    }
  }
  return true;
}

/**
 * @brief Slot called when the selection changes in the quest tree view.
 * @param path The new selected path or an empty string.
 */
void MainWindow::selected_path_changed(const QString& path) {

  Q_UNUSED(path);
  update_music_actions();
}

/**
 * @brief Slot called when the user wants to rename a file.
 *
 * The new file name will be prompted to the user.
 * It may or may not be a resource element file.
 *
 * @param quest The quest that holds this file.
 * @param path Path of the file to rename.
 */
void MainWindow::rename_file_requested(Quest& quest, const QString& path) {

  if (path.isEmpty()) {
    return;
  }

  if (path == quest.get_data_path()) {
    // We don't want to rename the data directory.
    return;
  }

  EditorTabs* found_tabs = nullptr;
  int editor_index = -1;
  for (EditorTabs* tabs : get_all_panes()) {
    editor_index = tabs->find_editor(path);
    if (editor_index != -1) {
      found_tabs = tabs;
      break;
    }
  }
  if (editor_index != -1) {
    // Don't rename a file that has unsaved changes.
    const Editor* editor = found_tabs->get_editor(editor_index);
    if (editor != nullptr && editor->has_unsaved_changes()) {
      QMessageBox::warning(this,
                           tr("File modified"),
                           tr("This file is open and has unsaved changes.\nPlease save it or close it before renaming."));
      found_tabs->show_editor(path);
      return;
    }
  }

  ResourceType resource_type;
  if (quest.is_resource_path(path, resource_type)) {
    // Don't rename built-in resource directories.
    return;
  }

  try {
    QString element_id;
    if (quest.is_resource_element(path, resource_type, element_id)) {
      // Change the filename (and therefore the id) of a resource element.

      ChangeResourceIdDialog dialog(quest, resource_type, element_id);
      int result = dialog.exec();
      if (result != QDialog::Accepted) {
        return;
      }
      const QString& new_element_id = dialog.get_element_id();
      if (new_element_id == element_id) {
        return;
      }
      if (!dialog.get_update_references()) {
        // Regular renaming.
        quest.rename_resource_element(resource_type, element_id, new_element_id);
      }
      else {
        // Refactoring.
        if (resource_type == ResourceType::MAP) {
          // Update teletransporters leading to this map.
          refactor_map_id(element_id, new_element_id);
        }
        else if (resource_type == ResourceType::TILESET) {
          // Update maps using this tileset.
          refactor_tileset_id(element_id, new_element_id);
        }
        else if (resource_type == ResourceType::MUSIC) {
          // Update maps using this music.
          refactor_music_id(element_id, new_element_id);
        }
        else if (resource_type == ResourceType::ENEMY) {
          // Update maps using this enemy model.
          refactor_enemy_id(element_id, new_element_id);
        }
        else if (resource_type == ResourceType::ENTITY) {
          // Update maps using this custom entity model.
          refactor_custom_entity_id(element_id, new_element_id);
        }
      }
    }
    else {
      // Rename a regular file or directory.
      bool ok = false;
      QFileInfo info(path);
      QString file_name = info.fileName();

      if (quest.is_image(path) && path.startsWith(quest.get_resource_path(ResourceType::SPRITE))) {
        // Rename a PNG file in the sprites directory.
        QString path_from_sprites = quest.get_path_relative_to_sprites_path(path);
        InputDialogWithCheckBox dialog(
              tr("Rename file"),
              tr("New name for file '%1':").arg(file_name),
              tr("Update existing sprites using this image"),
              path_from_sprites,
              this
        );
        int result = dialog.exec();
        if (result != QDialog::Accepted) {
          return;
        }
        const QString& new_path_from_sprites = dialog.get_value();
        if (new_path_from_sprites == path_from_sprites) {
          return;
        }
        Quest::check_valid_file_name(new_path_from_sprites);
        QString new_path = quest.get_sprite_image_path(new_path_from_sprites);
        if (!dialog.is_checked()) {
          // Regular renaming.
          quest.rename_file(path, new_path);
        } else {
          // Refactoring.
          refactor_image_file(path, new_path);
        }
      } else {
        QString new_file_name = QInputDialog::getText(
              this,
              tr("Rename file"),
              tr("New name for file '%1':").arg(file_name),
              QLineEdit::Normal,
              file_name,
              &ok);

        if (ok && new_file_name != file_name) {

          Quest::check_valid_file_name(file_name);
          QString new_path = QFileInfo(path).path() + '/' + new_file_name;
          if (!info.isDir()) {
            quest.rename_file(path, new_path);
          } else {
            quest.rename_dir(path, new_path);
          }
        }
      }
    }
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }

}

/**
 * @brief Slot called when the user wants to perform some refactoring.
 *
 * Makes sure that all files are saved first, performs the refactoring
 * and closes the files that were modified during the operation.
 *
 * @param refactoring The refactoring action to perform.
 */
void MainWindow::refactoring_requested(const Refactoring& refactoring) {

  try {

    // Make sure that all open files are saved before doing the refactoring.
    const QSet<QString> files_unsaved_allowed = refactoring.get_files_unsaved_allowed();
    bool has_unsaved_files = false;
    for (EditorTabs* tabs : get_all_panes()) {
      if (tabs->has_unsaved_files_other_than(files_unsaved_allowed)) {
        has_unsaved_files = true;
        break;
      }
    }
    if (has_unsaved_files) {

      QMessageBox::StandardButton answer = QMessageBox::question(
            nullptr,
            tr("Unsaved changes"),
            tr("All files must be saved before this operation.\nDo you want to save them now?"),
            QMessageBox::SaveAll | QMessageBox::Cancel,
            QMessageBox::SaveAll
      );

      switch (answer) {

      case QMessageBox::SaveAll:
        if (!save_all_files_any_pane()) {
          return;
        }
        break;

      case QMessageBox::Cancel:
      case QMessageBox::Escape:
        // Cancel the refactoring.
        return;

      default:
        return;
      }
    }

    // Do the work.
    QStringList modified_paths = refactoring.execute();

    // See if some of the impacted files was open, in any pane.
    for (const QString& path : std::as_const(modified_paths)) {

      QList<EditorTabs*> panes_with_file;
      for (EditorTabs* tabs : get_all_panes()) {
        if (tabs->find_editor(path) != -1) {
          panes_with_file << tabs;
        }
      }

      if (panes_with_file.size() == 1) {
        // Common case: reload in place, preserving the tab's position.
        EditorTabs* tabs = panes_with_file.first();
        tabs->reload_file_requested(tabs->find_editor(path));
      }
      else if (panes_with_file.size() > 1) {
        // The file is open in several panes at once (a shared document,
        // see MapDocument): close every view first so the document is
        // fully released and genuinely reloaded from disk, instead of
        // one pane reusing the other pane's still-in-memory version.
        for (EditorTabs* tabs : panes_with_file) {
          tabs->close_file_requested(tabs->find_editor(path));
        }
        for (EditorTabs* tabs : panes_with_file) {
          tabs->open_file_requested(quest, path);
        }
      }
    }
  }
  catch (const EditorException& ex) {
    ex.show_dialog();
  }
}

/**
 * @brief Changes the id of a map and updates teletransporters leading to it.
 * @param map_id_before Current map id.
 * @param map_id_after New map id.
 */
void MainWindow::refactor_map_id(const QString& map_id_before, const QString& map_id_after) {

  Refactoring refactoring([=]() {

    // Change the id.
    quest.rename_resource_element(ResourceType::MAP, map_id_before, map_id_after);

    // Update teletransporters in all maps.
    QStringList modified_paths;
    const QStringList& map_ids = quest.get_database().get_elements(ResourceType::MAP);
    for (const QString& map_id : map_ids) {
      if (update_destination_map_in_map(map_id, map_id_before, map_id_after)) {
        modified_paths << quest.get_map_data_file_path(map_id);
      }
    }
    return modified_paths;
  });

  refactoring_requested(refactoring);
}

/**
 * @brief Updates existing teletransporters in a map when a map id was changed.
 * @param map_id Id of the map to update.
 * @param map_id_before Id of the map that has changed.
 * @param map_id_after New id of the changed map.
 * @return @c true if there was a change.
 * @throws EditorException In case of error.
 */
bool MainWindow::update_destination_map_in_map(
    const QString& map_id,
    const QString& map_id_before,
    const QString& map_id_after
) {
  // We don't load the entire map with all its entities for performance.
  // Instead, we just find and replace the appropriate text in the map
  // data file.

  QString path = get_quest().get_map_data_file_path(map_id);
  if (!QFile(path).exists()) {
    return false;
  }

  QString pattern = QString("\n  destination_map = \"?%1\"?,\n").arg(
        QRegularExpression::escape(map_id_before));

  QString replacement = QString("\n  destination_map = \"%1\",\n").arg(map_id_after);

  return FileTools::replace_in_file(path, QRegularExpression(pattern), replacement);
}

/**
 * @brief Changes the id of a tileset and updates maps using it.
 * @param tileset_id_before Current tileset id.
 * @param tileset_id_after New tileset id.
 */
void MainWindow::refactor_tileset_id(const QString& tileset_id_before, const QString& tileset_id_after) {

  Refactoring refactoring([=]() {

    // Change the id.
    quest.rename_resource_element(ResourceType::TILESET, tileset_id_before, tileset_id_after);

    // Update all maps.
    QStringList modified_paths;
    const QStringList& map_ids = quest.get_database().get_elements(ResourceType::MAP);
    for (const QString& map_id : map_ids) {
      if (update_tileset_in_map(map_id, tileset_id_before, tileset_id_after)) {
        modified_paths << quest.get_map_data_file_path(map_id);
      }
    }
    return modified_paths;
  });

  refactoring_requested(refactoring);
}

/**
 * @brief Updates the tileset id in a map file.
 * @param map_id Id of the map to update.
 * @param tileset_id_before Id of the tileset that has changed.
 * @param tileset_id_after New id of the changed tileset.
 * @return @c true if there was a change.
 * @throws EditorException In case of error.
 */
bool MainWindow::update_tileset_in_map(
    const QString& map_id,
    const QString& tileset_id_before,
    const QString& tileset_id_after
) {
  // We don't load the entire map with all its entities for performance.
  // Instead, we just find and replace the appropriate text in the map
  // data file.

  QString path = get_quest().get_map_data_file_path(map_id);
  if (!QFile(path).exists()) {
    return false;
  }

  QString pattern = QString("\n  tileset = \"?%1\"?,\n").arg(
        QRegularExpression::escape(tileset_id_before));
  QString replacement = QString("\n  tileset = \"%1\",\n").arg(tileset_id_after);
  const bool replace_all = false;  // Don't replace it in tile entities.
  return FileTools::replace_in_file(path, QRegularExpression(pattern), replacement, replace_all);
}

/**
 * @brief Changes the id of a music and updates maps using it.
 * @param music_id_before Current music id.
 * @param music_id_after New music id.
 */
void MainWindow::refactor_music_id(const QString& music_id_before, const QString& music_id_after) {

  Refactoring refactoring([=]() {

    // Change the id.
    quest.rename_resource_element(ResourceType::MUSIC, music_id_before, music_id_after);

    // Update all maps.
    QStringList modified_paths;
    const QStringList& map_ids = quest.get_database().get_elements(ResourceType::MAP);
    for (const QString& map_id : map_ids) {
      if (update_music_in_map(map_id, music_id_before, music_id_after)) {
        modified_paths << quest.get_map_data_file_path(map_id);
      }
    }
    return modified_paths;
  });

  refactoring_requested(refactoring);
}

/**
 * @brief Updates the music id in a map file.
 * @param map_id Id of the map to update.
 * @param music_id_before Id of the music that has changed.
 * @param music_id_after New id of the changed music.
 * @return @c true if there was a change.
 * @throws EditorException In case of error.
 */
bool MainWindow::update_music_in_map(
    const QString& map_id,
    const QString& music_id_before,
    const QString& music_id_after
) {
  // We don't load the entire map with all its entities for performance.
  // Instead, we just find and replace the appropriate text in the map
  // data file.

  QString path = get_quest().get_map_data_file_path(map_id);
  if (!QFile(path).exists()) {
    return false;
  }

  QString pattern = QString("\n  music = \"?%1\"?,\n").arg(
        QRegularExpression::escape(music_id_before));

  QString replacement = QString("\n  music = \"%1\",\n").arg(music_id_after);

  return FileTools::replace_in_file(path, QRegularExpression(pattern), replacement);
}

/**
 * @brief Changes the id of an enemy breed and updates enemies having it.
 * @param enemy_id_before Current enemy breed.
 * @param enemy_id_after New enemy breed.
 */
void MainWindow::refactor_enemy_id(const QString& enemy_id_before, const QString& enemy_id_after) {

  Refactoring refactoring([=]() {

    // Change the id.
    quest.rename_resource_element(ResourceType::ENEMY, enemy_id_before, enemy_id_after);

    // Update enemies in all maps.
    QStringList modified_paths;
    const QStringList& map_ids = quest.get_database().get_elements(ResourceType::MAP);
    for (const QString& map_id : map_ids) {
      if (update_enemy_breed_in_map(map_id, enemy_id_before, enemy_id_after)) {
        modified_paths << quest.get_map_data_file_path(map_id);
      }
    }
    return modified_paths;
  });

  refactoring_requested(refactoring);
}

/**
 * @brief Updates existing enemies in a map when an enemy breed id was changed.
 * @param map_id Id of the map to update.
 * @param enemy_id_before Id of the enemy breed that has changed.
 * @param enemy_id_after New id of the enemy breed.
 * @return @c true if there was a change.
 * @throws EditorException In case of error.
 */
bool MainWindow::update_enemy_breed_in_map(
    const QString& map_id,
    const QString& enemy_id_before,
    const QString& enemy_id_after
) {
  // We don't load the entire map with all its entities for performance.
  // Instead, we just find and replace the appropriate text in the map
  // data file.

  QString path = get_quest().get_map_data_file_path(map_id);
  if (!QFile(path).exists()) {
    return false;
  }

  QString pattern = QString("\n  breed = \"?%1\"?,\n").arg(
        QRegularExpression::escape(enemy_id_before));

  QString replacement = QString("\n  breed = \"%1\",\n").arg(enemy_id_after);

  return FileTools::replace_in_file(path, QRegularExpression(pattern), replacement);
}

/**
 * @brief Changes the id of an custom entity model and updates enemies having it.
 * @param entity_id_before Current custom entity model.
 * @param entity_id_after New custom entity model.
 */
void MainWindow::refactor_custom_entity_id(const QString& entity_id_before, const QString& entity_id_after) {

  Refactoring refactoring([=]() {

    // Change the id.
    quest.rename_resource_element(ResourceType::ENTITY, entity_id_before, entity_id_after);

    // Update enemies in all maps.
    QStringList modified_paths;
    const QStringList& map_ids = quest.get_database().get_elements(ResourceType::MAP);
    for (const QString& map_id : map_ids) {
      if (update_custom_entity_model_in_map(map_id, entity_id_before, entity_id_after)) {
        modified_paths << quest.get_map_data_file_path(map_id);
      }
    }
    return modified_paths;
  });

  refactoring_requested(refactoring);
}

/**
 * @brief Updates existing enemies in a map when an custom entity model id was changed.
 * @param map_id Id of the map to update.
 * @param entity_id_before Id of the custom entity model that has changed.
 * @param entity_id_after New id of the custom entity model.
 * @return @c true if there was a change.
 * @throws EditorException In case of error.
 */
bool MainWindow::update_custom_entity_model_in_map(
    const QString& map_id,
    const QString& entity_id_before,
    const QString& entity_id_after
) {
  // We don't load the entire map with all its entities for performance.
  // Instead, we just find and replace the appropriate text in the map
  // data file.

  QString path = get_quest().get_map_data_file_path(map_id);
  if (!QFile(path).exists()) {
    return false;
  }

  QString pattern = QString("\n  model = \"?%1\"?,\n").arg(
        QRegularExpression::escape(entity_id_before));

  QString replacement = QString("\n  model = \"%1\",\n").arg(entity_id_after);

  return FileTools::replace_in_file(path, QRegularExpression(pattern), replacement);
}

/**
 * @brief Renames a PNG file and updates sprites referencing it.
 * @param image_path_before Path of the PNG file to rename.
 * @param image_path_after New path to set.
 */
void MainWindow::refactor_image_file(
    const QString& image_path_before,
    const QString& image_path_after) {

  if (image_path_after == image_path_before) {
    return;
  }

  Refactoring refactoring([this, image_path_before, image_path_after]() {

    QString relative_image_path_before = quest.get_path_relative_to_sprites_path(image_path_before);
    QString relative_image_path_after = quest.get_path_relative_to_sprites_path(image_path_after);

    if (relative_image_path_before.isEmpty() ||
        relative_image_path_after.isEmpty()) {
      return QStringList();
    }

    // Do the renaming.
    quest.rename_file(image_path_before, image_path_after);

    // Update source images in all sprites.
    QStringList modified_paths;
    const QStringList& sprite_ids = quest.get_database().get_elements(ResourceType::SPRITE);
    for (const QString& sprite_id : sprite_ids) {
      if (update_image_in_sprite(sprite_id, relative_image_path_before, relative_image_path_after)) {
        modified_paths << quest.get_sprite_path(sprite_id);
      }
    }
    return modified_paths;
  });

  refactoring_requested(refactoring);
}

/**
 * @brief Updates existing sprites after a PNG file was moved.
 * @param sprite_id Id of the sprite to update.
 * @param image_before Path of the PNG file that was renamed, relative to the sprites directory.
 * @param image_after New path after renaming, relative to the sprites directory.
 * @return @c true if there was a change.
 * @throws EditorException In case of error.
 */
bool MainWindow::update_image_in_sprite(
    const QString& sprite_id,
    const QString& image_before,
    const QString& image_after
) {
  QString path = get_quest().get_sprite_path(sprite_id);
  if (!QFile(path).exists()) {
    return false;
  }

  QString pattern = QString("\n  src_image = \"%1\",\n").arg(
        QRegularExpression::escape(image_before));

  QString replacement = QString("\n  src_image = \"%1\",\n").arg(image_after);

  return FileTools::replace_in_file(path, QRegularExpression(pattern), replacement);
}

/**
 * @brief Saves the quest tree width in settings
 * @param pos the position of the splitter
 * @param index of the element in the splitter
 */
void MainWindow::quest_tree_resized(int pos, int index) {
  if (index == 1) {
    EditorSettings settings;
    settings.set_value(EditorSettings::quest_tree_width, pos);
  }
}

/**
 * @brief Saves the console height in settings.
 * @param pos the position of the splitter
 * @param index of the element in the splitter
 */
void MainWindow::console_resized(int pos, int index) {
  if (index == 1 && ui.console_widget->isVisible()) {
    EditorSettings settings;
    settings.set_value(EditorSettings::console_height, ui.console_splitter->height() - pos);
  }
}

}
