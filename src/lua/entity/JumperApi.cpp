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
#include "solarus/entities/Jumper.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type jumper.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is an enemy.
 */
bool LuaContext::is_jumper(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::JUMPER));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * jumper and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The enemy.
 */
std::shared_ptr<Jumper> LuaContext::check_jumper(lua_State* l, int index) {
  return std::static_pointer_cast<Jumper>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::JUMPER)
  ));
}

/**
 * \brief Implementation of jumper:get_jump_length().
 * \param jumper The jumper to query.
 * \return The length of the jump in pixels.
 */
static int get_jump_length(Jumper& jumper) {
  return jumper.get_jump_length();
}

/**
 * \brief Implementation of jumper:set_jump_length().
 * \param jumper The jumper to update.
 * \param length The length of the jump in pixels.
 */
static void set_jump_length(Jumper& jumper, int length) {
  jumper.set_jump_length(length);
}

/**
 * \brief Implementation of jumper:get_delay().
 * \param jumper The jumper to query.
 * \return The delay in milliseconds before the jump is triggered.
 */
static int get_delay(Jumper& jumper) {
  return jumper.get_delay();
}

/**
 * \brief Implementation of jumper:set_delay().
 * \param context The calling Lua context.
 * \param jumper The jumper to update.
 * \param delay The delay in milliseconds before the jump is triggered.
 */
static void set_delay(LuaContext& context, Jumper& jumper, int delay) {
  if (delay < 0) {
    LuaTools::arg_error(context.get_internal_state(), 2, "Jumper delay should be positive or zero");
  }
  jumper.set_delay(delay);
}

/**
 * \brief Registers the jumper entity type to Lua.
 */
void LuaContext::register_jumper_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> jumper_methods = {};

  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    jumper_methods.insert(jumper_methods.end(), {
      { "get_jump_length", LUA_TO_C_BIND(get_jump_length) },
      { "set_jump_length", LUA_TO_C_BIND(set_jump_length) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 1 })) {
    jumper_methods.insert(jumper_methods.end(), {
      { "get_delay", LUA_TO_C_BIND(get_delay) },
      { "set_delay", LUA_TO_C_BIND(set_delay) },
    });
  }

  jumper_methods.insert(jumper_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::JUMPER),
      {},
      jumper_methods,
      metamethods
  );
}

}  // namespace Solarus
