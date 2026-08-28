/*
 * Copyright (C) 2006-2026 Christopho, Solarus - http://www.solarus-games.org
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
#include "solarus/audio/AudioContext.h"
#include "solarus/audio/Sound.h"
#include "solarus/audio/SoundBuffer.h"
#include "solarus/core/Game.h"
#include "solarus/core/Map.h"
#include "solarus/core/ResourceProvider.h"
#include "solarus/entities/Camera.h"
#include "solarus/entities/Entities.h"
#include "solarus/entities/Speaker.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include <algorithm>
#include <cmath>

namespace Solarus {

/**
 * \brief Constructor.
 * \param name Name of the entity.
 * \param layer Layer of the entity.
 * \param xy Coordinates where to create the entity.
 * \param sound_id Id of the sound to play.
 * \param looped \c true to play the sound in a loop.
 * \param inner_radius Distance from the camera below which the sound is at full volume.
 * \param outer_radius Distance from the camera beyond which the sound is silent.
 * \param gain Extra volume multiplier in [0.0, 1.0].
 */
Speaker::Speaker(
    const std::string& name,
    int layer,
    const Point& xy,
    const std::string& sound_id,
    bool looped,
    int inner_radius,
    int outer_radius,
    double gain):
  Entity(name, 0, layer, xy, Size(16, 16)),
  sound_id(sound_id),
  looped(looped),
  inner_radius(inner_radius),
  outer_radius(outer_radius),
  gain(gain) {

  set_origin(8, 8);
}

/**
 * \brief Returns the type of entity.
 * \return The type of entity.
 */
EntityType Speaker::get_type() const {
  return ThisType;
}

/**
 * \brief Returns whether this entity is an obstacle for another one.
 * \return \c false: a speaker never blocks anything.
 */
bool Speaker::is_obstacle_for(Entity& /* other */) {
  return false;
}

/**
 * \brief Returns the id of the sound played by this speaker.
 */
const std::string& Speaker::get_sound_id() const {
  return sound_id;
}

/**
 * \brief Sets the sound played by this speaker.
 *
 * If a sound is currently playing, it is replaced by the new one
 * immediately, preserving the paused state.
 *
 * \param sound_id Id of the sound to play.
 */
void Speaker::set_sound_id(const std::string& sound_id) {

  if (this->sound_id == sound_id) {
    return;
  }

  const bool was_active = (sound != nullptr);
  const bool was_paused = was_active && sound->is_paused();
  if (was_active) {
    stop();
  }

  this->sound_id = sound_id;

  if (was_active) {
    start();
    if (was_paused) {
      set_paused(true);
    }
  }
}

/**
 * \brief Returns whether this speaker plays its sound in a loop.
 */
bool Speaker::is_looped() const {
  return looped;
}

/**
 * \brief Returns the distance from the camera below which the sound is at full volume.
 */
int Speaker::get_inner_radius() const {
  return inner_radius;
}

/**
 * \brief Sets the distance from the camera below which the sound is at full volume.
 * \param inner_radius The new inner radius.
 */
void Speaker::set_inner_radius(int inner_radius) {
  this->inner_radius = inner_radius;
}

/**
 * \brief Returns the distance from the camera beyond which the sound is silent.
 */
int Speaker::get_outer_radius() const {
  return outer_radius;
}

/**
 * \brief Sets the distance from the camera beyond which the sound is silent.
 * \param outer_radius The new outer radius.
 */
void Speaker::set_outer_radius(int outer_radius) {
  this->outer_radius = outer_radius;
}

/**
 * \brief Returns the extra volume multiplier applied to this speaker's sound.
 */
double Speaker::get_gain() const {
  return gain;
}

/**
 * \brief Sets the extra volume multiplier applied to this speaker's sound.
 * \param gain The new gain, in [0.0, 1.0].
 */
void Speaker::set_gain(double gain) {
  this->gain = gain;
}

/**
 * \brief Notifies this entity that the map has just started.
 */
