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
#ifndef SOLARUSEDITOR_MAP_DOCUMENT_H
#define SOLARUSEDITOR_MAP_DOCUMENT_H

#include <memory>

class QUndoStack;

namespace SolarusEditor {

class MapModel;

/**
 * @brief The model and undo history of a map data file being edited.
 *
 * A single map file can be open in several map editor views at the same
 * time (for example in two panes of a split layout). All views of the
 * same map share one MapDocument: they see the same MapModel and the
 * same undo/redo history, so an edit made in one view is immediately
 * visible in every other view, and undoing it from any view undoes it
 * everywhere.
 *
 * The document is kept alive by std::shared_ptr as long as at least one
 * view references it (see Quest::find_open_map_document() and
 * Quest::register_map_document()), and destroyed automatically when the
 * last view closes.
 */
struct MapDocument {

  std::shared_ptr<MapModel> model;       /**< The map data being edited. */
  std::shared_ptr<QUndoStack> undo_stack; /**< Undo/redo history shared by all views. */

};

using MapDocumentPtr = std::shared_ptr<MapDocument>;

}

#endif
