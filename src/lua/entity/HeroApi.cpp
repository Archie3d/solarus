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
#include "solarus/core/AbilityInfo.h"
#include "solarus/core/Controls.h"
#include "solarus/core/CurrentQuest.h"
#include "solarus/core/Debug.h"
#include "solarus/core/Equipment.h"
#include "solarus/core/EquipmentItem.h"
#include "solarus/core/Game.h"
#include "solarus/core/Geometry.h"
#include "solarus/core/Map.h"
#include "solarus/core/ResourceType.h"
#include "solarus/core/Timer.h"
#include "solarus/core/Treasure.h"
#include "solarus/entities/CarriedObject.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/Hero.h"
#include "solarus/graphics/Sprite.h"
#include "solarus/hero/CustomState.h"
#include "solarus/hero/HeroSprites.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include <sstream>

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type hero.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a hero.
 */
bool LuaContext::is_hero(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::HERO));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * hero and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The hero.
 */
std::shared_ptr<Hero> LuaContext::check_hero(lua_State* l, int index) {
  return std::static_pointer_cast<Hero>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::HERO)
  ));
}

/**
 * \brief Pushes a hero userdata onto the stack.
 * \param l A Lua context.
 * \param hero A hero.
 */
void LuaContext::push_hero(lua_State* l, Hero& hero) {
  push_userdata(l, hero);
}

/**
 * \brief Implementation of hero:teleport().
 */
static void teleport(
    lua_State* l,
    Hero& hero,
    const std::string& map_id,
    std::optional<std::string> destination_name_arg,
    std::optional<Transition::Style> transition_style_arg
) {
  Game& game = hero.get_game();
  const std::string& destination_name = destination_name_arg.value_or("");
  Transition::Style transition_style = transition_style_arg.value_or(
      game.get_default_transition_style());

  if (!CurrentQuest::resource_exists(ResourceType::MAP, map_id)) {
    LuaTools::arg_error(l, 2, std::string("No such map: '") + map_id + "'");
  }

  HeroPtr hero_ptr = hero.shared_from_this_cast<Hero>();
  game.teleport_hero(hero_ptr, map_id, destination_name, transition_style);
}

/**
 * \brief Implementation of hero:get_direction().
 */
static int get_direction(Hero& hero) {
  return hero.get_animation_direction();
}

/**
 * \brief Implementation of hero:set_direction().
 */
static void set_direction(lua_State* l, Hero& hero, int direction) {
  if (direction < 0 || direction >= 4) {
    std::ostringstream oss;
    oss << "Invalid hero direction " << direction
        << ": should be between 0 and 3";
    LuaTools::arg_error(l, 2, oss.str());
  }
  hero.set_animation_direction(direction);
}

/**
 * \brief Implementation of hero:get_walking_speed().
 */
static int get_walking_speed(Hero& hero) {
  return hero.get_normal_walking_speed();
}

/**
 * \brief Implementation of hero:set_walking_speed().
 */
static void set_walking_speed(Hero& hero, int normal_walking_speed) {
  hero.set_normal_walking_speed(normal_walking_speed);
}

/**
 * \brief Implementation of hero:get_swimming_speed().
 */
static int get_swimming_speed(Hero& hero) {
  return hero.get_swimming_speed();
}

/**
 * \brief Implementation of hero:set_swimming_speed().
 */
static void set_swimming_speed(Hero& hero, int swimming_speed) {
  hero.set_swimming_speed(swimming_speed);
}

/**
 * \brief Implementation of hero:get_can_swim_faster().
 */
static bool get_can_swim_faster(Hero& hero) {
  return hero.get_can_swim_faster();
}

/**
 * \brief Implementation of hero:set_can_swim_faster().
 */
static void set_can_swim_faster(Hero& hero, bool can_swim_faster) {
  hero.set_can_swim_faster(can_swim_faster);
}

/**
 * \brief Implementation of hero:get_push_delay().
 */
static int get_push_delay(Hero& hero) {
  return hero.get_push_delay();
}

/**
 * \brief Implementation of hero:set_push_delay().
 */
static void set_push_delay(Hero& hero, int push_delay) {
  hero.set_push_delay(push_delay);
}

/**
 * \brief Implementation of hero:get_carry_height().
 */
static int get_carry_height(Hero& hero) {
  return hero.get_carry_height();
}

/**
 * \brief Implementation of hero:set_carry_height().
 */
static void set_carry_height(Hero& hero, int carry_height) {
  hero.set_carry_height(carry_height);
}

/**
 * \brief Implementation of hero:get_brandish_offset().
 */
static std::tuple<int, int> get_brandish_offset(Hero& hero) {
  const Point& offset = hero.get_brandish_offset();
  return { offset.x, offset.y };
}

/**
 * \brief Implementation of hero:set_brandish_offset().
 */
static void set_brandish_offset(Hero& hero, int x, int y) {
  hero.set_brandish_offset(Point(x, y));
}

/**
 * \brief Implementation of hero:get_state_animation().
 */
static std::string get_state_animation(lua_State* l, Hero& hero, const std::string& state) {
  if (!HeroSprites::is_state_animation_key(state)) {
    LuaTools::arg_error(l, 2, "Invalid hero state animation: '" + state + "'");
  }
  return hero.get_hero_sprites().get_state_animation(state);
}

/**
 * \brief Implementation of hero:set_state_animation().
 */
static void set_state_animation(
    lua_State* l,
    Hero& hero,
    const std::string& state,
    std::optional<std::string> animation
) {
  if (!HeroSprites::is_state_animation_key(state)) {
    LuaTools::arg_error(l, 2, "Invalid hero state animation: '" + state + "'");
  }
  hero.get_hero_sprites().set_state_animation(state, animation.value_or(""));
}

/**
 * \brief Implementation of hero:get_state_animations().
 */
static std::map<std::string, std::string> get_state_animations(Hero& hero) {
  return hero.get_hero_sprites().get_state_animations();
}

/**
 * \brief Implementation of hero:set_state_animations().
 */
static void set_state_animations(
    lua_State* l,
    Hero& hero,
    const std::map<std::string, std::string>& animations
) {
  for (const auto& kvp : animations) {
    if (!HeroSprites::is_state_animation_key(kvp.first)) {
      LuaTools::arg_error(l, 2, "Invalid hero state animation: '" + kvp.first + "'");
    }
  }
  for (const auto& kvp : animations) {
    hero.get_hero_sprites().set_state_animation(kvp.first, kvp.second);
  }
}

/**
 * \brief Implementation of hero:get_hitbox_size().
 */
static std::tuple<int, int> get_hitbox_size(Hero& hero) {
  const Size& size = hero.get_hitbox_size();
  return { size.width, size.height };
}

/**
 * \brief Implementation of hero:set_hitbox_size().
 */
