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
#include "entities/tile.h"
#include "ground_traits.h"
#include "map_model.h"
#include "quest.h"
#include "tileset_model.h"
#include <QPainter>
#include <QTransform>

namespace SolarusEditor {

/**
 * @brief Creates a normal tile.
 * @param map The map containing the entity.
 * @param index Index of the entity in the map.
 */
Tile::Tile(MapModel& map, const EntityIndex& index) :
  Tile(map, index, EntityType::TILE) {

}

/**
 * @brief Constructor.
 * @param map The map containing the entity.
 * @param index Index of the entity in the map.
 * @param type Concrete type of entity: TILE or DYNAMIC_TILE.
 */
Tile::Tile(MapModel& map, const EntityIndex& index, EntityType type) :
  EntityModel(map, index, type) {

  set_resizable(true);
  set_has_preferred_layer(true);
}

/**
 * @brief Creates a normal tile from a dynamic one.
 * @param map The map.
 * @param tile_index index of the dynamic tile to clone.
 * @return The tile created. It is not on the map yet.
 */
EntityModelPtr Tile::create_from_dynamic_tile(MapModel& map, const EntityIndex& dynamic_tile_index) {

  Q_ASSERT(map.get_entity_type(dynamic_tile_index) == EntityType::DYNAMIC_TILE);

  EntityModelPtr tile = EntityModel::create(map, EntityType::TILE);
  tile->set_field("pattern", map.get_entity_field(dynamic_tile_index, "pattern"));
  tile->set_field("tileset", map.get_entity_field(dynamic_tile_index, "tileset"));
  tile->set_field("flip_x", map.get_entity_field(dynamic_tile_index, "flip_x"));
  tile->set_field("flip_y", map.get_entity_field(dynamic_tile_index, "flip_y"));
  tile->set_field("rotation", map.get_entity_field(dynamic_tile_index, "rotation"));
  tile->set_xy(map.get_entity_xy(dynamic_tile_index));
  tile->set_size(map.get_entity_size(dynamic_tile_index));
  return tile;
}

/**
 * @brief Returns the pattern id used by this tile.
 * @return The pattern id.
 */
QString Tile::get_pattern_id() const {
  return get_field("pattern").toString();
}

/**
 * @brief Sets the pattern id used by this tile.
 * @param pattern_id The new pattern id.
 */
void Tile::set_pattern_id(const QString& pattern_id) {

  set_field("pattern", pattern_id);
}

/**
 * @brief Returns the tileset used by this tile.
 * @return The tileset.
 */
const TilesetModel* Tile::get_tileset() const {

  QString tileset_id = get_field("tileset").toString();
  if (tileset_id.isEmpty()) {
    return get_map().get_tileset_model();
  }

  return get_quest().get_tileset(tileset_id);
}

/**
 * @brief Returns whether this tile is drawn flipped horizontally.
 * @return @c true if this tile is flipped horizontally.
 */
bool Tile::is_flipped_x() const {
  return get_field("flip_x").toBool();
}

/**
 * @brief Returns whether this tile is drawn flipped vertically.
 * @return @c true if this tile is flipped vertically.
 */
bool Tile::is_flipped_y() const {
  return get_field("flip_y").toBool();
}

/**
 * @brief Returns the rotation applied to the pattern of this tile.
 * @return The rotation in degrees, clockwise: 0, 90, 180 or 270.
 */
int Tile::get_rotation() const {
  return get_field("rotation").toInt();
}

/**
 * @copydoc EntityModel::notify_field_changed
 */
void Tile::notify_field_changed(const QString& key, const QVariant& value) {

  EntityModel::notify_field_changed(key, value);

  if (key == "pattern" || key == "tileset" || key == "flip_x" || key == "flip_y" || key == "rotation") {
    update_pattern();
  }
}

/**
 * @brief Updates the representation of the tile.
 *
 * This function should be called when the pattern changes.
 */
void Tile::update_pattern() {

  const TilesetModel* tileset = get_tileset();
  if (tileset != nullptr) {
    int pattern_index = tileset->id_to_index(get_pattern_id());
    if (pattern_index != -1) {
      // Update the resizing rules.
      // A 90/270 degree rotation swaps the pattern's effective width and
      // height, so the resize step (and, below, which axis is allowed to
      // repeat) must swap too.
      QSize base_size = tileset->get_pattern_frame(pattern_index).size();
      if (get_rotation() % 180 == 90) {
        base_size.transpose();
      }
      set_base_size(base_size);
      set_resize_mode(get_pattern_resize_mode());

      // Update the preferred initial layer.
      set_preferred_layer(tileset->get_pattern_default_layer(pattern_index));

      // Update the traversable property.
      Ground ground = tileset->get_pattern_ground(pattern_index);
      set_traversable(GroundTraits::is_traversable(ground));
    }
  }

  // Invalidate the cached image.
  pattern_image = QPixmap();
}

/**
 * @brief Computes the resize mode for this tile from its pattern.
 * @return The appropriate resize mode.
 */
ResizeMode Tile::get_pattern_resize_mode() const {

  const TilesetModel* tileset = get_tileset();
  if (tileset == nullptr) {
    return ResizeMode::MULTI_DIMENSION_ALL;
  }

  int pattern_index = tileset->id_to_index(get_pattern_id());
  if (pattern_index == -1) {
    return ResizeMode::MULTI_DIMENSION_ALL;
  }

  // A 90/270 degree rotation swaps which screen axis the pattern's own
  // horizontal/vertical repeat direction corresponds to.
  const bool swapped = get_rotation() % 180 == 90;

  switch (tileset->get_pattern_repeat_mode(pattern_index)) {

  case PatternRepeatMode::ALL:
    return ResizeMode::MULTI_DIMENSION_ALL;

  case PatternRepeatMode::HORIZONTAL:
    return swapped ? ResizeMode::VERTICAL_ONLY : ResizeMode::HORIZONTAL_ONLY;

  case PatternRepeatMode::VERTICAL:
    return swapped ? ResizeMode::HORIZONTAL_ONLY : ResizeMode::VERTICAL_ONLY;

  case PatternRepeatMode::NONE:
    return ResizeMode::NONE;

  }

  return ResizeMode::MULTI_DIMENSION_ALL;
}

/**
 * @copydoc EntityModel::draw
 */
void Tile::draw(QPainter& painter, bool highlighted) const {

  if (pattern_image.isNull()) {
    // Lazily create the image.
    const TilesetModel* tileset = get_tileset();
    if (tileset != nullptr) {
      int pattern_index = tileset->id_to_index(get_pattern_id());
      if (pattern_index == -1) {
        // The pattern no longer exists: fallback to a generic tile icon.
        EntityModel::draw(painter, highlighted);
        return;
      }
      int pattern_width = tileset->get_pattern_frame(pattern_index).width();
      pattern_image = tileset->get_pattern_image(pattern_index).scaledToWidth(pattern_width);

      // Flipping and rotation must be baked into the single-cell pattern
      // image, before drawTiledPixmap() repeats it below: transforming the
      // tiled painter output as a whole would mirror/rotate the repeat
      // layout of a resized tile instead of transforming each repeated
      // cell in place.
      if (is_flipped_x() || is_flipped_y()) {
        pattern_image = QPixmap::fromImage(
            pattern_image.toImage().mirrored(is_flipped_x(), is_flipped_y()));
      }
      if (get_rotation() != 0) {
        // A 90/270 degree rotation changes the pixmap's own width/height,
        // which is exactly what makes the swapped entity size (see
        // update_pattern()) tile correctly below.
        QTransform transform;
        transform.rotate(get_rotation());
        pattern_image = pattern_image.transformed(transform);
      }
    }
  }

  painter.drawTiledPixmap(0, 0, get_width(), get_height(), pattern_image);
}

/**
 * @copydoc EntityModel::notify_tileset_changed
 */
void Tile::notify_tileset_changed(const QString& tileset_id) {

  EntityModel::notify_tileset_changed(tileset_id);
  update_pattern();
}

}
