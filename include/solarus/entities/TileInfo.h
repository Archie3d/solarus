/*
 * Copyright (C) 2006-2019 Christopho, Solarus - http://www.solarus-games.org
 *
 * Solarus is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Solarus is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef SOLARUS_TILE_INFO_H
#define SOLARUS_TILE_INFO_H

#include "solarus/core/Common.h"
#include "solarus/core/Rectangle.h"
#include <memory>
#include <string>

namespace Solarus {

class TilePattern;
class Tileset;

/**
 * \brief Wraps construction parameters of a tile.
 */
struct TileInfo {

  int layer;
  Rectangle box;
  std::string pattern_id;
  std::shared_ptr<TilePattern> pattern;  /**< nullptr if it does not exist in the tileset. */
  const Tileset* tileset = nullptr;      /**< nullptr means the tileset of the map. */
  bool flip_x = false;                   /**< Whether the pattern is flipped horizontally. */
  bool flip_y = false;                   /**< Whether the pattern is flipped vertically. */
  int rotation = 0;                      /**< Rotation of the pattern in degrees, clockwise.
                                           * Always one of 0, 90, 180, 270. */
};

/**
 * \brief Normalizes a tile rotation value expressed in degrees.
 *
 * Any multiple of 90 in the inclusive range [-360, 360] is mapped to the
 * canonical range {0, 90, 180, 270}: 360 and -360 both collapse to 0,
 * -90 becomes 270, and so on.
 *
 * \param rotation A rotation in degrees, assumed to already be a multiple
 * of 90 in [-360, 360] (callers parsing untrusted input should validate
 * this first).
 * \return The normalized rotation, in {0, 90, 180, 270}.
 */
inline int normalize_tile_rotation(int rotation) {
  return ((rotation % 360) + 360) % 360;
}

}

#endif
