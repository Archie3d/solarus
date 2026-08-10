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
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/Stream.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type stream.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a stream.
 */
bool LuaContext::is_stream(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::STREAM));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * stream and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The stream.
 */
std::shared_ptr<Stream> LuaContext::check_stream(lua_State* l, int index) {
  return std::static_pointer_cast<Stream>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::STREAM)
  ));
}

/**
 * \brief Pushes a stream userdata onto the stack.
 * \param l A Lua context.
 * \param stream A stream.
 */
void LuaContext::push_stream(lua_State* l, Stream& stream) {
  push_userdata(l, stream);
}

/**
 * \brief Implementation of stream:get_direction().
 */
static int get_direction(Stream& stream) {
  return stream.get_direction();
}

/**
 * \brief Implementation of stream:set_direction().
 * Keeps lua_State* to validate the direction range.
 */
static void set_direction(lua_State* l, Stream& stream) {
  int direction = LuaTools::check_int(l, 2);

  if (direction < 0 || direction >= 8) {
    LuaTools::arg_error(l, 2, "Invalid stream direction: must be between 0 and 7");
  }

  stream.set_direction(direction);
}

/**
 * \brief Implementation of stream:get_speed().
 */
static int get_speed(Stream& stream) {
  return stream.get_speed();
}

/**
 * \brief Implementation of stream:set_speed().
 */
static void set_speed(Stream& stream, int speed) {
  stream.set_speed(speed);
}

/**
 * \brief Implementation of stream:get_allow_movement().
 */
static bool get_allow_movement(Stream& stream) {
  return stream.get_allow_movement();
}

/**
 * \brief Implementation of stream:set_allow_movement().
 */
static void set_allow_movement(Stream& stream, std::optional<bool> allow_arg) {
  stream.set_allow_movement(allow_arg.value_or(true));
}

/**
 * \brief Implementation of stream:get_allow_attack().
 */
static bool get_allow_attack(Stream& stream) {
  return stream.get_allow_attack();
}

/**
 * \brief Implementation of stream:set_allow_attack().
 */
static void set_allow_attack(Stream& stream, std::optional<bool> allow_arg) {
  stream.set_allow_attack(allow_arg.value_or(true));
}

/**
 * \brief Implementation of stream:get_allow_item().
 */
static bool get_allow_item(Stream& stream) {
  return stream.get_allow_item();
}

/**
 * \brief Implementation of stream:set_allow_item().
 */
static void set_allow_item(Stream& stream, std::optional<bool> allow_arg) {
  stream.set_allow_item(allow_arg.value_or(true));
}

/**
 * \brief Registers the stream entity type to Lua.
 */
void LuaContext::register_stream_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> stream_methods = {
      { "get_direction", LUA_TO_C_BIND(get_direction) },
      { "set_direction", LUA_TO_C_BIND(set_direction) },
      { "get_speed", LUA_TO_C_BIND(get_speed) },
      { "set_speed", LUA_TO_C_BIND(set_speed) },
      { "get_allow_movement", LUA_TO_C_BIND(get_allow_movement) },
      { "set_allow_movement", LUA_TO_C_BIND(set_allow_movement) },
      { "get_allow_attack", LUA_TO_C_BIND(get_allow_attack) },
      { "set_allow_attack", LUA_TO_C_BIND(set_allow_attack) },
      { "get_allow_item", LUA_TO_C_BIND(get_allow_item) },
      { "set_allow_item", LUA_TO_C_BIND(set_allow_item) },
  };

  stream_methods.insert(stream_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::STREAM),
      {},
      stream_methods,
      metamethods
  );
}

}  // namespace Solarus
