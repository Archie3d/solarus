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
#include "solarus/core/Game.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/Pickable.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include <lua.hpp>

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type pickable.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a pickable.
 */
bool LuaContext::is_pickable(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::PICKABLE));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * pickable and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The pickable.
 */
std::shared_ptr<Pickable> LuaContext::check_pickable(lua_State* l, int index) {
  return std::static_pointer_cast<Pickable>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::PICKABLE)
  ));
}

/**
 * \brief Pushes a pickable userdata onto the stack.
 * \param l A Lua context.
 * \param pickable A pickable treasure.
 */
void LuaContext::push_pickable(lua_State* l, Pickable& pickable) {
  push_userdata(l, pickable);
}

/**
 * \brief Implementation of pickable:get_followed_entity().
 */
static LuaBind::OnStack get_followed_entity(lua_State* l, Pickable& pickable) {
  EntityPtr followed_entity = pickable.get_entity_followed();

  if (followed_entity != nullptr) {
    LuaContext::push_entity(l, *followed_entity);
  }
  else {
    lua_pushnil(l);
  }
  return { 1 };
}

/**
 * \brief Implementation of pickable:get_falling_height().
 */
static FallingHeight get_falling_height(Pickable& pickable) {
  return pickable.get_falling_height();
}

/**
 * \brief Implementation of pickable:get_treasure().
 */
static LuaBind::OnStack get_treasure(lua_State* l, Pickable& pickable) {
  const Treasure& treasure = pickable.get_treasure();

  LuaContext::push_item(l, treasure.get_item(pickable.get_game().get_equipment()));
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
 * \brief Implementation of pickable:get_falling_sound().
 */
static std::optional<std::string> get_falling_sound(Pickable& pickable) {
  const std::string& sound_id = pickable.get_falling_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of pickable:set_falling_sound().
 */
static void set_falling_sound(Pickable& pickable, std::optional<std::string> sound_id_arg) {
  pickable.set_falling_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of pickable:get_sinking_sound().
 */
static std::optional<std::string> get_sinking_sound(Pickable& pickable) {
  const std::string& sound_id = pickable.get_sinking_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of pickable:set_sinking_sound().
 */
static void set_sinking_sound(Pickable& pickable, std::optional<std::string> sound_id_arg) {
  pickable.set_sinking_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of pickable:set_pickable_by().
 */
static void set_pickable_by(lua_State* l, Pickable& pickable, const std::string& method, bool enabled) {
  if (method == "sword") {
    pickable.set_pickable_by_sword(enabled);
  }
  else if (method == "boomerang") {
    pickable.set_pickable_by_boomerang(enabled);
  }
  else if (method == "hookshot") {
    pickable.set_pickable_by_hookshot(enabled);
  }
  else {
    LuaTools::arg_error(l, 2, std::string("Unknown pickup method: '") + method + "'");
  }
}

/**
 * \brief Implementation of pickable:is_pickable_by().
 */
static bool is_pickable_by(lua_State* l, Pickable& pickable, const std::string& method) {
  if (method == "sword") {
    return pickable.is_pickable_by_sword();
  }
  if (method == "boomerang") {
    return pickable.is_pickable_by_boomerang();
  }
  if (method == "hookshot") {
    return pickable.is_pickable_by_hookshot();
  }
  LuaTools::arg_error(l, 2, std::string("Unknown pickup method: '") + method + "'");
  return false;
}

/**
 * \brief Registers the pickable entity type in Lua.
 * \param common_methods Methods common to all entities.
 * \param metamethods Metamethods common to all entities.
 */
void LuaContext::register_pickable_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> pickable_methods = {
    { "has_layer_independent_collisions", LUA_TO_C_BIND(entity_api_has_layer_independent_collisions) },
    { "set_layer_independent_collisions", LUA_TO_C_BIND(entity_api_set_layer_independent_collisions) },
    { "get_followed_entity", LUA_TO_C_BIND(get_followed_entity) },
    { "get_falling_height", LUA_TO_C_BIND(get_falling_height) },
    { "get_treasure", LUA_TO_C_BIND(get_treasure) },
  };
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    pickable_methods.insert(pickable_methods.end(), {
      { "get_falling_sound", LUA_TO_C_BIND(get_falling_sound) },
      { "set_falling_sound", LUA_TO_C_BIND(set_falling_sound) },
      { "get_sinking_sound", LUA_TO_C_BIND(get_sinking_sound) },
      { "set_sinking_sound", LUA_TO_C_BIND(set_sinking_sound) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    pickable_methods.insert(pickable_methods.end(), {
      { "set_pickable_by", LUA_TO_C_BIND(set_pickable_by) },
      { "is_pickable_by", LUA_TO_C_BIND(is_pickable_by) },
    });
  }

  pickable_methods.insert(pickable_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::PICKABLE),
    {},
    pickable_methods,
    metamethods
  );
}

}  // namespace Solarus