static void set_hitbox_size(lua_State* l, Hero& hero, int width, int height) {

  if (width <= 0) {
    std::ostringstream oss;
    oss << "Invalid width: " << width << ": should be positive";
    LuaTools::arg_error(l, 2, oss.str());
  }
  if (height <= 0) {
    std::ostringstream oss;
    oss << "Invalid height: " << height << ": should be positive";
    LuaTools::arg_error(l, 3, oss.str());
  }

  hero.set_hitbox_size(Size(width, height));
}

/**
 * \brief Implementation of hero:get_hitbox_offset().
 */
static std::tuple<int, int> get_hitbox_offset(Hero& hero) {
  const Point& offset = hero.get_hitbox_offset();
  return { offset.x, offset.y };
}

/**
 * \brief Implementation of hero:set_hitbox_offset().
 */
static void set_hitbox_offset(Hero& hero, int dx, int dy) {
  hero.set_hitbox_offset(Point(dx, dy));
}

/**
 * \brief Implementation of hero:save_solid_ground().
 */
static void save_solid_ground(lua_State* l, Hero& hero) {

  ScopedLuaRef callback;
  if (lua_gettop(l) == 2) {
    // Function parameter.
    if (lua_isnil(l, 2)) {
      hero.reset_target_solid_ground_callback();
      return;
    }
    else {
      callback = LuaTools::check_function(l, 2);
    }
  }
  else {
    // Coordinates and layer.
    int x = 0;
    int y = 0;
    int layer = 0;
    if (lua_gettop(l) >= 2) {
      x = LuaTools::check_int(l, 2);
      y = LuaTools::check_int(l, 3);
      layer = LuaTools::check_layer(l, 4, hero.get_map());
    }
    else {
      x = hero.get_x();
      y = hero.get_y();
      layer = hero.get_layer();
    }
    callback = hero.make_solid_ground_callback(Point(x, y), layer);
  }
  hero.set_target_solid_ground_callback(callback);
}

/**
 * \brief Implementation of hero:reset_solid_ground().
 */
static void reset_solid_ground(Hero& hero) {
  hero.reset_target_solid_ground_callback();
}

/**
 * \brief Implementation of hero:get_solid_ground_position().
 */
static LuaBind::OnStack get_solid_ground_position(lua_State* l, Hero& hero) {

  Point xy;
  int layer = 0;

  const ScopedLuaRef& solid_ground_callback = hero.get_target_solid_ground_callback();
  if (!solid_ground_callback.is_empty()) {
    // Coordinates memorized by hero:save_solid_ground().
    //TODO verify if this call is coroutine friendly
    solid_ground_callback.push(l);
    bool success = LuaTools::call_function(l, 0, 3, "Solid ground callback");
    if (!success) {
      // Fallback: use the last solid ground position.
      xy = hero.get_last_solid_ground_coords();
      layer = hero.get_last_solid_ground_layer();
      lua_pushinteger(l, xy.x);
      lua_pushinteger(l, xy.y);
      lua_pushinteger(l, layer);
      return { 3 };
    }
    else {
      // Normal case: use the result of the function.
      return { 3 };
    }
  }
  else if (hero.get_last_solid_ground_coords().x != -1) {
    xy = hero.get_last_solid_ground_coords();
    layer = hero.get_last_solid_ground_layer();
    // Last solid ground coordinates.
    lua_pushinteger(l, xy.x);
    lua_pushinteger(l, xy.y);
    lua_pushinteger(l, layer);
    return { 3 };
  }
  else {
    // No solid ground coordinates.
    // Maybe the map started in water.
    lua_pushnil(l);
    return { 1 };
  }
}

/**
 * \brief Implementation of hero:get_animation().
 */
static std::string get_animation(Hero& hero) {
  return hero.get_hero_sprites().get_tunic_animation();
}

/**
 * \brief Implementation of hero:set_animation().
 */
static void set_animation(
    lua_State* l,
    Hero& hero,
    const std::string& animation,
    std::optional<LuaBind::Callback> callback_arg
) {
  HeroSprites& sprites = hero.get_hero_sprites();
  if (!sprites.has_tunic_animation(animation)) {
    LuaTools::arg_error(l, 2,
        std::string("No such animation in tunic sprite: '") + animation + "'"
    );
  }

  sprites.set_animation(animation, callback_arg.value_or(LuaBind::Callback()));
}

/**
 * \brief Implementation of hero:get_tunic_sprite_id().
 */
static std::string get_tunic_sprite_id(Hero& hero) {
  return hero.get_hero_sprites().get_tunic_sprite_id();
}

/**
 * \brief Implementation of hero:set_tunic_sprite_id().
 */
static void set_tunic_sprite_id(Hero& hero, const std::string& sprite_id) {
  // TODO check the existence of the sprite animation set
  // (see also sol.sprite.create()).
  hero.get_hero_sprites().set_tunic_sprite_id(sprite_id);
}

/**
 * \brief Implementation of hero:get_sword_sprite_id().
 */
static std::string get_sword_sprite_id(Hero& hero) {
  return hero.get_hero_sprites().get_sword_sprite_id();
}

/**
 * \brief Implementation of hero:set_sword_sprite_id().
 */
static void set_sword_sprite_id(Hero& hero, const std::string& sprite_id) {
  hero.get_hero_sprites().set_sword_sprite_id(sprite_id);
}

/**
 * \brief Implementation of hero:get_sword_stars_sprite_id().
 */
static std::string get_sword_stars_sprite_id(Hero& hero) {
  return hero.get_hero_sprites().get_sword_stars_sprite_id();
}

/**
 * \brief Implementation of hero:set_sword_stars_sprite_id().
 */
static void set_sword_stars_sprite_id(Hero& hero, const std::string& sprite_id) {
  hero.get_hero_sprites().set_sword_stars_sprite_id(sprite_id);
}

/**
 * \brief Implementation of hero:get_sword_sound().
 */
static std::optional<std::string> get_sword_sound(Hero& hero) {
  const std::string& sound_id = hero.get_hero_sprites().get_sword_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \deprecated Use get_sword_sound() instead.
 * \brief Implementation of hero:get_sword_sound_id().
 */
static std::optional<std::string> get_sword_sound_id(Hero& hero) {
  LuaContext::get().warning_deprecated_removal(
      { 2, 0 },
      { 2, 4 },
      "hero:get_sword_sound_id()",
      "Use hero:get_sword_sound() instead.");
  return get_sword_sound(hero);
}

/**
 * \brief Implementation of hero:set_sword_sound().
 */
static void set_sword_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.get_hero_sprites().set_sword_sound_id(sound_id_arg.value_or(""));
}

/**
 * \deprecated Use set_sword_sound() instead.
 * \brief Implementation of hero:set_sword_sound_id().
 */
static void set_sword_sound_id(Hero& hero, std::optional<std::string> sound_id_arg) {
  LuaContext::get().warning_deprecated_removal(
      { 2, 0 },
      { 2, 4 },
      "hero:set_sword_sound_id()",
      "Use hero:set_sword_sound() instead.");
  set_sword_sound(hero, sound_id_arg);
}

