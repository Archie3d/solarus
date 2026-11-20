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
#include "solarus/core/CurrentQuest.h"
#include "solarus/entities/CustomEntity.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/Hero.h"
#include "solarus/entities/GroundInfo.h"
#include "solarus/graphics/Sprite.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type custom entity.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a custom entity.
 */
bool LuaContext::is_custom_entity(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::CUSTOM));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * custom entity and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The custom entity.
 */
std::shared_ptr<CustomEntity> LuaContext::check_custom_entity(lua_State* l, int index) {
  return std::static_pointer_cast<CustomEntity>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::CUSTOM)
  ));
}

/**
 * \brief Pushes a custom entity userdata onto the stack.
 * \param l A Lua context.
 * \param entity A custom entity.
 */
void LuaContext::push_custom_entity(lua_State* l, CustomEntity& entity) {
  push_userdata(l, entity);
}

/**
 * \brief Implementation of custom_entity:get_model().
 */
static const std::string& get_model(CustomEntity& entity) {
  return entity.get_model();
}

/**
 * \brief Implementation of custom_entity:get_direction().
 */
static int get_direction(CustomEntity& entity) {
  return entity.get_direction();
}

/**
 * \brief Implementation of custom_entity:set_direction().
 */
static void set_direction(CustomEntity& entity, int direction) {
  entity.set_sprites_direction(direction);
}

/**
 * \brief Implementation of custom_entity:set_traversable_by().
 *
 * Kept partially raw: the first argument is an optional entity type name
 * and the last one may be a boolean, a function or nil.
 */
static void set_traversable_by(lua_State* l, CustomEntity& entity) {

  bool type_specific = false;
  EntityType type = EntityType::TILE;
  int index = 2;
  if (lua_isstring(l, index)) {
    ++index;
    type_specific = true;
    type = LuaTools::check_enum<EntityType>(
        l, 2
    );
  }

  if (lua_isnil(l, index)) {
    // Reset the setting.
    if (!type_specific) {
      entity.reset_traversable_by_entities();
    }
    else {
      entity.reset_traversable_by_entities(type);
    }
  }
  else if (lua_isboolean(l, index)) {
    // Boolean value.
    bool traversable = lua_toboolean(l, index);
    if (!type_specific) {
      entity.set_traversable_by_entities(traversable);
    }
    else {
      entity.set_traversable_by_entities(type, traversable);
    }
  }
  else if (lua_isfunction(l, index)) {
    // Custom boolean function.
    const ScopedLuaRef& traversable_test_ref = LuaTools::check_function(l, index);
    if (!type_specific) {
      entity.set_traversable_by_entities(traversable_test_ref);
    }
    else {
      entity.set_traversable_by_entities(type, traversable_test_ref);
    }
  }
  else {
    LuaTools::type_error(l, index, "boolean, function or nil");
  }
}

/**
 * \brief Implementation of custom_entity:set_can_traverse().
 *
 * Kept partially raw: the first argument is an optional entity type name
 * and the last one may be a boolean, a function or nil.
 */
static void set_can_traverse(lua_State* l, CustomEntity& entity) {

  bool type_specific = false;
  EntityType type = EntityType::TILE;
  int index = 2;
  if (lua_isstring(l, index)) {
    ++index;
    type_specific = true;
    type = LuaTools::check_enum<EntityType>(
        l, 2
    );
  }

  if (lua_isnil(l, index)) {
    // Reset the setting.
    if (!type_specific) {
      entity.reset_can_traverse_entities();
    }
    else {
      entity.reset_can_traverse_entities(type);
    }
  }
  else if (lua_isboolean(l, index)) {
    // Boolean value.
    bool traversable = lua_toboolean(l, index);
    if (!type_specific) {
      entity.set_can_traverse_entities(traversable);
    }
    else {
      entity.set_can_traverse_entities(type, traversable);
    }
  }
  else if (lua_isfunction(l, index)) {
    // Custom boolean function.
    const ScopedLuaRef& traversable_test_ref = LuaTools::check_function(l, index);
    if (!type_specific) {
      entity.set_can_traverse_entities(traversable_test_ref);
    }
    else {
      entity.set_can_traverse_entities(type, traversable_test_ref);
    }
  }
  else {
    LuaTools::type_error(l, index, "boolean, function or nil");
  }
}

/**
 * \brief Implementation of custom_entity:can_traverse_ground().
 */
static bool can_traverse_ground(CustomEntity& entity, Ground ground) {
  return entity.can_traverse_ground(ground);
}

/**
 * \brief Implementation of custom_entity:set_can_traverse_ground().
 */
static void set_can_traverse_ground(CustomEntity& entity, Ground ground, std::optional<bool> traversable) {
  if (!traversable.has_value()) {
    entity.reset_can_traverse_ground(ground);
  }
  else {
    entity.set_can_traverse_ground(ground, *traversable);
  }
}

/**
 * \brief Implementation of custom_entity:add_collision_test().
 *
 * Kept partially raw: the second argument may be a built-in collision mode
 * name or a custom collision test function.
 */
static void add_collision_test(lua_State* l, CustomEntity& entity) {

  const ScopedLuaRef& callback_ref = LuaTools::check_function(l, 3);

  if (lua_isstring(l, 2)) {
    // Built-in collision test.
    CollisionMode collision_mode = LuaTools::check_enum<CollisionMode>(l, 2,
        EnumInfoTraits<CollisionMode>::names_no_none_no_custom
    );
    entity.add_collision_test(collision_mode, callback_ref);
  }
  else if (lua_isfunction(l, 2)) {
    // Custom collision test.
    const ScopedLuaRef& collision_test_ref = LuaTools::check_function(l, 2);
    entity.add_collision_test(collision_test_ref, callback_ref);
  }
  else {
    LuaTools::type_error(l, 2, "string or function");
  }
}

