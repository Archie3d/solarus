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
#include "solarus/entities/Teletransporter.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

#include <cmath>

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type teletransporter.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is an teletransporter.
 */
bool LuaContext::is_teletransporter(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::TELETRANSPORTER));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * teletransporter and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The teletransporter.
 */
std::shared_ptr<Teletransporter> LuaContext::check_teletransporter(lua_State* l, int index) {
  return std::static_pointer_cast<Teletransporter>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::TELETRANSPORTER)
  ));
}

/**
 * \brief Pushes an teletransporter userdata onto the stack.
 * \param l A Lua context.
 * \param teletransporter A teletransporter.
 */
void LuaContext::push_teletransporter(lua_State* l, Teletransporter& teletransporter) {
  push_userdata(l, teletransporter);
}

/**
 * \brief Implementation of teletransporter:get_sound().
 * \param teletransporter The teletransporter to query.
 * \return The sound played when using this teletransporter, or nullopt for
 * no sound.
 */
static std::optional<std::string> get_sound(Teletransporter& teletransporter) {
  const std::string& sound_id = teletransporter.get_sound_id();
  if (sound_id.empty()) {
    return std::nullopt;
  }
  return sound_id;
}

/**
 * \brief Implementation of teletransporter:set_sound().
 * \param teletransporter The teletransporter to update.
 * \param sound_id The sound to play when using this teletransporter, or
 * nullopt for no sound.
 */
static void set_sound(Teletransporter& teletransporter, const std::optional<std::string>& sound_id) {
  teletransporter.set_sound_id(sound_id.value_or(""));
}

/**
 * \brief Implementation of teletransporter:get_transition().
 * \param teletransporter The teletransporter to query.
 * \return Style of transition used by this teletransporter.
 */
static Transition::Style get_transition(Teletransporter& teletransporter) {
  return teletransporter.get_transition_style();
}

/**
 * \brief Implementation of teletransporter:set_transition().
 * \param teletransporter The teletransporter to update.
 * \param transition_style Style of transition to use.
 */
static void set_transition(Teletransporter& teletransporter, Transition::Style transition_style) {
  teletransporter.set_transition_style(transition_style);
}

/**
 * \brief Implementation of teletransporter:get_scrolling_speed().
 * \param teletransporter The teletransporter to query.
 * \return The camera scrolling speed used when the transition style is
 * scrolling, in pixels per second.
 */
static double get_scrolling_speed(Teletransporter& teletransporter) {
  return teletransporter.get_scrolling_speed();
}

/**
 * \brief Implementation of teletransporter:set_scrolling_speed().
 * \param context The calling Lua context.
 * \param teletransporter The teletransporter to update.
 * \param scrolling_speed The new camera scrolling speed used when the
 * transition style is scrolling, in pixels per second. Must be a positive,
 * finite value.
 */
static void set_scrolling_speed(LuaContext& context, Teletransporter& teletransporter, double scrolling_speed) {
  if (!std::isfinite(scrolling_speed) || scrolling_speed <= 0.0) {
    LuaTools::arg_error(context.get_internal_state(), 2, "Invalid scrolling speed: must be a positive finite number");
  }
  teletransporter.set_scrolling_speed(scrolling_speed);
}

/**
 * \brief Implementation of teletransporter:get_destination_map().
 * \param teletransporter The teletransporter to query.
 * \return Id of the destination map.
 */
static std::string get_destination_map(Teletransporter& teletransporter) {
  return teletransporter.get_destination_map_id();
}

/**
 * \brief Implementation of teletransporter:set_destination_map().
 * \param l The Lua state, for error reporting.
 * \param teletransporter The teletransporter to update.
 * \param map_id Id of the destination map.
 */
static void set_destination_map(lua_State* l, Teletransporter& teletransporter, const std::string& map_id) {

  if (!CurrentQuest::resource_exists(ResourceType::MAP, map_id)) {
    LuaTools::arg_error(l, 2, std::string("No such map: '") + map_id + "'");
  }

  teletransporter.set_destination_map_id(map_id);
}

/**
 * \brief Implementation of teletransporter:get_destination_name().
 * \param teletransporter The teletransporter to query.
 * \return Name of the destination on the destination map.
 */
static std::string get_destination_name(Teletransporter& teletransporter) {
  return teletransporter.get_destination_name();
}

/**
 * \brief Implementation of teletransporter:set_destination_name().
 * \param teletransporter The teletransporter to update.
 * \param destination_name Name of the destination on the destination map.
 */
static void set_destination_name(Teletransporter& teletransporter, const std::string& destination_name) {
  teletransporter.set_destination_name(destination_name);
}

/**
 * \brief Registers the teletransporter entity type to Lua.
 */
void LuaContext::register_teletransporter_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> teletransporter_methods = {
      { "get_sound", LUA_TO_C_BIND(get_sound) },
      { "set_sound", LUA_TO_C_BIND(set_sound) },
      { "get_transition", LUA_TO_C_BIND(get_transition) },
      { "set_transition", LUA_TO_C_BIND(set_transition) },
      { "get_destination_map", LUA_TO_C_BIND(get_destination_map) },
      { "set_destination_map", LUA_TO_C_BIND(set_destination_map) },
      { "get_destination_name", LUA_TO_C_BIND(get_destination_name) },
      { "set_destination_name", LUA_TO_C_BIND(set_destination_name) },
  };

  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    teletransporter_methods.insert(teletransporter_methods.end(), {
      { "get_scrolling_speed", LUA_TO_C_BIND(get_scrolling_speed) },
      { "set_scrolling_speed", LUA_TO_C_BIND(set_scrolling_speed) },
    });
  }

  teletransporter_methods.insert(teletransporter_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::TELETRANSPORTER),
      {},
      teletransporter_methods,
      metamethods
  );
}

}  // namespace Solarus
