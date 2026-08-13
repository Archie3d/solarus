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
#include "solarus/core/InputEvent.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * Name of the Lua table representing the input module.
 */
const std::string LuaContext::input_module_name = "sol.input";

void LuaContext::push_input(lua_State *current_l) {
  lua_getfield(current_l, LUA_REGISTRYINDEX, input_module_name.c_str());
}

// Events
void LuaContext::input_on_joypad_connected(Joypad& joy) {
  check_callback_thread();
  push_input(current_l);
  if (find_method("on_joypad_connected")) {
    push_joypad(current_l, joy);
    call_function(2, 0, "on_joypad_connected");
  }
  lua_pop(current_l,1);
}

/**
 * \brief Implementation of sol.input.is_joypad_enabled().
 */
static bool is_joypad_enabled() {
  return InputEvent::is_legacy_joypad_enabled();
}

/**
 * \brief Implementation of sol.input.set_joypad_enabled().
 */
static void set_joypad_enabled(std::optional<bool> joypad_enabled) {
  InputEvent::set_legacy_joypad_enabled(joypad_enabled.value_or(true));
}

/**
 * \brief Implementation of sol.input.is_key_pressed().
 */
static bool is_key_pressed(InputEvent::KeyboardKey key) {
  return InputEvent::is_key_down(key);
}

/**
 * \brief Implementation of sol.input.get_key_modifiers().
 */
static LuaBind::OnStack get_key_modifiers(lua_State* l) {

  const bool shift = InputEvent::is_shift_down();
  const bool control = InputEvent::is_control_down();
  const bool alt = InputEvent::is_alt_down();
  const bool caps_lock = InputEvent::is_caps_lock_on();
  const bool num_lock = InputEvent::is_num_lock_on();

  lua_newtable(l);
  if (shift) {
    lua_pushboolean(l, 1);
    lua_setfield(l, -2, "shift");
  }
  if (control) {
    lua_pushboolean(l, 1);
    lua_setfield(l, -2, "control");
  }
  if (alt) {
    lua_pushboolean(l, 1);
    lua_setfield(l, -2, "alt");
  }
  if (caps_lock) {
    lua_pushboolean(l, 1);
    lua_setfield(l, -2, "caps lock");
  }
  if (num_lock) {
    lua_pushboolean(l, 1);
    lua_setfield(l, -2, "num lock");
  }

  return { 1 };
}

/**
 * \brief Implementation of sol.input.is_joypad_button_pressed().
 */
static bool is_joypad_button_pressed(int button) {
  return InputEvent::is_joypad_button_down(button);
}

/**
 * \brief Implementation of sol.input.get_joypad_axis_state().
 */
static int get_joypad_axis_state(int axis) {
  return static_cast<int>(InputEvent::get_joypad_axis_state(axis));
}

/**
 * \brief Implementation of sol.input.get_joypad_hat_direction().
 */
static int get_joypad_hat_direction(int hat) {
  return InputEvent::get_joypad_hat_direction(hat);
}

/**
 * \brief Implementation of sol.input.is_mouse_button_pressed().
 */
static bool is_mouse_button_pressed(InputEvent::MouseButton button) {
  return InputEvent::is_mouse_button_down(button);
}

/**
 * \brief Implementation of sol.input.get_mouse_position().
 */
static std::tuple<int, int> get_mouse_position() {
  const Point mouse_xy = InputEvent::get_global_mouse_position();
  return { mouse_xy.x, mouse_xy.y };
}

/**
 * \brief Implementation of sol.input.is_finger_pressed().
 */
static bool is_finger_pressed(int finger_id) {
  return InputEvent::is_finger_down(finger_id);
}

/**
 * \brief Implementation of sol.input.get_finger_position().
 */
static LuaBind::OnStack get_finger_position(lua_State* l, int finger_id) {

  Point finger_xy;
  if (!InputEvent::get_global_finger_position(finger_id, finger_xy)) {
    lua_pushnil(l);
    return { 1 };
  }

  lua_pushinteger(l, finger_xy.x);
  lua_pushinteger(l, finger_xy.y);
  return { 2 };
}

/**
 * \brief Implementation of sol.input.get_finger_pressure().
 */
static std::optional<double> get_finger_pressure(int finger_id) {

  float finger_pressure = 0.0f;
  if (!InputEvent::get_global_finger_pressure(finger_id, finger_pressure)) {
    return std::nullopt;
  }

  return finger_pressure;
}

/**
 * \brief Implementation of sol.input.simulate_key_pressed().
 */
static void simulate_key_pressed(InputEvent::KeyboardKey key) {
  InputEvent::simulate_key_pressed(key);
}

/**
 * \brief Implementation of sol.input.simulate_key_released().
 */
static void simulate_key_released(InputEvent::KeyboardKey key) {
  InputEvent::simulate_key_released(key);
}

/**
 * \brief Implementation of sol.input.get_joypad_count().
 */
