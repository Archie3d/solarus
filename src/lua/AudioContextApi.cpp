/*
 * Copyright (C) 2006-2026 Metallizer, Solarus - http://www.solarus-games.org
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
#include "solarus/audio/AudioContext.h"
#include "solarus/core/CurrentQuest.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include <lua.hpp>

namespace Solarus {

/**
 * Name of the Lua type representing a custom audio context.
 */
const std::string LuaContext::audio_context_module_name = "sol.audio_context";

/**
 * \brief Returns whether a value is a userdata of type audio context.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return true if the value at this index is an audio context.
 */
bool LuaContext::is_audio_context(lua_State* l, int index) {
  return is_userdata(l, index, audio_context_module_name);
}

/**
 * \brief Checks that the userdata at the specified index of the stack is an
 * audio context and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The audio context.
 */
AudioContextPtr LuaContext::check_audio_context(lua_State* l, int index) {
  return std::static_pointer_cast<AudioContext>(check_userdata(
      l, index, audio_context_module_name
  ));
}

/**
 * \brief Pushes an audio context userdata onto the stack.
 * \param l A Lua context.
 * \param audio_context An audio context.
 */
void LuaContext::push_audio_context(lua_State* l, AudioContext& audio_context) {
  push_userdata(l, audio_context);
}

/**
 * \brief Checks that an audio context has not been removed yet, raising a
 * Lua error otherwise.
 * \param l The Lua context that is calling this function.
 * \param audio_context The audio context to check.
 */
static void check_not_removed(lua_State* l, const AudioContext& audio_context) {
  if (audio_context.is_removed()) {
    LuaTools::error(l, "This audio context has been removed");
  }
}

/**
 * \brief Implementation of sol.audio.create_context().
 *
 * Defined here (rather than in AudioApi.cpp, which registers sol.audio) so
 * that it lives next to the rest of the audio context logic; AudioApi.cpp
 * only references it by name when building the sol.audio function table.
 * \param l The Lua context that is calling this function.
 * \return The created audio context.
 */
AudioContextPtr LuaContext::lua_create_audio_context(lua_State* l) {
  const std::string& name = LuaTools::check_string(l, 1);

  if (name.empty() || name == "main" || name == "game" || name == "map") {
    LuaTools::arg_error(l, 1, "Invalid audio context name: '" + name + "'");
  }
  if (AudioContext::custom_context_name_taken(name)) {
    LuaTools::arg_error(l, 1, "An audio context named '" + name + "' already exists");
  }
  if (AudioContext::custom_context_limit_reached()) {
    LuaTools::error(l, "Cannot create a new audio context: the maximum of " +
        std::to_string(AudioContext::MAX_CUSTOM_CONTEXTS) + " custom audio contexts has been reached");
  }

  return AudioContext::create_custom_context(name);
}

/**
 * \brief Implementation of audio_context:get_name().
 * \param l The Lua context that is calling this function.
 * \return The name of the audio context.
 */
static const std::string& get_name(lua_State* l) {
  auto audio_context = LuaContext::check_audio_context(l, 1);
  return audio_context->get_name();
}

/**
 * \brief Implementation of audio_context:remove().
 * \param l The Lua context that is calling this function.
 */
static void remove(lua_State* l) {
  auto audio_context = LuaContext::check_audio_context(l, 1);
  if (audio_context->is_removed()) {
    // Already removed: harmless no-op.
    return;
  }
  AudioContext::remove_custom_context(audio_context->get_identifier());
}

/**
 * \brief Implementation of audio_context:add_effect().
 * \param l The Lua context that is calling this function.
 */
static void add_effect(lua_State* l) {
  auto audio_context = LuaContext::check_audio_context(l, 1);
  check_not_removed(l, *audio_context);
  lua_remove(l, 1);
  LuaContext::lua_add_audio_effect(l, *audio_context);
}

