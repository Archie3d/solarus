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
#include "solarus/entities/CarriedObject.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type carried object.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a carried object.
 */
bool LuaContext::is_carried_object(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::CARRIED_OBJECT));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * carried object and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The carried object.
 */
std::shared_ptr<CarriedObject> LuaContext::check_carried_object(lua_State* l, int index) {
  return std::static_pointer_cast<CarriedObject>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::CARRIED_OBJECT)
  ));
}

/**
 * \brief Pushes a carried object userdata onto the stack.
 * \param l A Lua context.
 * \param carried_object A carried object.
 */
void LuaContext::push_carried_object(lua_State* l, CarriedObject& carried_object) {
  push_userdata(l, carried_object);
}

/**
 * \brief Implementation of carried_object:get_carrier().
 */
static EntityPtr get_carrier(CarriedObject& carried_object) {
  return carried_object.get_carrier();
}

/**
 * \brief Implementation of carried_object:get_destruction_sound().
 */
static std::optional<std::string> get_destruction_sound(CarriedObject& carried_object) {
  const std::string& destruction_sound_id = carried_object.get_destruction_sound();
  return destruction_sound_id.empty() ? std::nullopt : std::make_optional(destruction_sound_id);
}

/**
 * \brief Implementation of carried_object:set_destruction_sound().
 */
static void set_destruction_sound(CarriedObject& carried_object, std::optional<std::string> sound_id_arg) {
  carried_object.set_destruction_sound(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of carried_object:get_throwing_sound().
 */
static std::optional<std::string> get_throwing_sound(CarriedObject& carried_object) {
  const std::string& sound_id = carried_object.get_throwing_sound();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of carried_object:set_throwing_sound().
 */
static void set_throwing_sound(CarriedObject& carried_object, std::optional<std::string> sound_id_arg) {
  carried_object.set_throwing_sound(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of carried_object:get_falling_sound().
 */
static std::optional<std::string> get_falling_sound(CarriedObject& carried_object) {
  const std::string& sound_id = carried_object.get_falling_sound();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of carried_object:set_falling_sound().
 */
static void set_falling_sound(CarriedObject& carried_object, std::optional<std::string> sound_id_arg) {
  carried_object.set_falling_sound(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of carried_object:get_sinking_sound().
 */
static std::optional<std::string> get_sinking_sound(CarriedObject& carried_object) {
  const std::string& sound_id = carried_object.get_sinking_sound();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of carried_object:set_sinking_sound().
 */
static void set_sinking_sound(CarriedObject& carried_object, std::optional<std::string> sound_id_arg) {
  carried_object.set_sinking_sound(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of carried_object:get_exploding_sound().
 */
static std::optional<std::string> get_exploding_sound(CarriedObject& carried_object) {
  const std::string& sound_id = carried_object.get_exploding_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of carried_object:set_exploding_sound().
 */
static void set_exploding_sound(CarriedObject& carried_object, std::optional<std::string> sound_id_arg) {
  carried_object.set_exploding_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of carried_object:get_damage_on_enemies().
 */
static int get_damage_on_enemies(CarriedObject& carried_object) {
  return carried_object.get_damage_on_enemies();
}

/**
 * \brief Implementation of carried_object:set_damage_on_enemies().
 */
static void set_damage_on_enemies(CarriedObject& carried_object, int damage_on_enemies) {
  carried_object.set_damage_on_enemies(damage_on_enemies);
}

/**
 * \brief Implementation of carried_object:get_object_height().
 */
static int get_object_height(CarriedObject& carried_object) {
  return carried_object.get_object_height();
}

/**
 * \brief Implementation of carried_object:set_object_height().
 */
static void set_object_height(CarriedObject& carried_object, int height) {
  carried_object.set_object_height(height);
}

/**
 * \brief Calls the on_lifted() method of a Lua carried object.
 *
 * Does nothing if the method is not defined.
 *
 * \param carried_object A carried object.
 */
void LuaContext::carried_object_on_lifted(CarriedObject& carried_object) {

  if (!userdata_has_field(carried_object, "on_lifted")) {
    return;
  }
  run_on_main([this, &carried_object](lua_State* l){
    push_carried_object(l, carried_object);
    on_lifted();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_thrown() method of a Lua carried object.
 *
 * Does nothing if the method is not defined.
 *
 * \param carried_object A carried object.
 */
void LuaContext::carried_object_on_thrown(CarriedObject& carried_object) {

  if (!userdata_has_field(carried_object, "on_thrown")) {
    return;
  }
  run_on_main([this, &carried_object](lua_State* l){
    push_carried_object(l, carried_object);
    on_thrown();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_breaking() method of a Lua carried object.
 *
 * Does nothing if the method is not defined.
 *
 * \param carried_object A carried object.
 */
void LuaContext::carried_object_on_breaking(CarriedObject& carried_object) {

  if (!userdata_has_field(carried_object, "on_breaking")) {
    return;
  }
  run_on_main([this, &carried_object](lua_State* l){
    push_carried_object(l, carried_object);
    on_breaking();
    lua_pop(l, 1);
  });
}

void LuaContext::register_carried_object_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> carried_object_methods = {
  };
  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    carried_object_methods.insert(carried_object_methods.end(), {
        { "get_carrier", LUA_TO_C_BIND(get_carrier) },
        { "get_destruction_sound", LUA_TO_C_BIND(get_destruction_sound) },
        { "set_destruction_sound", LUA_TO_C_BIND(set_destruction_sound) },
        { "get_damage_on_enemies", LUA_TO_C_BIND(get_damage_on_enemies) },
        { "set_damage_on_enemies", LUA_TO_C_BIND(set_damage_on_enemies) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    carried_object_methods.insert(carried_object_methods.end(), {
        { "get_object_height", LUA_TO_C_BIND(get_object_height) },
        { "set_object_height", LUA_TO_C_BIND(set_object_height) },
        { "get_throwing_sound", LUA_TO_C_BIND(get_throwing_sound) },
        { "set_throwing_sound", LUA_TO_C_BIND(set_throwing_sound) },
        { "get_falling_sound", LUA_TO_C_BIND(get_falling_sound) },
        { "set_falling_sound", LUA_TO_C_BIND(set_falling_sound) },
        { "get_sinking_sound", LUA_TO_C_BIND(get_sinking_sound) },
        { "set_sinking_sound", LUA_TO_C_BIND(set_sinking_sound) },
        { "get_exploding_sound", LUA_TO_C_BIND(get_exploding_sound) },
        { "set_exploding_sound", LUA_TO_C_BIND(set_exploding_sound) },
    });
  }

  carried_object_methods.insert(carried_object_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::CARRIED_OBJECT),
      {},
      carried_object_methods,
      metamethods
  );
}

}  // namespace Solarus
