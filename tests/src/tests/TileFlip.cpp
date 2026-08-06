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
#include "tools/TestEnvironment.h"
#include <sstream>
#include <vector>

using namespace Solarus;

namespace {

/**
 * \brief Checks that flipping a ground gives the expected result.
 */
void check_flip(Ground ground, bool flip_x, bool flip_y, Ground expected) {

  Ground result = GroundInfo::get_flipped_ground(ground, flip_x, flip_y);
  if (result != expected) {
    std::ostringstream oss;
    oss << "Wrong flipped ground for " << enum_to_name(ground)
        << " (flip_x=" << flip_x << ", flip_y=" << flip_y << "): "
        << "expected " << enum_to_name(expected)
        << ", got " << enum_to_name(result);
    Debug::die(oss.str());
  }
}

/**
 * \brief Non-diagonal grounds are flip-invariant.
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
    check_flip(ground, false, false, ground);
    check_flip(ground, true, false, ground);
    check_flip(ground, false, true, ground);
    check_flip(ground, true, true, ground);
    TestEnvironment::verify(!GroundInfo::is_ground_diagonal(ground),
        "Ground unexpectedly reported as diagonal");
  }
}

/**
 * \brief No flip at all is a no-op for diagonal grounds too.
 */
void test_no_flip_is_identity(TestEnvironment& /* env */) {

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
    check_flip(ground, false, false, ground);
    TestEnvironment::verify(GroundInfo::is_ground_diagonal(ground),
        "Ground unexpectedly reported as non-diagonal");
  }
}

/**
 * \brief Horizontal flip swaps the left/right corners.
 */
void test_flip_x(TestEnvironment& /* env */) {

  check_flip(Ground::WALL_TOP_RIGHT, true, false, Ground::WALL_TOP_LEFT);
  check_flip(Ground::WALL_TOP_LEFT, true, false, Ground::WALL_TOP_RIGHT);
  check_flip(Ground::WALL_BOTTOM_LEFT, true, false, Ground::WALL_BOTTOM_RIGHT);
  check_flip(Ground::WALL_BOTTOM_RIGHT, true, false, Ground::WALL_BOTTOM_LEFT);

  check_flip(Ground::WALL_TOP_RIGHT_WATER, true, false, Ground::WALL_TOP_LEFT_WATER);
  check_flip(Ground::WALL_TOP_LEFT_WATER, true, false, Ground::WALL_TOP_RIGHT_WATER);
  check_flip(Ground::WALL_BOTTOM_LEFT_WATER, true, false, Ground::WALL_BOTTOM_RIGHT_WATER);
  check_flip(Ground::WALL_BOTTOM_RIGHT_WATER, true, false, Ground::WALL_BOTTOM_LEFT_WATER);
}

/**
 * \brief Vertical flip swaps the top/bottom corners.
 */
void test_flip_y(TestEnvironment& /* env */) {

  check_flip(Ground::WALL_TOP_RIGHT, false, true, Ground::WALL_BOTTOM_RIGHT);
  check_flip(Ground::WALL_BOTTOM_RIGHT, false, true, Ground::WALL_TOP_RIGHT);
  check_flip(Ground::WALL_TOP_LEFT, false, true, Ground::WALL_BOTTOM_LEFT);
  check_flip(Ground::WALL_BOTTOM_LEFT, false, true, Ground::WALL_TOP_LEFT);

  check_flip(Ground::WALL_TOP_RIGHT_WATER, false, true, Ground::WALL_BOTTOM_RIGHT_WATER);
  check_flip(Ground::WALL_BOTTOM_RIGHT_WATER, false, true, Ground::WALL_TOP_RIGHT_WATER);
  check_flip(Ground::WALL_TOP_LEFT_WATER, false, true, Ground::WALL_BOTTOM_LEFT_WATER);
  check_flip(Ground::WALL_BOTTOM_LEFT_WATER, false, true, Ground::WALL_TOP_LEFT_WATER);
}

/**
 * \brief Flipping both ways is equivalent to a 180 degree rotation
 * (opposite corner).
 */
void test_flip_both(TestEnvironment& /* env */) {

  check_flip(Ground::WALL_TOP_RIGHT, true, true, Ground::WALL_BOTTOM_LEFT);
  check_flip(Ground::WALL_BOTTOM_LEFT, true, true, Ground::WALL_TOP_RIGHT);
  check_flip(Ground::WALL_TOP_LEFT, true, true, Ground::WALL_BOTTOM_RIGHT);
  check_flip(Ground::WALL_BOTTOM_RIGHT, true, true, Ground::WALL_TOP_LEFT);
}

/**
 * \brief Flipping twice on the same axis is the identity.
 */
void test_flip_is_involutive(TestEnvironment& /* env */) {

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
    for (bool flip_x : { false, true }) {
      for (bool flip_y : { false, true }) {
        Ground flipped = GroundInfo::get_flipped_ground(ground, flip_x, flip_y);
        Ground flipped_twice = GroundInfo::get_flipped_ground(flipped, flip_x, flip_y);
        TestEnvironment::verify(flipped_twice == ground,
            "Flipping twice with the same flags should be the identity");
      }
    }
  }
}

}

/**
 * Tests for tile flipping (ground mirroring).
 */
int main(int argc, char** argv) {

  TestEnvironment env(argc, argv);

  test_non_diagonal_grounds_are_unaffected(env);
  test_no_flip_is_identity(env);
  test_flip_x(env);
  test_flip_y(env);
  test_flip_both(env);
  test_flip_is_involutive(env);

  return 0;
}
