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
#include "solarus/core/Geometry.h"
#include "solarus/core/System.h"
#include "solarus/core/Profiler.h"
#include "solarus/entities/Entity.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/movements/StraightMovement.h"
#include <cmath>

namespace Solarus {

/**
 * \brief Constructor.
 * \param ignore_obstacles true to ignore obstacles of the map
 * (used only when there is a map and the movement is attached to an entity of this map)
 * \param smooth true to adjust the trajectory if an obstacle is reached
 * (only when ignore_obstacles is false)
 */
StraightMovement::StraightMovement(bool ignore_obstacles, bool smooth):
  Movement(ignore_obstacles),
  angle(0),
  x_speed(0),
  y_speed(0),
  next_move_date_x(System::now_ns()),
  next_move_date_y(System::now_ns()),
  x_delay(0),
  y_delay(0),
  x_move(0),
  y_move(0),
  max_distance(0),
  finished(false),
  smooth(smooth) {

}

/**
 * \brief Destructor.
 */
StraightMovement::~StraightMovement() {
}

/**
 * \brief Notifies this movement that the object it controls has changed.
 */
void StraightMovement::notify_object_controlled() {

  Movement::notify_object_controlled();
  initial_xy = get_xy();

  // Reset movement dates to current time to avoid the movement "jumping"
  // to where it would have been if it had started earlier.
  uint64_t now = System::now_ns();
  if (x_delay > 0) {
    next_move_date_x = now + x_delay;
  }
  if (y_delay > 0) {
    next_move_date_y = now + y_delay;
  }
}

/**
 * \brief Returns the x speed of the object.
 * \return the x speed of the entity, between -100 and 100
 */
double StraightMovement::get_x_speed() const {
  return x_speed;
}

/**
 * \brief Returns the y speed of the object.
 * \return the y speed of the entity, between -100 and 100
 */
double StraightMovement::get_y_speed() const {
  return y_speed;
}

/**
 * \brief Returns the total speed of the object.
 *
 * The speed is calculated as sqrt(x_speed^2 + y_speed^2).
 *
 * \return the speed in pixels per second
 */
double StraightMovement::get_speed() const {
  return std::sqrt(x_speed * x_speed + y_speed * y_speed);
}

void StraightMovement::set_dim_speed(uint64_t& delay,
                                     uint64_t& next_move_date,
                                     double &current_speed,
                                     int& move,
                                     double target_speed) {
  if (std::abs(target_speed) <= 1E-6) {
    target_speed = 0;
  }

  uint64_t now = System::now_ns();

  bool same_dir = std::signbit(target_speed) == std::signbit(current_speed);
  int64_t remaining = std::abs(current_speed) <= 1e-6 ? 0 : static_cast<int64_t>(delay) - (static_cast<int64_t>(next_move_date) - static_cast<int64_t>(now));
  remaining = std::max((int64_t)0, remaining); // Remaining time should not be negative
  int64_t to_go = (same_dir ? remaining : -remaining);

  auto speed_ratio = std::abs(current_speed / target_speed);
  to_go *= speed_ratio; //We need to conserve pixel movement not time, if speeds differ by order of magnitude this is really important

  current_speed = target_speed;
  // compute x_delay, x_move and next_move_date_x
  if (target_speed == 0) {
    move = 0;
  }
  else {
    if (target_speed > 0) {
      delay = (uint64_t) (1000000000 / target_speed);
      move = 1;
    }
    else {
      delay = (uint64_t) (1000000000 / (-target_speed));
      move = -1;
    }

    // Clamp the resulting date rather than clamping to_go itself.
    // to_go legitimately exceeds one delay period whenever this dimension
    // owes more than one step from the previous period - e.g. because delay
    // is shorter than the time between two calls to this function, which
    // happens for any speed above ~1 px per tick combined with anything
    // that recomputes the movement more than once per tick. Gamepad input
    // does exactly that: PlayerMovement recomputes the movement on every
    // stick axis event, i.e. on virtually every tick while the stick angle
    // is changing, whereas keyboard input only changes on discrete
    // direction presses. Clamping to_go tightly to +/-delay (as done here
    // before) discards that legitimate banked credit on every such call and
    // silently caps the effective speed well below the requested one for as
    // long as the stick keeps turning - see bug #2061 (gamepad-only
    // "hitching" while changing direction with omnidirectional movement).
    //
    // We still need *some* bound: an extreme speed_ratio (e.g. dropping to
    // a near-zero speed right after a fast one) can make to_go enormous,
    // and "now + delay - to_go" computed in unsigned arithmetic would then
    // underflow into a date billions of years away, freezing the entity
    // forever - this was bug #1350. So clamp the final date instead: never
    // before "now" (the earliest it can legitimately be due) and never more
    // than a small, generous margin beyond the normal "now + delay"
    // schedule.
    constexpr int64_t max_schedule_margin_ns = 250000000;  // 250 ms.
    int64_t next_move_date_signed = static_cast<int64_t>(now) + static_cast<int64_t>(delay) - to_go;
    int64_t max_next_move_date = static_cast<int64_t>(now) + static_cast<int64_t>(delay) + max_schedule_margin_ns;
    next_move_date_signed = std::clamp(next_move_date_signed, int64_t(0), max_next_move_date);
    set_next_move_date(next_move_date, static_cast<uint64_t>(next_move_date_signed));
  }
  angle = Geometry::get_angle(0.0, 0.0, x_speed * 100.0, y_speed * 100.0);
  // Note: this runs on every speed change, including the two calls to
  // set_x/y_speed(0) made by stop() (and therefore by set_finished()).
  // Do NOT reset initial_xy here: it must only move when set_max_distance()
  // is explicitly called (see the comment there). Doing it here used to
  // shift the max_distance reference point on every speed change (fixed by
  // "Fix changing movement speed changed the max distance"), but it also
  // masked a bug in update(): stop() flips `finished` back to false, and if
  // update()'s catch-up loop calls stop() again on an already-stopped
  // movement without initial_xy having moved, the max_distance check can
  // re-trigger endlessly without ever refreshing x_move_now/y_move_now,
  // spinning forever. See update() and update_non_smooth_xy() for the
  // other half of this invariant.
  finished = false;

  notify_movement_changed();
}

/**
 * \brief Sets the x speed.
 * \param x_speed the x speed of the object in pixels per second
 */
void StraightMovement::set_x_speed(double x_speed) {
  set_dim_speed(x_delay, next_move_date_x, this->x_speed, x_move, x_speed);
}

/**
 * \brief Sets the y speed.
 * \param y_speed the y speed of the object in pixels per second
 */
void StraightMovement::set_y_speed(double y_speed) {
  set_dim_speed(y_delay, next_move_date_y, this->y_speed, y_move, y_speed);
}

/**
 * \brief Changes the speed, keeping the same direction of the movement.
 *
 * x_speed and y_speed are recomputed so that the movement direction is unchanged.
 *
 * \param speed the new speed
 */
void StraightMovement::set_speed(double speed) {

  // compute the new speed vector
  double old_angle = this->angle;
  set_x_speed(speed * std::cos(old_angle));
  set_y_speed(-speed * std::sin(old_angle));
  this->angle = old_angle;

  notify_movement_changed();
}

/**
 * \brief Returns whether the speed is not zero.
 * \return true if the object is moving, false otherwise
 */
bool StraightMovement::is_started() const {
  return x_speed != 0 || y_speed != 0;
}

/**
 * \brief Sets the speed to zero.
 */
void StraightMovement::stop() {

  double old_angle = this->angle;
  set_x_speed(0);
  set_y_speed(0);
  x_move = 0;
  y_move = 0;
  this->angle = old_angle;

  notify_movement_changed();
}

/**
 * @copydoc Movement::get_subpixel_offset
 * @return
 */
glm::vec2 StraightMovement::get_subpixel_offset() const {
  auto now = System::now_ns();
  auto remaining = [&](uint64_t /*delay*/, uint64_t next_move_date) {
    return now < next_move_date ? static_cast<int64_t>(next_move_date) - static_cast<int64_t>(now) : 0;
  };
  auto x_rem = std::min(remaining(x_delay, next_move_date_x), (int64_t)x_delay);
  auto y_rem = std::min(remaining(y_delay, next_move_date_y), (int64_t)y_delay);
  return {
    x_blocked ? 0.f : x_move + x_rem * -1e-9f * x_move * std::abs(get_x_speed()),
    y_blocked ? 0.f : y_move + y_rem * -1e-9f * y_move * std::abs(get_y_speed())
  };
}

/**
 * \brief Sets the date of the next change of the dim coordinate.
 * \param next_move_date_x the date in milliseconds
 */
void StraightMovement::set_next_move_date(uint64_t& current_next_move_date, uint64_t next_move_date) {

  if (is_suspended()) {
    uint64_t delay = next_move_date - System::now_ns();
    current_next_move_date = get_when_suspended_ns() + delay;
  }
  else {
    current_next_move_date = next_move_date;
  }
}

/**
 * \copydoc Movement::get_angle
 */
double StraightMovement::get_angle() const {
  return angle;
}

/**
 * \brief Changes the direction of the movement vector, keeping the same speed.
 *
 * x_speed and y_speed are recomputed so that the total speed is unchanged.
 *
 * \param angle the new movement direction in radians
 */
void StraightMovement::set_angle(double angle) {

  if (!is_stopped()) {
    double speed = get_speed();
    set_x_speed(speed * std::cos(angle));
    set_y_speed(-speed * std::sin(angle));
  }
  // Normalize to [0, TWO_PI) so get_angle() always returns a bounded value.
  // Without normalization, repeated incremental calls from Lua (e.g. tracking
  // projectiles) accumulate the angle without bound, eventually causing
  // get_displayed_direction4() to return a negative value and crashing in
  // Entity::get_touching_point().
  this->angle = std::fmod(angle, Geometry::TWO_PI);
  if (this->angle < 0.0) {
    this->angle += Geometry::TWO_PI;
  }

  notify_movement_changed();
}

/**
 * \brief Returns the distance after which the movement stops.
 * \return the maximum distance in pixels (0 means no limit)
 */
int StraightMovement::get_max_distance() const {
  return max_distance;
}

/**
 * \brief Sets the distance after which the movement stops.
 * \param max_distance the maximum distance in pixels (0 means no limit)
 */
void StraightMovement::set_max_distance(int max_distance) {
  this->max_distance = max_distance;
  // initial_xy is the reference point the max_distance check in update()
  // measures from. This is the only place that should touch it: it must
  // stay fixed across ordinary speed changes and stop() calls, or the
  // distance check in update() can end up comparing against a moving
  // target and never converge. See the note in set_dim_speed() for the
  // regression this caused when that invariant was briefly broken.
  initial_xy = get_xy();
}

/**
 * \brief Returns whether the movement is finished.
 *
 * This functions returns true when max_distance is reached.
 *
 * \return true if the movement is finished
 */
bool StraightMovement::is_finished() const {
  return finished;
}

/**
 * \brief Stops the movement and marks it finished.
 */
void StraightMovement::set_finished() {

  stop();
  this->finished = true;
}

/**
 * \copydoc Movement::get_displayed_direction4
 */
int StraightMovement::get_displayed_direction4() const {

  int direction = (Geometry::radians_to_degrees(angle) + 45) / 90;
  return ((direction % 4) + 4) % 4;
}

/**
 * \brief Returns true if the object is about to try to move.
 *
 * This function returns true if x_move is not equal to zero
 * and next_move_date_x is past, or the same thing for y.
 *
 * \return true if the entity is about to try to move
 */
bool StraightMovement::has_to_move_now() const {

  uint64_t now = System::now_ns();

  return (x_move != 0 && now >= next_move_date_x)
    || (y_move != 0 && now >= next_move_date_y);
}

/**
 * \brief Suspends or resumes the movement.
 *
 * This function is called by the entity when the game is suspended or resumed.
 *
 * \param suspended true to suspend the movement, false to resume it
 */
void StraightMovement::set_suspended(bool suspended) {

  Movement::set_suspended(suspended);

  if (!suspended) {

    // recalculate the next move date
    if (get_when_suspended_ns() != 0) {
      uint64_t diff = System::now_ns() - get_when_suspended_ns();
      next_move_date_x += diff;
      next_move_date_y += diff;
    }
  }
}

/**
 * \brief Returns whether the movement adjusts its trajectory when
 * an obstacle is reached.
 * \return true if the movement is smooth
 */
bool StraightMovement::is_smooth() const {
  return this->smooth;
}

/**
 * \brief Sets whether the movement adjusts its trajectory when
 * an obstacle is reached.
 * \param smooth true if the movement is smooth
 */
void StraightMovement::set_smooth(bool smooth) {
  this->smooth = smooth;
}

/**
 * @brief Updates the x and y coordinates of one step
 * in the smooth case.
 */
void StraightMovement::update_smooth_xy() {
  SOL_PFUN();
  // Save the current coordinates.
  Point old_xy = get_xy();

  uint64_t now = System::now_ns();
  bool x_move_now = x_move != 0 && now >= next_move_date_x;
  bool y_move_now = y_move != 0 && now >= next_move_date_y;

  if (x_move_now) {
    // it's time to make an x move

    if (y_move_now) {
      // but it's also time to make a y move

      if (next_move_date_x <= next_move_date_y) {
        // x move first
        update_smooth_x();
        if (now >= next_move_date_y) {
          update_smooth_y();
        }
      }
      else {
        // y move first
        update_smooth_y();
        if (now >= next_move_date_x) {
          update_smooth_x();
        }
      }
    }
    else {
      update_smooth_x();
    }
  }
  else {
    update_smooth_y();
  }

  if (!is_suspended() && get_entity() != nullptr && !finished) {

    // the movement was successful if the entity's coordinates have changed
    // and the movement was not stopped
    bool success = (get_xy() != old_xy)
        && (x_move != 0 || y_move != 0);

    if (!success) {
      notify_obstacle_reached();
    }
  }

}

/**
 * \brief Updates the x position of the entity if it wants to move
 * (smooth version).
 */
void StraightMovement::update_smooth_x() {

  if (x_move != 0) {  // The entity wants to move on x.

    // By default, next_move_date_x will be incremented by x_delay,
    // unless we modify below the movement in such a way that the
    // x speed needs to be fixed.

    bool did_increment = false;
    auto increment_next_move_date = [&](uint64_t incr) {
      did_increment = true;
      next_move_date_x += incr;
    };

    if (!test_collision_with_obstacles(x_move, 0)) {

      if (y_move != 0 && test_collision_with_obstacles(x_move, y_move)) {
        // If there is also a y move, and if this y move is illegal,
        // we still allow the x move and we give it all the speed.
        increment_next_move_date(1000000000.0 / get_speed());
      } else {
        increment_next_move_date(x_delay);
      }

      translate_x(x_move);  // Make the move.
      x_blocked = false;
    }
    else {
      x_blocked = true;
      if (y_move == 0) {
        // The move on x is not possible and there is no y move:
        // let's try to add a move on y to make a diagonal move,
        // but only if the wall is really diagonal: otherwise, the hero
        // could bypass sensors.

        if (!test_collision_with_obstacles(x_move, 1)    // Can move diagonally and:
            && (test_collision_with_obstacles(0, -1) ||  // the wall is really diagonal
                test_collision_with_obstacles(0, 1))     // or we don't have a choice anyway.
        ) {
          increment_next_move_date(x_delay * Geometry::SQRT_2);
          translate_xy(x_move, 1);
        }
        else if (!test_collision_with_obstacles(x_move, -1)
            && (test_collision_with_obstacles(0, 1) ||
                test_collision_with_obstacles(0, -1))
        ) {
          increment_next_move_date(x_delay * Geometry::SQRT_2);
          translate_xy(x_move, -1);
        }
        else {
          // The diagonal moves didn't work either.
          // So we look for a place (up to 8 pixels up and down)
          // where the required move would be allowed.
          // If we find a such place, then we move towards this place.

          bool moved = false;
          for (int i = 1; i <= 8 && !moved; i++) {

            if (!test_collision_with_obstacles(x_move, i) && !test_collision_with_obstacles(0, 1)) {
              translate_y(1);
              moved = true;
            }
            else if (!test_collision_with_obstacles(x_move, -i) && !test_collision_with_obstacles(0, -1)) {
              translate_y(-1);
              moved = true;
            }
          }
          increment_next_move_date(x_delay);
        }
      }
      else {
        // The move on x is not possible, but there is also a vertical move.
        if (!test_collision_with_obstacles(0, y_move)) {
          // Do the vertical move right now, don't wait uselessly.
          update_smooth_y();
          y_blocked = true;
        }
        else {
          // The x move is not possible and neither is the y move.
          // Last chance: do both x and y moves in one step.
          // This case is only necessary in narrow diagonal passages.
          // We do it as a last resort, because we want separate x and y
          // steps whenever possible: otherwise, the hero could bypass sensors.
          if (!test_collision_with_obstacles(x_move, y_move)) {
            next_move_date_y += y_delay;  // Delay the next update_smooth_y() since we just replaced it.
            translate_xy(x_move, y_move);
          }
        }
      }
    }
    // Increment anyway if it wasn't done (in case the move was impossible.
    if (not did_increment) {
      increment_next_move_date(x_delay);
    }
  }
}

/**
 * \brief Updates the y position of the entity if it wants to move
 * (smooth version).
 */
void StraightMovement::update_smooth_y() {
  if (y_move != 0) {  // The entity wants to move on y.

    // By default, next_move_date_y will be incremented by y_delay,
    // unless we modify the movement in such a way that the
    // y speed needs to be fixed.

    bool did_increment = false;
    auto increment_next_move_date = [&](uint64_t incr) {
      next_move_date_y += incr;
      did_increment = true;
    };

    if (!test_collision_with_obstacles(0, y_move)) {
      //Doing this before to fix the speed
      if (x_move != 0 && test_collision_with_obstacles(x_move, y_move)) {
        // If there is also an x move, and if this x move is illegal,
        // we still allow the y move and we give it all the speed.
        increment_next_move_date(1000000000.0 / get_speed());
      } else {
        increment_next_move_date(y_delay);
      }
      translate_y(y_move);  // Make the move.
      y_blocked = false;
    }
    else {
      y_blocked = true;
      if (x_move == 0) {
        // The move on y is not possible and there is no x move:
        // let's try to add a move on x to make a diagonal move,
        // but only if the wall is really diagonal: otherwise, the hero
        // could bypass sensors.

        if (!test_collision_with_obstacles(1, y_move)    // Can move diagonally and:
            && (test_collision_with_obstacles(-1, 0) ||  // the wall is really diagonal
                test_collision_with_obstacles(1, 0))     // or we don't have a choice anyway.
        ) {
          increment_next_move_date(y_delay * Geometry::SQRT_2);  // Fix the speed.
          translate_xy(1, y_move);
        }
        else if (!test_collision_with_obstacles(-1, y_move)
            && (test_collision_with_obstacles(1, 0) ||
                test_collision_with_obstacles(-1, 0))
        ) {
          increment_next_move_date(y_delay * Geometry::SQRT_2);
          translate_xy(-1, y_move);
        }
        else {
          // The diagonal moves didn't work either.
          // So we look for a place (up to 8 pixels on the left and on the right)
          // where the required move would be allowed.
          // If we find a such place, then we move towards this place.


          bool moved = false;
          for (int i = 1; i <= 8 && !moved; i++) {

            if (!test_collision_with_obstacles(i, y_move) && !test_collision_with_obstacles(1, 0)) {

              translate_x(1);
              moved = true;
            }
            else if (!test_collision_with_obstacles(-i, y_move) && !test_collision_with_obstacles(-1, 0)) {
              translate_x(-1);
              moved = true;
            }
          }
          increment_next_move_date(y_delay);
        }
      }
      else {
        // The move on y is not possible, but there is also a horizontal move.
        if (!test_collision_with_obstacles(x_move, 0)) {
          // Do the horizontal move right now, don't wait uselessly.
          update_smooth_x();
          x_blocked = true;
        }
        else {
          // The y move is not possible and neither is the x move.
          // Last chance: do both x and y moves in one step.
          // This case is only necessary in narrow diagonal passages.
          // We do it as a last resort, because we want separate x and y
          // steps whenever possible: otherwise, the hero could bypass sensors.
          if (!test_collision_with_obstacles(x_move, y_move)) {
            next_move_date_x += x_delay;  // Delay the next update_smooth_x() since we just replaced it.
            translate_xy(x_move, y_move);
          }
        }
      }
    }
    // Increment anyway if it wasn't done (in case the move was impossible).
    if (not did_increment) {
      increment_next_move_date(y_delay);
    }
  }
}

/**
 * @brief Updates the x and y coordinates of one step
 * in the non-smooth case.
 */
void StraightMovement::update_non_smooth_xy() {
  SOL_PFUN();
  // Save the current coordinates.
  Point old_xy = get_xy();

  uint64_t now = System::now_ns();
  bool x_move_now = x_move != 0 && now >= next_move_date_x;
  bool y_move_now = y_move != 0 && now >= next_move_date_y;

  if (x_move_now) {
    // it's time to make an x move

    if (y_move_now) {
      // but it's also time to make a y move

      next_move_date_x += x_delay;
      next_move_date_y += y_delay;
      if (!test_collision_with_obstacles(x_move, y_move)) {
        translate_xy(x_move, y_move);
      }
    }
    else {
      next_move_date_x += x_delay;
      if (!test_collision_with_obstacles(x_move, 0)) {
        translate_x(x_move);
      }

    }
  }
  else if (y_move != 0) {
    // it's time to make a y move (and there is no x move to make).
    // The y_move != 0 guard matters: without it, this branch used to run
    // even when the movement was already fully stopped (x_move == y_move
    // == 0), calling translate_y(0). That no-op translate still fires
    // notify_position_changed(), which for TargetMovement can re-trigger
    // check_target_reached() -> stop() on every single catch-up iteration
    // of update()'s while loop below, repeatedly flipping `finished` back
    // to false (see set_dim_speed()) and never letting that loop refresh
    // x_move_now/y_move_now -> infinite loop. Keep this guard.
    next_move_date_y += y_delay;
    if (!test_collision_with_obstacles(0, y_move)) {
      translate_y(y_move);
    }

  }

  if (!is_suspended() &&
      get_entity() != nullptr &&
      !finished) {
    // the movement was successful if the entity's coordinates have changed
    // and the movement was not stopped
    bool success = (get_xy() != old_xy)
        && (x_move != 0 || y_move != 0);

    if (!success) {
      notify_obstacle_reached();
    }
  }

}

/**
 * \brief Updates the position of the object controlled by this movement.
 *
 * This function is called repeatedly.
 */
void StraightMovement::update() {
  SOL_PFUN();
  if (!is_suspended()) {

    uint64_t now = System::now_ns();
    bool x_move_now = x_move != 0 && now >= next_move_date_x;
    bool y_move_now = y_move != 0 && now >= next_move_date_y;

    while (x_move_now || y_move_now) { // while it's time to move

      if (is_smooth()) {
        update_smooth_xy();
      }
      else {
        update_non_smooth_xy();
      }

      now = System::now_ns();

      // Note: x_move_now/y_move_now are only refreshed in the else branch
      // below. If this if-branch keeps being taken on every iteration
      // (which happens if `finished` keeps flipping back to false - see
      // set_dim_speed() - while initial_xy stays put at max_distance),
      // those flags stay stuck at their last (possibly stale-true) value
      // forever and this loop never exits. update_smooth_xy() and
      // update_non_smooth_xy() must never call translate_x/y/xy (and
      // thus notify_position_changed()) when the corresponding move is
      // actually 0, or a harmless repeated stop() can trigger exactly
      // that.
      if (!finished &&
          max_distance != 0 &&
          Geometry::get_distance(initial_xy, get_xy()) >= max_distance) {
        set_finished();
      }
      else {
        x_move_now = x_move != 0 && now >= next_move_date_x;
        y_move_now = y_move != 0 && now >= next_move_date_y;
      }
    }
  }

  // Do this at last so that Movement::update() knows whether we are finished.
  Movement::update();
}

/**
 * \brief Returns the name identifying this type in Lua.
 * \return the name identifying this type in Lua
 */
const std::string& StraightMovement::get_lua_type_name() const {
  return LuaContext::movement_straight_module_name;
}

}

