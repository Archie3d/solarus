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
#include "solarus/graphics/Shader.h"
#include "solarus/graphics/Video.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include <optional>

namespace Solarus {

// Implementation of sol.shader.create().
static LuaBind::OnStack create(lua_State* l) {

  ShaderPtr shader;
  if (lua_isstring(l, 1)) {
    const std::string& shader_id = LuaTools::check_string(l, 1);

    shader = Video::get_renderer().create_shader(shader_id);
    SOLARUS_ASSERT(shader != nullptr, "Failed to create shader '" + shader_id + "'");
    if (!shader->is_valid()) {
      LuaTools::error(l, "Failed to create shader: '" + shader_id + "': " + shader->get_error());
    }
  }
  else if (lua_istable(l, 1)) {
    const std::string& vertex_source = LuaTools::opt_string_field(l, 1, "vertex_source", "");
    const std::string& fragment_source = LuaTools::opt_string_field(l, 1, "fragment_source", "");
    double scaling_factor = LuaTools::opt_number_field(l, 1, "scaling_factor", 0.0);
    shader = Video::get_renderer().create_shader(vertex_source, fragment_source, scaling_factor);
    if (!shader->is_valid()) {
      LuaTools::error(l, "Failed to create shader: " + shader->get_error());
    }
  }
  else {
    LuaTools::type_error(l, 1, "string or table");
  }

  SOLARUS_ASSERT(shader != nullptr, "Missing shader");
  LuaContext::push_shader(l, *shader);
  return { 1 };
}

// Implementation of sol.shader.get_opengl_version().
static std::string get_opengl_version() {
  return Video::get_opengl_version();
}

// Implementation of sol.shader.get_shading_language_version().
static std::string get_shading_language_version() {
  return Video::get_shading_language_version();
}

// Implementation of shader:get_vertex_file().
static std::optional<std::string> get_vertex_file(Shader& shader) {
  const std::string& vertex_file = shader.get_data().get_vertex_file();
  if (vertex_file.empty()) {
    return std::nullopt;
  }
  return vertex_file;
}

// Implementation of shader:get_fragment_file().
static std::optional<std::string> get_fragment_file(Shader& shader) {
  const std::string& fragment_file = shader.get_data().get_fragment_file();
  if (fragment_file.empty()) {
    return std::nullopt;
  }
  return fragment_file;
}

// Implementation of shader:get_scaling_factor().
static std::optional<double> get_scaling_factor(Shader& shader) {
  double scaling_factor = shader.get_data().get_scaling_factor();
  if (scaling_factor == 0.0) {
    return std::nullopt;
  }
  return scaling_factor;
}

// Implementation of shader:set_scaling_factor().
// Accepts a positive number or nil (nil resets to 0.0).
static void set_scaling_factor(lua_State* l, Shader& shader) {
  if (lua_isnil(l, 2)) {
    shader.set_scaling_factor(0.0);
    return;
  }

  if (!lua_isnumber(l, 2)) {
    LuaTools::type_error(l, 2, "number or nil");
  }
  const double scaling_factor = LuaTools::check_number(l, 2);

  if (scaling_factor <= 0.0) {
    LuaTools::arg_error(l, 2, "Scaling factor must be positive");
  }

  shader.set_scaling_factor(scaling_factor);
}

// Implementation of shader:set_uniform().
// Accepts bool, number, table of 2/3/4 numbers, or surface.
static void set_uniform(lua_State* l, Shader& shader) {
  const std::string& uniform_name = LuaTools::check_string(l, 2);

  if (lua_isboolean(l, 3)) {
    shader.set_uniform_1b(uniform_name, lua_toboolean(l, 3));
  }
  else if (lua_isnumber(l, 3)) {
    shader.set_uniform_1f(uniform_name, static_cast<float>(lua_tonumber(l, 3)));
  }
  else if (lua_istable(l, 3)) {
    const char* table_error_message = "Table parameter should have 2, 3 or 4 number elements";

    lua_rawgeti(l, 3, 1);
    if (!lua_isnumber(l, -1)) {
      LuaTools::arg_error(l, 3, table_error_message);
    }
    const float value_1 = static_cast<float>(LuaTools::check_number(l, -1));

    lua_rawgeti(l, 3, 2);
    if (!lua_isnumber(l, -1)) {
      LuaTools::arg_error(l, 3, table_error_message);
    }
    const float value_2 = static_cast<float>(LuaTools::check_number(l, -1));

    lua_rawgeti(l, 3, 3);
    if (lua_isnil(l, -1)) {
      shader.set_uniform_2f(uniform_name, value_1, value_2);
      return;
    }

    if (!lua_isnumber(l, -1)) {
      LuaTools::arg_error(l, 3, table_error_message);
    }
    const float value_3 = static_cast<float>(LuaTools::check_number(l, -1));

    lua_rawgeti(l, 3, 4);
    if (lua_isnil(l, -1)) {
      shader.set_uniform_3f(uniform_name, value_1, value_2, value_3);
      return;
    }

    if (!lua_isnumber(l, -1)) {
      LuaTools::arg_error(l, 3, table_error_message);
    }
    const float value_4 = static_cast<float>(LuaTools::check_number(l, -1));
    shader.set_uniform_4f(uniform_name, value_1, value_2, value_3, value_4);
  }
  else if (LuaContext::is_surface(l, 3)) {
    const SurfacePtr& value = LuaContext::check_surface(l, 3);
    bool success = shader.set_uniform_texture(uniform_name, value);
    if (!success) {
      LuaTools::arg_error(l, 3, "Cannot use this surface in a shader");
    }
  }
  else {
    LuaTools::type_error(l, 3, "boolean, number, table or surface");
  }
}

/**
 * Name of the Lua table representing the shader module.
 */
const std::string LuaContext::shader_module_name = "sol.shader";

/**
 * \brief Initializes the shader features provided to Lua.
 */
void LuaContext::register_shader_module() {

  if (!CurrentQuest::is_format_at_least({ 1, 6 })) {
    return;
  }

  // Functions of sol.shader.
  const std::vector<luaL_Reg> functions = {
      { "create", LUA_TO_C_BIND(create) },
      { "get_opengl_version", LUA_TO_C_BIND(get_opengl_version) },
      { "get_shading_language_version", LUA_TO_C_BIND(get_shading_language_version) },
  };

  // Methods of the shader type.
  const std::vector<luaL_Reg> methods = {
      { "get_id", LUA_TO_C_BIND(&Shader::get_id) },
      { "get_vertex_file", LUA_TO_C_BIND(get_vertex_file) },
      { "get_vertex_source", LUA_TO_C_BIND(&Shader::get_vertex_source) },
      { "get_fragment_file", LUA_TO_C_BIND(get_fragment_file) },
      { "get_fragment_source", LUA_TO_C_BIND(&Shader::get_fragment_source) },
      { "get_scaling_factor", LUA_TO_C_BIND(get_scaling_factor) },
      { "set_scaling_factor", LUA_TO_C_BIND(set_scaling_factor) },
      { "set_uniform", LUA_TO_C_BIND(set_uniform) },
  };

  const std::vector<luaL_Reg> metamethods = {
      { "__gc", userdata_meta_gc },
      { "__newindex", userdata_meta_newindex_as_table },
      { "__index", userdata_meta_index_as_table },
  };

  register_type(shader_module_name, functions, methods, metamethods);
}

/**
 * \brief Returns whether a value is a userdata of type shader.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a shader.
 */
bool LuaContext::is_shader(lua_State* l, int index) {
  return is_userdata(l, index, shader_module_name);
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * shader and returns it.
 * \param l a Lua context
 * \param index an index in the stack
 * \return The shader.
 */
ShaderPtr LuaContext::check_shader(lua_State* l, int index) {
  return std::static_pointer_cast<Shader>(
      check_userdata(l, index, shader_module_name)
  );
}

/**
 * \brief Pushes a shader userdata onto the stack.
 * \param l A Lua context.
 * \param shader A shader.
 */
void LuaContext::push_shader(lua_State* l, Shader& shader) {
  push_userdata(l, shader);
}

}
