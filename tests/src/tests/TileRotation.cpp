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
#include "solarus/entities/Ground.h"
#include "solarus/entities/GroundInfo.h"
#include "solarus/entities/TileInfo.h"
#include "tools/TestEnvironment.h"
#include <sstream>
#include <vector>

using namespace Solarus;

namespace {

/**
 * \brief Checks that rotating a ground gives the expected result.
 */
void check_rotation(Ground ground, int rotation, Ground expected) {

  Ground result = GroundInfo::get_rotated_ground(ground, rotation);
  if (result != expected) {
    std::ostringstream oss;
    oss << "Wrong rotated ground for " << enum_to_name(ground)
        << " (rotation=" << rotation << "): "
        << "expected " << enum_to_name(expected)
        << ", got " << enum_to_name(result);
    Debug::die(oss.str());
  }
}

/**
 * \brief Non-diagonal grounds are rotation-invariant.
 */
void test_non_diagonal_grounds_are_unaffected(TestEnvironment& /* env */) {

  const std::vector<Ground> non_diagonal_grounds = {
      Ground::EMPTY,
      Ground::TRAVERSABLE,
      Ground::WALL,
      Ground::LOW_WALL,
      Ground::DEEP_WATER,
      Ground::SHALLOW_WATER,
      Ground::GRASS,
      Ground::HOLE,
      Ground::ICE,
      Ground::LADDER,
      Ground::PRICKLE,
      Ground::LAVA,
  };

  for (Ground ground : non_diagonal_grounds) {
    for (int rotation : { 0, 90, 180, 270, -90, -180, -270, 360, -360 }) {
      check_rotation(ground, rotation, ground);
    }
  }
}

/**
 * \brief No rotation at all is a no-op for diagonal grounds too.
 */
void test_no_rotation_is_identity(TestEnvironment& /* env */) {

  const std::vector<Ground> diagonal_grounds = {
      Ground::WALL_TOP_RIGHT,
      Ground::WALL_TOP_LEFT,
      Ground::WALL_BOTTOM_LEFT,
      Ground::WALL_BOTTOM_RIGHT,
      Ground::WALL_TOP_RIGHT_WATER,
      Ground::WALL_TOP_LEFT_WATER,
      Ground::WALL_BOTTOM_LEFT_WATER,
      Ground::WALL_BOTTOM_RIGHT_WATER,
  };

  for (Ground ground : diagonal_grounds) {
    check_rotation(ground, 0, ground);
    check_rotation(ground, 360, ground);
    check_rotation(ground, -360, ground);
  }
}

/**
 * \brief A 90 degree clockwise rotation cycles the diagonal corner:
 * top_right -> bottom_right -> bottom_left -> top_left -> top_right.
 */
void test_rotation_90(TestEnvironment& /* env */) {

  check_rotation(Ground::WALL_TOP_RIGHT, 90, Ground::WALL_BOTTOM_RIGHT);
  check_rotation(Ground::WALL_BOTTOM_RIGHT, 90, Ground::WALL_BOTTOM_LEFT);
  check_rotation(Ground::WALL_BOTTOM_LEFT, 90, Ground::WALL_TOP_LEFT);
  check_rotation(Ground::WALL_TOP_LEFT, 90, Ground::WALL_TOP_RIGHT);

  check_rotation(Ground::WALL_TOP_RIGHT_WATER, 90, Ground::WALL_BOTTOM_RIGHT_WATER);
  check_rotation(Ground::WALL_BOTTOM_RIGHT_WATER, 90, Ground::WALL_BOTTOM_LEFT_WATER);
  check_rotation(Ground::WALL_BOTTOM_LEFT_WATER, 90, Ground::WALL_TOP_LEFT_WATER);
  check_rotation(Ground::WALL_TOP_LEFT_WATER, 90, Ground::WALL_TOP_RIGHT_WATER);
}

/**
 * \brief A -90 degree (counter-clockwise) rotation cycles the other way.
 */
void test_rotation_minus_90(TestEnvironment& /* env */) {

  check_rotation(Ground::WALL_TOP_RIGHT, -90, Ground::WALL_TOP_LEFT);
  check_rotation(Ground::WALL_TOP_LEFT, -90, Ground::WALL_BOTTOM_LEFT);
  check_rotation(Ground::WALL_BOTTOM_LEFT, -90, Ground::WALL_BOTTOM_RIGHT);
  check_rotation(Ground::WALL_BOTTOM_RIGHT, -90, Ground::WALL_TOP_RIGHT);
}

/**
 * \brief A 180 degree rotation gives the opposite corner, same as flipping
 * both ways.
 */
void test_rotation_180(TestEnvironment& /* env */) {

  check_rotation(Ground::WALL_TOP_RIGHT, 180, Ground::WALL_BOTTOM_LEFT);
  check_rotation(Ground::WALL_BOTTOM_LEFT, 180, Ground::WALL_TOP_RIGHT);
  check_rotation(Ground::WALL_TOP_LEFT, 180, Ground::WALL_BOTTOM_RIGHT);
  check_rotation(Ground::WALL_BOTTOM_RIGHT, 180, Ground::WALL_TOP_LEFT);

  check_rotation(Ground::WALL_TOP_RIGHT, -180, Ground::WALL_BOTTOM_LEFT);
}

/**
 * \brief 360 and -360 degrees are equivalent to no rotation (a full turn).
 */
void test_rotation_full_turn(TestEnvironment& /* env */) {

  const std::vector<Ground> diagonal_grounds = {
      Ground::WALL_TOP_RIGHT,
      Ground::WALL_TOP_LEFT,
      Ground::WALL_BOTTOM_LEFT,
      Ground::WALL_BOTTOM_RIGHT,
  };

  for (Ground ground : diagonal_grounds) {
    check_rotation(ground, 360, ground);
    check_rotation(ground, -360, ground);
  }
}

/**
 * \brief Rotating four times by 90 degrees (in either direction) is the
 * identity.
 */
void test_rotation_is_periodic(TestEnvironment& /* env */) {

  const std::vector<Ground> diagonal_grounds = {
      Ground::WALL_TOP_RIGHT,
      Ground::WALL_TOP_LEFT,
      Ground::WALL_BOTTOM_LEFT,
      Ground::WALL_BOTTOM_RIGHT,
      Ground::WALL_TOP_RIGHT_WATER,
      Ground::WALL_TOP_LEFT_WATER,
      Ground::WALL_BOTTOM_LEFT_WATER,
      Ground::WALL_BOTTOM_RIGHT_WATER,
  };

  for (Ground ground : diagonal_grounds) {
    for (int step : { 90, -90 }) {
      Ground result = ground;
      for (int i = 0; i < 4; ++i) {
        result = GroundInfo::get_rotated_ground(result, step);
      }
      TestEnvironment::verify(result == ground,
          "Rotating four times by the same step should be the identity");
    }
  }
}

/**
 * \brief normalize_tile_rotation() maps any multiple of 90 in [-360, 360]
 * to the canonical range {0, 90, 180, 270}.
 */
void test_normalize_tile_rotation(TestEnvironment& /* env */) {

  const std::vector<std::pair<int, int>> cases = {
      { 0, 0 },
      { 90, 90 },
      { 180, 180 },
      { 270, 270 },
      { 360, 0 },
      { -360, 0 },
      { -90, 270 },
      { -180, 180 },
      { -270, 90 },
  };

  for (const auto& test_case : cases) {
    int result = normalize_tile_rotation(test_case.first);
    if (result != test_case.second) {
      std::ostringstream oss;
      oss << "Wrong normalized rotation for " << test_case.first
          << ": expected " << test_case.second << ", got " << result;
      Debug::die(oss.str());
    }
  }
}

}

/**
 * Tests for tile rotation (ground rotation and rotation normalization).
 */
int main(int argc, char** argv) {

  TestEnvironment env(argc, argv);

  test_non_diagonal_grounds_are_unaffected(env);
  test_no_rotation_is_identity(env);
  test_rotation_90(env);
  test_rotation_minus_90(env);
  test_rotation_180(env);
  test_rotation_full_turn(env);
  test_rotation_is_periodic(env);
  test_normalize_tile_rotation(env);

  return 0;
}
