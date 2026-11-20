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
#include "solarus/core/CommandsEffects.h"
#include "solarus/entities/Arrow.h"
#include "solarus/entities/Block.h"
#include "solarus/entities/Hero.h"
#include "solarus/entities/Switch.h"
#include "solarus/core/Debug.h"
#include "solarus/core/Game.h"
#include "solarus/core/Map.h"
#include "solarus/core/QuestFiles.h"
#include "solarus/core/System.h"
#include "solarus/graphics/Sprite.h"
#include "solarus/lua/LuaContext.h"

namespace Solarus {

namespace {

/**
 * \brief Returns the name of the animation of a switch sprite for the
 * deactivated state.
 *
 * Quests older than Solarus 2.2 call this animation "inactivated".
 *
 * \param sprite A switch sprite.
 * \return The name of the animation to use.
 */
const char* get_deactivated_animation_name(const Sprite& sprite) {
  return sprite.has_animation("deactivated") ? "deactivated" : "inactivated";
}

}

const std::map<Switch::Subtype, std::string> Switch::subtype_names = {
    { Subtype::WALKABLE, "walkable" },
    { Subtype::ARROW_TARGET, "arrow_target" },
    { Subtype::SOLID, "solid" }
};

/**
 * \brief Constructor.
 * \param name Name of the entity.
 * \param layer Layer of the entity.
 * \param xy Coordinates the entity.
 * \param subtype The subtype of switch.
 * \param sprite_name Sprite animation set id to use, or an empty string.
 * \param sound_id Sound to play when activating the switch,
 * or an empty string.
 * \param needs_block \c true if a block is required to activate this switch.
 * \param deactivate_when_leaving \c true to deactivate the switch when the
 * hero or the block leaves it.
 * \param can_be_deactivated \c true to allow an arrow_target or solid switch
 * to be triggered again to deactivate it.
 */
Switch::Switch(
    const std::string& name,
    int layer,
    const Point& xy,
    Subtype subtype,
    const std::string& sprite_name,
    const std::string& sound_id,
    bool needs_block,
    bool deactivate_when_leaving,
    bool can_be_deactivated):
  Entity(name, 0, layer, xy, Size(16, 16)),
  subtype(subtype),
  sound_id(sound_id),
  activated(false),
  locked(false),
  needs_block(needs_block),
  deactivate_when_leaving(deactivate_when_leaving),
  entity_overlapping(nullptr),
  entity_overlapping_still_present(false),
  can_be_deactivated(can_be_deactivated),
  next_possible_toggle_date(System::now_ms()) {

  // Sprite.
  if (!sprite_name.empty()) {
    const SpritePtr& sprite = create_sprite(sprite_name);
    sprite->set_current_animation(get_deactivated_animation_name(*sprite));
  }

  // Collisions.
  if (is_walkable()) {
    set_collision_modes(CollisionMode::COLLISION_CUSTOM);
  }
  else if (subtype == Subtype::ARROW_TARGET) {
    set_collision_modes(CollisionMode::COLLISION_FACING);
  }
  else if (subtype == Subtype::SOLID) {
    // The facing mode is only used to let the hero interact with the switch.
    set_collision_modes(
        CollisionMode::COLLISION_SPRITE |
        CollisionMode::COLLISION_OVERLAPPING |
        CollisionMode::COLLISION_FACING
    );
  }
}

/**
 * \brief Returns the type of entity.
 * \return the type of entity
 */
EntityType Switch::get_type() const {
  return ThisType;
}

/**
 * \brief Returns the subtype of this switch.
 * \return the subtype of switch entity.
 */
Switch::Subtype Switch::get_subtype() const {
  return subtype;
}

/**
 * \brief Sets the subtype of this switch.
 * \param subtype the subtype of switch entity.
 */
void Switch::set_subtype(Switch::Subtype subtype) {
  this->subtype = subtype;
}

/**
 * \brief Returns the id of the sound to play when activating this switch.
 * \return The sound id, or an empty string if no sound.
 */
const std::string& Switch::get_sound_id() const {
  return sound_id;
}

/**
 * \brief Sets the id of the sound to play when activating this switch.
 * \param sound_id The sound id, or an empty string for no sound.
 */
void Switch::set_sound_id(const std::string& sound_id) {
  this->sound_id = sound_id;
}

/**
 * \brief Returns whether this entity is an obstacle for another one when
 * it is enabled.
 * \param other another entity
 * \return true if this entity is an obstacle for the other one
 */
bool Switch::is_obstacle_for(Entity& other) {
  return other.is_switch_obstacle(*this);
}

/**
 * \brief Returns whether this switch is a walkable switch.
 * \return \c true if the subtype of this switch is WALKABLE.
 */
bool Switch::is_walkable() const {
  return subtype == Subtype::WALKABLE;
}

/**
 * \brief Returns whether this switch is an arrow target.
 * \return \c true if the subtype of this switch is ARROW_TARGET.
 */
bool Switch::is_arrow_target() const {
  return subtype == Subtype::ARROW_TARGET;
}

/**
 * \brief Returns whether this switch is a solid switch.
 * \return \c true if the subtype of this switch is SOLID.
 */
bool Switch::is_solid() const {
  return subtype == Subtype::SOLID;
}

/**
 * \brief Returns whether this switch is currently activated.
 *
 * \return true if the switch is activated
 */
bool Switch::is_activated() const {
  return activated;
}

/**
 * \brief Activates the switch, playing a sound and notifying the map script.
 *
 * This function does nothing if the switch is already activated.
 * It works even if the switch is locked: callers that represent other
 * entities are responsible for checking is_locked() beforehand.
 *
 * \param opt_entity The entity that activates the switch, or nullptr.
 */
void Switch::activate(Entity* opt_entity) {

  if (!activated) {

    set_activated(true);

    if (!sound_id.empty()) {
      Sound::play_on_map(sound_id);
    }

    get_lua_context()->switch_on_activated(*this, opt_entity);
  }
}

/**
 * \brief Deactivates the switch, playing a sound and notifying the map script.
 *
 * This function does nothing if the switch is already deactivated.
 * It works even if the switch is locked: callers that represent other
 * entities are responsible for checking is_locked() beforehand.
 *
 * \param opt_entity The entity that deactivates the switch, or nullptr.
 */
void Switch::deactivate(Entity* opt_entity) {

  if (activated) {

    set_activated(false);

    if (!sound_id.empty()) {
      Sound::play_on_map(sound_id);
    }

    get_lua_context()->switch_on_deactivated(*this, opt_entity);
  }
}

/**
 * \brief Activates or deactivates the switch, not playing any sound.
 *
 * This function can change the switch state even if the switch is locked.
 *
 * \param activated true to make the switch on, false to make it off
 */
void Switch::set_activated(bool activated) {

  if (activated != this->activated) {
    this->activated = activated;

    const SpritePtr& sprite = get_sprite();
    if (sprite != nullptr) {
      if (activated) {
        sprite->set_current_animation("activated");
      }
      else {
        sprite->set_current_animation(get_deactivated_animation_name(*sprite));
      }
    }
  }
}

/**
 * \brief Returns whether this switch is locked its current state.
 *
 * When the switch is locked, it cannot be activated or deactivated
 * by other entities.
 * However, the state can still be changed manually by calling
 * set_activated().
 *
 * \return \c true if the switch is locked.
 */
bool Switch::is_locked() const {
  return locked;
}

/**
 * \brief Locks this switch is its current state or unlocks it.
 *
 * When the switch is locked, it cannot be activated or deactivated
 * by other entities.
 * However, the state can still be changed manually by calling
 * set_activated().
 *
 * \param locked \c true to lock the switch in its current state,
 * \c false to unlock it.
 */
void Switch::set_locked(bool locked) {
  this->locked = locked;
}

/** 
 * \brief Returns whether this walkable switch becomes deactivated when the hero or the block leaves it.
 * \return \c true if deactivated when leaving
 */

bool Switch::is_deactivate_when_leaving() const{
  return deactivate_when_leaving;
}

/** 
 * \brief Sets whether this walkable switch becomes deactivated when the hero or the block leaves it.
 * \return \c true if deactivated when leaving
 */

void Switch::set_deactivate_when_leaving(bool deactivate_when_leaving){
   this->deactivate_when_leaving = deactivate_when_leaving;
}

/**
 * \brief Returns whether this arrow_target or solid switch can be triggered
 * again to deactivate it.
 * \return \c true if it can be deactivated.
 */
bool Switch::get_can_be_deactivated() const {
  return can_be_deactivated;
}

/**
 * \brief Sets whether this arrow_target or solid switch can be triggered
 * again to deactivate it.
 * \param can_be_deactivated \c true to allow it to be deactivated.
 */
void Switch::set_can_be_deactivated(bool can_be_deactivated) {
  this->can_be_deactivated = can_be_deactivated;
}

/**
 * \brief Updates this switch.
 */
void Switch::update() {

  Entity::update();

  if (is_enabled() &&
      is_walkable() &&
      entity_overlapping != nullptr) {

    // if an entity was on the switch, see if it is still there
    entity_overlapping_still_present = false;
    check_collision(*entity_overlapping);

    if (!entity_overlapping_still_present) {
      // the entity just left the switch or disappeared from the map
      // (it may even have been freed)
      Entity* old_overlap = entity_overlapping;
      entity_overlapping = nullptr;
      if (is_activated() && deactivate_when_leaving && !locked) {
        set_activated(false);
        get_lua_context()->switch_on_deactivated(*this, old_overlap);
      }
      get_lua_context()->switch_on_left(*this, *old_overlap);
    }
  }
}

/**
 * \brief Tests whether an entity's collides with this entity.
 * \param entity an entity
 * \return true if the entity's collides with this entity
 */
bool Switch::test_collision_custom(Entity& entity) {

  // This collision test is performed for walkable switches only.

  const Rectangle& entity_rectangle = entity.get_bounding_box();
  int x1 = entity_rectangle.get_x() + 4;
  int x2 = x1 + entity_rectangle.get_width() - 9;
  int y1 = entity_rectangle.get_y() + 4;
  int y2 = y1 + entity_rectangle.get_height() - 9;

  return overlaps(x1, y1) && overlaps(x2, y1) &&
    overlaps(x1, y2) && overlaps(x2, y2);
}

/**
 * \brief This function is called by the engine when an entity overlaps the switch.
 * \param entity_overlapping the entity overlapping the detector
 * \param collision_mode the collision mode that detected the collision
 */
void Switch::notify_collision(
    Entity& entity_overlapping, CollisionMode collision_mode) {

  if (collision_mode == CollisionMode::COLLISION_FACING &&
      entity_overlapping.is_hero()) {
    // The hero is facing this switch: show the action icon if the script
    // wants to handle the interaction.
    Hero& hero = static_cast<Hero&>(entity_overlapping);
    CommandsEffects& commands_effects = hero.get_commands_effects();
    if (commands_effects.get_action_key_effect() == CommandsEffects::ACTION_KEY_NONE &&
        hero.is_free() &&
        get_lua_context()->userdata_has_field(*this, "on_interaction")) {
      commands_effects.set_action_key_effect(CommandsEffects::ACTION_KEY_LOOK);
    }
  }

  if (is_solid() && collision_mode == CollisionMode::COLLISION_FACING) {
    // Other entities must keep triggering solid switches by overlapping only.
    return;
  }

  if (&entity_overlapping == this->entity_overlapping) {
    // already overlapping
    entity_overlapping_still_present = true;
    return;
  }

  if (!locked) {
    entity_overlapping.notify_collision_with_switch(*this, collision_mode);
  }
}

/**
 * \copydoc Entity::notify_collision(Entity&, Sprite&, Sprite&)
 */
void Switch::notify_collision(
    Entity& other_entity,
    Sprite& /* this_sprite */,
    Sprite& other_sprite
) {
  if (!locked) {
    other_entity.notify_collision_with_switch(*this, other_sprite);
  }
}

/**
 * \copydoc Entity::notify_action_command_pressed
 */
bool Switch::notify_action_command_pressed(Hero& hero) {

  if (!is_walkable() &&
      get_lua_context()->entity_on_interaction(*this, hero)) {
    return true;
  }
  return Entity::notify_action_command_pressed(hero);
}

/**
 * \brief This function is called when the hero overlaps this switch.
 *
 * The switch is activated if its properties allow it.
 *
 * \param hero the hero
 */
void Switch::try_activate(Hero& hero) {

  if (is_walkable() &&
      !needs_block &&
      !is_activated() &&
      !locked) {
    // this switch allows the hero to activate it
    activate(&hero);
  }
  this->entity_overlapping = &hero;
}

/**
 * \brief This function is called when a block overlaps this switch.
 *
 * The switch is activated if its properties allow it.
 *
 * \param block the block overlapping this switch
 */
void Switch::try_activate(Block& block) {

  if (is_walkable() &&
      !is_activated() &&
      !locked) {
    // blocks can only activate walkable, visible switches
    activate(&block);
  }
  this->entity_overlapping = &block;
}

/**
 * \brief This function is called when an arrow overlaps this switch.
 *
 * The switch is activated if its properties allow it.
 *
 * \param arrow the arrow overlapping this switch
 */
void Switch::try_activate(Arrow& arrow) {

  if (!locked &&
      (subtype == Subtype::ARROW_TARGET || subtype == Subtype::SOLID)) {
    // arrows can only activate arrow targets and solid switches
    if (!can_be_deactivated) {
      if (!is_activated()) {
        activate(&arrow);
      }
    }
    else if (System::now_ms() >= next_possible_toggle_date) {
      // Toggle the state, but not more than once per sustained hit.
      if (is_activated()) {
        deactivate(&arrow);
      }
      else {
        activate(&arrow);
      }
      next_possible_toggle_date = System::now_ms() + 1000;
    }
  }
}

/**
 * \brief This function is called when any entity overlaps this switch.
 *
 * Only solid switches can be activated this way.
 * The switch is activated if its properties allow it.
 */
void Switch::try_activate() {

  // arbitrary entities can activate solid switches
  if (!locked && subtype == Subtype::SOLID) {
    if (!can_be_deactivated) {
      if (!is_activated()) {
        activate(nullptr);
      }
    }
    else if (System::now_ms() >= next_possible_toggle_date) {
      // Toggle the state, but not more than once per sustained hit.
      if (is_activated()) {
        deactivate(nullptr);
      }
      else {
        activate(nullptr);
      }
      next_possible_toggle_date = System::now_ms() + 1000;
    }
  }
}

}

