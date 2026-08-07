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
#include "solarus/entities/Destination.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type destination.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is an destination.
 */
bool LuaContext::is_destination(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::DESTINATION));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * destination and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The destination.
 */
std::shared_ptr<Destination> LuaContext::check_destination(lua_State* l, int index) {
  return std::static_pointer_cast<Destination>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::DESTINATION)
  ));
}

/**
 * \brief Pushes an destination userdata onto the stack.
 * \param l A Lua context.
 * \param destination A destination.
 */
void LuaContext::push_destination(lua_State* l, Destination& destination) {
  push_userdata(l, destination);
}

/**
 * \brief Implementation of destination:get_starting_location_mode().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::destination_api_get_starting_location_mode(lua_State* l) {

  return state_boundary_handle(l, [&] {
    const Destination& destination = *check_destination(l, 1);

    StartingLocationMode mode = destination.get_starting_location_mode();

    push_string(l, enum_to_name(mode));
    return 1;
  });
}

/**
 * \brief Implementation of destination:set_starting_location_mode().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::destination_api_set_starting_location_mode(lua_State* l) {

  return state_boundary_handle(l, [&] {
    Destination& destination = *check_destination(l, 1);
    StartingLocationMode mode = StartingLocationMode::WHEN_WORLD_CHANGES;

    if (lua_gettop(l) == 1) {
      LuaTools::type_error(l, 2, "string or nil");
    }
    if (!lua_isnil(l, 2)) {
      mode = LuaTools::check_enum<StartingLocationMode>(l, 2);
    }

    destination.set_starting_location_mode(mode);
    return 0;
  });
}

/**
 * \brief Implementation of destination:is_default().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::destination_api_is_default(lua_State* l) {

  return state_boundary_handle(l, [&] {
    const Destination& destination = *check_destination(l, 1);

    lua_pushboolean(l, destination.is_default());
    return 1;
  });
}

/**
 * \brief Implementation of destination:get_direction().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::destination_api_get_direction(lua_State* l) {

  return state_boundary_handle(l, [&] {
    const Destination& destination = *check_destination(l, 1);

    const int direction = destination.get_direction();
    if (direction == -1) {
      lua_pushnil(l);
    } else {
      lua_pushinteger(l, direction);
    }
    return 1;
  });
}

/**
 * \brief Registers the destination entity type to Lua.
 */
void LuaContext::register_destination_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> destination_methods = {
      { "get_starting_location_mode", destination_api_get_starting_location_mode },
      { "set_starting_location_mode", destination_api_set_starting_location_mode },
  };
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    destination_methods.insert(destination_methods.end(), {
      { "is_default", destination_api_is_default },
      { "get_direction", destination_api_get_direction},
    });
  }

  destination_methods.insert(destination_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::DESTINATION),
      {},
      destination_methods,
      metamethods
  );
}

}  // namespace Solarus
