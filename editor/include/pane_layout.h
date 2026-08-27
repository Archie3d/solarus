/*
 * Copyright (C) 2014-2016 Christopho, Solarus - http://www.solarus-games.org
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
#pragma once

/**
 * @brief How the main window's editor tabs are arranged into panes.
 */
enum class PaneLayout {
  SINGLE,        /**< A single pane, no split. */
  SIDE_BY_SIDE,  /**< Two panes, left and right. */
  STACKED,       /**< Two panes, top and bottom. */
  GRID_2X2       /**< Four panes, in a 2x2 grid. */
};

/**
 * @brief Returns how many panes a given layout has.
 * @param layout A pane layout.
 * @return The number of panes it uses: 1, 2 or 4.
 */
inline int get_pane_count(PaneLayout layout) {

  switch (layout) {
  case PaneLayout::SINGLE:
    return 1;
  case PaneLayout::SIDE_BY_SIDE:
  case PaneLayout::STACKED:
    return 2;
  case PaneLayout::GRID_2X2:
    return 4;
  }
  return 1;
}
