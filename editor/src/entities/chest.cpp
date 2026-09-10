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
#include "entities/chest.h"

namespace SolarusEditor {

/**
 * @brief Constructor.
 * @param map The map containing the entity.
 * @param index Index of the entity in the map.
 */
Chest::Chest(MapModel& map, const EntityIndex& index) :
  EntityModel(map, index, EntityType::CHEST) {

  // The origin point is declared as origin_x/origin_y specific properties
  // (see EntityData), so EntityModel automatically keeps it in sync with
  // those fields instead of it being hardcoded here.

  set_base_size(QSize(8, 8));
  set_resizable(true);

  set_traversable(false);
}

/**
 * @copydoc EntityModel::draw
 *
 * Also draws a preview of the chest's treasure above the chest,
 * but only while the chest is selected or hovered by the mouse,
 * to avoid cluttering the map view.
 */
void Chest::draw(QPainter& painter, bool highlighted) const {

  EntityModel::draw(painter, highlighted);

  if (highlighted) {
    draw_treasure_preview(painter);
  }
}

}
