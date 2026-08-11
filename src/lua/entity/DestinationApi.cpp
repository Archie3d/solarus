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
#include "solarus/lua/LuaBind.h"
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
 * \param destination The destination to query.
 * \return The starting location mode of this destination.
 */
static StartingLocationMode get_starting_location_mode(Destination& destination) {
  return destination.get_starting_location_mode();
}

/**
 * \brief Implementation of destination:set_starting_location_mode().
 * \param l The Lua state.
 * \param destination The destination to update.
 */
static void set_starting_location_mode(lua_State* l, Destination& destination) {

  StartingLocationMode mode = StartingLocationMode::WHEN_WORLD_CHANGES;

  if (lua_gettop(l) == 1) {
    LuaTools::type_error(l, 2, "string or nil");
  }
  if (!lua_isnil(l, 2)) {
    mode = LuaTools::check_enum<StartingLocationMode>(l, 2);
  }

  destination.set_starting_location_mode(mode);
}

/**
 * \brief Implementation of destination:is_default().
 * \param destination The destination to query.
 * \return \c true if this is the default destination of the map.
 */
static bool is_default(Destination& destination) {
  return destination.is_default();
}

/**
 * \brief Implementation of destination:get_direction().
 * \param destination The destination to query.
 * \return The initial direction of the hero on this destination, or
 * nullopt if none is set.
 */
static std::optional<int> get_direction(Destination& destination) {

  const int direction = destination.get_direction();
  if (direction == -1) {
    return std::nullopt;
  }
  return direction;
}

/**
 * \brief Registers the destination entity type to Lua.
 */
void LuaContext::register_destination_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> destination_methods = {
      { "get_starting_location_mode", LUA_TO_C_BIND(get_starting_location_mode) },
      { "set_starting_location_mode", LUA_TO_C_BIND(set_starting_location_mode) },
  };
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    destination_methods.insert(destination_methods.end(), {
      { "is_default", LUA_TO_C_BIND(is_default) },
      { "get_direction", LUA_TO_C_BIND(get_direction)},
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
