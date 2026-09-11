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
#include "solarus/core/EquipmentItem.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/Hero.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include "solarus/entities/Chest.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type chest.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a chest.
 */
bool LuaContext::is_chest(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::CHEST));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * chest and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The chest.
 */
std::shared_ptr<Chest> LuaContext::check_chest(lua_State* l, int index) {
  return std::static_pointer_cast<Chest>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::CHEST)
  ));
}

/**
 * \brief Pushes a chest userdata onto the stack.
 * \param l A Lua context.
 * \param chest A chest.
 */
void LuaContext::push_chest(lua_State* l, Chest& chest) {
  push_userdata(l, chest);
}

// Methods:

namespace methods {

/**
 * \brief Implementation of chest:is_open().
 */
static bool is_open(Chest& chest) {
  return chest.is_open();
}

/**
 * \brief Implementation of chest:set_open().
 */
static void set_open(Chest& chest, std::optional<bool> open_arg) {
  chest.set_open(open_arg.value_or(true));
}

/**
 * \brief Implementation of chest:get_treasure().
 */
static LuaBind::OnStack get_treasure(lua_State* l, Chest& chest) {
  const Treasure& treasure = chest.get_treasure();

  if (treasure.is_empty()) {
    lua_pushnil(l);
    lua_pushnil(l);
  }
  else {
    LuaContext::push_string(l, treasure.get_item_name());
    lua_pushinteger(l, treasure.get_variant());
  }
  if (!treasure.is_saved()) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_string(l, treasure.get_savegame_variable());
  }
  return { 3 };
}

/**
 * \brief Implementation of chest:set_treasure().
 */
static void set_treasure(lua_State* l, Chest& chest) {
  std::string item_name;
  int variant = 1;
  std::string savegame_variable;

  if (lua_gettop(l) >= 2 && !lua_isnil(l, 2)) {
    item_name = LuaTools::check_string(l, 2);
  }
  if (lua_gettop(l) >= 3 && !lua_isnil(l, 3)) {
    variant = LuaTools::check_int(l, 3);
  }
  if (lua_gettop(l) >= 4 && !lua_isnil(l, 4)) {
    savegame_variable = LuaTools::check_string(l, 4);
  }

  if (!savegame_variable.empty()
      && !LuaTools::is_valid_lua_identifier(savegame_variable)) {
    LuaTools::arg_error(l, 4,
        std::string("savegame variable identifier expected, got '")
    + savegame_variable + "'");
  }

  Treasure treasure(item_name, variant, savegame_variable);
  chest.set_treasure(treasure);
}

/**
 * \brief Implementation of chest:get_opening_method().
 */
static Chest::OpeningMethod get_opening_method(Chest& chest) {
  return chest.get_opening_method();
}

/**
 * \brief Implementation of chest:get_opening_condition().
 */
static std::optional<std::string> get_opening_condition(Chest& chest) {
  if (chest.get_opening_method() == Chest::OpeningMethod::BY_INTERACTION) {
    return std::nullopt;
  }
  return chest.get_opening_condition();
}

/**
 * \brief Implementation of chest:is_opening_condition_consumed().
 */
static bool is_opening_condition_consumed(Chest& chest) {
  return chest.is_opening_condition_consumed();
}

/**
 * \brief Implementation of chest:set_opening_method().
 */
static void set_opening_method(Chest& chest, Chest::OpeningMethod method) {
  chest.set_opening_method(method);
}

/**
 * \brief Implementation of chest:set_opening_condition().
 */
static LuaBind::OnStack set_opening_condition(lua_State* l, Chest& chest) {
  if (chest.get_opening_method() == Chest::OpeningMethod::BY_INTERACTION) {
    return { 0 };
  }
  const std::string& condition = LuaTools::check_string(l, 2);
  chest.set_opening_condition(condition);
  return { 0 };
}

/**
 * \brief Implementation of chest:set_opening_condition_consumed().
 */
static void set_opening_condition_consumed(Chest& chest, std::optional<bool> consumed_arg) {
  chest.set_opening_condition_consumed(consumed_arg.value_or(true));
}

/**
 * \brief Implementation of chest:get_cannot_open_sound().
 */
