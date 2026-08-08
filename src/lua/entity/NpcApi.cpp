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
#include "solarus/entities/Npc.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type NPC.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is an NPC.
 */
bool LuaContext::is_npc(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::NPC));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is an
 * NPC and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The NPC.
 */
std::shared_ptr<Npc> LuaContext::check_npc(lua_State* l, int index) {
  return std::static_pointer_cast<Npc>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::NPC))
  );
}

/**
 * \brief Pushes an NPC userdata onto the stack.
 * \param l A Lua context.
 * \param npc An NPC.
 */
void LuaContext::push_npc(lua_State* l, Npc& npc) {
  push_userdata(l, npc);
}

/**
 * \brief Implementation of npc:is_traversable().
 * \param npc The NPC to query.
 * \return \c true if this NPC is traversable.
 */
static bool is_traversable(Npc& npc) {
  return npc.is_traversable();
}

/**
 * \brief Implementation of npc:set_traversable().
 * \param npc The NPC to update.
 * \param traversable_arg Either the new value or nullopt which becomes true.
 */
static void set_traversable(Npc& npc, std::optional<bool> traversable_arg) {
  bool traversable = traversable_arg.value_or(true);
  npc.set_traversable(traversable);
}

/**
 * \brief Implementation of npc:get_subtype().
 * \param npc The NPC to query.
 * \return The subtype of this NPC.
 */
static int get_subtype(Npc& npc) {
  return npc.get_subtype();
}

/**
 * \brief Implementation of npc:set_subtype().
 * \param npc The NPC to update.
 * \param subtype_arg Either the new subtype or nullopt which becomes
 * Npc::Subtype::USUAL_NPC.
 */
static void set_subtype(Npc& npc, std::optional<int> subtype_arg) {
  int subtype = subtype_arg.value_or(Npc::Subtype::USUAL_NPC);
  switch (subtype) {
    case Npc::Subtype::GENERALIZED_NPC:
      npc.set_subtype(Npc::Subtype::GENERALIZED_NPC);
      break;
    case Npc::Subtype::USUAL_NPC:
    default:
      npc.set_subtype(Npc::Subtype::USUAL_NPC);
      break;
  }
}

/**
 * \brief Registers the NPC entity type to Lua.
 */
void LuaContext::register_npc_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> npc_methods = {
      { "is_traversable", LUA_TO_C_BIND(is_traversable) },
      { "set_traversable", LUA_TO_C_BIND(set_traversable) },
  };

  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    npc_methods.insert(npc_methods.end(), {
      { "get_subtype", LUA_TO_C_BIND(get_subtype) },
      { "set_subtype", LUA_TO_C_BIND(set_subtype) },
    });
  }

  npc_methods.insert(npc_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::NPC),
      {},
      npc_methods,
      metamethods
  );
}

}  // namespace Solarus
