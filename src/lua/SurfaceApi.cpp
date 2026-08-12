/*
 *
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
#include "solarus/graphics/BlendModeInfo.h"
#include "solarus/graphics/Color.h"
#include "solarus/graphics/Shader.h"
#include "solarus/graphics/Sprite.h"
#include "solarus/graphics/Surface.h"
#include "solarus/graphics/TransitionFade.h"
#include "solarus/graphics/Video.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include "solarus/movements/Movement.h"

namespace Solarus {

/**
 * \brief Implementation of sol.surface.create().
 *
 * Accepts no arguments (screen size), two numbers (w, h), or a string
 * (deprecated file path) — a union of types that LuaBind cannot express,
 * so this stays hand-written.
 */
static LuaBind::OnStack surface_create(lua_State* l) {

  LuaContext& ctx = LuaContext::get();
  SurfacePtr surface;
  if (lua_gettop(l) == 0) {
    surface = Surface::create(Video::get_quest_size());
  }
  else if (lua_type(l, 1) == LUA_TNUMBER) {
    int width = LuaTools::check_int(l, 1);
    int height = LuaTools::check_int(l, 2);
    surface = Surface::create(width, height);
  }
  else if (lua_type(l, 1) == LUA_TSTRING) {
    ctx.warning_deprecated_removal(
        { 2, 0 },
        { 2, 4 },
        "sol.surface.create(file_name, [language_specific])",
        "Use sol.surface.load() instead."
        );
    const std::string& file_name = lua_tostring(l, 1);
    bool language_specific = LuaTools::opt_boolean(l, 2, false);
    surface = Surface::create(file_name, language_specific ?
        Surface::DIR_LANGUAGE : Surface::DIR_SPRITES);
  }
  else {
    LuaTools::type_error(l, 1, "number, string or no value");
  }

  if (surface == nullptr) {
    lua_pushnil(l);
  }
  else {
    ctx.add_drawable(surface);
    LuaContext::push_surface(l, *surface);
  }
  return { 1 };
}

/**
 * \brief Implementation of sol.surface.load().
 */
static SurfacePtr surface_load(LuaContext& context, const std::string& file_name) {

  SurfacePtr surface = Surface::create(file_name, Surface::DIR_DATA);
  if (surface == nullptr) {
    LuaTools::error(context.get_internal_state(),
        std::string("Failed to load image '") + file_name + ("'"));
  }
  context.add_drawable(surface);
  return surface;
}

/**
 * \brief Implementation of surface:save().
 */
static void surface_save(lua_State* l, Surface& surface) {

  const std::string& file_name = LuaTools::check_string(l, 2);
  if (!surface.save(file_name)) {
    LuaTools::error(l, "Failed to save surface");
  }
}

/**
 * \brief Implementation of surface:get_size().
 */
static std::tuple<int, int> surface_get_size(Surface& surface) {
  return { surface.get_width(), surface.get_height() };
}

/**
 * \brief Implementation of surface:clear().
 */
static void surface_clear(Surface& surface) {
  surface.clear();
}

/**
 * \brief Implementation of surface:fill_color().
 *
 * Color is a {r,g,b,a} table not supported by LuaBind, and the rectangle
 * arguments are optional, so this stays hand-written.
 */
static void surface_fill_color(lua_State* l, Surface& surface) {

  Color color = LuaTools::check_color(l, 2);
  if (lua_gettop(l) >= 3) {
    int x = LuaTools::check_int(l, 3);
    int y = LuaTools::check_int(l, 4);
    int width = LuaTools::check_int(l, 5);
    int height = LuaTools::check_int(l, 6);
    surface.fill_with_color(color, Rectangle(x, y, width, height));
  }
  else {
    surface.fill_with_color(color);
  }
}

/**
 * \brief Implementation of surface:get_pixels().
 */
static std::string surface_get_pixels(Surface& surface) {
  return surface.get_pixels();
}

