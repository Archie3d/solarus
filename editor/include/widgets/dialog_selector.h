/*
 * Copyright (C) 2006-2026 Christopho, Solarus - http://www.solarus-games.org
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
#ifndef SOLARUSEDITOR_DIALOG_SELECTOR_H
#define SOLARUSEDITOR_DIALOG_SELECTOR_H

#include <QComboBox>
#include <QElapsedTimer>
#include <QMap>
#include <QPersistentModelIndex>

class QEvent;
class QStandardItem;
class QStandardItemModel;
class QTreeView;

namespace SolarusEditor {

class Quest;

/**
 * @brief A combo box that allows to choose a dialog id.
 *
 * Dialog ids are presented in a tree view: each dot of an id creates a level
 * of the hierarchy (for example "npc.old_man.hello" is shown as "hello"
 * inside "old_man", itself inside "npc").
 * A dialog id can be both a selectable dialog and the prefix of other
 * dialogs.
 *
 * In the popup, a click on a dialog selects it and closes the popup, even if
 * it is also the prefix of other dialogs: only the branch arrow expands or
 * collapses an item. An item that is only a prefix of dialogs, and not a
 * dialog itself, is expanded or collapsed by a click anywhere on it.
 *
 * Unlike resource elements, dialogs belong to a language and are not listed
 * in the quest database, so this widget is not a ResourceSelector.
 */
class DialogSelector : public QComboBox {
  Q_OBJECT

public:

  explicit DialogSelector(QWidget* parent = nullptr);

  static QStringList load_dialog_ids(const Quest& quest);

  void set_dialog_ids(const QStringList& dialog_ids);

  QString get_selected_id() const;
  void set_selected_id(const QString& dialog_id);
  void add_missing_value(const QString& dialog_id, const QString& text);

  void showPopup() override;
  void hidePopup() override;

protected:

  void paintEvent(QPaintEvent* event) override;
  bool eventFilter(QObject* watched, QEvent* event) override;

private:

  bool handle_popup_mouse_event(QEvent* event);
  void choose_from_popup(const QModelIndex& index);

  struct Node;

  void populate(const QStringList& dialog_ids);
  void add_children(QStandardItem& parent, const Node& node);

  QTreeView* tree_view;                    /**< The tree view shown in the combo box. */
  QStandardItemModel* model;               /**< The underlying model. */
  QMap<QString, QStandardItem*> items;     /**< Items by dialog id. */
  QPersistentModelIndex pressed_index;     /**< Item where the mouse was pressed in the popup. */
  bool pressed_index_was_expanded = false; /**< Whether pressed_index was expanded before the press. */
  QElapsedTimer popup_timer;               /**< Time since the popup was shown. */

};

}

#endif