static int get_joypad_count() {
  return InputEvent::get_joypad_count();
}

/**
 * \brief Implementation of sol.input.get_joypads().
 */
static std::vector<JoypadPtr> get_joypads() {

  std::vector<JoypadPtr> joypads;
  for (const auto& pair : InputEvent::get_joypads()) {
    joypads.push_back(pair.second);
  }
  return joypads;
}

/**
 * \brief Implementation of sol.input.get_joypad_deadzone().
 */
static double get_joypad_deadzone() {
  return InputEvent::get_joypad_deadzone() / 32767.0;
}

/**
 * \brief Implementation of sol.input.set_joypad_deadzone().
 */
static void set_joypad_deadzone(lua_State* l, double deadzone) {

  if (deadzone < 0.0 || deadzone > 1.0) {
    LuaTools::arg_error(l, 1, "joypad deadzone must be in range [0, 1]");
  }
  InputEvent::set_joypad_deadzone(static_cast<int>(deadzone * 32767));
}

/**
 * \brief Implementation of sol.input.simulate_mouse_pressed().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::input_api_simulate_mouse_pressed(lua_State* l) {

  return state_boundary_handle(l, [&] {

    const std::string& button_name = LuaTools::check_string(l, 1);
    InputEvent::MouseButton button = name_to_enum(button_name, InputEvent::MouseButton::NONE);
    int x = LuaTools::check_int(l, 2);
    int y = LuaTools::check_int(l, 3);

    if (button == InputEvent::MouseButton::NONE) {
      LuaTools::arg_error(l, 1, std::string(
          "Unknown mouse button name: '") + button_name + "'");
    }

    InputEvent::simulate_mouse_pressed(button, Point(x, y));
    return 0;
  });
}

/**
 * \brief Implementation of sol.input.simulate_mouse_released().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::input_api_simulate_mouse_released(lua_State* l) {

  return state_boundary_handle(l, [&] {

    const std::string& button_name = LuaTools::check_string(l, 1);
    InputEvent::MouseButton button = name_to_enum(button_name, InputEvent::MouseButton::NONE);
    int x = LuaTools::check_int(l, 2);
    int y = LuaTools::check_int(l, 3);

    if (button == InputEvent::MouseButton::NONE) {
      LuaTools::arg_error(l, 1, std::string(
          "Unknown mouse button name: '") + button_name + "'");
    }

    InputEvent::simulate_mouse_released(button, Point(x, y));
    return 0;
  });
}

/**
 * \brief Initializes the input features provided to Lua.
 */
void LuaContext::register_input_module() {

  std::vector<luaL_Reg> functions = {
    { "is_joypad_enabled", LUA_TO_C_BIND(is_joypad_enabled) },
    { "set_joypad_enabled", LUA_TO_C_BIND(set_joypad_enabled) },
    { "is_key_pressed", LUA_TO_C_BIND(is_key_pressed) },
    { "get_key_modifiers", LUA_TO_C_BIND(get_key_modifiers) },
    { "is_joypad_button_pressed", LUA_TO_C_BIND(is_joypad_button_pressed) },
    { "get_joypad_axis_state", LUA_TO_C_BIND(get_joypad_axis_state) },
    { "get_joypad_hat_direction", LUA_TO_C_BIND(get_joypad_hat_direction) },
    { "is_mouse_button_pressed", LUA_TO_C_BIND(is_mouse_button_pressed) },
    { "get_mouse_position", LUA_TO_C_BIND(get_mouse_position) },
  };
  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    functions.insert(functions.end(), {
      { "is_finger_pressed", LUA_TO_C_BIND(is_finger_pressed) },
      { "get_finger_position", LUA_TO_C_BIND(get_finger_position) },
      { "get_finger_pressure", LUA_TO_C_BIND(get_finger_pressure) },
      { "simulate_key_pressed", LUA_TO_C_BIND(simulate_key_pressed) },
      { "simulate_key_released", LUA_TO_C_BIND(simulate_key_released) }
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    functions.insert(functions.end(), {
      { "get_joypad_count", LUA_TO_C_BIND(get_joypad_count)},
      { "get_joypads", LUA_TO_C_BIND(get_joypads)},
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 1 })) {
    functions.insert(functions.end(), {
      { "get_joypad_deadzone", LUA_TO_C_BIND(get_joypad_deadzone) },
      { "set_joypad_deadzone", LUA_TO_C_BIND(set_joypad_deadzone) },
      { "simulate_mouse_pressed", input_api_simulate_mouse_pressed },
      { "simulate_mouse_released", input_api_simulate_mouse_released },
    });
  }

  register_functions(input_module_name, functions);

  // ...
  lua_getglobal(current_l, "sol");
  // ... sol
  lua_getfield(current_l, -1, "input");
  // ... sol input
  lua_setfield(current_l, LUA_REGISTRYINDEX, input_module_name.c_str());
  // ... sol
  lua_pop(current_l, 1);
  // ...
}

}