/**
 * \brief Implementation of custom_entity:clear_collision_tests().
 */
static void clear_collision_tests(CustomEntity& entity) {
  entity.clear_collision_tests();
}

/**
 * \brief Implementation of custom_entity:get_modified_ground().
 */
static std::optional<Ground> get_modified_ground(CustomEntity& entity) {

  const Ground modified_ground = entity.get_modified_ground();
  if (modified_ground == Ground::EMPTY) {
    return std::nullopt;
  }
  return modified_ground;
}

/**
 * \brief Implementation of custom_entity:set_modified_ground().
 *
 * Kept partially raw: an explicitly missing argument is an error, but nil
 * is accepted and resets the setting.
 */
static void set_modified_ground(lua_State* l, CustomEntity& entity) {

  Ground modified_ground = Ground::EMPTY;

  if (lua_gettop(l) == 1) {
    LuaTools::type_error(l, 2, "string or nil");
  }
  if (!lua_isnil(l, 2)) {
    modified_ground = LuaTools::check_enum<Ground>(l, 2);
  }

  entity.set_modified_ground(modified_ground);
}

/**
 * \brief Implementation of custom_entity:is_tiled().
 */
static bool is_tiled(CustomEntity& entity) {
  return entity.is_tiled();
}

/**
 * \brief Implementation of custom_entity:set_tiled().
 */
static void set_tiled(CustomEntity& entity, std::optional<bool> tiled_arg) {
  entity.set_tiled(tiled_arg.value_or(true));
}

/**
 * \brief Implementation of custom_entity:get_follow_streams().
 */
static bool get_follow_streams(CustomEntity& entity) {
  return entity.get_follow_streams();
}

/**
 * \brief Implementation of custom_entity:set_follow_streams().
 */
static void set_follow_streams(CustomEntity& entity, std::optional<bool> follow_streams_arg) {
  entity.set_follow_streams(follow_streams_arg.value_or(true));
}

/**
 * \brief Implementation of custom_entity:save_solid_ground().
 */
static void save_solid_ground(lua_State* l, CustomEntity& entity) {

  HeroPtr hero;
  if (lua_gettop(l) >= 2 && !lua_isnil(l, 2)) {
    hero = LuaContext::check_hero(l, 2);
  }
  else {
    hero = entity.get_default_hero().shared_from_this_cast<Hero>();
  }
  hero->set_target_solid_ground_callback(entity.make_solid_ground_callback(*hero));
}

/**
 * \brief Registers the custom entity type to Lua.
 */
void LuaContext::register_custom_entity_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> custom_entity_methods = {
    { "get_model", LUA_TO_C_BIND(get_model) },
    { "set_size", LUA_TO_C_BIND(entity_api_set_size) },
    { "set_origin", LUA_TO_C_BIND(entity_api_set_origin) },
    { "get_direction", LUA_TO_C_BIND(get_direction) },
    { "set_direction", LUA_TO_C_BIND(set_direction) },
    { "set_traversable_by", LUA_TO_C_BIND(set_traversable_by) },
    { "set_can_traverse", LUA_TO_C_BIND(set_can_traverse) },
    { "can_traverse_ground", LUA_TO_C_BIND(can_traverse_ground) },
    { "set_can_traverse_ground", LUA_TO_C_BIND(set_can_traverse_ground) },
    { "add_collision_test", LUA_TO_C_BIND(add_collision_test) },
    { "clear_collision_tests", LUA_TO_C_BIND(clear_collision_tests) },
    { "has_layer_independent_collisions", LUA_TO_C_BIND(entity_api_has_layer_independent_collisions) },
    { "set_layer_independent_collisions", LUA_TO_C_BIND(entity_api_set_layer_independent_collisions) },
    { "get_modified_ground", LUA_TO_C_BIND(get_modified_ground) },
    { "set_modified_ground", LUA_TO_C_BIND(set_modified_ground) },
  };
  if (CurrentQuest::is_format_at_most({ 1, 5 })) {
    // Available to all entities since 1.6.
    custom_entity_methods.insert(custom_entity_methods.end(), {
      { "set_size", LUA_TO_C_BIND(entity_api_set_size) },
      { "set_origin", LUA_TO_C_BIND(entity_api_set_origin) },
      { "is_drawn_in_y_order", LUA_TO_C_BIND(entity_api_is_drawn_in_y_order) },
      { "set_drawn_in_y_order", LUA_TO_C_BIND(entity_api_set_drawn_in_y_order) },
      { "create_sprite", LUA_TO_C_BIND(entity_api_create_sprite) },
      { "remove_sprite", LUA_TO_C_BIND(entity_api_remove_sprite) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    custom_entity_methods.insert(custom_entity_methods.end(), {
      { "is_tiled", LUA_TO_C_BIND(is_tiled) },
      { "set_tiled", LUA_TO_C_BIND(set_tiled) },
      { "get_follow_streams", LUA_TO_C_BIND(get_follow_streams) },
      { "set_follow_streams", LUA_TO_C_BIND(set_follow_streams) },
    });
  }

  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    custom_entity_methods.insert(custom_entity_methods.end(), {
      { "save_solid_ground", LUA_TO_C_BIND(save_solid_ground) },
    });
  }

  custom_entity_methods.insert(custom_entity_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::CUSTOM),
    {},
    custom_entity_methods,
    metamethods
  );
}

}  // namespace Solarus
