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
#include "solarus/core/Treasure.h"
#include "solarus/entities/Destructible.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/GroundInfo.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type destructible object.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a destructible object.
 */
bool LuaContext::is_destructible(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::DESTRUCTIBLE));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * destructible object and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The destructible object.
 */
std::shared_ptr<Destructible> LuaContext::check_destructible(lua_State* l, int index) {
  return std::static_pointer_cast<Destructible>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::DESTRUCTIBLE)
  ));
}

/**
 * \brief Pushes a destructible userdata onto the stack.
 * \param l A Lua context.
 * \param destructible A destructible object.
 */
void LuaContext::push_destructible(lua_State* l, Destructible& destructible) {
  push_userdata(l, destructible);
}

/**
 * \brief Implementation of destructible:get_treasure().
 */
static LuaBind::OnStack get_treasure(lua_State* l, Destructible& destructible) {
  const Treasure& treasure = destructible.get_treasure();

  if (treasure.get_item_name().empty()) {
    lua_pushnil(l);
    return { 1 };
  }

  LuaContext::push_string(l, treasure.get_item_name());
  lua_pushinteger(l, treasure.get_variant());
  if (!treasure.is_saved()) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_string(l, treasure.get_savegame_variable());
  }
  return { 3 };
}

/**
 * \brief Implementation of destructible:set_treasure().
 */
static void set_treasure(
    lua_State* l,
    Destructible& destructible,
    std::optional<std::string> item_name_arg,
    std::optional<int> variant_arg,
    std::optional<std::string> savegame_variable_arg
) {
  const std::string& item_name = item_name_arg.value_or("");
  const int variant = variant_arg.value_or(1);
  const std::string& savegame_variable = savegame_variable_arg.value_or("");

  if (!savegame_variable.empty()
      && !LuaTools::is_valid_lua_identifier(savegame_variable)) {
    LuaTools::arg_error(l, 4,
        std::string("savegame variable identifier expected, got '")
    + savegame_variable + "'");
  }

  destructible.set_treasure(Treasure(item_name, variant, savegame_variable));
}

/**
 * \brief Implementation of destructible:get_destruction_sound().
 */
