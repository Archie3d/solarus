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
#include "solarus/core/Debug.h"
#include "solarus/entities/GroundInfo.h"

namespace Solarus {

const std::string EnumInfoTraits<Ground>::pretty_name = "ground";

const EnumInfo<Ground>::names_type EnumInfoTraits<Ground>::names = {
    { Ground::EMPTY, "empty" } ,
    { Ground::TRAVERSABLE, "traversable" },
    { Ground::WALL, "wall" },
    { Ground::LOW_WALL, "low_wall" },
    { Ground::WALL_TOP_RIGHT, "wall_top_right" },
    { Ground::WALL_TOP_LEFT, "wall_top_left" },
    { Ground::WALL_BOTTOM_LEFT, "wall_bottom_left" },
    { Ground::WALL_BOTTOM_RIGHT, "wall_bottom_right" },
    { Ground::WALL_TOP_RIGHT_WATER, "wall_top_right_water" },
    { Ground::WALL_TOP_LEFT_WATER, "wall_top_left_water" },
    { Ground::WALL_BOTTOM_LEFT_WATER, "wall_bottom_left_water" },
    { Ground::WALL_BOTTOM_RIGHT_WATER, "wall_bottom_right_water" },
    { Ground::DEEP_WATER, "deep_water" },
    { Ground::SHALLOW_WATER, "shallow_water" },
    { Ground::GRASS, "grass" },
    { Ground::HOLE, "hole" },
    { Ground::ICE, "ice" },
    { Ground::LADDER, "ladder" },
    { Ground::PRICKLE, "prickles" },
    { Ground::LAVA, "lava" }
};

/**
 * \brief Returns whether a ground value represents a diagonal obstacle.
 * \return ground The ground to test.
 * \retrun \c true if this is diagonal ground.
 */
bool GroundInfo::is_ground_diagonal(Ground ground) {

  switch (ground) {

  case Ground::WALL_TOP_RIGHT:
  case Ground::WALL_TOP_LEFT:
  case Ground::WALL_BOTTOM_LEFT:
  case Ground::WALL_BOTTOM_RIGHT:
  case Ground::WALL_TOP_RIGHT_WATER:
  case Ground::WALL_TOP_LEFT_WATER:
  case Ground::WALL_BOTTOM_LEFT_WATER:
  case Ground::WALL_BOTTOM_RIGHT_WATER:
    return true;

  case Ground::EMPTY:
  case Ground::TRAVERSABLE:
  case Ground::WALL:
  case Ground::LOW_WALL:
  case Ground::DEEP_WATER:
  case Ground::SHALLOW_WATER:
  case Ground::GRASS:
  case Ground::HOLE:
  case Ground::ICE:
  case Ground::LADDER:
  case Ground::PRICKLE:
  case Ground::LAVA:
    return false;

  }

  return false;
}

namespace {

/**
 * \brief Swaps the left/right side of a diagonal ground.
 * \param ground The ground to mirror horizontally.
 * \return The mirrored ground.
 */
Ground mirror_ground_x(Ground ground) {

  switch (ground) {

  case Ground::WALL_TOP_RIGHT:
    return Ground::WALL_TOP_LEFT;
  case Ground::WALL_TOP_LEFT:
    return Ground::WALL_TOP_RIGHT;
  case Ground::WALL_BOTTOM_LEFT:
    return Ground::WALL_BOTTOM_RIGHT;
  case Ground::WALL_BOTTOM_RIGHT:
    return Ground::WALL_BOTTOM_LEFT;
  case Ground::WALL_TOP_RIGHT_WATER:
    return Ground::WALL_TOP_LEFT_WATER;
  case Ground::WALL_TOP_LEFT_WATER:
    return Ground::WALL_TOP_RIGHT_WATER;
  case Ground::WALL_BOTTOM_LEFT_WATER:
    return Ground::WALL_BOTTOM_RIGHT_WATER;
  case Ground::WALL_BOTTOM_RIGHT_WATER:
    return Ground::WALL_BOTTOM_LEFT_WATER;

  default:
    return ground;
  }
}

/**
 * \brief Swaps the top/bottom side of a diagonal ground.
 * \param ground The ground to mirror vertically.
 * \return The mirrored ground.
 */
Ground mirror_ground_y(Ground ground) {

  switch (ground) {

  case Ground::WALL_TOP_RIGHT:
    return Ground::WALL_BOTTOM_RIGHT;
  case Ground::WALL_BOTTOM_RIGHT:
    return Ground::WALL_TOP_RIGHT;
  case Ground::WALL_TOP_LEFT:
    return Ground::WALL_BOTTOM_LEFT;
  case Ground::WALL_BOTTOM_LEFT:
    return Ground::WALL_TOP_LEFT;
  case Ground::WALL_TOP_RIGHT_WATER:
    return Ground::WALL_BOTTOM_RIGHT_WATER;
  case Ground::WALL_BOTTOM_RIGHT_WATER:
    return Ground::WALL_TOP_RIGHT_WATER;
  case Ground::WALL_TOP_LEFT_WATER:
    return Ground::WALL_BOTTOM_LEFT_WATER;
  case Ground::WALL_BOTTOM_LEFT_WATER:
    return Ground::WALL_TOP_LEFT_WATER;

  default:
    return ground;
  }
}

/**
 * \brief Rotates a diagonal ground by 90 degrees clockwise.
 * \param ground The ground to rotate.
 * \return The rotated ground.
 */
Ground rotate_ground_90(Ground ground) {

  switch (ground) {

  case Ground::WALL_TOP_RIGHT:
    return Ground::WALL_BOTTOM_RIGHT;
  case Ground::WALL_BOTTOM_RIGHT:
    return Ground::WALL_BOTTOM_LEFT;
  case Ground::WALL_BOTTOM_LEFT:
    return Ground::WALL_TOP_LEFT;
  case Ground::WALL_TOP_LEFT:
    return Ground::WALL_TOP_RIGHT;
  case Ground::WALL_TOP_RIGHT_WATER:
    return Ground::WALL_BOTTOM_RIGHT_WATER;
  case Ground::WALL_BOTTOM_RIGHT_WATER:
    return Ground::WALL_BOTTOM_LEFT_WATER;
  case Ground::WALL_BOTTOM_LEFT_WATER:
    return Ground::WALL_TOP_LEFT_WATER;
  case Ground::WALL_TOP_LEFT_WATER:
    return Ground::WALL_TOP_RIGHT_WATER;

  default:
    return ground;
  }
}

}  // namespace

/**
 * \brief Returns the ground obtained by flipping a tile pattern's ground.
 *
 * Only diagonal grounds (the four WALL_xxx_xxx corner values and their
 * water variants) are affected: flipping mirrors which corner is the
 * obstacle. Non-diagonal grounds (WALL, TRAVERSABLE, DEEP_WATER, etc.) are
 * flip-invariant and returned unchanged.
 *
 * \param ground The ground of the pattern, as authored in the tileset.
 * \param flip_x \c true if the tile is flipped horizontally.
 * \param flip_y \c true if the tile is flipped vertically.
 * \return The resulting ground to use for collisions.
 */
Ground GroundInfo::get_flipped_ground(Ground ground, bool flip_x, bool flip_y) {

  if (flip_x) {
    ground = mirror_ground_x(ground);
  }
  if (flip_y) {
    ground = mirror_ground_y(ground);
  }
  return ground;
}

/**
 * \brief Returns the ground obtained by rotating a tile pattern's ground.
 *
 * Only diagonal grounds (the four WALL_xxx_xxx corner values and their
 * water variants) are affected: rotating cycles which corner is the
 * obstacle. Non-diagonal grounds (WALL, TRAVERSABLE, DEEP_WATER, etc.) are
 * rotation-invariant and returned unchanged.
 *
 * \param ground The ground of the pattern, as authored in the tileset.
 * \param rotation The rotation to apply, in degrees clockwise (any
 * multiple of 90, not necessarily normalized).
 * \return The resulting ground to use for collisions.
 */
Ground GroundInfo::get_rotated_ground(Ground ground, int rotation) {

  const int steps = ((rotation / 90) % 4 + 4) % 4;
  for (int i = 0; i < steps; ++i) {
    ground = rotate_ground_90(ground);
  }
  return ground;
}

}
