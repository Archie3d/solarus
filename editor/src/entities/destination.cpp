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
#include "entities/destination.h"
#include "map_model.h"

namespace SolarusEditor {

/**
 * @brief Constructor.
 * @param map The map containing the entity.
 * @param index Index of the entity in the map.
 */
Destination::Destination(MapModel& map, const EntityIndex& index) :
  EntityModel(map, index, EntityType::DESTINATION),
  update_teletransporters(true) {

  set_origin(QPoint(8, 13));

  set_num_directions(4);
  set_no_direction_allowed(true);
  set_no_direction_text(MapModel::tr("Keep the same direction"));
}

/**
 * @copydoc EntityModel::set_initial_values
 */
void Destination::set_initial_values() {

  EntityModel::set_initial_values();

  // Set a default name to avoid surprises with destinations that save
  // the starting location.
  // (Its uniqueness will be ensured later by appending a suffix.)
  set_name("destination");
}

/**
 * @copydoc EntityModel::notify_field_changed
 */
void Destination::notify_field_changed(const QString& key, const QVariant& value) {

  EntityModel::notify_field_changed(key, value);

  if (key == "default") {
    update_drawing_info();
  }
}

/**
 * @brief Updates the representation of the destination.
 *
 * Draws an image that depends on the direction.
 * The default destination of the map is drawn with a special icon so that
 * it can be easily distinguished from the other destinations.
 * This function should be called when the "default" property changes.
 */
void Destination::update_drawing_info() {

  bool is_default = get_field("default").toBool();

  QString file_name(":/images/entity_destination_all.png");
  constexpr int length = 128;
  int y = is_default ? length : 0;

  DrawImageInfo info;
  info.scale = 8.0;
  info.image_no_direction.file_name = file_name;
  info.image_no_direction.src_rect = QRect(0, y, length, length);
  for (int direction = 0; direction < 4; ++direction) {
    SubImage sub_image;
    sub_image.file_name = file_name;
    sub_image.src_rect = QRect((direction + 1) * length, y, length, length);
    info.images_by_direction.append(sub_image);
  }
  set_draw_image_info(info);
}

/**
 * @brief Returns whether existing teletransporters should be updated when
 * the name of this destination changes.
 * @return @c true if teletransporters should be updated.
 */
bool Destination::get_update_teletransporters() const {
  return update_teletransporters;
}

/**
 * @brief Sets whether existing teletransporters should be updated when
 * the name of this destination changes.
 * @param update_teletransporters @c true if teletransporters should be updated.
 */
void Destination::set_update_teletransporters(bool update_teletransporters) {
  this->update_teletransporters = update_teletransporters;
}

}
