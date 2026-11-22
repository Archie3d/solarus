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
#include "widgets/dialog_selector.h"
#include "natural_comparator.h"
#include "quest.h"
#include "quest_database.h"
#include <solarus/core/DialogResources.h>
#include <QApplication>
#include <QHeaderView>
#include <QMouseEvent>
#include <QPointer>
#include <QSet>
#include <QStandardItemModel>
#include <QStyleOptionComboBox>
#include <QStylePainter>
#include <QTreeView>
#include <algorithm>

namespace SolarusEditor {

namespace {

/**
 * Item role holding the id of the dialog, empty for items that only exist as
 * the prefix of other dialogs.
 */
constexpr int DIALOG_ID_ROLE = Qt::UserRole;

/**
 * Item role holding the full id to show in the closed combo box, since the
 * text of an item is only its last part.
 */
constexpr int FULL_ID_ROLE = Qt::UserRole + 1;

}

/**
 * @brief A node of the hierarchy of dialog ids.
 */
struct DialogSelector::Node {

  bool is_dialog = false;               /**< Whether the id of this node is an actual dialog. */
  QString id;                           /**< Full id of this node. */
  QMap<QString, Node> children;         /**< Children by name. */
};

/**
 * @brief Creates a dialog selector.
 * @param parent The parent object or nullptr.
 */
DialogSelector::DialogSelector(QWidget* parent) :
  QComboBox(parent),
  tree_view(new QTreeView(this)),
  model(new QStandardItemModel(this)),
  items() {

  setMaxVisibleItems(100);
  setModel(model);

  tree_view->setModel(model);
  tree_view->setEditTriggers(QTreeView::NoEditTriggers);
  tree_view->setAlternatingRowColors(true);
  tree_view->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
  tree_view->setHeaderHidden(true);
  tree_view->setUniformRowHeights(true);

  QPointer<QAbstractItemDelegate> delegate = this->itemDelegate();
  setView(tree_view);
  if (delegate != nullptr) {
    setItemDelegate(delegate);  // Keep any delegate created by Qlementine.
  }

  // Installed after the popup container installed its own filter, so that
  // this one gets the mouse events first.
  tree_view->viewport()->installEventFilter(this);

  // Nothing selected until told otherwise.
  setPlaceholderText(tr("(select a dialog)"));
  setCurrentIndex(-1);
}

/**
 * @brief Returns the ids of all dialogs of the quest.
 *
 * Dialogs are specific to a language, so this returns the union of the
 * dialogs of all languages of the quest. Dialog files that cannot be read
 * are ignored.
 *
 * @param quest The quest.
 * @return The dialog ids, without duplicates, in no particular order.
 */
QStringList DialogSelector::load_dialog_ids(const Quest& quest) {

  QSet<QString> ids;
  const QStringList languages = quest.get_database().get_elements(ResourceType::LANGUAGE);
  for (const QString& language_id : languages) {
    Solarus::DialogResources resources;
    const QString path = quest.get_dialogs_path(language_id);
    if (!resources.import_from_file(path.toLocal8Bit().toStdString())) {
      continue;
    }
    for (const auto& dialog : resources.get_dialogs()) {
      ids.insert(QString::fromStdString(dialog.first));
    }
  }

  return QStringList(ids.begin(), ids.end());
}

/**
 * @brief Sets the dialogs to choose from.
 *
 * The current selection is cleared.
 *
 * @param dialog_ids Ids of the dialogs.
 */
void DialogSelector::set_dialog_ids(const QStringList& dialog_ids) {

  populate(dialog_ids);
  setCurrentIndex(-1);
}

/**
 * @brief Returns the id of the selected dialog.
 * @return The selected id, or an empty string if nothing is selected.
 */
QString DialogSelector::get_selected_id() const {

  return currentData(DIALOG_ID_ROLE).toString();
}

/**
 * @brief Selects the specified dialog.
 *
 * Nothing is selected if there is no such dialog in the list.
 * An empty id clears the selection.
 *
 * @param dialog_id Id of the dialog to select.
 */
void DialogSelector::set_selected_id(const QString& dialog_id) {

  if (dialog_id.isEmpty()) {
    setCurrentIndex(-1);
    return;
  }

  const auto it = items.constFind(dialog_id);
  if (it == items.constEnd()) {
    return;
  }

  const QModelIndex index = it.value()->index();

  // To make the label of the combobox show the correct value,
  // we need to call setCurrentIndex(),
  // but this function only works with top-level elements of the hierarchy.
  // A workaround is to temporarily change the root of the tree.
  setRootModelIndex(index.parent());
  setCurrentIndex(index.row());  // Relative to the new root.
  setRootModelIndex(QModelIndex());

  // Make the selection visible when the popup opens.
  for (QModelIndex ancestor = index.parent(); ancestor.isValid(); ancestor = ancestor.parent()) {
    tree_view->expand(ancestor);
  }
}

/**
 * @brief Adds a top-level item for a dialog id that is not in the list.
 *
 * This can be used to keep showing a value whose dialog was renamed or
 * deleted instead of silently selecting something else.
 *
 * @param dialog_id The dialog id the item stands for.
 * @param text Text to show for this item.
 */
void DialogSelector::add_missing_value(const QString& dialog_id, const QString& text) {

  QStandardItem* item = new QStandardItem(text);
  item->setData(dialog_id, DIALOG_ID_ROLE);
  items.insert(dialog_id, item);
  model->insertRow(0, item);
}

/**
 * @brief Shows the popup.
 */
void DialogSelector::showPopup() {

  pressed_index = QModelIndex();
  popup_timer.start();
  QComboBox::showPopup();
}

/**
 * @brief Hides the popup.
 */
void DialogSelector::hidePopup() {

  pressed_index = QModelIndex();
  QComboBox::hidePopup();
}

/**
 * @brief Filters the mouse events of the popup.
 *
 * The default combo box popup does not fit a tree whose items can be
 * expanded: when the mouse is released, it selects its current item, which
 * is not necessarily the item under the cursor (for example the item of the
 * current value, which is shown right over the combo box), and closes the
 * popup. This is wrong for items that have children, since a click on them
 * should only expand or collapse them.
 *
 * @param watched The object that receives the event.
 * @param event The event.
 * @return @c true to stop the event from being processed further.
 */
bool DialogSelector::eventFilter(QObject* watched, QEvent* event) {

  if (watched == tree_view->viewport() && handle_popup_mouse_event(event)) {
    return true;
  }
  return QComboBox::eventFilter(watched, event);
}

/**
 * @brief Handles a mouse event of the popup.
 * @param event The event.
 * @return @c true if the event was handled and must not be processed further.
 */
bool DialogSelector::handle_popup_mouse_event(QEvent* event) {

  const QEvent::Type type = event->type();
  if (type != QEvent::MouseButtonPress &&
      type != QEvent::MouseButtonRelease &&
      type != QEvent::MouseButtonDblClick) {
    return false;
  }

  const QMouseEvent* mouse_event = static_cast<const QMouseEvent*>(event);
  if (mouse_event->button() != Qt::LeftButton) {
    return false;
  }

  const QModelIndex index = tree_view->indexAt(mouse_event->position().toPoint());

  if (type == QEvent::MouseButtonPress) {
    // Let the view handle it (it expands or collapses with the branch arrows),
    // but remember what was pressed to find out what the release must do.
    pressed_index = index;
    pressed_index_was_expanded = index.isValid() && tree_view->isExpanded(index);
    return false;
  }

  const bool has_children = index.isValid() && model->hasChildren(index);
  const bool is_dialog = index.isValid() && !index.data(DIALOG_ID_ROLE).toString().isEmpty();

  if (type == QEvent::MouseButtonDblClick) {
    pressed_index = QModelIndex();
    if (!is_dialog) {
      return false;  // Default behavior (expand or collapse).
    }
    choose_from_popup(index);
    return true;
  }

  // Mouse release.
  const bool press_was_in_popup = pressed_index.isValid();
  const bool same_item = index.isValid() && pressed_index == index;
  const bool toggled_by_press = same_item && tree_view->isExpanded(index) != pressed_index_was_expanded;
  pressed_index = QModelIndex();

  if (!press_was_in_popup) {
    // The press was on the combo box that opened the popup. Like the default
    // popup, ignore a quick click (this is the release of the click that
    // opened the popup), but allow to press, drag and release on an item.
    if (popup_timer.isValid() && popup_timer.elapsed() < QApplication::doubleClickInterval()) {
      return true;
    }
    if (is_dialog) {
      choose_from_popup(index);
    }
    return true;
  }

  if (!same_item || toggled_by_press) {
    // Dragged elsewhere, or the branch arrow already did the job.
    return true;
  }

  if (is_dialog) {
    // Even if it has children: only the branch arrow expands it.
    choose_from_popup(index);
  }
  else if (has_children) {
    // Only a prefix of dialogs, there is nothing to choose: expand or collapse.
    tree_view->setExpanded(index, !tree_view->isExpanded(index));
  }
  return true;
}

/**
 * @brief Selects the dialog of an item of the popup and closes the popup.
 * @param index An item of the popup that is a dialog.
 */
void DialogSelector::choose_from_popup(const QModelIndex& index) {

  hidePopup();
  set_selected_id(index.data(DIALOG_ID_ROLE).toString());
  emit activated(currentIndex());
}

/**
 * @brief Draws the combo box, showing the full dialog id.
 *
 * The text of a tree item is only the last part of the id, which would be
 * ambiguous once the popup is closed.
 *
 * @param event The paint event (unused).
 */
void DialogSelector::paintEvent(QPaintEvent* /* event */) {

  QStylePainter painter(this);
  painter.setPen(palette().color(QPalette::Text));

  QStyleOptionComboBox option;
  initStyleOption(&option);
  const QString full_id = currentData(FULL_ID_ROLE).toString();
  if (!full_id.isEmpty()) {
    option.currentText = full_id;
  }

  painter.drawComplexControl(QStyle::CC_ComboBox, option);
  painter.drawControl(QStyle::CE_ComboBoxLabel, option);
}

/**
 * @brief Rebuilds the tree from a list of dialog ids.
 * @param dialog_ids Ids of the dialogs.
 */
void DialogSelector::populate(const QStringList& dialog_ids) {

  model->clear();
  items.clear();

  // Build the hierarchy first, because an id can be both a dialog and the
  // prefix of other dialogs, in any order.
  Node root;
  for (const QString& dialog_id : dialog_ids) {
    Node* node = &root;
    QString prefix;
    const QStringList parts = dialog_id.split('.');
    for (const QString& part : parts) {
      prefix += prefix.isEmpty() ? part : "." + part;
      node = &node->children[part];
      node->id = prefix;
    }
    node->is_dialog = true;
  }

  add_children(*model->invisibleRootItem(), root);
}

/**
 * @brief Adds to the model the items of the children of a node.
 * @param parent The item to fill.
 * @param node The corresponding node.
 */
void DialogSelector::add_children(QStandardItem& parent, const Node& node) {

  QStringList names = node.children.keys();
  const NaturalComparator comparator;
  std::sort(names.begin(), names.end(), comparator);

  for (const QString& name : names) {
    const auto child_it = node.children.constFind(name);
    const Node& child = child_it.value();
    QStandardItem* item = new QStandardItem(name);
    if (child.is_dialog) {
      item->setData(child.id, DIALOG_ID_ROLE);
      item->setData(child.id, FULL_ID_ROLE);
      items.insert(child.id, item);
    }
    else {
      // Only a prefix of other dialogs: not a valid choice.
      item->setSelectable(false);
    }
    parent.appendRow(item);
    add_children(*item, child);
  }
}

}
