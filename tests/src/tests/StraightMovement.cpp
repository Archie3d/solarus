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
#include "solarus/movements/StraightMovement.h"
#include "tools/TestEnvironment.h"
#include <cmath>

using namespace Solarus;

namespace {

/**
 * \brief Converts an angle from degrees to radians.
 *
 * Geometry::degrees_to_radians() is not exported from libsolarus, so this
 * test uses its own small helper instead.
 */
double degrees_to_radians(double degrees) {
  const double pi = 3.14159265358979323846;
  return degrees * pi / 180.0;
}

/**
 * \brief Bug #2061: gamepad omnidirectional movement hitches while
 * changing direction.
 *
 * PlayerMovement recomputes the movement (set_speed() then set_angle())
 * every time the wanted direction changes, which for gamepad input happens
 * on virtually every tick while the stick is being turned (unlike keyboard
 * input, whose 8 discrete directions rarely change from one tick to the
 * next). This test reproduces that calling pattern directly on a
 * StraightMovement: recompute the movement on every tick while sweeping
 * the angle from 0 to 90 degrees, then check that the distance covered
 * still matches the requested speed.
 *
 * Before the fix, StraightMovement::set_dim_speed() clamped the banked
 * "to_go" credit tightly to a single delay period on every such call. That
 * discarded legitimate multi-step credit whenever this function was
 * called more than once per delay period - which happens here because at
 * 88 px/s a pixel step is due roughly every 11 ms, faster than the 10 ms
 * engine tick - silently capping the effective speed well below the
 * requested one for as long as the angle kept changing.
 */
void gamepad_direction_change_test(TestEnvironment& env) {

  const double speed = 88.0;

  StraightMovement m(false, true);  // Same as PlayerMovement: obstacles not ignored, smooth.
  m.set_speed(speed);
  m.set_angle(0.0);

  const uint32_t sweep_duration_ms = 150;  // Time to turn the "stick" from 0 to 90 degrees.
  const uint32_t total_duration_ms = 600;
  const uint32_t start_date = env.now();

  // Measure the total path length actually covered (the sum of every
  // tick's move), not the net displacement between the start and end
  // points: the path curves while the angle sweeps, so even a perfectly
  // smooth turn covers more distance than the straight-line chord between
  // its endpoints. Path length is what should match speed * time.
  double path_length = 0.0;
  int previous_x = m.get_x();
  int previous_y = m.get_y();

  while (env.now() < start_date + total_duration_ms) {

    const uint32_t elapsed_ms = env.now() - start_date;
    const double angle_degrees = elapsed_ms < sweep_duration_ms ?
        90.0 * elapsed_ms / sweep_duration_ms : 90.0;

    // Recompute the movement every tick, exactly like PlayerMovement does
    // on every gamepad stick axis event while the stick is turning.
    m.set_speed(speed);
    m.set_angle(degrees_to_radians(angle_degrees));

    m.update();
    env.step();

    const int x = m.get_x();
    const int y = m.get_y();
    const double dx = x - previous_x;
    const double dy = y - previous_y;
    path_length += std::sqrt(dx * dx + dy * dy);
    previous_x = x;
    previous_y = y;
  }

  const double expected_path_length = speed * total_duration_ms / 1000.0;

  // Before the fix, the entity only covered a bit more than half of the
  // expected path length while the direction kept changing. Allow a little
  // slack for rounding, but a big shortfall means the "hitching"
  // regression is back.
  TestEnvironment::verify(path_length >= expected_path_length * 0.95,
      "Movement is way slower than expected while changing direction "
      "(bug #2061): path_length=" + std::to_string(path_length) +
      ", expected=" + std::to_string(expected_path_length));
}

}

/**
 * \brief Tests for the straight movement.
 */
int main(int argc, char** argv) {

  TestEnvironment env(argc, argv);

  gamepad_direction_change_test(env);

  return 0;
}