/**
 * \brief Implementation of hero:get_shield_sprite_id().
 */
static std::string get_shield_sprite_id(Hero& hero) {
  return hero.get_hero_sprites().get_shield_sprite_id();
}

/**
 * \brief Implementation of hero:set_shield_sprite_id().
 */
static void set_shield_sprite_id(Hero& hero, const std::string& sprite_id) {
  hero.get_hero_sprites().set_shield_sprite_id(sprite_id);
}

/**
 * \brief Implementation of hero:get_shadow_sprite_id().
 */
static std::string get_shadow_sprite_id(Hero& hero) {
  return hero.get_hero_sprites().get_shadow_sprite_id();
}

/**
 * \brief Implementation of hero:set_shadow_sprite_id().
 */
static void set_shadow_sprite_id(Hero& hero, const std::string& sprite_id) {
  hero.get_hero_sprites().set_shadow_sprite_id(sprite_id);
}

/**
 * \brief Implementation of hero:get_trail_sprite_id().
 */
static std::string get_trail_sprite_id(Hero& hero) {
  return hero.get_hero_sprites().get_trail_sprite_id();
}

/**
 * \brief Implementation of hero:set_trail_sprite_id().
 */
static void set_trail_sprite_id(Hero& hero, const std::string& sprite_id) {
  hero.get_hero_sprites().set_trail_sprite_id(sprite_id);
}

/**
 * \brief Implementation of hero:get_falling_sound().
 */