static std::optional<std::string> get_cannot_open_sound(Chest& chest) {
  const std::string& sound_id = chest.get_cannot_open_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of chest:set_cannot_open_sound().
 */
static void set_cannot_open_sound(Chest& chest, std::optional<std::string> sound_id_arg) {
  chest.set_cannot_open_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of chest:get_opening_sound().
 */
static std::optional<std::string> get_opening_sound(Chest& chest) {
  const std::string& sound_id = chest.get_opening_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of chest:set_opening_sound().
 */
static void set_opening_sound(Chest& chest, std::optional<std::string> sound_id_arg) {
  chest.set_opening_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of chest:get_openable_sides().
 */
static LuaBind::OnStack get_openable_sides(lua_State* l, Chest& chest) {
  lua_pushboolean(l, chest.is_openable_from(1));  // Top (up).
  lua_pushboolean(l, chest.is_openable_from(2));  // Left.
  lua_pushboolean(l, chest.is_openable_from(0));  // Right.
  lua_pushboolean(l, chest.is_openable_from(3));  // Bottom (down).
  return { 4 };
}

/**
 * \brief Implementation of chest:set_openable_sides().
 */
static void set_openable_sides(Chest& chest, bool top, bool left, bool right, bool bottom) {
  chest.set_openable_from(1, top);
  chest.set_openable_from(2, left);
  chest.set_openable_from(0, right);
  chest.set_openable_from(3, bottom);
}

} // namespace methods

// Events:

namespace events {

/**
 * \brief Implementation of chest:on_opened().
 */
static bool on_opened(LuaContext& ctx, Chest& chest, const Treasure& treasure, Hero& hero) {
  std::optional<std::shared_ptr<EquipmentItem>> item_opt;
  std::optional<int> variant_opt;
  if (!treasure.is_empty()) {
    item_opt = treasure.get_item(hero.get_equipment()).shared_from_this_cast<EquipmentItem>();
    variant_opt = treasure.get_variant();
  }
  std::optional<std::string> savegame_opt;
  if (treasure.is_saved()) {
    savegame_opt = treasure.get_savegame_variable();
  }
  return ctx.call_lua_event("on_opened", chest, item_opt, variant_opt, savegame_opt, hero);
}

/**
 * \brief Implementation of chest:on_open_failed().
 */
static bool on_open_failed(LuaContext& ctx, Chest& chest, Hero& hero) {
  return ctx.call_lua_event("on_open_failed", chest, hero);
}

} // namespace events

/**
 * \brief Registers the chest entity type in Lua.
 * \param common_methods Methods common to all entities.
 * \param metamethods Metamethods common to all entities.
 */
void LuaContext::register_chest_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> chest_methods = {
    { "is_open", LUA_TO_C_BIND(methods::is_open) },
    { "set_open", LUA_TO_C_BIND(methods::set_open) },
    { "get_treasure", LUA_TO_C_BIND(methods::get_treasure) },
    { "set_treasure", LUA_TO_C_BIND(methods::set_treasure) },
  };

  std::vector<EntityEventReg> chest_events = {
    { "on_opened", C_TO_LUA_BIND(events::on_opened) },
  };

  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    chest_methods.insert(chest_methods.end(), {
      { "get_opening_method", LUA_TO_C_BIND(methods::get_opening_method) },
      { "get_opening_condition", LUA_TO_C_BIND(methods::get_opening_condition) },
      { "is_opening_condition_consumed", LUA_TO_C_BIND(methods::is_opening_condition_consumed) },
      { "set_opening_method", LUA_TO_C_BIND(methods::set_opening_method) },
      { "set_opening_condition", LUA_TO_C_BIND(methods::set_opening_condition) },
      { "set_opening_condition_consumed", LUA_TO_C_BIND(methods::set_opening_condition_consumed) },
      { "get_cannot_open_sound", LUA_TO_C_BIND(methods::get_cannot_open_sound) },
      { "set_cannot_open_sound", LUA_TO_C_BIND(methods::set_cannot_open_sound) },
      { "get_opening_sound", LUA_TO_C_BIND(methods::get_opening_sound) },
      { "set_opening_sound", LUA_TO_C_BIND(methods::set_opening_sound) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    chest_methods.insert(chest_methods.end(), {
      { "get_openable_sides", LUA_TO_C_BIND(methods::get_openable_sides) },
      { "set_openable_sides", LUA_TO_C_BIND(methods::set_openable_sides) },
    });
    chest_events.insert(chest_events.end(), {
      { "on_open_failed", C_TO_LUA_BIND(events::on_open_failed) },
    });
  }

  chest_methods.insert(chest_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::CHEST),
    {},
    chest_methods,
    metamethods
  );

  register_entity_events(EntityType::CHEST, chest_events);
}

}  // namespace Solarus