void Speaker::notify_map_started(Map& map, const std::shared_ptr<Destination>& destination) {

  Entity::notify_map_started(map, destination);

  if (is_enabled()) {
    start();
  }
}

/**
 * \brief Notifies this entity that it was just enabled or disabled.
 * \param enabled \c true if the entity is now enabled.
 */
void Speaker::notify_enabled(bool enabled) {

  Entity::notify_enabled(enabled);

  if (!is_on_map() || !get_map().is_started()) {
    // The initial sound will be started by notify_map_started().
    return;
  }

  if (enabled) {
    start();
  }
  else {
    stop();
  }
}

/**
 * \brief Notifies this entity that it is about to be removed from the map.
 */
void Speaker::notify_being_removed() {

  stop();
  Entity::notify_being_removed();
}

/**
 * \brief Updates this entity.
 */
void Speaker::update() {

  Entity::update();

  if (sound == nullptr) {
    return;
  }

  if (sound->is_paused()) {
    // Don't touch spatialization or treat a paused sound as finished.
    return;
  }

  if (!sound->is_playing()) {
    // The sound reached its end on its own
    // (a manual stop() already clears the "sound" pointer,
    // so reaching this point means natural completion).
    const std::string finished_sound_id = sound_id;
    sound = nullptr;
    get_lua_context()->fire_entity_event(
        EntityType::SPEAKER, "on_playback_finished", *this, finished_sound_id);
    return;
  }

  update_spatialization();
}

/**
 * \brief Starts or resumes playing this speaker's sound.
 *
 * Does nothing if the sound is already playing, resumes it if it was
 * paused, or starts it from the beginning otherwise.
 */
void Speaker::start() {

  if (sound_id.empty()) {
    return;
  }

  if (sound != nullptr) {
    if (sound->is_paused()) {
      sound->set_paused(false);
    }
    return;
  }

  SoundBuffer& buffer = get_game().get_resource_provider().get_sound(sound_id);
  sound = Sound::create(buffer);
  sound->set_looped(looped);
  update_spatialization();
  AudioContext::get_context(AudioContext::MAP)->play_sound(sound);
}

/**
 * \brief Stops playing this speaker's sound if any.
 */
void Speaker::stop() {

  if (sound == nullptr) {
    return;
  }

  AudioContext::get_context(AudioContext::MAP)->stop_sound(sound);
  sound = nullptr;
}

/**
 * \brief Pauses or resumes this speaker's sound.
 * \param paused \c true to pause it, \c false to resume it.
 */
void Speaker::set_paused(bool paused) {

  if (sound == nullptr) {
    return;
  }

  sound->set_paused(paused);
}

/**
 * \brief Recomputes the volume and panning of the currently playing sound
 * from the distance and horizontal offset to the nearest camera.
 */
void Speaker::update_spatialization() {

  const Cameras& cameras = get_map().get_entities().get_cameras();
  if (cameras.empty()) {
    return;
  }

  const Point speaker_center = get_center_point();
  double nearest_distance = -1.0;
  int nearest_dx = 0;
  for (const CameraPtr& camera : cameras) {
    const Point camera_center = camera->get_center_point();
    const int dx = speaker_center.x - camera_center.x;
    const int dy = speaker_center.y - camera_center.y;
    const double distance = std::sqrt(static_cast<double>(dx * dx + dy * dy));
    if (nearest_distance < 0.0 || distance < nearest_distance) {
      nearest_distance = distance;
      nearest_dx = dx;
    }
  }

  double base_volume = 0.0;
  if (nearest_distance <= inner_radius) {
    base_volume = 100.0;
  }
  else if (outer_radius > inner_radius && nearest_distance < outer_radius) {
    base_volume = 100.0 * (outer_radius - nearest_distance) / (outer_radius - inner_radius);
  }
  const int volume = static_cast<int>(std::lround(base_volume * gain));

  double pan = 0.0;
  if (outer_radius > 0) {
    pan = std::min(1.0, std::max(-1.0, nearest_dx / static_cast<double>(outer_radius)));
  }

  sound->set_volume(volume);
  sound->set_pan(static_cast<float>(pan));
}

}
