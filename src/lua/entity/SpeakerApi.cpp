/*
 * Copyright (C) 2006-2026 Christopho, Solarus - http://www.solarus-games.org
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
#include "solarus/entities/Speaker.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include <cmath>

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type speaker.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a speaker.
 */
bool LuaContext::is_speaker(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::SPEAKER));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * speaker and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The speaker.
 */
std::shared_ptr<Speaker> LuaContext::check_speaker(lua_State* l, int index) {
  return std::static_pointer_cast<Speaker>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::SPEAKER)
  ));
}

/**
 * \brief Pushes a speaker userdata onto the stack.
 * \param l A Lua context.
 * \param speaker A speaker.
 */
void LuaContext::push_speaker(lua_State* l, Speaker& speaker) {
  push_userdata(l, speaker);
}

namespace {

/**
 * \brief Implementation of speaker:get_sound().
 */
std::optional<std::string> get_sound(Speaker& speaker) {
  const std::string& sound_id = speaker.get_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of speaker:set_sound().
 */
void set_sound(Speaker& speaker, std::optional<std::string> sound_id_arg) {
  speaker.set_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of speaker:get_inner_radius().
 */
int get_inner_radius(Speaker& speaker) {
  return speaker.get_inner_radius();
}

/**
 * \brief Implementation of speaker:set_inner_radius().
 */
void set_inner_radius(Speaker& speaker, int inner_radius) {
  speaker.set_inner_radius(inner_radius);
}

/**
 * \brief Implementation of speaker:get_outer_radius().
 */
int get_outer_radius(Speaker& speaker) {
  return speaker.get_outer_radius();
}

/**
 * \brief Implementation of speaker:set_outer_radius().
 */
void set_outer_radius(Speaker& speaker, int outer_radius) {
  speaker.set_outer_radius(outer_radius);
}

/**
 * \brief Implementation of speaker:get_gain().
 */
double get_gain(Speaker& speaker) {
  return speaker.get_gain();
}

/**
 * \brief Implementation of speaker:set_gain().
 */
void set_gain(LuaContext& context, Speaker& speaker, double gain) {
  if (!std::isfinite(gain) || gain < 0.0 || gain > 1.0) {
    LuaTools::arg_error(context.get_internal_state(), 2, "Invalid gain: must be a number between 0.0 and 1.0");
  }
  speaker.set_gain(gain);
}

/**
 * \brief Implementation of speaker:start().
 */
void start(Speaker& speaker) {
  speaker.start();
}

/**
 * \brief Implementation of speaker:stop().
 */
void stop(Speaker& speaker) {
  speaker.stop();
}

/**
 * \brief Implementation of speaker:set_paused().
 */
void set_paused(Speaker& speaker, bool paused) {
  speaker.set_paused(paused);
}

}  // namespace

namespace events {

/**
 * \brief Implementation of speaker:on_playback_finished().
 */
static bool on_playback_finished(LuaContext& ctx, Speaker& speaker, const std::string& sound_id) {
  return ctx.call_lua_event("on_playback_finished", speaker, sound_id);
}

}  // namespace events

/**
 * \brief Registers the speaker entity type to Lua.
 */
void LuaContext::register_speaker_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> speaker_methods = {
    { "get_sound", LUA_TO_C_BIND(get_sound) },
    { "set_sound", LUA_TO_C_BIND(set_sound) },
    { "get_inner_radius", LUA_TO_C_BIND(get_inner_radius) },
    { "set_inner_radius", LUA_TO_C_BIND(set_inner_radius) },
    { "get_outer_radius", LUA_TO_C_BIND(get_outer_radius) },
    { "set_outer_radius", LUA_TO_C_BIND(set_outer_radius) },
    { "get_gain", LUA_TO_C_BIND(get_gain) },
    { "set_gain", LUA_TO_C_BIND(set_gain) },
    { "start", LUA_TO_C_BIND(start) },
    { "stop", LUA_TO_C_BIND(stop) },
    { "set_paused", LUA_TO_C_BIND(set_paused) },
  };

  std::vector<EntityEventReg> speaker_events = {
    { "on_playback_finished", C_TO_LUA_BIND(events::on_playback_finished) },
  };

  speaker_methods.insert(speaker_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::SPEAKER),
    {},
    speaker_methods,
    metamethods
  );

  register_entity_events(EntityType::SPEAKER, speaker_events);
}

}  // namespace Solarus
