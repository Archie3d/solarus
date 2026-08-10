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
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/Stairs.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type stairs.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a stairs entity.
 */
bool LuaContext::is_stairs(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::STAIRS));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * stairs entity and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The stairs.
 */
std::shared_ptr<Stairs> LuaContext::check_stairs(lua_State* l, int index) {
  return std::static_pointer_cast<Stairs>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::STAIRS))
  );
}

/**
 * \brief Pushes a stairs userdata onto the stack.
 * \param l A Lua context.
 * \param stairs A stairs entity.
 */
void LuaContext::push_stairs(lua_State* l, Stairs& stairs) {
  push_userdata(l, stairs);
}

/**
 * \brief Implementation of stairs:get_direction().
 */
static int get_direction(Stairs& stairs) {
  return stairs.get_direction();
}

/**
 * \brief Implementation of stairs:is_inner().
 */
static bool is_inner(Stairs& stairs) {
  return stairs.is_inside_floor();
}

/**
 * \brief Implementation of stairs:get_subtype().
 */
static Stairs::Subtype get_subtype(Stairs& stairs) {
  return stairs.get_subtype();
}

/**
 * \brief Implementation of stairs:set_subtype().
 */
static void set_subtype(Stairs& stairs, Stairs::Subtype subtype) {
  stairs.set_subtype(subtype);
}

/**
 * \brief Calls the on_entered() method of a Lua stairs.
 *
 * Does nothing if the method is not defined.
 *
 * \param stairs Stairs entity.
 */
void LuaContext::stairs_on_entered(Stairs& stairs, Stairs::Way way) {

  if (!userdata_has_field(stairs, "on_entered")) {
    return;
  }
  run_on_main([this, &stairs, &way](lua_State* l){
    push_stairs(l, stairs);
    if (find_method("on_entered")) {
      push_string(l, way == Stairs::NORMAL_WAY ? "normal" : "reverse");
      call_function(2, 0, "on_entered");
    }
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_exited() method of a Lua stairs.
 *
 * Does nothing if the method is not defined.
 *
 * \param stairs Stairs entity.
 */
void LuaContext::stairs_on_exited(Stairs& stairs) {

  if (!userdata_has_field(stairs, "on_exited")) {
    return;
  }
  run_on_main([this, &stairs](lua_State* l){
    push_stairs(l, stairs);
    on_exited();
    lua_pop(l, 1);
  });
}

/**
 * \brief Registers the stairs entity type to Lua.
 */
void LuaContext::register_stairs_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> stairs_methods = {
  };
  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    stairs_methods.insert(stairs_methods.end(), {
        { "get_direction", LUA_TO_C_BIND(get_direction) },
        { "is_inner", LUA_TO_C_BIND(is_inner) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 1 })) {
    stairs_methods.insert(stairs_methods.end(), {
      { "get_subtype", LUA_TO_C_BIND(get_subtype) },
      { "set_subtype", LUA_TO_C_BIND(set_subtype) },
    });
  }

  stairs_methods.insert(stairs_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::STAIRS),
      {},
      stairs_methods,
      metamethods
  );
}

}  // namespace Solarus
