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
#include "solarus/audio/Sound.h"
#include "solarus/hero/HeroSprites.h"
#include "solarus/core/Debug.h"
#include "solarus/core/Equipment.h"
#include "solarus/core/Game.h"
#include "solarus/core/Map.h"
#include "solarus/core/QuestFiles.h"
#include "solarus/core/System.h"
#include "solarus/entities/CarriedObject.h"
#include "solarus/entities/Hero.h"
#include "solarus/graphics/Sprite.h"
#include "solarus/graphics/SpriteAnimationSet.h"
#include "solarus/lua/LuaContext.h"
#include <algorithm>
#include <map>
#include <lua.hpp>
#include <sstream>

namespace Solarus {

/**
 * \brief Associates to each movement direction the possible directions of the hero's sprites.
 *
 * This array indicates the possible directions of the hero's animation (from 0 to 3, or -1 for no change)
 * for each movement direction.
 * Each combination of directional keys can be associated to one or two directions.
 * When one direction is specified (i.e. the second one is set to -1), the hero's sprite always takes
 * this direction.
 * When two directions are specified,
 * the hero sprite takes the first direction, unless it is already under the second one
 * (then it stays in the second one). This permits a natural behavior for diagonal directions.
 */
const int HeroSprites::animation_directions[][2] = {
  { 0, -1},  // right
  { 0,  1},  // right-up: right or up
  { 1, -1},  // up
  { 2,  1},  // left-up: left or up
  { 2, -1},  // left
  { 2,  3},  // left-down: left or down
  { 3, -1},  // down
  { 0,  3}   // right-down: right or down
};

/**
 * \brief Constructor.
 * \param hero the hero
 * \param equipment the equipment
 */
HeroSprites::HeroSprites(Hero& hero, Equipment& equipment):
  hero(hero),
  equipment(equipment) {
}

/**
 * \brief Returns the Lua context of the hero.
 * \return The Lua context.
 */
LuaContext& HeroSprites::get_lua_context() {
  return *hero.get_lua_context();
}

/**
 * \brief Loads (or reloads) the sprites and sounds of the hero and his
 * equipment.
 *
 * The sprites and sounds loaded may depend on his tunic, sword and shield as
 * specified in the savegame.
 * This function must be called at the game beginning
 * and as soon as the hero's equipment is changed.
 */
void HeroSprites::rebuild_equipment() {

  // Make the tunic sprite be the default one.
  hero.set_default_sprite_name("tunic");

  int animation_direction = -1;
  if (tunic_sprite != nullptr) {
    // Save the direction.
    animation_direction = tunic_sprite->get_current_direction();
  }

  // The hero's body.
  if (has_default_tunic_sprite) {
    set_tunic_sprite_id(get_default_tunic_sprite_id());
  }

  // The hero's sword.
  if (has_default_sword_sprite) {
    set_sword_sprite_id(get_default_sword_sprite_id());
  }

  if (has_default_sword_sound) {
    set_sword_sound_id(get_default_sword_sound_id());
  }

  if (has_default_sword_stars_sprite) {
    set_sword_stars_sprite_id(get_default_sword_stars_sprite_id());
  }

  // The hero's shield.
  if (has_default_shield_sprite) {
    set_shield_sprite_id(get_default_shield_sprite_id());
  }

  // The trail.
  if (trail_sprite != nullptr) {
    trail_sprite->stop_animation();
  }

  // Restore the animation direction.
  if (animation_direction != -1) {
    set_animation_direction(animation_direction);
  }
}

/**
 * \brief Returns the animation set id used for the tunic sprite.
 * \return The tunic sprite animation set id.
 */
const std::string& HeroSprites::get_tunic_sprite_id() const {

  return tunic_sprite_id;
}

/**
 * \brief Sets the animation set id to use for the tunic sprite.
 * \param sprite_id The tunic sprite animation set id.
 */
void HeroSprites::set_tunic_sprite_id(const std::string& sprite_id) {

  if (sprite_id == this->tunic_sprite_id) {
    return;
  }

  this->tunic_sprite_id = sprite_id;

  int order = -1;
  std::string animation;
  int direction = -1;
  if (tunic_sprite != nullptr) {
    // Delete the previous sprite, but save its animation and direction.
    animation = tunic_sprite->get_current_animation();
    direction = tunic_sprite->get_current_direction();
    order = hero.get_sprite_order(*tunic_sprite);
    hero.remove_sprite(*tunic_sprite);
    tunic_sprite = nullptr;
  }

  tunic_sprite = hero.create_sprite(sprite_id, "tunic", order);
  tunic_sprite->enable_pixel_collisions();
  if (!animation.empty()) {
    set_tunic_animation(animation);
    tunic_sprite->set_current_direction(direction);
  }

  has_default_tunic_sprite = (sprite_id == get_default_tunic_sprite_id());

  // Synchronize other sprites to the new tunic sprite.
  if (sword_sprite != nullptr) {
    sword_sprite->set_synchronized_to(tunic_sprite);
  }
  if (shield_sprite != nullptr) {
    shield_sprite->set_synchronized_to(tunic_sprite);
  }
}

/**
 * \brief Returns the animation set id of the default tunic sprite.
 *
 * The default tunic sprite id is "hero/tunicX" where X is the tunic level.
 *
 * \return The default tunic sprite animation set id.
 */
std::string HeroSprites::get_default_tunic_sprite_id() const {

  const int tunic_level = equipment.get_ability(Ability::TUNIC);
  std::ostringstream oss;
  oss << "hero/tunic" << tunic_level;
  return oss.str();
}

/**
 * \brief Returns the animation set id used for the sword sprite.
 * \return The sword sprite animation set id.
 */
const std::string& HeroSprites::get_sword_sprite_id() const {

  return sword_sprite_id;
}

/**
 * \brief Sets the animation set id to use for the sword sprite.
 * \param sprite_id The sword sprite animation set id.
 * An empty string means no sword sprite.
 */
void HeroSprites::set_sword_sprite_id(const std::string& sprite_id) {

  if (sprite_id == this->sword_sprite_id) {
    return;
  }

  this->sword_sprite_id = sprite_id;

  int order = -1;
  std::string animation;
  int direction = -1;
  if (sword_sprite != nullptr) {
    // Delete the previous sprite, but save its animation and direction.
    if (sword_sprite->is_animation_started()) {
      animation = sword_sprite->get_current_animation();
      direction = sword_sprite->get_current_direction();
    }
    order = hero.get_sprite_order(*sword_sprite);
    hero.remove_sprite(*sword_sprite);
    sword_sprite = nullptr;
  }

  if (!sprite_id.empty()) {
    // There is a sword sprite specified.
    sword_sprite = hero.create_sprite(sprite_id, "sword", order);
    sword_sprite->enable_pixel_collisions();
    sword_sprite->set_synchronized_to(tunic_sprite);
    if (animation.empty()) {
      sword_sprite->stop_animation();
    }
    else {
      sword_sprite->set_current_animation(animation);
      sword_sprite->set_current_direction(direction);
    }
  }

  has_default_sword_sprite = (sprite_id == get_default_sword_sprite_id());
}

/**
 * \brief Returns the animation set id used for the sword stars sprite.
 * \return The sword stars sprite animation set id.
 */
const std::string& HeroSprites::get_sword_stars_sprite_id() const {

  return sword_stars_sprite_id;
}

/**
 * \brief Sets the animation set id to use for the sword stars sprite.
 * \param sprite_id The sword stars sprite animation set id.
 * An empty string means no sword stars sprite.
 */
void HeroSprites::set_sword_stars_sprite_id(const std::string& sprite_id) {

  if (sprite_id == this->sword_stars_sprite_id) {
    return;
  }

  this->sword_stars_sprite_id = sprite_id;

  int order = -1;
  std::string animation;
  int direction = -1;
  if (sword_stars_sprite != nullptr) {
    // Delete the previous sprite, but save its animation and direction.
    if (sword_stars_sprite->is_animation_started()) {
      animation = sword_stars_sprite->get_current_animation();
      direction = sword_stars_sprite->get_current_direction();
    }
    order = hero.get_sprite_order(*sword_stars_sprite);
    hero.remove_sprite(*sword_stars_sprite);
    sword_stars_sprite = nullptr;
  }

  if (!sprite_id.empty() && sprite_exists(sprite_id)) {
    // There is a sword stars sprite specified and its file exists.
    sword_stars_sprite = hero.create_sprite(sprite_id, "sword_stars", order);
    if (animation.empty()) {
      sword_stars_sprite->stop_animation();
    }
    else {
      sword_stars_sprite->set_current_animation(animation);
      sword_stars_sprite->set_current_direction(direction);
    }
  }

  has_default_sword_stars_sprite = (sprite_id == get_default_sword_stars_sprite_id());
}

/**
 * \brief Returns the animation set id of the default sword sprite.
 *
 * The default sword sprite id is "hero/swordX" where X is the sword level,
 * or no sprite if the sword level is 0.
 *
 * \return The default sword sprite animation set id.
 */
std::string HeroSprites::get_default_sword_sprite_id() const {

  const int sword_level = equipment.get_ability(Ability::SWORD);
  if (sword_level == 0) {
    return "";
  }

  std::ostringstream oss;
  oss << "hero/sword" << sword_level;
  return oss.str();
}

/**
 * \brief Returns the animation set id of the default sword stars sprite.
 *
 * The default sword stars sprite id is "hero/sword_starsX" where X is the
 * sword level, or "hero/sword_stars1" if the sword level is 0 (the sprite
 * is created anyway, just kept invisible, so that the hero's bounding box
 * always accounts for it).
 *
 * \return The default sword stars sprite animation set id.
 */
std::string HeroSprites::get_default_sword_stars_sprite_id() const {

  // TODO make this sprite depend on the sword sprite: sword_sprite_id + "_stars"
  const int sword_level = std::max(equipment.get_ability(Ability::SWORD), 1);

  std::ostringstream oss;
  oss << "hero/sword_stars" << sword_level;
  return oss.str();
}

/**
 * \brief Returns the id of the sound played when using the sword.
 * \return The sword sound id.
 */
const std::string& HeroSprites::get_sword_sound_id() const {

  return sword_sound_id;
}

/**
 * \brief Sets the sound to play when using the sword.
 * \param sound_id The sword sound id.
 * An empty string means no sword sound.
 */
void HeroSprites::set_sword_sound_id(const std::string& sound_id) {

  if (sound_id == this->sword_sound_id) {
    return;
  }

  this->sword_sound_id = sound_id;

  has_default_sword_sound = (sound_id == get_default_sword_sound_id());
}

/**
 * \brief Returns the id of default sound to play when using the sword.
 *
 * The default sword sound is "swordX" where X is the sword level,
 * or no sound if the sword level is 0.
 *
 * \return The default sword sound id.
 */
std::string HeroSprites::get_default_sword_sound_id() const {

  const int sword_level = equipment.get_ability(Ability::SWORD);
  if (sword_level == 0) {
    return "";
  }

  std::ostringstream oss;
  oss << "sword" << sword_level;
  return oss.str();
}

/**
 * \brief Returns the animation set id used for the shield sprite.
 * \return The shield sprite animation set id.
 */
const std::string& HeroSprites::get_shield_sprite_id() const {

  return shield_sprite_id;
}

/**
 * \brief Sets the animation set id to use for the shield sprite.
 * \param sprite_id The shield sprite animation set id.
 * An empty string means no sword sprite.
 */
void HeroSprites::set_shield_sprite_id(const std::string& sprite_id) {

  if (sprite_id == this->shield_sprite_id) {
    return;
  }

  this->shield_sprite_id = sprite_id;

  int order = -1;
  std::string animation;
  int direction = -1;
  if (shield_sprite != nullptr) {
    // Delete the previous sprite, but save its animation and direction.
    if (shield_sprite->is_animation_started()) {
      animation = shield_sprite->get_current_animation();
      direction = shield_sprite->get_current_direction();
    }
    order = hero.get_sprite_order(*shield_sprite);
    hero.remove_sprite(*shield_sprite);
    shield_sprite = nullptr;
  }

  if (!sprite_id.empty()) {
    // There is a shield sprite specified.
    shield_sprite = hero.create_sprite(sprite_id, "shield", order);
    shield_sprite->set_synchronized_to(tunic_sprite);
    if (animation.empty()) {
      shield_sprite->stop_animation();
    }
    else {
      shield_sprite->set_current_animation(animation);
      shield_sprite->set_current_direction(direction);
    }
  }

  has_default_shield_sprite = (sprite_id == get_default_shield_sprite_id());
}

/**
 * \brief Returns the animation set id of the default shield sprite.
 *
 * The default shield sprite id is "hero/shieldX" where X is the shield level,
 * or no shield if the sword level is 0.
 *
 * \return The default shield sprite animation set id.
 */
std::string HeroSprites::get_default_shield_sprite_id() const {

  const int shield_level = equipment.get_ability(Ability::SHIELD);
  if (shield_level == 0) {
    return "";
  }

  std::ostringstream oss;
  oss << "hero/shield" << shield_level;
  return oss.str();
}

/**
 * \brief Returns the animation set id used for the shadow sprite.
 * \return The shadow sprite animation set id.
 */
const std::string& HeroSprites::get_shadow_sprite_id() const {

  return shadow_sprite_id;
}

/**
 * \brief Sets the animation set id to use for the shadow sprite.
 * \param sprite_id The shadow sprite animation set id.
 * An empty string means no shadow sprite.
 */
void HeroSprites::set_shadow_sprite_id(const std::string& sprite_id) {

  if (sprite_id == this->shadow_sprite_id) {
    return;
  }

  this->shadow_sprite_id = sprite_id;

  int order = -1;
  if (shadow_sprite != nullptr) {
    order = hero.get_sprite_order(*shadow_sprite);
    hero.remove_sprite(*shadow_sprite);
    shadow_sprite = nullptr;
  }

  if (!sprite_id.empty() && sprite_exists(sprite_id)) {
    // There is a shadow sprite specified and its file exists.
    shadow_sprite = hero.create_sprite(sprite_id, "shadow", order);
    shadow_sprite->stop_animation();
  }

  has_default_shadow_sprite = (sprite_id == "entities/shadow");
}

/**
 * \brief Returns the animation set id used for the trail sprite.
 * \return The trail sprite animation set id.
 */
const std::string& HeroSprites::get_trail_sprite_id() const {

  return trail_sprite_id;
}

/**
 * \brief Sets the animation set id to use for the trail sprite.
 * \param sprite_id The trail sprite animation set id.
 * An empty string means no trail sprite.
 */
void HeroSprites::set_trail_sprite_id(const std::string& sprite_id) {

  if (sprite_id == this->trail_sprite_id) {
    return;
  }

  this->trail_sprite_id = sprite_id;

  int order = -1;
  if (trail_sprite != nullptr) {
    order = hero.get_sprite_order(*trail_sprite);
    hero.remove_sprite(*trail_sprite);
    trail_sprite = nullptr;
  }

  if (!sprite_id.empty() && sprite_exists(sprite_id)) {
    // There is a trail sprite specified and its file exists.
    trail_sprite = hero.create_sprite(sprite_id, "trail", order);
    trail_sprite->stop_animation();
  }

  has_default_trail_sprite = (sprite_id == "hero/trail");
}

/**
 * \brief Returns whether the sword is currently displayed on the screen.
 * \return true if the sword is currently displayed on the screen
 */
bool HeroSprites::is_sword_visible() const {
  return equipment.has_ability(Ability::SWORD)
      && sword_sprite != nullptr
      && sword_sprite->is_animation_started();
}

/**
 * \brief Returns whether the stars of the sword are currently displayed on the screen.
 * \return true if the stars of the sword are currently displayed on the screen
 */
bool HeroSprites::is_sword_stars_visible() const {
  return equipment.has_ability(Ability::SWORD)
      && sword_stars_sprite != nullptr
      && sword_stars_sprite->is_animation_started();
}

/**
 * \brief Returns whether the shield is currently displayed on the screen.
 * \return true if the shield is currently displayed on the screen
 */
bool HeroSprites::is_shield_visible() const {
  return equipment.has_ability(Ability::SHIELD)
      && shield_sprite != nullptr
      && shield_sprite->is_animation_started();
}

/**
 * \brief Returns whether the trail of dust is currently displayed.
 * \return true if the trail of dust is currently displayed
 */
bool HeroSprites::is_trail_visible() const {
  return trail_sprite != nullptr &&
           trail_sprite->is_animation_started();
}

/**
 * \brief Returns whether a special ground is displayed under the hero.
 * \return true if a ground is currently visible under the hero
 */
bool HeroSprites::is_ground_visible() const {
  return hero.is_ground_visible()
      && ground_sprite != nullptr
      && ground_sprite->is_animation_started();
}

/**
 * \brief Stops displaying the sword and the sword stars (if any).
 */
void HeroSprites::stop_displaying_sword() {

  if (is_sword_visible()) {
    sword_sprite->stop_animation();
  }
  stop_displaying_sword_stars();
}

/**
 * \brief Stops displaying the sword stars (if any).
 */
void HeroSprites::stop_displaying_sword_stars() {

  if (is_sword_stars_visible()) {
    sword_stars_sprite->stop_animation();
  }
}

/**
 * \brief Stops displaying the shield (if any).
 */
void HeroSprites::stop_displaying_shield() {

  if (equipment.has_ability(Ability::SHIELD) &&
      shield_sprite != nullptr) {
    shield_sprite->stop_animation();
  }
}

/**
 * \brief Stops displaying the trail (if any).
 */
void HeroSprites::stop_displaying_trail() {
  if (trail_sprite != nullptr) {
    trail_sprite->stop_animation();
  }
}

/**
 * \brief Makes the hero blink for a while.
 * \param duration Delay before stopping blinking.
 * 0 means infinite.
 */
void HeroSprites::blink(uint32_t duration) {

  const uint32_t blink_delay = 50;

  blinking = true;
  tunic_sprite->set_blinking(blink_delay);

  if (equipment.has_ability(Ability::SHIELD)) {
    shield_sprite->set_blinking(blink_delay);
  }
  if (equipment.has_ability(Ability::SWORD)) {
    sword_sprite->set_blinking(blink_delay);
  }
  if (trail_sprite != nullptr) {
    trail_sprite->set_blinking(blink_delay);
  }

  if (duration == 0) {
    // No end date.
    end_blink_date = 0;
  }
  else {
    end_blink_date = System::now_ms() + duration;
  }
}

/**
 * \brief Stops making the hero's sprites blink.
 */
void HeroSprites::stop_blinking() {

  blinking = false;
  end_blink_date = 0;

  tunic_sprite->set_blinking(0);

  if (equipment.has_ability(Ability::SHIELD)) {
    shield_sprite->set_blinking(0);
  }
  if (equipment.has_ability(Ability::SWORD)) {
    sword_sprite->set_blinking(0);
  }
  if (trail_sprite != nullptr) {
    trail_sprite->set_blinking(0);
  }
}

/**
 * \brief Returns whether the hero's sprites are currently blinking.
 * \return \c true if the hero's sprites are currently blinking.
 */
bool HeroSprites::is_blinking() const {
  return blinking;
}

/**
 * \brief Sets a rectangle of the map where the drawing of the hero's sprite will be restricted to.
 *
 * A (0,0,0,0) rectangle means that the sprite is not restricted to a subarea of the map.
 *
 * \param clipping_rectangle a subarea of the map to restrict the drawing to
 */
void HeroSprites::set_clipping_rectangle(const Rectangle& clipping_rectangle) {
  this->clipping_rectangle = clipping_rectangle;
}

/**
 * \brief Returns whether the sprites have currently a walking animation.
 * \return true if the sprites are walking
 */
bool HeroSprites::is_walking() const {
  return walking;
}

/**
 * \brief Returns the direction of the hero's sprites.
 *
 * It is different from the movement direction.
 *
 * \return the direction of the sprites (0 to 3)
 */
int HeroSprites::get_animation_direction() const {
  return tunic_sprite->get_current_direction();
}

/**
 * \brief Returns the direction of the hero's sprites.
 *
 * It is different from the movement direction.
 *
 * \return the direction of the sprites (0 to 7, except diagonal directions)
 */
int HeroSprites::get_animation_direction8() const {
  return get_animation_direction() * 2;
}

/**
 * \brief Returns the direction that the hero's sprites should take.
 *
 * This function returns the direction that the hero's sprites should take depending on the direction wanted
 * by the player and the real movement direction.
 * For diagonal directions, the direction returned depends
 * on the current real direction of the hero's sprites.
 *
 * \param keys_direction the direction defined by the combination of directional keys pressed (0 to 7),
 * or -1 if this is not a valid direction
 * \param real_movement_direction the direction of the hero's actual movement (may be different from keys_direction)
 * \return the direction of the sprites corresponding to these arrows (0 to 3),
 * or -1 if the directional keys combination is illegal
 */
int HeroSprites::get_animation_direction(
    int keys_direction, int real_movement_direction) const {

  int result;

  if (keys_direction == -1) {
    // the player is not pressing a valid combination of directional keys: don't change the sprite's direction
    result = -1;
  }
  else if (keys_direction % 2 == 0) {
    // the player is pressing only one of the four main directions
    // (i.e. he is not trying to make a diagonal move, even if the real movement is diagonal)
    // we just give the sprite this direction
    result = keys_direction / 2;
  }
  // the movement is diagonal: we have to choose between two directions
  else if (animation_directions[real_movement_direction][1] == get_animation_direction()) {
    // we choose the second direction if it was already the sprite's direction
    result = animation_directions[real_movement_direction][1];
  }
  else {
    // otherwise we choose the first direction
    result = animation_directions[real_movement_direction][0];
  }

  return result;
}

/**
 * \brief Changes the direction of the hero's sprites.
 *
 * It is different from the movement direction.
 *
 * \param direction the direction to set (0 to 3)
 */
void HeroSprites::set_animation_direction(int direction) {

  SOLARUS_REQUIRE(direction >= 0 && direction < 4,
    "Invalid direction for set_animation_direction");

  if (tunic_sprite != nullptr) {
    tunic_sprite->set_current_direction(direction);
  }

  if (is_sword_visible()) {
    sword_sprite->set_current_direction(direction);
  }

  if (is_sword_stars_visible()) {
    sword_stars_sprite->set_current_direction(direction);
  }

  if (is_shield_visible()) {
    shield_sprite->set_current_direction(direction);
  }

  if (is_trail_visible()) {
    trail_sprite->set_current_direction(direction);
  }

  if (lifted_item != nullptr) {
    const SpritePtr& sprite = lifted_item->get_sprite();
    if (sprite != nullptr) {
      sprite->restart_animation();
      if (direction < sprite->get_nb_directions()) {
        sprite->set_current_direction(direction);
      }
    }
    const SpritePtr& shadow_sprite = lifted_item->get_sprite("shadow");
    if (shadow_sprite != nullptr && direction < shadow_sprite->get_nb_directions()) {
      shadow_sprite->set_current_direction(direction);
    }
  }
}

/**
 * \brief Changes the direction of the hero's sprites.
 *
 * The direction specified is one of the 8 possible movement directions of the hero.
 * The hero's sprites only have four directions, so when
 * the specified direction is a diagonal one,
 * one of the two closest main directions is picked.
 *
 * \param direction the movement direction (0 to 7)
 */
void HeroSprites::set_animation_direction8(int direction) {

  if (get_animation_direction() != animation_directions[direction][1]) {
    set_animation_direction(animation_directions[direction][0]);
  }
}

/**
 * \brief Returns whether the sprites animations are finished.
 * \return true if the animation is finished
 */
bool HeroSprites::is_animation_finished() const {
  return tunic_sprite->is_animation_finished();
}

/**
 * \brief Returns the current frame of the tunic sprite.
 * \return the current frame
 */
int HeroSprites::get_current_frame() const {
  return tunic_sprite->get_current_frame();
}

/**
 * \brief Saves the current direction of the the sprite.
 *
 * Call restore_animation_direction() to restore the direction saved here.
 */
void HeroSprites::save_animation_direction() {
  this->animation_direction_saved = get_animation_direction();
}

/**
 * \brief Restores the direction of the hero's sprite saved by the last
 * call to save_animation_direction().
 */
void HeroSprites::restore_animation_direction() {
  set_animation_direction(animation_direction_saved);
}

/**
 * \brief Updates the animation of the hero's sprites if necessary.
 */
void HeroSprites::update() {

  if (shadow_sprite != nullptr) {
    if (hero.is_shadow_visible()) {
      if (!shadow_sprite->is_animation_started()) {
        shadow_sprite->set_current_animation("big");
      }
      shadow_sprite->set_xy(hero.get_xy() - hero.get_displayed_xy());
    } else {
      if (shadow_sprite->is_animation_started()) {
        shadow_sprite->stop_animation();
      }
    }
  }

  if (ground_sprite != nullptr && !hero.is_ground_visible()) {
    destroy_ground();
  }

  hero.update_sprites();

  // Blinking.
  if (is_blinking()
      && end_blink_date != 0
      && System::now_ms() >= end_blink_date) {
    stop_blinking();
  }

  // Lua callback.
  if (tunic_sprite->is_animation_finished() &&
      !animation_callback_ref.is_empty()) {
    animation_callback_ref.clear_and_call("hero animation callback");
  }
}

/**
 * \brief Called after sprites of the hero were drawn on the camera.
 * \param camera The camera where to draw.
 */
void HeroSprites::draw_on_map(Camera& camera) {
  hero.draw_sprites(camera, clipping_rectangle);

  if (lifted_item != nullptr) {
    lifted_item->draw(camera);
  }
}

/**
 * \brief Suspends or resumes the animation of the hero's sprites.
 *
 * This function is called when the hero is suspended or resumed.
 *
 * \param suspended \c true to suspend the hero's sprites, \c false to resume them.
 */
void HeroSprites::set_suspended(bool suspended) {

  hero.set_sprites_suspended(suspended);

  // Timer.
  uint32_t now = System::now_ms();
  if (suspended) {
    when_suspended = now;
  }
  else if (end_blink_date != 0) {
    end_blink_date += now - when_suspended;
  }
}

/**
 * \brief Returns whether a sprite animation set file exists in the quest.
 * \param animation_set_id Id of the sprite animation set to check.
 * \return \c true if the corresponding data file exists.
 */
bool HeroSprites::sprite_exists(const std::string& animation_set_id) const {
  return QuestFiles::data_file_exists("sprites/" + animation_set_id + ".dat");
}

/**
 * \brief Called when the hero it is being created on a map and the map is ready.
 */
void HeroSprites::notify_creating() {

  // Create sprites only now because some of them may be tileset dependent.
  // Built-in order:
  // Shadow, tunic, trail, ground, sword, sword stars, shield.
  hero.set_default_sprite_name("tunic");
  if (has_default_shadow_sprite) {
    // Only set it if Lua has not customized it already.
    set_shadow_sprite_id("entities/shadow");
  }
  if (has_default_tunic_sprite) {
    // Only set it if Lua has not customized it already.
    set_tunic_sprite_id(get_default_tunic_sprite_id());
  }
  if (has_default_trail_sprite) {
    // Only set it if Lua has not customized it already.
    set_trail_sprite_id("hero/trail");
  }
  create_ground(Ground::SHALLOW_WATER);
  if (ground_sprite != nullptr) {
    ground_sprite->stop_animation();
  }
  if (has_default_sword_sprite) {
    set_sword_sprite_id(get_default_sword_sprite_id());
  }
  if (has_default_shield_sprite) {
    set_shield_sprite_id(get_default_shield_sprite_id());
  }

  rebuild_equipment();
}

/**
 * \brief Notifies the hero's sprites that the tileset has just changed.
 */
void HeroSprites::notify_tileset_changed() {

  // Some sprites may be tileset dependent.
  if (lifted_item != nullptr) {
    lifted_item->notify_tileset_changed();
  }

  if (is_ground_visible()) {
    ground_sprite->set_tileset(hero.get_map().get_tileset());
  }
}

/**
 * \brief Restarts the animation of the hero's sprites.
 *
 * This function is called when the sprites have to
 * get back to their first frame.
 */
void HeroSprites::restart_animation() {

  tunic_sprite->restart_animation();

  if (is_sword_visible()) {
    sword_sprite->restart_animation();
  }

  if (is_sword_stars_visible()) {
    sword_stars_sprite->restart_animation();
  }

  if (is_shield_visible()) {
    shield_sprite->restart_animation();
  }

  if (is_trail_visible()) {
    trail_sprite->restart_animation();
  }

  if (is_ground_visible()) {
    ground_sprite->restart_animation();
  }
}

/**
 * \brief Sets whether the hero's sprite should keep playing their animation
 * when the game is suspended.
 * \param ignore_suspend true to make the sprites continue their animation even
 * when the game is suspended
 */
void HeroSprites::set_ignore_suspend(bool ignore_suspend) {

  tunic_sprite->set_ignore_suspend(ignore_suspend);

  if (is_sword_visible()) {
    sword_sprite->set_ignore_suspend(ignore_suspend);
  }

  if (is_sword_stars_visible()) {
    sword_stars_sprite->set_ignore_suspend(ignore_suspend);
  }

  if (is_shield_visible()) {
    shield_sprite->set_ignore_suspend(ignore_suspend);
  }

  if (is_trail_visible()) {
    trail_sprite->set_ignore_suspend(ignore_suspend);
  }

  if (is_ground_visible()) {
    ground_sprite->set_ignore_suspend(ignore_suspend);
  }
}

/**
 * \brief This function is called when the sprites take a "stopped" animation.
 *
 * It makes instructions common to all states having a "stopped" animation.
 * (e.g. free or carrying).
 */
void HeroSprites::set_animation_stopped_common() {

  if (is_ground_visible()
      && hero.get_ground_below() != Ground::SHALLOW_WATER) {
    ground_sprite->set_current_animation("stopped");
  }
  walking = false;
}

/**
 * \brief Starts the basic "stopped" animation of the hero's sprites.
 */
void HeroSprites::set_animation_stopped_normal() {

  set_animation_stopped_common();

  if (equipment.has_ability(Ability::SHIELD)) {

    set_tunic_state_animation("stopped_with_shield");
    if (shield_sprite != nullptr) {
      shield_sprite->set_current_animation("stopped");
      shield_sprite->set_current_direction(get_animation_direction());
    }
  }
  else {
    set_tunic_state_animation("stopped");
  }
  stop_displaying_sword();
  stop_displaying_trail();
}

/**
 * \brief Starts the "stopped" animation of the hero's sprites with the sword loading.
 */
void HeroSprites::set_animation_stopped_sword_loading() {

  set_animation_stopped_common();

  int direction = get_animation_direction();

  set_tunic_state_animation("sword_loading_stopped");
  sword_sprite->set_current_animation("sword_loading_stopped");
  sword_sprite->set_current_direction(direction);
  if (sword_stars_sprite != nullptr) {
    sword_stars_sprite->set_current_animation("loading");
    sword_stars_sprite->set_current_direction(direction);
  }

  if (equipment.has_ability(Ability::SHIELD) &&
      shield_sprite != nullptr) {
    shield_sprite->set_current_animation("sword_loading_stopped");
    shield_sprite->set_current_direction(direction);
  }
  stop_displaying_trail();
}

/**
 * \brief Starts the "stopped" animation with sprites that represent
 * the hero carrying something.
 *
 * If the hero actually carries an item, the carried object also takes a "stopped" animation.
 */
void HeroSprites::set_animation_stopped_carrying() {

  set_animation_stopped_common();
  set_tunic_state_animation("carrying_stopped");

  if (lifted_item != nullptr) {
    lifted_item->set_animation_stopped();
  }
  stop_displaying_trail();
}

/**
 * \brief Starts the "stopped" animation with sprites that represent
 * the hero swimming.
 */
void HeroSprites::set_animation_stopped_swimming() {

  set_animation_stopped_common();
  set_tunic_state_animation("swimming_stopped");
  stop_displaying_sword();
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief This function is called when the sprites take a "walking" animation.
 *
 * It makes instructions common to all states having a "walking" animation.
 * (e.g. free or carrying).
 */
void HeroSprites::set_animation_walking_common() {

  if (is_ground_visible() && hero.get_ground_below() != Ground::SHALLOW_WATER) {
    ground_sprite->set_current_animation("walking");
  }

  walking = true;
}

/**
 * \brief Starts the normal "walking" animation of the hero's sprites.
 */
void HeroSprites::set_animation_walking_normal() {

  set_animation_walking_common();

  if (equipment.has_ability(Ability::SHIELD)) {

    set_tunic_state_animation("walking_with_shield");

    shield_sprite->set_current_animation("walking");
    shield_sprite->set_current_direction(get_animation_direction());
  }
  else {
    set_tunic_state_animation("walking");
  }
  stop_displaying_sword();
  stop_displaying_trail();
}

/**
 * \brief Starts the "walking" animation of the hero's sprites with the sword loading.
 */
void HeroSprites::set_animation_walking_sword_loading() {

  set_animation_walking_common();

  int direction = get_animation_direction();

  set_tunic_state_animation("sword_loading_walking");
  if (equipment.has_ability(Ability::SWORD)) {
    sword_sprite->set_current_animation("sword_loading_walking");
    sword_sprite->set_current_direction(direction);
    if (sword_stars_sprite != nullptr) {
      sword_stars_sprite->set_current_animation("loading");
      sword_stars_sprite->set_current_direction(direction);
    }
  }

  if (equipment.has_ability(Ability::SHIELD)) {
    shield_sprite->set_current_animation("sword_loading_walking");
    shield_sprite->set_current_direction(direction);
  }
  stop_displaying_trail();
}

/**
 * \brief Starts the "walking" animation with sprites that represent
 * the hero carrying something.
 *
 * If the hero actually carries an item, the carried object also takes a "walking" animation.
 */
void HeroSprites::set_animation_walking_carrying() {

  set_animation_walking_common();

  set_tunic_state_animation("carrying_walking");

  if (lifted_item != nullptr) {
    lifted_item->set_animation_walking();
  }
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "swimming_slow" animation of the sprites.
 */
void HeroSprites::set_animation_swimming_slow() {

  set_animation_walking_common();

  set_tunic_state_animation("swimming_slow");
  stop_displaying_sword();
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "swimming_fast" animation of the sprites.
 */
void HeroSprites::set_animation_swimming_fast() {

  set_animation_walking_common();

  set_tunic_state_animation("swimming_fast");
  stop_displaying_sword();
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "walking_diagonal" animation of the hero's sprites.
 * \param direction8 the diagonal direction to take (1, 3, 5 or 7)
 */
void HeroSprites::set_animation_walking_diagonal(int direction8) {

  stop_displaying_sword();
  stop_displaying_shield();
  stop_displaying_trail();
  set_tunic_state_animation("walking_diagonal");
  tunic_sprite->set_current_direction(direction8 / 2);
}

/**
 * \brief Starts (or restarts) the "sword" animation of the hero's sprites.
 */
void HeroSprites::set_animation_sword() {

  int direction = get_animation_direction();

  set_tunic_state_animation("sword");
  tunic_sprite->restart_animation();

  sword_sprite->set_current_animation("sword");
  sword_sprite->set_current_direction(direction);
  sword_sprite->restart_animation();
  if (sword_stars_sprite != nullptr) {
    sword_stars_sprite->stop_animation();
  }

  if (equipment.has_ability(Ability::SHIELD)) {

    shield_sprite->set_current_animation("sword");
    if (shield_sprite->get_nb_directions() == 2) {
      // Legacy behavior: only two directions (right is 0 and left is 1).
      if (direction % 2 != 0) {
        shield_sprite->set_current_direction(direction / 2);
        shield_sprite->restart_animation();
      }
      else {
        stop_displaying_shield();
      }
    }
    else {
      shield_sprite->set_current_direction(direction);
      shield_sprite->restart_animation();
    }
  }

  stop_displaying_trail();
}

/**
 * \brief Plays the sound corresponding to the current sword.
 */
void HeroSprites::play_sword_sound() {
  Sound::play_on_map(sword_sound_id);
}

/**
 * \brief Starts (or restarts) the "sword tapping" animation of the hero's sprites.
 */
void HeroSprites::set_animation_sword_tapping() {

  int direction = get_animation_direction();

  set_tunic_state_animation("sword_tapping");
  tunic_sprite->restart_animation();

  sword_sprite->set_current_animation("sword_tapping");
  sword_sprite->set_current_direction(direction);
  sword_sprite->restart_animation();
  if (sword_stars_sprite != nullptr) {
    sword_stars_sprite->stop_animation();
  }

  if (equipment.has_ability(Ability::SHIELD)) {

    shield_sprite->set_current_animation("sword_tapping");
    shield_sprite->set_current_direction(direction);
    shield_sprite->restart_animation();
  }
  stop_displaying_trail();
}

/**
 * \brief Starts (or restarts) the "spin_attack" animation of the hero's sprites.
 */
void HeroSprites::set_animation_spin_attack() {

  set_tunic_state_animation("spin_attack");
  sword_sprite->set_current_animation("spin_attack");
  stop_displaying_sword_stars();
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts (or restarts) the "super_spin_attack" animation of the hero's sprites.
 */
void HeroSprites::set_animation_super_spin_attack() {

  set_tunic_state_animation("super_spin_attack");
  sword_sprite->set_current_animation("super_spin_attack");
  stop_displaying_sword_stars();
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "grabbing" animation of the hero's sprites.
 */
void HeroSprites::set_animation_grabbing() {

  set_tunic_state_animation("grabbing");
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "pulling" animation of the hero's sprites.
 */
void HeroSprites::set_animation_pulling() {

  set_tunic_state_animation("pulling");
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "pushing" animation of the hero's sprites.
 */
void HeroSprites::set_animation_pushing() {

  set_tunic_state_animation("pushing");
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "lifting" animation of the hero's sprites.
 */
void HeroSprites::set_animation_lifting() {

  set_tunic_state_animation("lifting");
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "jumping" animation of the hero's sprites.
 */
void HeroSprites::set_animation_jumping() {

  set_tunic_state_animation("jumping");

  if (equipment.has_ability(Ability::SHIELD)) {
    shield_sprite->set_current_animation("stopped");
    shield_sprite->set_current_direction(get_animation_direction());
  }
  stop_displaying_sword();
  stop_displaying_trail();
}

/**
 * \brief Starts the "hurt" animation of the hero's sprites.
 */
void HeroSprites::set_animation_hurt() {

  set_tunic_state_animation("hurt");
  stop_displaying_sword();
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "falling" animation of the hero's sprites.
 */
void HeroSprites::set_animation_falling() {

  // show the animation
  set_tunic_state_animation("falling");
  stop_displaying_sword();
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "brandish" animation of the hero's sprites.
 */
void HeroSprites::set_animation_brandish() {

  set_tunic_state_animation("brandish");
  tunic_sprite->set_current_direction(1);
  stop_displaying_sword();
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "victory" animation of the hero's sprites.
 */
void HeroSprites::set_animation_victory() {

  set_tunic_state_animation("victory");
  tunic_sprite->set_current_direction(1);
  if (sword_sprite != nullptr) {
    sword_sprite->set_current_animation("victory");
    sword_sprite->set_current_direction(1);
  }
  stop_displaying_sword_stars();
  stop_displaying_shield();
  stop_displaying_trail();
}

/**
 * \brief Starts the "prepare running" animation of the hero's sprites.
 */
void HeroSprites::set_animation_prepare_running() {

  set_animation_walking_normal();
  if (state_animations.count("prepare_running") > 0) {
    set_tunic_state_animation("prepare_running");
  }
  if (trail_sprite != nullptr) {
    trail_sprite->set_current_animation("running");
    if (tunic_sprite->get_current_direction() < trail_sprite->get_nb_directions()) {
      trail_sprite->set_current_direction(tunic_sprite->get_current_direction());
   }
  }
}

/**
 * \brief Starts the "running" animation of the hero's sprites.
 */
void HeroSprites::set_animation_running() {

  set_animation_walking_sword_loading();
  if (state_animations.count("running") > 0) {
    set_tunic_state_animation("running");
  }
  stop_displaying_sword_stars();
  if (trail_sprite != nullptr) {
    trail_sprite->set_current_animation("running");
    if (tunic_sprite->get_current_direction() < trail_sprite->get_nb_directions()) {
      trail_sprite->set_current_direction(tunic_sprite->get_current_direction());
    }
  }
}

/**
 * \brief Starts the "boomerang" animation of the hero's sprites.
 * \param tunic_preparing_animation Animation name of the hero's tunic sprite
 * when preparing the boomerang.
 */
void HeroSprites::set_animation_boomerang(
    const std::string& tunic_preparing_animation) {

  set_tunic_animation(tunic_preparing_animation);

  if (shield_sprite != nullptr
      && shield_sprite->has_animation("boomerang")) {
    shield_sprite->set_current_animation("boomerang");
  }
  else {
    stop_displaying_shield();
  }
  stop_displaying_sword();
  stop_displaying_trail();
}

/**
 * \brief Returns whether the specified animation exists in the tunic sprite.
 * \param animation Name of the animation to check.
 * \return \c true if the tunic sprite has an animation with this name.
 */
bool HeroSprites::has_tunic_animation(const std::string& animation) const {

  return tunic_sprite->has_animation(animation);
}

/**
 * \brief Returns the current animation of the tunic sprite.
 * \return The animation name of the tunic sprite.
 */
const std::string& HeroSprites::get_tunic_animation() const {

  return tunic_sprite->get_current_animation();
}

/**
 * \brief Changes the animation of the tunic sprite.
 *
 * Cancels the Lua callback if any.
 *
 * \param animation The animation name of the tunic sprite.
 */
void HeroSprites::set_tunic_animation(const std::string& animation) {

  set_tunic_animation(animation, ScopedLuaRef());
}


/**
 * \brief Changes the animation of the tunic sprite.
 *
 * Cancels the Lua callback if any.
 *
 * \param animation The animation name of the tunic sprite.
 * \param callback_ref Lua ref of a function to call when the animation ends
 * or an empty ref.
 */
void HeroSprites::set_tunic_animation(
    const std::string& animation,
    const ScopedLuaRef& callback_ref
) {

  this->animation_callback_ref = callback_ref;

  if (tunic_sprite != nullptr) {
    tunic_sprite->set_current_animation(animation);
  }
}

namespace {

/**
 * \brief Keys of the states whose tunic animation can be customized.
 *
 * The value is the key whose animation is used when this one has no override,
 * or an empty string if the default animation has the same name as the key.
 */
const std::map<std::string, std::string> state_animation_keys = {
  { "stopped", "" },
  { "stopped_with_shield", "" },
  { "walking", "" },
  { "walking_with_shield", "" },
  { "walking_diagonal", "" },
  { "sword_loading_stopped", "" },
  { "sword_loading_walking", "" },
  { "sword", "" },
  { "sword_tapping", "" },
  { "spin_attack", "" },
  { "super_spin_attack", "" },
  { "carrying_stopped", "" },
  { "carrying_walking", "" },
  { "lifting", "" },
  { "swimming_stopped", "" },
  { "swimming_slow", "" },
  { "swimming_fast", "" },
  { "grabbing", "" },
  { "pulling", "" },
  { "pushing", "" },
  { "jumping", "" },
  { "hurt", "" },
  { "falling", "" },
  { "plunging_water", "" },
  { "plunging_lava", "" },
  { "bow", "" },
  { "hookshot", "" },
  { "brandish", "" },
  { "victory", "" },
  { "prepare_running", "walking" },
  { "running", "sword_loading_walking" },
};

}

/**
 * \brief Returns whether a string is a valid state animation key.
 * \param state The string to check.
 * \return \c true if the tunic animation of this state can be customized.
 */
bool HeroSprites::is_state_animation_key(const std::string& state) {

  return state_animation_keys.find(state) != state_animation_keys.end();
}

/**
 * \brief Returns the tunic animation name to use for a state.
 * \param state A valid state animation key.
 * \param use_overrides \c false to ignore the animations set by the user.
 * \return The animation name.
 */
std::string HeroSprites::resolve_state_animation(
    const std::string& state, bool use_overrides) const {

  if (use_overrides) {
    const auto it = state_animations.find(state);
    if (it != state_animations.end()) {
      return it->second;
    }
  }

  const auto it = state_animation_keys.find(state);
  if (it == state_animation_keys.end() || it->second.empty()) {
    return state;
  }
  return resolve_state_animation(it->second, use_overrides);
}

/**
 * \brief Returns the tunic animation currently configured for a state.
 * \param state A valid state animation key.
 * \return The animation name, which is the default one if none was set.
 */
std::string HeroSprites::get_state_animation(const std::string& state) const {

  return resolve_state_animation(state, true);
}

/**
 * \brief Returns the tunic animation currently configured for each state.
 * \return The animation names, indexed by state animation key.
 */
std::map<std::string, std::string> HeroSprites::get_state_animations() const {

  std::map<std::string, std::string> result;
  for (const auto& kvp : state_animation_keys) {
    result[kvp.first] = get_state_animation(kvp.first);
  }
  return result;
}

/**
 * \brief Sets the tunic animation to use for a state.
 *
 * The change applies the next time the hero enters this state.
 *
 * \param state A valid state animation key.
 * \param animation The animation name, or an empty string to restore the
 * default one.
 */
void HeroSprites::set_state_animation(
    const std::string& state, const std::string& animation) {

  if (animation.empty()) {
    state_animations.erase(state);
  }
  else {
    state_animations[state] = animation;
  }
}

/**
 * \brief Changes the tunic animation to the one configured for a state.
 *
 * If the configured animation does not exist in the tunic sprite, an error
 * is reported and the default animation is used instead.
 *
 * \param state A valid state animation key.
 */
void HeroSprites::set_tunic_state_animation(const std::string& state) {

  std::string animation = resolve_state_animation(state, true);
  if (tunic_sprite != nullptr
      && state_animations.count(state) > 0
      && !tunic_sprite->has_animation(animation)) {
    Debug::error("Sprite '" + tunic_sprite->get_animation_set_id() + "': Animation '" + animation
        + "' not found for state '" + state + "', using the default one.");
    animation = resolve_state_animation(state, false);
  }
  set_tunic_animation(animation);
}

/**
 * \brief Starts a custom animation of the hero's sprites.
 *
 * All sprites of the hero that have an animation with this name take the
 * animation. The ones that don't have such an animation are not displayed.
 * Many simple animations can be started with this function.
 * More complex one have dedicated functions.
 *
 * \param animation Name of the animation to give to the hero's sprites.
 */
void HeroSprites::set_animation(const std::string& animation) {

  set_animation(animation, ScopedLuaRef());
}

/**
 * \brief Starts a custom animation of the hero's sprites.
 *
 * All sprites of the hero that have an animation with this name take the
 * animation. The ones that don't have such an animation are not displayed.
 * Many simple animations can be started with this function.
 * More complex one have dedicated functions.
 *
 * \param animation Name of the animation to give to the hero's sprites.
 * \param callback_ref Lua ref of a function to call when the animation ends
 * or an empty ref.
 */
void HeroSprites::set_animation(
    const std::string& animation,
    const ScopedLuaRef& callback_ref
) {

  set_animation_all_sprites(animation, animation, callback_ref);
}

/**
 * \brief Starts the animation of the hero's sprites for a state.
 *
 * Like set_animation(), but the tunic sprite uses the animation configured
 * for this state (see set_state_animation()) while the other sprites use the
 * default animation name.
 *
 * \param state A state animation key.
 */
void HeroSprites::start_state_animation(const std::string& state) {

  set_animation_all_sprites(
      resolve_state_animation(state, true), state, ScopedLuaRef());
}

/**
 * \brief Starts an animation on all sprites of the hero.
 * \param tunic_animation Animation name for the tunic sprite.
 * \param animation Animation name for the other sprites.
 * \param callback_ref Lua ref of a function to call when the animation ends
 * or an empty ref.
 */
void HeroSprites::set_animation_all_sprites(
    const std::string& tunic_animation,
    const std::string& animation,
    const ScopedLuaRef& callback_ref
) {

  if (tunic_sprite->has_animation(tunic_animation)) {
    set_tunic_animation(tunic_animation, callback_ref);
  }
  else {
    Debug::error("Sprite '" + tunic_sprite->get_animation_set_id() + "': Animation '" + tunic_animation + "' not found.");
  }

  if (shield_sprite != nullptr
      && shield_sprite->has_animation(animation)) {
    shield_sprite->set_current_animation(animation);
  }
  else {
    stop_displaying_shield();
  }

  if (sword_sprite != nullptr
      && sword_sprite->has_animation(animation)) {
    sword_sprite->set_current_animation(animation);
  }
  else {
    stop_displaying_sword();
  }

  if (sword_stars_sprite != nullptr
      && sword_stars_sprite->has_animation(animation)) {
    sword_stars_sprite->set_current_animation(animation);
  }
  else {
    stop_displaying_sword_stars();
  }

  if (trail_sprite != nullptr
      && trail_sprite->has_animation(animation)) {
    trail_sprite->set_current_animation(animation);
  }
  else {
    stop_displaying_trail();
  }
}

/**
 * \brief Creates the ground sprite and sound corresponding to the specified
 * ground.
 * \param ground A ground.
 */
void HeroSprites::create_ground(Ground ground) {

  int order = -1;
  if (ground_sprite != nullptr) {
    order = hero.get_sprite_order(*ground_sprite);
    hero.remove_sprite(*ground_sprite);
  }
  ground_sprite = nullptr;

  std::string sprite_id;
  if (ground == Ground::GRASS) {
    sprite_id = hero.get_walking_on_grass_sprite_id();
    ground_sound_id = hero.get_walking_on_grass_sound_id();
  }
  else if (ground == Ground::SHALLOW_WATER) {
    sprite_id = hero.get_walking_on_water_sprite_id();
    ground_sound_id = hero.get_walking_on_water_sound_id();
  }

  if (!sprite_id.empty() && sprite_exists(sprite_id)) {
    ground_sprite = hero.create_sprite(sprite_id, "ground", order);
    ground_sprite->set_tileset(hero.get_map().get_tileset());
    if (ground != Ground::SHALLOW_WATER) {
      ground_sprite->set_current_animation(walking ? "walking" : "stopped");
    }
  }
}

/**
 * \brief Deletes the ground sprite.
 */
void HeroSprites::destroy_ground() {

  if (ground_sprite != nullptr) {
    hero.remove_sprite(*ground_sprite);
    ground_sprite = nullptr;
  }
}

/**
 * \brief Plays a sound for the ground displayed under the hero.
 */
void HeroSprites::play_ground_sound() {
  Sound::play_on_map(ground_sound_id);
}

/**
 * \brief Indicates a lifted item to display with the hero's sprites.
 *
 * Calling this function makes this class display the lifted item and
 * give it the appropriate animation, so that you don't have to make it yourself.
 * However, this class only handles displaying:
 * you still have to update it and make it follow the hero.
 *
 * \param lifted_item the item to display, or nullptr to stop displaying a lifted item
 */
void HeroSprites::set_lifted_item(
    const std::shared_ptr<CarriedObject>& lifted_item
) {
  this->lifted_item = lifted_item;
}

}

