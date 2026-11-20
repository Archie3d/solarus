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
#include "solarus/entities/Switch.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type switch.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a switch.
 */
bool LuaContext::is_switch(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::SWITCH));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * switch and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The switch.
 */
std::shared_ptr<Switch> LuaContext::check_switch(lua_State* l, int index) {
  return std::static_pointer_cast<Switch>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::SWITCH)
  ));
}

/**
 * \brief Pushes a switch userdata onto the stack.
 * \param l A Lua context.
 * \param sw A switch.
 */
void LuaContext::push_switch(lua_State* l, Switch& sw) {
  push_userdata(l, sw);
}

/**
 * \brief Implementation of switch:is_activated().
 * \param sw The switch to query.
 * \return \c true if the switch is activated.
 */
static bool is_activated(Switch& sw) {
  return sw.is_activated();
}

/**
 * \brief Implementation of switch:set_activated().
 * \param sw The switch to update.
 * \param activated_arg Whether to activate the switch, or nullopt which becomes true.
 */
static void set_activated(Switch& sw, std::optional<bool> activated_arg) {
  sw.set_activated(activated_arg.value_or(true));
}

/**
 * \brief Implementation of switch:activate().
 * \param sw The switch to activate.
 */
static void activate(Switch& sw) {
  sw.activate(nullptr);
}

/**
 * \brief Implementation of switch:deactivate().
 * \param sw The switch to deactivate.
 */
static void deactivate(Switch& sw) {
  sw.deactivate(nullptr);
}

/**
 * \brief Implementation of switch:is_locked().
 * \param sw The switch to query.
 * \return \c true if the switch is locked.
 */
static bool is_locked(Switch& sw) {
  return sw.is_locked();
}

/**
 * \brief Implementation of switch:set_locked().
 * \param sw The switch to update.
 * \param locked_arg Whether to lock the switch, or nullopt which becomes true.
 */
static void set_locked(Switch& sw, std::optional<bool> locked_arg) {
  sw.set_locked(locked_arg.value_or(true));
}

/**
 * \brief Implementation of switch:is_walkable().
 * \param sw The switch to query.
 * \return \c true if the switch is walkable.
 */
static bool is_walkable(Switch& sw) {
  return sw.is_walkable();
}

/**
 * \brief Implementation of switch:get_deactivate_when_leaving().
 * \param sw The switch to query.
 * \return \c true if the switch deactivates when the entity leaves it.
 */
static bool get_deactivate_when_leaving(Switch& sw) {
  return sw.is_deactivate_when_leaving();
}

/**
 * \brief Implementation of switch:set_deactivate_when_leaving().
 * \param sw The switch to update.
 * \param dwl_arg Whether the switch deactivates when left, or nullopt which becomes true.
 */
static void set_deactivate_when_leaving(Switch& sw, std::optional<bool> dwl_arg) {
  sw.set_deactivate_when_leaving(dwl_arg.value_or(true));
}

/**
 * \brief Implementation of switch:get_inactivate_when_leaving().
 * \param context The Lua context.
 * \param sw The switch to query.
 * \return \c true if the switch deactivates when the entity leaves it.
 * \deprecated Since Solarus 2.2. Use switch:get_deactivate_when_leaving() instead.
 */
static bool get_inactivate_when_leaving(LuaContext& context, Switch& sw) {
  context.warning_deprecated_removal(
      { 2, 2 },
      { 2, 4 },
      "switch:get_inactivate_when_leaving()",
      "Use switch:get_deactivate_when_leaving() instead.");
  return sw.is_deactivate_when_leaving();
}

/**
 * \brief Implementation of switch:set_inactivate_when_leaving().
 * \param context The Lua context.
 * \param sw The switch to update.
 * \param iwl_arg Whether the switch deactivates when left, or nullopt which becomes true.
 * \deprecated Since Solarus 2.2. Use switch:set_deactivate_when_leaving() instead.
 */
static void set_inactivate_when_leaving(LuaContext& context, Switch& sw, std::optional<bool> iwl_arg) {
  context.warning_deprecated_removal(
      { 2, 2 },
      { 2, 4 },
      "switch:set_inactivate_when_leaving()",
      "Use switch:set_deactivate_when_leaving() instead.");
  sw.set_deactivate_when_leaving(iwl_arg.value_or(true));
}