/**
 * \brief Implementation of surface:set_pixels().
 */
static void surface_set_pixels(Surface& surface, const std::string& buffer) {
  surface.set_pixels(buffer);
}

/**
 * \brief Implementation of surface:gl_bind_as_texture().
 */
static void surface_gl_bind_as_texture(Surface& surface) {
  surface.bind_as_texture();
}

/**
 * \brief Implementation of surface:gl_bind_as_target().
 */
static void surface_gl_bind_as_target(Surface& surface) {
  surface.bind_as_target();
}

/**
 * \brief Implementation of surface:draw_line().
 *
 * Color is a {r,g,b,a} table not supported by LuaBind.
 */
static void surface_draw_line(lua_State* l, Surface& surface) {

  int x1 = LuaTools::check_int(l, 2);
  int y1 = LuaTools::check_int(l, 3);
  int x2 = LuaTools::check_int(l, 4);
  int y2 = LuaTools::check_int(l, 5);
  Color color = LuaTools::check_color(l, 6);
  double thickness = LuaTools::opt_number(l, 7, 1.0);

  if (thickness < 1.0) {
    LuaTools::arg_error(l, 7, "thickness must be at least 1");
  }

  surface.draw_line(Point(x1, y1), Point(x2, y2), color, static_cast<float>(thickness));
}

/**
 * \brief Implementation of surface:draw_rectangle().
 *
 * Color is a {r,g,b,a} table not supported by LuaBind.
 */
static void surface_draw_rectangle(lua_State* l, Surface& surface) {

  int x      = LuaTools::check_int(l, 2);
  int y      = LuaTools::check_int(l, 3);
  int width  = LuaTools::check_int(l, 4);
  int height = LuaTools::check_int(l, 5);
  Color color = LuaTools::check_color(l, 6);
  double thickness = LuaTools::opt_number(l, 7, 1.0);
  bool filled = LuaTools::opt_boolean(l, 8, false);

  if (width <= 0 || height <= 0) {
    LuaTools::arg_error(l, 4, "rectangle width and height must be positive");
  }
  if (thickness < 1.0) {
    LuaTools::arg_error(l, 7, "thickness must be at least 1");
  }

  surface.draw_rectangle(Rectangle(x, y, width, height), color, static_cast<float>(thickness), filled);
}

/**
 * \brief Implementation of surface:draw_circle().
 *
 * Color is a {r,g,b,a} table not supported by LuaBind.
 */
static void surface_draw_circle(lua_State* l, Surface& surface) {

  int x      = LuaTools::check_int(l, 2);
  int y      = LuaTools::check_int(l, 3);
  int radius = LuaTools::check_int(l, 4);
  Color color = LuaTools::check_color(l, 5);
  double thickness = LuaTools::opt_number(l, 6, 1.0);
  bool filled = LuaTools::opt_boolean(l, 7, false);

  if (radius < 1) {
    LuaTools::arg_error(l, 4, "radius must be at least 1");
  }
  if (thickness < 1.0) {
    LuaTools::arg_error(l, 6, "thickness must be at least 1");
  }

  surface.draw_circle(Point(x, y), radius, color, static_cast<float>(thickness), filled);
}

/**
 * Name of the Lua table representing the surface module.
 */
const std::string LuaContext::surface_module_name = "sol.surface";

/**
 * \brief Initializes the surface features provided to Lua.
 */