static std::optional<std::string> get_falling_sound(Hero& hero) {
  const std::string& sound_id = hero.get_falling_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_falling_sound().
 */
static void set_falling_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_falling_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_respawn_sound().
 */
static std::optional<std::string> get_respawn_sound(Hero& hero) {
  const std::string& sound_id = hero.get_respawn_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_respawn_sound().
 */
static void set_respawn_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_respawn_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_landing_sound().
 */
static std::optional<std::string> get_landing_sound(Hero& hero) {
  const std::string& sound_id = hero.get_landing_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_landing_sound().
 */
static void set_landing_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_landing_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_jumping_sound().
 */
static std::optional<std::string> get_jumping_sound(Hero& hero) {
  const std::string& sound_id = hero.get_jumping_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_jumping_sound().
 */
static void set_jumping_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_jumping_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_hurt_sound().
 */
static std::optional<std::string> get_hurt_sound(Hero& hero) {
  const std::string& sound_id = hero.get_hurt_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_hurt_sound().
 */
static void set_hurt_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_hurt_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_sinking_sound().
 */
static std::optional<std::string> get_sinking_sound(Hero& hero) {
  const std::string& sound_id = hero.get_sinking_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_sinking_sound().
 */
static void set_sinking_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_sinking_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_swimming_sound().
 */
static std::optional<std::string> get_swimming_sound(Hero& hero) {
  const std::string& sound_id = hero.get_swimming_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_swimming_sound().
 */
static void set_swimming_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_swimming_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_walking_on_grass_sound().
 */
static std::optional<std::string> get_walking_on_grass_sound(Hero& hero) {
  const std::string& sound_id = hero.get_walking_on_grass_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_walking_on_grass_sound().
 */
static void set_walking_on_grass_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_walking_on_grass_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_walking_on_water_sound().
 */
static std::optional<std::string> get_walking_on_water_sound(Hero& hero) {
  const std::string& sound_id = hero.get_walking_on_water_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_walking_on_water_sound().
 */
static void set_walking_on_water_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_walking_on_water_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_walking_on_grass_sprite_id().
 */
static std::string get_walking_on_grass_sprite_id(Hero& hero) {
  return hero.get_walking_on_grass_sprite_id();
}

/**
 * \brief Implementation of hero:set_walking_on_grass_sprite_id().
 */
static void set_walking_on_grass_sprite_id(Hero& hero, const std::string& sprite_id) {
  hero.set_walking_on_grass_sprite_id(sprite_id);
}

/**
 * \brief Implementation of hero:get_walking_on_water_sprite_id().
 */
static std::string get_walking_on_water_sprite_id(Hero& hero) {
  return hero.get_walking_on_water_sprite_id();
}

/**
 * \brief Implementation of hero:set_walking_on_water_sprite_id().
 */
static void set_walking_on_water_sprite_id(Hero& hero, const std::string& sprite_id) {
  hero.set_walking_on_water_sprite_id(sprite_id);
}

/**
 * \brief Implementation of hero:get_lifting_sound().
 */
static std::optional<std::string> get_lifting_sound(Hero& hero) {
  const std::string& sound_id = hero.get_lifting_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_lifting_sound().
 */
static void set_lifting_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_lifting_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_running_sound().
 */
static std::optional<std::string> get_running_sound(Hero& hero) {
  const std::string& sound_id = hero.get_running_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_running_sound().
 */
static void set_running_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_running_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_running_obstacle_sound().
 */
static std::optional<std::string> get_running_obstacle_sound(Hero& hero) {
  const std::string& sound_id = hero.get_running_obstacle_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_running_obstacle_sound().
 */
static void set_running_obstacle_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_running_obstacle_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_spin_attack_load_sound().
 */
static std::optional<std::string> get_spin_attack_load_sound(Hero& hero) {
  const std::string& sound_id = hero.get_spin_attack_load_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_spin_attack_load_sound().
 */
static void set_spin_attack_load_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_spin_attack_load_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_spin_attack_release_sound().
 */
static std::optional<std::string> get_spin_attack_release_sound(Hero& hero) {
  const std::string& sound_id = hero.get_spin_attack_release_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_spin_attack_release_sound().
 */
static void set_spin_attack_release_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_spin_attack_release_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_victory_sound().
 */
static std::optional<std::string> get_victory_sound(Hero& hero) {
  const std::string& sound_id = hero.get_victory_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_victory_sound().
 */
static void set_victory_sound(Hero& hero, std::optional<std::string> sound_id_arg) {
  hero.set_victory_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_sword_tapping_sound_against().
 */
static std::optional<std::string> get_sword_tapping_sound_against(
    Hero& hero, Hero::SwordTappingSoundType type) {
  const std::string& sound_id = hero.get_sword_tapping_sound_against(type);
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of hero:set_sword_tapping_sound_against().
 */
static void set_sword_tapping_sound_against(
    Hero& hero, Hero::SwordTappingSoundType type, std::optional<std::string> sound_id_arg) {
  hero.set_sword_tapping_sound_against(type, sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of hero:get_sword_tapping_sounds().
 */
static std::map<Hero::SwordTappingSoundType, std::optional<std::string>> get_sword_tapping_sounds(Hero& hero) {

  std::map<Hero::SwordTappingSoundType, std::optional<std::string>> sounds;
  for (Hero::SwordTappingSoundType type : {
      Hero::SwordTappingSoundType::OBSTACLE,
      Hero::SwordTappingSoundType::DOOR,
      Hero::SwordTappingSoundType::WEAK_WALL
  }) {
    sounds[type] = get_sword_tapping_sound_against(hero, type);
  }
  return sounds;
}

/**
 * \brief Implementation of hero:set_sword_tapping_sounds().
 */
static void set_sword_tapping_sounds(
    Hero& hero,
    const std::map<Hero::SwordTappingSoundType, std::optional<std::string>>& sounds) {

  for (const auto& kvp : sounds) {
    hero.set_sword_tapping_sound_against(kvp.first, kvp.second.value_or(""));
  }
}

/**
 * \brief Implementation of hero:is_blinking().
 */
static bool is_blinking(Hero& hero) {
  return hero.get_hero_sprites().is_blinking();
}

/**
 * \brief Implementation of hero:set_blinking().
 */
static void set_blinking(Hero& hero, std::optional<bool> blinking_arg, std::optional<int> duration_arg) {
  bool blinking = blinking_arg.value_or(true);
  int duration = duration_arg.value_or(0);

  if (blinking) {
    hero.get_hero_sprites().blink(duration);
  }
  else {
    hero.get_hero_sprites().stop_blinking();
  }
}

/**
 * \brief Implementation of hero:is_invincible().
 */
static bool is_invincible(Hero& hero) {
  return hero.is_invincible();
}

/**
 * \brief Implementation of hero:set_invincible().
 */
static void set_invincible(Hero& hero, std::optional<bool> invincible_arg, std::optional<int> duration_arg) {
  bool invincible = invincible_arg.value_or(true);
  int duration = duration_arg.value_or(0);

  hero.set_invincible(invincible, duration);
}

/**
 * \brief Implementation of hero:get_carried_object().
 */
static std::shared_ptr<CarriedObject> get_carried_object(Hero& hero) {
  return hero.get_carried_object();
}

/**
 * \brief Implementation of hero:freeze().
 */
static void freeze(lua_State* l, Hero& hero) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_frozen();
}

/**
 * \brief Implementation of hero:unfreeze().
 */
static void unfreeze(lua_State* l, Hero& hero) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }
  if (!hero.is_on_map()) {
    LuaTools::error(l, "Cannot change state: the map is unloaded");
  }

  hero.start_state_from_ground();
}

/**
 * \brief Implementation of hero:walk().
 */
static void walk(
    lua_State* l,
    Hero& hero,
    const std::string& path,
    std::optional<bool> loop_arg,
    std::optional<bool> ignore_obstacles_arg
) {
  bool loop = loop_arg.value_or(false);
  bool ignore_obstacles = ignore_obstacles_arg.value_or(false);

  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_forced_walking(path, loop, ignore_obstacles);
}

/**
 * \brief Implementation of hero:start_attack().
 */
static void start_attack(lua_State* l, Hero& hero) {
  if (hero.can_start_sword()) {
    if (hero.get_state()->is_stopping()) {
      LuaTools::error(l, "Cannot change state: another state is already about to start");
    }
    hero.start_sword();
  }
}

/**
 * \brief Implementation of hero:start_attack_loading().
 */
static void start_attack_loading(lua_State* l, Hero& hero, std::optional<int> spin_attack_delay_arg) {
  int spin_attack_delay = spin_attack_delay_arg.value_or(1000);

  if (hero.can_start_sword()) {
    hero.start_sword_loading(spin_attack_delay);
    if (hero.get_state()->is_stopping()) {
      LuaTools::error(l, "Cannot change state: another state is already about to start");
    }
  }
}

/**
 * \brief Implementation of hero:start_item().
 */
static void start_item(lua_State* l, Hero& hero, EquipmentItem& item) {
  if (!item.is_saved()) {
    LuaTools::arg_error(l, 2,
        std::string("Cannot use item '" + item.get_name() + "': this item is not saved"));
  }
  if (hero.can_start_item(item)) {
    if (hero.get_state()->is_stopping()) {
      LuaTools::error(l, "Cannot change state: another state is already about to start");
    }

    hero.start_item(item);
  }
}

/**
 * \brief Implementation of hero:start_grabbing().
 */
static void start_grabbing(lua_State* l, Hero& hero) {
  if (hero.get_equipment().has_ability(Ability::GRAB)) {
    if (hero.get_state()->is_stopping()) {
      LuaTools::error(l, "Cannot change state: another state is already about to start");
    }
    hero.start_grabbing();
  }
}

/**
 * \brief Implementation of hero:start_lifting().
 */
static bool start_lifting(lua_State* l, Hero& hero, Entity* entity_arg) {

  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  Entity* entity = entity_arg;
  if (entity == nullptr) {
    entity = hero.get_facing_entity();
    if (entity == nullptr) {
      // Nothing to lift.
      return false;
    }
  }

  if (!entity->is_on_map() || entity->is_being_removed()) {
    LuaTools::arg_error(l, 2, "Cannot lift an entity that is not on a map");
  }
  if (&entity->get_map() != &hero.get_map()) {
    LuaTools::arg_error(l, 2, "Cannot lift an entity that is on another map");
  }

  if (hero.get_carried_object() != nullptr || !entity->can_be_lifted(hero)) {
    return false;
  }

  entity->start_lifted_by(hero);
  return true;
}

/**
 * \brief Implementation of hero:start_jumping().
 */
static void start_jumping(
    lua_State* l,
    Hero& hero,
    int direction,
    int length,
    std::optional<bool> ignore_obstacles_arg
) {
  bool ignore_obstacles = ignore_obstacles_arg.value_or(false);

  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_jumping(direction, length, ignore_obstacles, false);
}

/**
 * \brief Implementation of hero:start_treasure().
 */
static void start_treasure(
    lua_State* l,
    Hero& hero,
    const std::string& item_name,
    std::optional<int> variant_arg,
    std::optional<std::string> savegame_variable_arg,
    std::optional<LuaBind::Callback> callback_arg
) {
  int variant = variant_arg.value_or(1);
  const std::string& savegame_variable = savegame_variable_arg.value_or("");

  if (!savegame_variable.empty()
      && !LuaTools::is_valid_lua_identifier(savegame_variable)) {
    LuaTools::arg_error(l, 4, std::string(
        "savegame variable identifier expected, got '") +
        savegame_variable + "'");
  }

  if (!hero.get_equipment().item_exists(item_name)) {
    LuaTools::arg_error(l, 2, std::string("No such item: '") + item_name + "'");
  }

  Treasure treasure(item_name, variant, savegame_variable);
  if (treasure.is_found(hero.get_equipment())) {
    LuaTools::arg_error(l, 4, "This treasure is already found");
  }
  if (!treasure.is_obtainable(hero.get_equipment())) {
    LuaTools::arg_error(l, 4, "This treasure is not obtainable");
  }

  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }
  hero.start_treasure(treasure, callback_arg.value_or(LuaBind::Callback()));
}

/**
 * \brief Implementation of hero:start_victory().
 */
static void start_victory(lua_State* l, Hero& hero, std::optional<LuaBind::Callback> callback_arg) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_victory(callback_arg.value_or(LuaBind::Callback()));
}

/**
 * \brief Implementation of hero:start_boomerang().
 */
static void start_boomerang(
    lua_State* l,
    Hero& hero,
    int max_distance,
    int speed,
    const std::string& tunic_preparing_animation,
    const std::string& sprite_name
) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_boomerang(max_distance, speed,
      tunic_preparing_animation, sprite_name);
}

/**
 * \brief Implementation of hero:start_bow().
 */
static void start_bow(lua_State* l, Hero& hero) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_bow();
}

/**
 * \brief Implementation of hero:start_hookshot().
 */
static void start_hookshot(lua_State* l, Hero& hero) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_hookshot();
}

/**
 * \brief Implementation of hero:start_running().
 */
static void start_running(lua_State* l, Hero& hero) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_running();
}

/**
 * \brief Implementation of hero:start_plunging().
 */
static void start_plunging(lua_State* l, Hero& hero) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_plunging();
}

/**
 * \brief Implementation of hero:start_falling().
 */
static void start_falling(lua_State* l, Hero& hero) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  hero.start_falling();
}

/**
 * \brief Implementation of hero:start_back_to_solid_ground().
 */
static void start_back_to_solid_ground(
    lua_State* l,
    Hero& hero,
    std::optional<bool> use_specified_position_arg,
    std::optional<int> end_delay_arg,
    std::optional<bool> with_sound_arg
) {
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot change state: another state is already about to start");
  }

  bool use_specified_position = use_specified_position_arg.value_or(true);
  uint32_t end_delay = static_cast<uint32_t>(end_delay_arg.value_or(0));
  bool with_sound = with_sound_arg.value_or(true);

  hero.start_back_to_solid_ground(use_specified_position, end_delay, with_sound);
}

/**
 * \brief Implementation of hero:start_hurt().
 */
static void start_hurt(lua_State* l, Hero& hero) {

  // There are three possible prototypes:
  // - hero:start_hurt(damage)
  // - hero:start_hurt(source_x, source_y, damage)
  // - hero:start_hurt(source_entity, [source_sprite], damage)
  if (lua_gettop(l) <= 2) {
    // hero:start_hurt(damage)
    int damage = LuaTools::check_int(l, 2);
    hero.hurt(damage);
  }
  else if (lua_isnumber(l, 2)) {
    // hero:start_hurt(source_x, source_y, damage)
    int source_x = LuaTools::check_int(l, 2);
    int source_y = LuaTools::check_int(l, 3);
    int damage = LuaTools::check_int(l, 4);
    hero.hurt(Point(source_x, source_y), damage);
  }
  else {
    // hero:start_hurt(source_entity, [source_sprite], damage)
    Entity& source_entity = *LuaContext::check_entity(l, 2);
    SpritePtr source_sprite;
    int index = 3;
    if (LuaContext::is_sprite(l, 3)) {
      source_sprite = LuaContext::check_sprite(l, 3);
      index = 4;
    }
    int damage = LuaTools::check_int(l, index);
    hero.hurt(source_entity, source_sprite.get(), damage);
  }
}

/**
 * \brief Implementation of hero:start_state().
 */
static void start_state(lua_State* l, Hero& hero, const std::shared_ptr<CustomState>& state) {

  if (state->is_current_state()) {
    LuaTools::arg_error(l, 1, "This state is already active");
  }
  if (hero.get_state()->is_stopping()) {
    LuaTools::error(l, "Cannot start custom state: another state is already about to start");
  }

  hero.start_custom_state(state);
}

/**
 * \brief Implementation of hero:get_state_object().
 */
static std::shared_ptr<CustomState> get_state_object(Hero& hero) {
  if (hero.get_state_name() != "custom") {
    return nullptr;
  }
  return std::static_pointer_cast<CustomState>(hero.get_state());
}

/**
 * \brief Implementation of hero:get_controls().
 */
static ControlsPtr get_controls(Hero& hero) {
  return hero.get_controls();
}

/**
 * \brief Implementation of hero:set_controls().
 */
static void set_controls(Hero& hero, Controls& controls) {
  hero.set_controls(controls.shared_from_this_cast<Controls>());
}

/**
 * \brief Implementation of hero:get_life().
 */
static int get_life(Hero& hero) {
  return hero.get_equipment().get_life();
}

/**
 * \brief Implementation of hero:set_life().
 */
static void set_life(Hero& hero, int life) {
  hero.get_equipment().set_life(life);
}

/**
 * \brief Implementation of hero:add_life().
 */
static void add_life(Hero& hero, int life) {
  hero.get_equipment().add_life(life);
}

/**
 * \brief Implementation of hero:remove_life().
 */
static void remove_life(Hero& hero, int life) {
  hero.get_equipment().remove_life(life);
}

/**
 * \brief Implementation of hero:get_max_life().
 */
static int get_max_life(Hero& hero) {
  return hero.get_equipment().get_max_life();
}

/**
 * \brief Implementation of hero:set_max_life().
 */
static void set_max_life(Hero& hero, int max_life) {
  hero.get_equipment().set_max_life(max_life);
}

/**
 * \brief Implementation of hero:add_max_life().
 */
static void add_max_life(Hero& hero, int life_to_add) {
  Equipment& equipment = hero.get_equipment();
  int max_life = equipment.get_max_life();
  equipment.set_max_life(max_life + life_to_add);
}

/**
 * \brief Implementation of hero:get_money().
 */
static int get_money(Hero& hero) {
  return hero.get_equipment().get_money();
}

/**
 * \brief Implementation of hero:set_money().
 */
static void set_money(Hero& hero, int money) {
  hero.get_equipment().set_money(money);
}

/**
 * \brief Implementation of hero:add_money().
 */
static void add_money(Hero& hero, int money) {
  hero.get_equipment().add_money(money);
}

/**
 * \brief Implementation of hero:remove_money().
 */
static void remove_money(Hero& hero, int money) {
  hero.get_equipment().remove_money(money);
}

/**
 * \brief Implementation of hero:get_max_money().
 */
static int get_max_money(Hero& hero) {
  return hero.get_equipment().get_max_money();
}

/**
 * \brief Implementation of hero:set_max_money().
 */
static void set_max_money(Hero& hero, int max_money) {
  hero.get_equipment().set_max_money(max_money);
}

/**
 * \brief Implementation of hero:get_magic().
 */
static int get_magic(Hero& hero) {
  return hero.get_equipment().get_magic();
}

/**
 * \brief Implementation of hero:set_magic().
 */
static void set_magic(Hero& hero, int magic) {
  hero.get_equipment().set_magic(magic);
}

/**
 * \brief Implementation of hero:add_magic().
 */
static void add_magic(Hero& hero, int magic) {
  hero.get_equipment().add_magic(magic);
}

/**
 * \brief Implementation of hero:remove_magic().
 */
static void remove_magic(Hero& hero, int magic) {
  hero.get_equipment().remove_magic(magic);
}

/**
 * \brief Implementation of hero:get_max_magic().
 */
static int get_max_magic(Hero& hero) {
  return hero.get_equipment().get_max_magic();
}

/**
 * \brief Implementation of hero:set_max_magic().
 */
static void set_max_magic(lua_State* l, Hero& hero, int magic) {
  if (magic < 0) {
    LuaTools::arg_error(l, 2, "Invalid magic points value: must be positive or zero");
  }

  hero.get_equipment().set_max_magic(magic);
}

/**
 * \brief Implementation of hero:has_ability().
 */
static bool has_ability(Hero& hero, Ability ability) {
  return hero.get_equipment().has_ability(ability);
}

/**
 * \brief Implementation of hero:get_ability().
 */
static int get_ability(lua_State* l, Hero& hero, Ability ability) {
  if (ability == Ability::SWORD_KNOWLEDGE) {
    LuaTools::arg_error(l, 2, "Invalid ability name 'sword_knowledge': use 'sword_spin_attack' instead");
  }

  return hero.get_equipment().get_ability(ability);
}

/**
 * \brief Implementation of hero:set_ability().
 */
static void set_ability(lua_State* l, Hero& hero, Ability ability, int level) {
  if (ability == Ability::SWORD_KNOWLEDGE) {
    LuaTools::arg_error(l, 2, "Invalid ability name 'sword_knowledge': use 'sword_spin_attack' instead");
  }

  hero.get_equipment().set_ability(ability, level);
}

/**
 * \brief Implementation of hero:get_item().
 */
static EquipmentItem* get_item(lua_State* l, Hero& hero, const std::string& item_name) {
  if (!hero.get_equipment().item_exists(item_name)) {
    LuaTools::error(l, std::string("No such item: '") + item_name + "'");
  }

  return &hero.get_equipment().get_item(item_name);
}

/**
 * \brief Implementation of hero:has_item().
 */
static bool has_item(lua_State* l, Hero& hero, const std::string& item_name) {
  const Equipment& equipment = hero.get_equipment();
  if (!equipment.item_exists(item_name)) {
    LuaTools::error(l, std::string("No such item: '") + item_name + "'");
  }

  if (!equipment.get_item(item_name).is_saved()) {
    LuaTools::error(l, std::string("Item '") + item_name + "' is not saved");
  }

  return equipment.get_item(item_name).get_variant() > 0;
}

/**
 * \brief Implementation of hero:get_item_assigned().
 */
static EquipmentItem* get_item_assigned(lua_State* l, Hero& hero, int slot) {
  if (slot < 1 || slot > Equipment::MAX_ITEM_SLOTS) {
    LuaTools::arg_error(l, 2, "The item slot should be between 1 and " + std::to_string(Equipment::MAX_ITEM_SLOTS));
  }

  return hero.get_equipment().get_item_assigned(slot);
}

/**
 * \brief Implementation of hero:set_item_assigned().
 */
static void set_item_assigned(lua_State* l, Hero& hero, int slot, EquipmentItem* item) {
  if (slot < 1 || slot > Equipment::MAX_ITEM_SLOTS) {
    LuaTools::arg_error(l, 2, "The item slot should be between 1 and " + std::to_string(Equipment::MAX_ITEM_SLOTS));
  }

  if (item != nullptr) {
    if (!item->is_assignable()) {
      LuaTools::arg_error(l, 3, "Item '" + item->get_name() + "' is not assignable");
    }
    if (!item->is_saved()) {
      LuaTools::arg_error(l, 3, "Item '" + item->get_name() + "' is not saved");
    }
    if (item->get_variant() == 0) {
      LuaTools::arg_error(l, 3, "The player does not have the item '" + item->get_name() + "'");
    }
  }

  hero.get_equipment().set_item_assigned(slot, item);
}

/**
 * \brief Implementation of hero:get_attack_item().
 */
static EquipmentItem* get_hero_attack_item(Hero& hero) {
  EquipmentItem* item = hero.get_attack_item();
  if (item != nullptr) {
    return item;
  }
  return hero.get_equipment().get_attack_item();
}

/**
 * \brief Implementation of hero:set_attack_item().
 */
static void set_hero_attack_item(lua_State* l, Hero& hero, EquipmentItem* item) {
  if (item != nullptr && item->get_variant() == 0) {
    LuaTools::arg_error(l, 2, "The player does not have the item '" + item->get_name() + "'");
  }
  hero.set_attack_item(item);
}

/**
 * \brief Notifies Lua that the hero is brandishing a treasure.
 *
 * Lua then manages the treasure's dialog if any.
 *
 * \param treasure The treasure being brandished.
 * \param callback_ref Lua ref to a function to call when the
 * treasure's dialog finishes (possibly an empty ref).
 */
void LuaContext::notify_hero_brandish_treasure(
    Hero& hero,
    const Treasure& treasure,
    const ScopedLuaRef& callback_ref
) {
  // This is getting tricky. We will define our own dialog callback
  // that will do some work and call callback_ref.
  std::ostringstream oss;
  oss << "_treasure." << treasure.get_item_name() << "." << treasure.get_variant();
  const std::string& dialog_id = oss.str();
  Game& game = hero.get_game();

  push_item(current_l, treasure.get_item(hero.get_equipment()));
  lua_pushinteger(current_l, treasure.get_variant());
  push_string(current_l, treasure.get_savegame_variable());
  push_ref(current_l, callback_ref);
  push_hero(current_l, hero);
  lua_pushcclosure(current_l, l_treasure_brandish_finished, 5);
  const ScopedLuaRef& treasure_callback_ref = create_ref();

  if (!CurrentQuest::dialog_exists(dialog_id) || game.is_dialog_enabled()) {
    // Don't show a treasure dialog. Keep brandishing the treasure for some delay
    // and then execute the callback.
    TimerPtr timer = std::make_shared<Timer>(3000);
    push_map(current_l, hero.get_map());
    add_timer(timer, -1, treasure_callback_ref);
    lua_pop(current_l, 1);
  }
  else {
    // Show the treasure dialog and then execute the callback.
    game.start_dialog(dialog_id, ScopedLuaRef(), treasure_callback_ref);
  }
}

/**
 * \brief Callback function executed after the animation of brandishing
 * a treasure.
 *
 * Upvalues: item, variant, savegame variable, callback/nil, hero
 *
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::l_treasure_brandish_finished(lua_State* l) {

  return state_boundary_handle(l, [&] {
    LuaContext& lua_context = get();

    // The treasure's dialog is over.
    EquipmentItem& item = *check_item(l, lua_upvalueindex(1));
    int treasure_variant = LuaTools::check_int(l, lua_upvalueindex(2));
    const std::string& treasure_savegame_variable =
        LuaTools::check_string(l, lua_upvalueindex(3));
    Hero& hero = *check_hero(l, lua_upvalueindex(5));
    lua_pushvalue(l, lua_upvalueindex(4));

    // Check upvalues. Any error here would be the fault of the C++ side
    // because the user cannot call this function.
    SOLARUS_REQUIRE(item.get_game() != nullptr,
        "Equipment item without game");

    SOLARUS_REQUIRE(lua_isnil(l, -1) || lua_isfunction(l, -1),
        "Expected function or nil for treasure callback");

    const Treasure treasure(item.get_name(), treasure_variant, treasure_savegame_variable);

    // Notify the Lua item and the Lua map.
    if (!lua_isnil(l, -1)) {
      // There is a user callback for this treasure.
      lua_context.call_function(0, 0, "treasure callback");
    }
    lua_context.item_on_obtained(item, treasure);
    lua_context.map_on_obtained_treasure(hero.get_map(), treasure, hero);

    if (hero.is_brandishing_treasure()) {
      // The script may have changed the hero's state.
      // If not, stop the treasure state.
      hero.start_free();
    }

    return 0;
  });
}

/**
 * \brief Registers the hero entity type in Lua.
 * \param common_methods Methods common to all entity types.
 * \param metamethods Metamethods common to all entity types.
 */
void LuaContext::register_hero_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> hero_methods = {
    { "teleport", LUA_TO_C_BIND(teleport) },
    { "get_direction", LUA_TO_C_BIND(get_direction) },
    { "set_direction", LUA_TO_C_BIND(set_direction) },
    { "get_walking_speed", LUA_TO_C_BIND(get_walking_speed) },
    { "set_walking_speed", LUA_TO_C_BIND(set_walking_speed) },
    { "save_solid_ground", LUA_TO_C_BIND(save_solid_ground) },
    { "reset_solid_ground", LUA_TO_C_BIND(reset_solid_ground) },
    { "get_solid_ground_position", LUA_TO_C_BIND(get_solid_ground_position) },
    { "get_animation", LUA_TO_C_BIND(get_animation) },
    { "set_animation", LUA_TO_C_BIND(set_animation) },
    { "get_tunic_sprite_id", LUA_TO_C_BIND(get_tunic_sprite_id) },
    { "set_tunic_sprite_id", LUA_TO_C_BIND(set_tunic_sprite_id) },
    { "get_sword_sprite_id", LUA_TO_C_BIND(get_sword_sprite_id) },
    { "set_sword_sprite_id", LUA_TO_C_BIND(set_sword_sprite_id) },
    { "get_sword_sound_id", LUA_TO_C_BIND(get_sword_sound_id) }, // deprecated
    { "set_sword_sound_id", LUA_TO_C_BIND(set_sword_sound_id) }, // deprecated
    { "get_shield_sprite_id", LUA_TO_C_BIND(get_shield_sprite_id) },
    { "set_shield_sprite_id", LUA_TO_C_BIND(set_shield_sprite_id) },
    { "is_blinking", LUA_TO_C_BIND(is_blinking) },
    { "set_blinking", LUA_TO_C_BIND(set_blinking) },
    { "is_invincible", LUA_TO_C_BIND(is_invincible) },
    { "set_invincible", LUA_TO_C_BIND(set_invincible) },
    { "freeze", LUA_TO_C_BIND(freeze) },
    { "unfreeze", LUA_TO_C_BIND(unfreeze) },
    { "walk", LUA_TO_C_BIND(walk) },  // TODO use the more general movement:start
    { "start_attack", LUA_TO_C_BIND(start_attack) },
    { "start_attack_loading", LUA_TO_C_BIND(start_attack_loading) },
    { "start_item", LUA_TO_C_BIND(start_item) },
    { "start_grabbing", LUA_TO_C_BIND(start_grabbing) },
    { "start_lifting", LUA_TO_C_BIND(start_lifting) },
    { "start_jumping", LUA_TO_C_BIND(start_jumping) },
    { "start_treasure", LUA_TO_C_BIND(start_treasure) },
    { "start_victory", LUA_TO_C_BIND(start_victory) },
    { "start_boomerang", LUA_TO_C_BIND(start_boomerang) },
    { "start_bow", LUA_TO_C_BIND(start_bow) },
    { "start_hookshot", LUA_TO_C_BIND(start_hookshot) },
    { "start_running", LUA_TO_C_BIND(start_running) },
    { "start_hurt", LUA_TO_C_BIND(start_hurt) },
    { "get_state", LUA_TO_C_BIND(entity_api_get_state) },
    { "get_state_object", LUA_TO_C_BIND(get_state_object) },
  };
  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    hero_methods.insert(hero_methods.end(), {
      { "get_carried_object", LUA_TO_C_BIND(get_carried_object) },
      { "start_state", LUA_TO_C_BIND(start_state) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    const std::vector<luaL_Reg> hero_2_0_methods = {
      { "get_controls", LUA_TO_C_BIND(get_controls) },
      { "set_controls", LUA_TO_C_BIND(set_controls) },
      { "get_swimming_speed", LUA_TO_C_BIND(get_swimming_speed) },
      { "set_swimming_speed", LUA_TO_C_BIND(set_swimming_speed) },
      { "get_can_swim_faster", LUA_TO_C_BIND(get_can_swim_faster) },
      { "set_can_swim_faster", LUA_TO_C_BIND(set_can_swim_faster) },
      { "get_push_delay", LUA_TO_C_BIND(get_push_delay) },
      { "set_push_delay", LUA_TO_C_BIND(set_push_delay) },
      { "get_carry_height", LUA_TO_C_BIND(get_carry_height) },
      { "set_carry_height", LUA_TO_C_BIND(set_carry_height) },
      { "get_life", LUA_TO_C_BIND(get_life) },
      { "set_life", LUA_TO_C_BIND(set_life) },
      { "add_life", LUA_TO_C_BIND(add_life) },
      { "remove_life", LUA_TO_C_BIND(remove_life) },
      { "get_max_life", LUA_TO_C_BIND(get_max_life) },
      { "set_max_life", LUA_TO_C_BIND(set_max_life) },
      { "add_max_life", LUA_TO_C_BIND(add_max_life) },
      { "get_money", LUA_TO_C_BIND(get_money) },
      { "set_money", LUA_TO_C_BIND(set_money) },
      { "add_money", LUA_TO_C_BIND(add_money) },
      { "remove_money", LUA_TO_C_BIND(remove_money) },
      { "get_max_money", LUA_TO_C_BIND(get_max_money) },
      { "set_max_money", LUA_TO_C_BIND(set_max_money) },
      { "get_magic", LUA_TO_C_BIND(get_magic) },
      { "set_magic", LUA_TO_C_BIND(set_magic) },
      { "add_magic", LUA_TO_C_BIND(add_magic) },
      { "remove_magic", LUA_TO_C_BIND(remove_magic) },
      { "get_max_magic", LUA_TO_C_BIND(get_max_magic) },
      { "set_max_magic", LUA_TO_C_BIND(set_max_magic) },
      { "has_ability", LUA_TO_C_BIND(has_ability) },
      { "get_ability", LUA_TO_C_BIND(get_ability) },
      { "set_ability", LUA_TO_C_BIND(set_ability) },
      { "get_item", LUA_TO_C_BIND(get_item) },
      { "has_item", LUA_TO_C_BIND(has_item) },
      { "get_item_assigned", LUA_TO_C_BIND(get_item_assigned) },
      { "set_item_assigned", LUA_TO_C_BIND(set_item_assigned) },
      { "get_sword_sound", LUA_TO_C_BIND(get_sword_sound) },
      { "set_sword_sound", LUA_TO_C_BIND(set_sword_sound) },
      { "get_falling_sound", LUA_TO_C_BIND(get_falling_sound) },
      { "set_falling_sound", LUA_TO_C_BIND(set_falling_sound) },
      { "get_respawn_sound", LUA_TO_C_BIND(get_respawn_sound) },
      { "set_respawn_sound", LUA_TO_C_BIND(set_respawn_sound) },
      { "get_landing_sound", LUA_TO_C_BIND(get_landing_sound) },
      { "set_landing_sound", LUA_TO_C_BIND(set_landing_sound) },
      { "get_jumping_sound", LUA_TO_C_BIND(get_jumping_sound) },
      { "set_jumping_sound", LUA_TO_C_BIND(set_jumping_sound) },
      { "get_hurt_sound", LUA_TO_C_BIND(get_hurt_sound) },
      { "set_hurt_sound", LUA_TO_C_BIND(set_hurt_sound) },
      { "get_sinking_sound", LUA_TO_C_BIND(get_sinking_sound) },
      { "set_sinking_sound", LUA_TO_C_BIND(set_sinking_sound) },
      { "get_swimming_sound", LUA_TO_C_BIND(get_swimming_sound) },
      { "set_swimming_sound", LUA_TO_C_BIND(set_swimming_sound) },
      { "get_walking_on_grass_sound", LUA_TO_C_BIND(get_walking_on_grass_sound) },
      { "set_walking_on_grass_sound", LUA_TO_C_BIND(set_walking_on_grass_sound) },
      { "get_walking_on_water_sound", LUA_TO_C_BIND(get_walking_on_water_sound) },
      { "set_walking_on_water_sound", LUA_TO_C_BIND(set_walking_on_water_sound) },
      { "get_lifting_sound", LUA_TO_C_BIND(get_lifting_sound) },
      { "set_lifting_sound", LUA_TO_C_BIND(set_lifting_sound) },
      { "get_running_sound", LUA_TO_C_BIND(get_running_sound) },
      { "set_running_sound", LUA_TO_C_BIND(set_running_sound) },
      { "get_running_obstacle_sound", LUA_TO_C_BIND(get_running_obstacle_sound) },
      { "set_running_obstacle_sound", LUA_TO_C_BIND(set_running_obstacle_sound) },
      { "get_spin_attack_load_sound", LUA_TO_C_BIND(get_spin_attack_load_sound) },
      { "set_spin_attack_load_sound", LUA_TO_C_BIND(set_spin_attack_load_sound) },
      { "get_spin_attack_release_sound", LUA_TO_C_BIND(get_spin_attack_release_sound) },
      { "set_spin_attack_release_sound", LUA_TO_C_BIND(set_spin_attack_release_sound) },
      { "get_victory_sound", LUA_TO_C_BIND(get_victory_sound) },
      { "set_victory_sound", LUA_TO_C_BIND(set_victory_sound) },
    };
    // Avoid GCC 5.1+ false positive warnings when inserting a big initializer list.
    hero_methods.reserve(hero_methods.size() + hero_2_0_methods.size());
    hero_methods.insert(hero_methods.end(), hero_2_0_methods.begin(), hero_2_0_methods.end());
  }

  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    hero_methods.insert(hero_methods.end(), {
      { "get_brandish_offset", LUA_TO_C_BIND(get_brandish_offset) },
      { "set_brandish_offset", LUA_TO_C_BIND(set_brandish_offset) },
      { "get_state_animation", LUA_TO_C_BIND(get_state_animation) },
      { "set_state_animation", LUA_TO_C_BIND(set_state_animation) },
      { "get_state_animations", LUA_TO_C_BIND(get_state_animations) },
      { "set_state_animations", LUA_TO_C_BIND(set_state_animations) },
      { "get_hitbox_size", LUA_TO_C_BIND(get_hitbox_size) },
      { "set_hitbox_size", LUA_TO_C_BIND(set_hitbox_size) },
      { "get_hitbox_offset", LUA_TO_C_BIND(get_hitbox_offset) },
      { "set_hitbox_offset", LUA_TO_C_BIND(set_hitbox_offset) },
      { "get_attack_item", LUA_TO_C_BIND(get_hero_attack_item) },
      { "set_attack_item", LUA_TO_C_BIND(set_hero_attack_item) },
      { "get_sword_tapping_sound_against", LUA_TO_C_BIND(get_sword_tapping_sound_against) },
      { "set_sword_tapping_sound_against", LUA_TO_C_BIND(set_sword_tapping_sound_against) },
      { "get_sword_tapping_sounds", LUA_TO_C_BIND(get_sword_tapping_sounds) },
      { "set_sword_tapping_sounds", LUA_TO_C_BIND(set_sword_tapping_sounds) },
      { "start_plunging", LUA_TO_C_BIND(start_plunging) },
      { "start_falling", LUA_TO_C_BIND(start_falling) },
      { "start_back_to_solid_ground", LUA_TO_C_BIND(start_back_to_solid_ground) },
      { "get_sword_stars_sprite_id", LUA_TO_C_BIND(get_sword_stars_sprite_id) },
      { "set_sword_stars_sprite_id", LUA_TO_C_BIND(set_sword_stars_sprite_id) },
      { "get_shadow_sprite_id", LUA_TO_C_BIND(get_shadow_sprite_id) },
      { "set_shadow_sprite_id", LUA_TO_C_BIND(set_shadow_sprite_id) },
      { "get_trail_sprite_id", LUA_TO_C_BIND(get_trail_sprite_id) },
      { "set_trail_sprite_id", LUA_TO_C_BIND(set_trail_sprite_id) },
      { "get_walking_on_grass_sprite_id", LUA_TO_C_BIND(get_walking_on_grass_sprite_id) },
      { "set_walking_on_grass_sprite_id", LUA_TO_C_BIND(set_walking_on_grass_sprite_id) },
      { "get_walking_on_water_sprite_id", LUA_TO_C_BIND(get_walking_on_water_sprite_id) },
      { "set_walking_on_water_sprite_id", LUA_TO_C_BIND(set_walking_on_water_sprite_id) },
    });
  }

  hero_methods.insert(hero_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::HERO),
    {},
    hero_methods,
    metamethods
  );
}

}  // namespace Solarus