static std::optional<std::string> get_destruction_sound(Destructible& destructible) {
  const std::string& sound_id = destructible.get_destruction_sound();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of destructible:set_destruction_sound().
 */
static void set_destruction_sound(Destructible& destructible, std::optional<std::string> sound_id_arg) {
  destructible.set_destruction_sound(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of destructible:get_exploding_sound().
 */
static std::optional<std::string> get_exploding_sound(Destructible& destructible) {
  const std::string& sound_id = destructible.get_exploding_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of destructible:set_exploding_sound().
 */
static void set_exploding_sound(Destructible& destructible, std::optional<std::string> sound_id_arg) {
  destructible.set_exploding_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of destructible:get_can_be_cut().
 */
static bool get_can_be_cut(Destructible& destructible) {
  return destructible.get_can_be_cut();
}

/**
 * \brief Implementation of destructible:set_can_be_cut().
 */
static void set_can_be_cut(Destructible& destructible, std::optional<bool> can_be_cut_arg) {
  destructible.set_can_be_cut(can_be_cut_arg.value_or(true));
}

/**
 * \brief Implementation of destructible:get_cut_method().
 */
static Destructible::CutMethod get_cut_method(Destructible& destructible) {
  return destructible.get_cut_method();
}

/**
 * \brief Implementation of destructible:set_cut_method().
 */
static void set_cut_method(Destructible& destructible, Destructible::CutMethod cut_method) {
  destructible.set_cut_method(cut_method);
}

/**
 * \brief Implementation of destructible:get_can_explode().
 */
static bool get_can_explode(Destructible& destructible) {
  return destructible.get_can_explode();
}

/**
 * \brief Implementation of destructible:set_can_explode().
 */
static void set_can_explode(Destructible& destructible, std::optional<bool> can_explode_arg) {
  destructible.set_can_explode(can_explode_arg.value_or(true));
}

/**
 * \brief Implementation of destructible:get_can_regenerate().
 */
static bool get_can_regenerate(Destructible& destructible) {
  return destructible.get_can_regenerate();
}

/**
 * \brief Implementation of destructible:set_can_regenerate().
 */
static void set_can_regenerate(Destructible& destructible, std::optional<bool> can_regenerate_arg) {
  destructible.set_can_regenerate(can_regenerate_arg.value_or(true));
}

/**
 * \brief Implementation of destructible:get_damage_on_enemies().
 */
static int get_damage_on_enemies(Destructible& destructible) {
  return destructible.get_damage_on_enemies();
}

/**
 * \brief Implementation of destructible:set_damage_on_enemies().
 */
static void set_damage_on_enemies(Destructible& destructible, int damage_on_enemies) {
  destructible.set_damage_on_enemies(damage_on_enemies);
}

/**
 * \brief Implementation of destructible:get_modified_ground().
 */
static Ground get_modified_ground(Destructible& destructible) {
  return destructible.get_modified_ground();
}

/**
 * \brief Calls the on_looked() method of a Lua destructible.
 *
 * Does nothing if the method is not defined.
 *
 * \param destructible A destructible object.
 */
void LuaContext::destructible_on_looked(Destructible& destructible) {

  if (!userdata_has_field(destructible, "on_looked")) {
    return;
  }
  run_on_main([this, &destructible](lua_State* l){
    push_destructible(l, destructible);
    on_looked();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_cut() method of a Lua destructible.
 *
 * Does nothing if the method is not defined.
 *
 * \param destructible A destructible object.
 */
void LuaContext::destructible_on_cut(Destructible& destructible) {

  if (!userdata_has_field(destructible, "on_cut")) {
    return;
  }
  run_on_main([this, &destructible](lua_State* l){
    push_destructible(l, destructible);
    on_cut();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_exploded() method of a Lua destructible.
 *
 * Does nothing if the method is not defined.
 *
 * \param destructible A destructible object.
 */
void LuaContext::destructible_on_exploded(Destructible& destructible) {

  if (!userdata_has_field(destructible, "on_exploded")) {
    return;
  }
  run_on_main([this, &destructible](lua_State* l){
    push_destructible(l, destructible);
    on_exploded();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_regenerating() method of a Lua destructible.
 *
 * Does nothing if the method is not defined.
 *
 * \param destructible A destructible object.
 */
void LuaContext::destructible_on_regenerating(Destructible& destructible) {

  if (!userdata_has_field(destructible, "on_regenerating")) {
    return;
  }

  run_on_main([this, &destructible](lua_State* l){
    push_destructible(l, destructible);
    on_regenerating();
    lua_pop(l, 1);
  });
}

void LuaContext::register_destructible_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> destructible_methods = {
      { "get_treasure", LUA_TO_C_BIND(get_treasure) },
      { "set_treasure", LUA_TO_C_BIND(set_treasure) },
      { "get_destruction_sound", LUA_TO_C_BIND(get_destruction_sound) },
      { "set_destruction_sound", LUA_TO_C_BIND(set_destruction_sound) },
      { "get_can_be_cut", LUA_TO_C_BIND(get_can_be_cut) },
      { "set_can_be_cut", LUA_TO_C_BIND(set_can_be_cut) },
      { "get_cut_method", LUA_TO_C_BIND(get_cut_method) },
      { "set_cut_method", LUA_TO_C_BIND(set_cut_method) },
      { "get_can_explode", LUA_TO_C_BIND(get_can_explode) },
      { "set_can_explode", LUA_TO_C_BIND(set_can_explode) },
      { "get_can_regenerate", LUA_TO_C_BIND(get_can_regenerate) },
      { "set_can_regenerate", LUA_TO_C_BIND(set_can_regenerate) },
      { "get_damage_on_enemies", LUA_TO_C_BIND(get_damage_on_enemies) },
      { "set_damage_on_enemies", LUA_TO_C_BIND(set_damage_on_enemies) },
      { "get_modified_ground", LUA_TO_C_BIND(get_modified_ground) },
  };
  if (CurrentQuest::is_format_at_least({ 2, 1 })) {
    destructible_methods.insert(destructible_methods.end(), {
        { "cut", LUA_TO_C_BIND(&Destructible::cut) },
    });
  }
  if (CurrentQuest::is_format_at_most({ 1, 5 })) {
    destructible_methods.insert(destructible_methods.end(), {
        // Available to all entities since 1.6.
        { "get_weight", LUA_TO_C_BIND(entity_api_get_weight) },
        { "set_weight", LUA_TO_C_BIND(entity_api_set_weight) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    destructible_methods.insert(destructible_methods.end(), {
        { "get_exploding_sound", LUA_TO_C_BIND(get_exploding_sound) },
        { "set_exploding_sound", LUA_TO_C_BIND(set_exploding_sound) },
    });
  }

  destructible_methods.insert(destructible_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::DESTRUCTIBLE),
      {},
      destructible_methods,
      metamethods
  );
}

}  // namespace Solarus