void LuaContext::register_surface_module() {

  std::vector<luaL_Reg> functions = {
      { "create", LUA_TO_C_BIND(surface_create) }
  };

  std::vector<luaL_Reg> methods = {
      { "get_size", LUA_TO_C_BIND(surface_get_size) },
      { "clear", LUA_TO_C_BIND(surface_clear) },
      { "fill_color", LUA_TO_C_BIND(surface_fill_color) },
      { "draw", LUA_TO_C_BIND(drawable_draw) },
      { "draw_region", LUA_TO_C_BIND(drawable_draw_region) },
      { "get_blend_mode", LUA_TO_C_BIND(&Drawable::get_blend_mode) },
      { "set_blend_mode", LUA_TO_C_BIND(&Drawable::set_blend_mode) },
      { "get_opacity", LUA_TO_C_BIND(drawable_get_opacity) },
      { "set_opacity", LUA_TO_C_BIND(drawable_set_opacity) },
      { "fade_in", LUA_TO_C_BIND(drawable_fade_in) },
      { "fade_out", LUA_TO_C_BIND(drawable_fade_out) },
      { "get_xy", LUA_TO_C_BIND(drawable_get_xy) },
      { "set_xy", LUA_TO_C_BIND(drawable_set_xy) },
      { "get_movement", LUA_TO_C_BIND(&Drawable::get_movement) },
      { "stop_movement", LUA_TO_C_BIND(&Drawable::stop_movement) },
      { "get_pixels", LUA_TO_C_BIND(surface_get_pixels) },
  };

  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    methods.insert(methods.end(), {
      { "set_color_modulation", LUA_TO_C_BIND(drawable_set_color_modulation) },
      { "get_color_modulation", LUA_TO_C_BIND(drawable_get_color_modulation) },
      { "set_pixels", LUA_TO_C_BIND(surface_set_pixels) },
      { "set_shader", LUA_TO_C_BIND(&Drawable::set_shader) },
      { "get_shader", LUA_TO_C_BIND(&Drawable::get_shader) },
      { "set_rotation", LUA_TO_C_BIND(&Drawable::set_rotation) },
      { "get_rotation", LUA_TO_C_BIND(&Drawable::get_rotation) },
      { "set_scale", LUA_TO_C_BIND(drawable_set_scale) },
      { "get_scale", LUA_TO_C_BIND(drawable_get_scale) },
      { "set_transformation_origin", LUA_TO_C_BIND(drawable_set_transformation_origin) },
      { "get_transformation_origin", LUA_TO_C_BIND(drawable_get_transformation_origin) },
      { "gl_bind_as_texture", LUA_TO_C_BIND(surface_gl_bind_as_texture) },
      { "gl_bind_as_target", LUA_TO_C_BIND(surface_gl_bind_as_target) }
    });
  }

  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    methods.insert(methods.end(), {
      { "save", LUA_TO_C_BIND(surface_save) }
    });
    functions.insert(functions.end(), {
      { "load", LUA_TO_C_BIND(surface_load) }
    });
  }

  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    methods.insert(methods.end(), {
      { "draw_line", LUA_TO_C_BIND(surface_draw_line) },
      { "draw_rectangle", LUA_TO_C_BIND(surface_draw_rectangle) },
      { "draw_circle", LUA_TO_C_BIND(surface_draw_circle) }
    });
  }

  const std::vector<luaL_Reg> metamethods = {
      { "__gc", LUA_TO_C_BIND(drawable_meta_gc) },
      { "__newindex", userdata_meta_newindex_as_table },
      { "__index", userdata_meta_index_as_table }
  };

  register_type(surface_module_name, functions, methods, metamethods);
}

/**
 * \brief Returns whether a value is a userdata of type surface.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return true if the value at this index is a surface.
 */
bool LuaContext::is_surface(lua_State* l, int index) {
  return is_userdata(l, index, surface_module_name);
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * surface and returns it.
 * \param l a Lua context
 * \param index an index in the stack
 * \return the surface
 */
SurfacePtr LuaContext::check_surface(lua_State* l, int index) {
  return std::static_pointer_cast<Surface>(check_userdata(
      l, index, surface_module_name
  ));
}

/**
 * \brief Pushes a surface userdata onto the stack.
 * \param l a Lua context
 * \param surface a surface
 */
void LuaContext::push_surface(lua_State* l, Surface& surface) {
  push_userdata(l, surface);
}

}