/**
 * \brief Implementation of audio_context:set_effect().
 * \param l The Lua context that is calling this function.
 */
static void set_effect(lua_State* l) {
  auto audio_context = LuaContext::check_audio_context(l, 1);
  check_not_removed(l, *audio_context);
  lua_remove(l, 1);
  LuaContext::lua_set_audio_effect(l, *audio_context);
}

/**
 * \brief Implementation of audio_context:remove_effect().
 * \param l The Lua context that is calling this function.
 */
static void remove_effect(lua_State* l) {
  auto audio_context = LuaContext::check_audio_context(l, 1);
  check_not_removed(l, *audio_context);
  lua_remove(l, 1);
  LuaContext::lua_remove_audio_effect(l, *audio_context);
}

/**
 * \brief Implementation of audio_context:remove_all_effects().
 * \param l The Lua context that is calling this function.
 */
static void remove_all_effects(lua_State* l) {
  auto audio_context = LuaContext::check_audio_context(l, 1);
  check_not_removed(l, *audio_context);
  LuaContext::lua_remove_all_audio_effects(*audio_context);
}

/**
 * \brief Implementation of sol.main.add_audio_effect(), sol.game.add_audio_effect(),
 * sol.map.add_audio_effect() and audio_context:add_effect().
 * \param l The Lua context that is calling this function.
 * \param audio_context The audio context to add the effect to.
 */
void LuaContext::lua_add_audio_effect(lua_State* l, AudioContext& audio_context) {
  auto audio_effect_id = LuaTools::check_enum<AudioEffectId>(l, 1);

  if (audio_context.is_effect_enabled(audio_effect_id)) {
    LuaTools::error(l, "Unable to add audio effect because it's already defined in "
        + audio_context.get_name() + " audio context.");
    return;
  }
  // The cap on the number of simultaneous effects per context is new in
  // format 2.2 (together with custom audio contexts): quests written for
  // an earlier format keep the legacy unlimited behavior.
  if (CurrentQuest::is_format_at_least({ 2, 2 }) && !audio_context.can_add_new_effect(audio_effect_id)) {
    LuaTools::error(l, "Unable to add audio effect because " + audio_context.get_name() +
        " audio context already has the maximum of " +
        std::to_string(AudioContext::MAX_EFFECTS_PER_CONTEXT) + " effects.");
    return;
  }

  switch (audio_effect_id) {
    case AudioEffectId::REVERB: {
      auto preset = LuaTools::check_enum<ReverbPreset>(l, 2);
      audio_context.add_reverb_effect(preset);
      break;
    }
    case AudioEffectId::CHORUS: {
      auto preset = LuaTools::check_enum<ChorusPreset>(l, 2);
      audio_context.add_chorus_effect(preset);
      break;
    }
    case AudioEffectId::LOW_PASS: {
      float gain   = static_cast<float>(LuaTools::opt_number(l, 2, 1.0));
      float gainhf = static_cast<float>(LuaTools::opt_number(l, 3, 1.0));
      audio_context.add_low_pass_filter(gain, gainhf);
      break;
    }
    case AudioEffectId::HIGH_PASS: {
      float gain   = static_cast<float>(LuaTools::opt_number(l, 2, 1.0));
      float gainlf = static_cast<float>(LuaTools::opt_number(l, 3, 1.0));
      audio_context.add_high_pass_filter(gain, gainlf);
      break;
    }
    case AudioEffectId::ECHO: {
      auto preset = LuaTools::check_enum<EchoPreset>(l, 2);
      audio_context.add_echo_effect(preset);
      break;
    }
    case AudioEffectId::FLANGER: {
      auto preset = LuaTools::check_enum<FlangerPreset>(l, 2);
      audio_context.add_flanger_effect(preset);
      break;
    }
  }
}

/**
 * \brief Implementation of sol.main.set_audio_effect(), sol.game.set_audio_effect(),
 * sol.map.set_audio_effect() and audio_context:set_effect().
 * \param l The Lua context that is calling this function.
 * \param audio_context The audio context to update the effect of.
 */
