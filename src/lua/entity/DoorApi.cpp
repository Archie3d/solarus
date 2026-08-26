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
#include "solarus/audio/Sound.h"
#include "solarus/core/CurrentQuest.h"
#include "solarus/entities/Door.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type door.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a door.
 */
bool LuaContext::is_door(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::DOOR));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * door and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The door.
 */
std::shared_ptr<Door> LuaContext::check_door(lua_State* l, int index) {
  return std::static_pointer_cast<Door>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::DOOR))
  );
}

/**
 * \brief Pushes a door userdata onto the stack.
 * \param l A Lua context.
 * \param door A door.
 */
void LuaContext::push_door(lua_State* l, Door& door) {
  push_userdata(l, door);
}

// Methods:

namespace methods {

/**
 * \brief Implementation of door:get_savegame_variable().
 * \param door The door to query.
 * \return The savegame variable name, or nullopt if unsaved.
 */
static std::optional<std::string> get_savegame_variable(Door& door) {
  if (door.is_saved()) {
    return door.get_savegame_variable();
  }
  return std::nullopt;
}

/**
 * \brief Implementation of door:open().
 * \param door The door to open.
 */
static void open(Door& door) {
  if (!door.is_open() && !door.is_opening()) {
    door.open();
    if (!door.get_opening_sound_id().empty()) {
      Sound::play_on_map(door.get_opening_sound_id());
    }
  }
}

/**
 * \brief Implementation of door:close().
 * \param door The door to close.
 */
static void close(Door& door) {
  if (!door.is_closed() && !door.is_closing()) {
    door.close();
    if (!door.get_closing_sound_id().empty()) {
      Sound::play_on_map(door.get_closing_sound_id());
    }
  }
}

/**
 * \brief Implementation of door:set_open().
 * \param door The door to update.
 * \param open_arg Whether to open the door, or nullopt which becomes true.
 */
static void set_open(Door& door, std::optional<bool> open_arg) {
  door.set_open(open_arg.value_or(true));
}

/**
 * \brief Implementation of door:get_opening_method().
 * \param door The door to query.
 * \return The opening method as a string.
 */
static Door::OpeningMethod get_opening_method(Door& door) {
  return door.get_opening_method();
}

/**
 * \brief Implementation of door:get_opening_condition().
 * \param door The door to query.
 * \return The opening condition string, or nullopt if BY_INTERACTION.
 */
static std::optional<std::string> get_opening_condition(Door& door) {
  if (door.get_opening_method() == Door::OpeningMethod::BY_INTERACTION) {
    return std::nullopt;
  }
  return door.get_opening_condition();
}

/**
 * \brief Implementation of door:set_opening_method().
 * \param door The door to update.
 * \param method The new opening method.
 */
static void set_opening_method(Door& door, Door::OpeningMethod method) {
  door.set_opening_method(method);
}

/**
 * \brief Implementation of door:set_opening_condition().
 * \param l The Lua state.
 * \param door The door to update.
 * \return Number of values to return to Lua.
 */
static LuaBind::OnStack set_opening_condition(lua_State* l, Door& door) {
  Door::OpeningMethod method = door.get_opening_method();
  if (method == Door::OpeningMethod::BY_INTERACTION
      || method == Door::OpeningMethod::BY_EXPLOSION
      || method == Door::OpeningMethod::NONE) {
    return { 0 };
  }
  const std::string& condition = LuaTools::check_string(l, 2);
  door.set_opening_condition(condition);
  return { 0 };
}

/**
 * \brief Implementation of door:set_opening_condition_consumed().
 * \param door The door to update.
 * \param consumed_arg Whether the condition is consumed, or nullopt which becomes true.
 */
static void set_opening_condition_consumed(Door& door, std::optional<bool> consumed_arg) {
  door.set_opening_condition_consumed(consumed_arg.value_or(true));
}

/**
 * \brief Implementation of door:get_cannot_open_sound().
 * \param door The door to query.
 * \return The sound ID, or nullopt if none.
 */
static std::optional<std::string> get_cannot_open_sound(Door& door) {
  const std::string& sound_id = door.get_cannot_open_dialog_id();
  if (sound_id.empty()) {
    return std::nullopt;
  }
  return sound_id;
}

/**
 * \brief Implementation of door:set_cannot_open_sound().
 * \param door The door to update.
 * \param sound_id_arg The sound ID, or nullopt to clear it.
 */
static void set_cannot_open_sound(Door& door, std::optional<std::string> sound_id_arg) {
  door.set_cannot_open_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of door:get_opening_sound().
 * \param door The door to query.
 * \return The sound ID, or nullopt if none.
 */
static std::optional<std::string> get_opening_sound(Door& door) {
  const std::string& sound_id = door.get_opening_sound_id();
  if (sound_id.empty()) {
    return std::nullopt;
  }
  return sound_id;
}

/**
 * \brief Implementation of door:set_opening_sound().
 * \param door The door to update.
 * \param sound_id_arg The sound ID, or nullopt to clear it.
 */
static void set_opening_sound(Door& door, std::optional<std::string> sound_id_arg) {
  door.set_opening_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of door:get_closing_sound().
 * \param door The door to query.
 * \return The sound ID, or nullopt if none.
 */
static std::optional<std::string> get_closing_sound(Door& door) {
  const std::string& sound_id = door.get_closing_sound_id();
  if (sound_id.empty()) {
    return std::nullopt;
  }
  return sound_id;
}

/**
 * \brief Implementation of door:set_closing_sound().
 * \param door The door to update.
 * \param sound_id_arg The sound ID, or nullopt to clear it.
 */
static void set_closing_sound(Door& door, std::optional<std::string> sound_id_arg) {
  door.set_closing_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of door:get_unlocking_sound().
 * \param door The door to query.
 * \return The sound ID, or nullopt if none.
 */
static std::optional<std::string> get_unlocking_sound(Door& door) {
  const std::string& sound_id = door.get_unlocking_sound_id();
  if (sound_id.empty()) {
    return std::nullopt;
  }
  return sound_id;
}

/**
 * \brief Implementation of door:set_unlocking_sound().
 * \param door The door to update.
 * \param sound_id_arg The sound ID, or nullopt to clear it.
 */
static void set_unlocking_sound(Door& door, std::optional<std::string> sound_id_arg) {
  door.set_unlocking_sound_id(sound_id_arg.value_or(""));
}

} // namespace methods

// Events:

namespace events {

/**
 * \brief Implementation of door:on_opened().
 * \param ctx The Lua context.
 * \param door The door that was opened.
 */
static bool on_opened(LuaContext& ctx, Door& door) {
  return ctx.call_lua_event("on_opened", door);
}

/**
 * \brief Implementation of door:on_closed().
 * \param ctx The Lua context.
 * \param door The door that was closed.
 */
static bool on_closed(LuaContext& ctx, Door& door) {
  return ctx.call_lua_event("on_closed", door);
}

} // namespace events

/**
 * \brief Registers the door entity type to Lua.
 */
void LuaContext::register_door_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> door_methods = {
    { "is_open", LUA_TO_C_BIND(&Door::is_open) },
    { "is_opening", LUA_TO_C_BIND(&Door::is_opening) },
    { "is_closed", LUA_TO_C_BIND(&Door::is_closed) },
    { "is_closing", LUA_TO_C_BIND(&Door::is_closing) },
  };
  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    door_methods.insert(door_methods.end(), {
      { "open", LUA_TO_C_BIND(methods::open) },
      { "close", LUA_TO_C_BIND(methods::close) },
      { "set_open", LUA_TO_C_BIND(methods::set_open) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    door_methods.insert(door_methods.end(), {
      { "get_opening_method", LUA_TO_C_BIND(methods::get_opening_method) },
      { "get_opening_condition", LUA_TO_C_BIND(methods::get_opening_condition) },
      { "is_opening_condition_consumed", LUA_TO_C_BIND(&Door::is_opening_condition_consumed) },
      { "set_opening_method", LUA_TO_C_BIND(methods::set_opening_method) },
      { "set_opening_condition", LUA_TO_C_BIND(methods::set_opening_condition) },
      { "set_opening_condition_consumed", LUA_TO_C_BIND(methods::set_opening_condition_consumed) },
      { "get_savegame_variable", LUA_TO_C_BIND(methods::get_savegame_variable) },
      { "get_cannot_open_sound", LUA_TO_C_BIND(methods::get_cannot_open_sound) },
      { "set_cannot_open_sound", LUA_TO_C_BIND(methods::set_cannot_open_sound) },
      { "get_opening_sound", LUA_TO_C_BIND(methods::get_opening_sound) },
      { "set_opening_sound", LUA_TO_C_BIND(methods::set_opening_sound) },
      { "get_closing_sound", LUA_TO_C_BIND(methods::get_closing_sound) },
      { "set_closing_sound", LUA_TO_C_BIND(methods::set_closing_sound) },
      { "get_unlocking_sound", LUA_TO_C_BIND(methods::get_unlocking_sound) },
      { "set_unlocking_sound", LUA_TO_C_BIND(methods::set_unlocking_sound) },
    });
  }

  door_methods.insert(door_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::DOOR),
    {},
    door_methods,
    metamethods
  );

  std::vector<EntityEventReg> door_events = {
    { "on_opened", C_TO_LUA_BIND(events::on_opened) },
    { "on_closed", C_TO_LUA_BIND(events::on_closed) },
  };
  register_entity_events(EntityType::DOOR, door_events);
}

}  // namespace Solarus