/**
 * \brief Implementation of switch:get_can_be_deactivated().
 * \param sw The switch to query.
 * \return \c true if the switch can be triggered again to deactivate it.
 */
static bool get_can_be_deactivated(Switch& sw) {
  return sw.get_can_be_deactivated();
}

/**
 * \brief Implementation of switch:set_can_be_deactivated().
 * \param sw The switch to update.
 * \param can_be_deactivated_arg Whether the switch can be deactivated, or nullopt which becomes true.
 */
static void set_can_be_deactivated(Switch& sw, std::optional<bool> can_be_deactivated_arg) {
  sw.set_can_be_deactivated(can_be_deactivated_arg.value_or(true));
}

/**
 * \brief Implementation of switch:get_sound().
 * \param sw The switch to query.
 * \return The sound id, or nullopt if no sound.
 */
static std::optional<std::string> get_sound(Switch& sw) {
  const std::string& sound_id = sw.get_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of switch:set_sound().
 * \param sw The switch to update.
 * \param sound_id_arg The sound id, or nullopt to remove the sound.
 */
static void set_sound(Switch& sw, std::optional<std::string> sound_id_arg) {
  sw.set_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of switch:get_subtype().
 * \param l The Lua state.
 * \param sw The switch to query.
 * \return Number of values to return to Lua.
 */
static LuaBind::OnStack get_subtype(lua_State* l, Switch& sw) {
  for (const auto& pair : Switch::subtype_names) {
    if (pair.first == sw.get_subtype()) {
      LuaContext::push_string(l, pair.second);
      return { 1 };
    }
  }
  lua_pushnil(l);
  return { 1 };
}

/**
 * \brief Implementation of switch:set_subtype().
 * \param l The Lua state.
 * \param sw The switch to update.
 * \return Number of values to return to Lua.
 */
static LuaBind::OnStack set_subtype(lua_State* l, Switch& sw) {
  std::string subtype_name = LuaTools::check_string(l, 2);
  for (const auto& pair : Switch::subtype_names) {
    if (pair.second == subtype_name) {
      sw.set_subtype(pair.first);
      return { 0 };
    }
  }
  return { 0 };
}

/**
 * \brief Registers the switch entity type to Lua.
 */
void LuaContext::register_switch_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> switch_methods = {
    { "is_activated", LUA_TO_C_BIND(is_activated) },
    { "set_activated", LUA_TO_C_BIND(set_activated) },
    { "is_locked", LUA_TO_C_BIND(is_locked) },
    { "set_locked", LUA_TO_C_BIND(set_locked) },
    { "is_walkable", LUA_TO_C_BIND(is_walkable) },
  };
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    switch_methods.insert(switch_methods.end(), {
      { "get_inactivate_when_leaving", LUA_TO_C_BIND(get_inactivate_when_leaving) },
      { "set_inactivate_when_leaving", LUA_TO_C_BIND(set_inactivate_when_leaving) },
      { "get_subtype", LUA_TO_C_BIND(get_subtype) },
      { "set_subtype", LUA_TO_C_BIND(set_subtype) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    switch_methods.insert(switch_methods.end(), {
      { "get_sound", LUA_TO_C_BIND(get_sound) },
      { "set_sound", LUA_TO_C_BIND(set_sound) },
      { "get_can_be_deactivated", LUA_TO_C_BIND(get_can_be_deactivated) },
      { "set_can_be_deactivated", LUA_TO_C_BIND(set_can_be_deactivated) },
      { "activate", LUA_TO_C_BIND(activate) },
      { "deactivate", LUA_TO_C_BIND(deactivate) },
      { "get_deactivate_when_leaving", LUA_TO_C_BIND(get_deactivate_when_leaving) },
      { "set_deactivate_when_leaving", LUA_TO_C_BIND(set_deactivate_when_leaving) },
    });
  }

  switch_methods.insert(switch_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::SWITCH),
    {},
    switch_methods,
    metamethods
  );
}

}  // namespace Solarus