void LuaContext::lua_set_audio_effect(lua_State* l, AudioContext& audio_context) {
  auto audio_effect_id = LuaTools::check_enum<AudioEffectId>(l, 1);

  switch (audio_effect_id) {
    case AudioEffectId::REVERB: {
      auto preset = LuaTools::check_enum<ReverbPreset>(l, 2);
      audio_context.set_reverb_preset(preset);
      break;
    }
    case AudioEffectId::CHORUS: {
      auto preset = LuaTools::check_enum<ChorusPreset>(l, 2);
      audio_context.set_chorus_preset(preset);
      break;
    }
    case AudioEffectId::LOW_PASS: {
      float gain   = static_cast<float>(LuaTools::opt_number(l, 2, 1.0));
      float gainhf = static_cast<float>(LuaTools::opt_number(l, 3, 1.0));
      audio_context.set_low_pass_params(gain, gainhf);
      break;
    }
    case AudioEffectId::HIGH_PASS: {
      float gain   = static_cast<float>(LuaTools::opt_number(l, 2, 1.0));
      float gainlf = static_cast<float>(LuaTools::opt_number(l, 3, 1.0));
      audio_context.set_high_pass_params(gain, gainlf);
      break;
    }
    case AudioEffectId::ECHO: {
      auto preset = LuaTools::check_enum<EchoPreset>(l, 2);
      audio_context.set_echo_preset(preset);
      break;
    }
    case AudioEffectId::FLANGER: {
      auto preset = LuaTools::check_enum<FlangerPreset>(l, 2);
      audio_context.set_flanger_preset(preset);
      break;
    }
    default:
      LuaTools::error(l, "set_audio_effect not supported for this effect.");
      break;
  }
}

/**
 * \brief Implementation of sol.main.remove_audio_effect(), sol.game.remove_audio_effect(),
 * sol.map.remove_audio_effect() and audio_context:remove_effect().
 * \param l The Lua context that is calling this function.
 * \param audio_context The audio context to remove the effect from.
 */
void LuaContext::lua_remove_audio_effect(lua_State* l, AudioContext& audio_context) {
  auto audio_effect_id = LuaTools::check_enum<AudioEffectId>(l, 1);
  audio_context.remove_effect(audio_effect_id);
}

/**
 * \brief Implementation of sol.main.remove_all_audio_effects(), sol.game.remove_all_audio_effects(),
 * sol.map.remove_all_audio_effects() and audio_context:remove_all_effects().
 * \param audio_context The audio context to remove all effects from.
 */
void LuaContext::lua_remove_all_audio_effects(AudioContext& audio_context) {
  audio_context.remove_all_effects();
}

/**
 * \brief Initializes the audio context features provided to Lua.
 */
void LuaContext::register_audio_context_module() {

  if (!CurrentQuest::is_format_at_least({ 2, 2 })) {
    return;
  }

  // No functions: instances are only created via sol.audio.create_context().
  const std::vector<luaL_Reg> functions = {};

  // Methods of the audio context type.
  const std::vector<luaL_Reg> methods = {
    { "get_name", LUA_TO_C_BIND(get_name) },
    { "remove", LUA_TO_C_BIND(remove) },
    { "add_effect", LUA_TO_C_BIND(add_effect) },
    { "set_effect", LUA_TO_C_BIND(set_effect) },
    { "remove_effect", LUA_TO_C_BIND(remove_effect) },
    { "remove_all_effects", LUA_TO_C_BIND(remove_all_effects) },
  };

  const std::vector<luaL_Reg> metamethods = {
    { "__gc", userdata_meta_gc },
    { "__newindex", userdata_meta_newindex_as_table },
    { "__index", userdata_meta_index_as_table },
  };

  register_type(audio_context_module_name, functions, methods, metamethods);
}

}
