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
#include "entities/destructible.h"
#include "ground_traits.h"

namespace SolarusEditor {

/**
 * @brief Constructor.
 * @param map The map containing the entity.
 * @param index Index of the entity in the map.
 */
Destructible::Destructible(MapModel& map, const EntityIndex& index) :
  EntityModel(map, index, EntityType::DESTRUCTIBLE) {

  // The origin point is declared as origin_x/origin_y specific properties
  // (see EntityData), so EntityModel automatically keeps it in sync with
  // those fields instead of it being hardcoded here.

  set_base_size(QSize(8, 8));
  set_resizable(true);
}

/**
 * @copydoc EntityModel::draw
 *
 * Also draws a preview of the destructible object's treasure above it,
 * but only while it is selected or hovered by the mouse,
 * to avoid cluttering the map view.
 */
void Destructible::draw(QPainter& painter, bool highlighted) const {

  EntityModel::draw(painter, highlighted);

  if (highlighted) {
    draw_treasure_preview(painter);
  }
}

/**
 * @copydoc EntityModel::notify_field_changed
 */
void Destructible::notify_field_changed(const QString& key, const QVariant& value) {

  EntityModel::notify_field_changed(key, value);

  if (key == "ground") {
    update_ground();
  }
}

/**
 * @brief Updates the representation of the entity.
 *
 * This function should be called when the ground changes.
 */
void Destructible::update_ground() {

  Ground ground = GroundTraits::get_by_lua_name(get_field("ground").toString());
  set_traversable(GroundTraits::is_traversable(ground));
}

}
