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
#include "solarus/core/FontResource.h"
#include "solarus/core/QuestFiles.h"
#include "solarus/graphics/BlendModeInfo.h"
#include "solarus/graphics/Shader.h"
#include "solarus/graphics/TextSurface.h"
#include "solarus/graphics/TextSurfaceInfo.h"
#include "solarus/graphics/Surface.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include "solarus/movements/Movement.h"
#include <SDL_ttf.h>
#include <algorithm>

namespace Solarus {

using RenderingMode = TextSurface::RenderingMode;
using HorizontalAlignment = TextSurface::HorizontalAlignment;
using VerticalAlignment = TextSurface::VerticalAlignment;
using HintingSetting = TextSurface::HintingSetting;

/**
 * Name of the Lua table representing the text surface module.
 */
const std::string LuaContext::text_surface_module_name = "sol.text_surface";

/**
 * \brief Implementation of sol.text_surface.create().
 */
static std::shared_ptr<TextSurface> text_surface_create(lua_State* l) {
  std::shared_ptr<TextSurface> text_surface =
      std::make_shared<TextSurface>(0, 0);

  if (lua_gettop(l) > 0) {
    LuaTools::check_type(l, 1, LUA_TTABLE);

    const std::string& font_id = LuaTools::opt_string_field(
        l, 1, "font", FontResource::get_default_font_id()
    );
    RenderingMode rendering_mode =
        LuaTools::opt_enum_field<RenderingMode>(
            l, 1, "rendering_mode", EnumInfoTraits<RenderingMode>::names, RenderingMode::SOLID
        );
    HorizontalAlignment horizontal_alignment =
        LuaTools::opt_enum_field<HorizontalAlignment>(
            l, 1, "horizontal_alignment", EnumInfoTraits<HorizontalAlignment>::names, HorizontalAlignment::LEFT
        );
    VerticalAlignment vertical_alignment =
        LuaTools::opt_enum_field<VerticalAlignment>(
            l, 1, "vertical_alignment", EnumInfoTraits<VerticalAlignment>::names, VerticalAlignment::MIDDLE
        );
    HintingSetting font_hinting =
        LuaTools::opt_enum_field<HintingSetting>(
            l, 1, "font_hinting", EnumInfoTraits<HintingSetting>::names, HintingSetting::NORMAL
        );
    bool font_kerning =
        LuaTools::opt_boolean_field(
            l, 1, "font_kerning", true
        );
    const Color& color = LuaTools::opt_color_field(l, 1, "color", Color::white);
    int font_size = LuaTools::opt_int_field(l, 1, "font_size", TextSurface::default_font_size);
    int letter_spacing = LuaTools::opt_int_field(l, 1, "letter_spacing", 0);
    const std::string& text = LuaTools::opt_string_field(l, 1, "text", "");
    const std::string& text_key = LuaTools::opt_string_field(l, 1, "text_key", "");

    if (!FontResource::exists(font_id)) {
      LuaTools::error(l, std::string("No such font: '") + font_id + "'");
    }
    text_surface->set_font(font_id);
    text_surface->set_rendering_mode(rendering_mode);
    text_surface->set_horizontal_alignment(horizontal_alignment);
    text_surface->set_vertical_alignment(vertical_alignment);
    text_surface->set_text_color(color);
    text_surface->set_font_size(font_size);
    text_surface->set_font_hinting(font_hinting);
    text_surface->set_font_kerning(font_kerning);
    text_surface->set_letter_spacing(letter_spacing);

    if (!text.empty()) {
      text_surface->set_text(text);
    }
    else if (!text_key.empty()) {
        if (!CurrentQuest::string_exists(text_key)) {
          LuaTools::error(l, std::string("No value with key '") + text_key
              + "' in strings.dat for language '"
              + CurrentQuest::get_language() + "'"
          );
        }
        text_surface->set_text(CurrentQuest::get_string(text_key));
    }
  }
  LuaContext::get().add_drawable(text_surface);
  return text_surface;
}

/**
 * @brief Implementation of text_surface.get_predicted_size()
 */
static LuaBind::OnStack get_predicted_size(
    lua_State* l,
    const std::string& font_id,
    int font_size,
    const std::string& text,
    std::optional<int> letter_spacing_opt) {

  if (!FontResource::exists(font_id)) {
    LuaTools::error(l, std::string("No such font: '") + font_id + "'");
  }
  int letter_spacing = letter_spacing_opt.value_or(0);
  int w = 0, h = 0;
  // A string with only whitespaces (or no text at all) never actually
  // gets a surface built for it (see TextSurface::is_empty()), so its
  // real size is always (0, 0). Match that here.
  const std::string whitespaces = " \t\n\r";
  bool text_is_empty = text.find_first_not_of(whitespaces) == std::string::npos;
  if (!text_is_empty) {
    if (FontResource::is_bitmap_font(font_id)) {
      int utf8len = 0;
      for (char c : text) {
        utf8len += (c & 0xc0) != 0x80;
      }
      const SurfacePtr& bitmap = FontResource::get_bitmap_font(font_id);
      const Size& bitmap_size = bitmap->get_size();
      int char_width = bitmap_size.width / 128;
      h = bitmap_size.height / 16;
      // Must stay in sync with TextSurface::rebuild_bitmap()'s formula.
      int advance = std::max(1, char_width - 1 + letter_spacing);
      w = advance * (utf8len - 1) + char_width;
    } else {
      // TODO API change needed for passing font hinting and kerning, using defaults for now
      // letter_spacing currently has no effect on outline fonts.
      TTF_Font& font = FontResource::get_outline_font(font_id, font_size, HintingSetting::NORMAL, true);
      TTF_SizeUTF8(&font, text.c_str(), &w, &h);
    }
  }
  lua_pushinteger(l, w);
  lua_pushinteger(l, h);
  return { 2 };
}

static HorizontalAlignment get_horizontal_alignment(TextSurface& text_surface) {
  return text_surface.get_horizontal_alignment();
}

static void set_horizontal_alignment(TextSurface& text_surface, HorizontalAlignment alignment) {
  text_surface.set_horizontal_alignment(alignment);
}

static VerticalAlignment get_vertical_alignment(TextSurface& text_surface) {
  return text_surface.get_vertical_alignment();
}

static void set_vertical_alignment(TextSurface& text_surface, VerticalAlignment alignment) {
  text_surface.set_vertical_alignment(alignment);
}

static std::string get_font(TextSurface& text_surface) {
  return text_surface.get_font();
}

static void set_font(lua_State* l, TextSurface& text_surface, const std::string& font_id) {
  if (!FontResource::exists(font_id)) {
    LuaTools::arg_error(l, 2, std::string("No such font: '") + font_id + "'");
  }
  text_surface.set_font(font_id);
}

static RenderingMode get_rendering_mode(TextSurface& text_surface) {
  return text_surface.get_rendering_mode();
}

static void set_rendering_mode(TextSurface& text_surface, RenderingMode mode) {
  text_surface.set_rendering_mode(mode);
}

static LuaBind::OnStack get_color(lua_State* l, TextSurface& text_surface) {
  LuaContext::push_color(l, text_surface.get_text_color());
  return { 1 };
}

static void set_color(lua_State* l, TextSurface& text_surface) {
  const Color& color = LuaTools::check_color(l, 2);
  text_surface.set_text_color(color);
}

static int get_font_size(TextSurface& text_surface) {
  return text_surface.get_font_size();
}

static void set_font_size(TextSurface& text_surface, int font_size) {
  text_surface.set_font_size(font_size);
}

static int get_letter_spacing(TextSurface& text_surface) {
  return text_surface.get_letter_spacing();
}

static void set_letter_spacing(TextSurface& text_surface, int letter_spacing) {
  text_surface.set_letter_spacing(letter_spacing);
}

static std::string get_text(TextSurface& text_surface) {
  return text_surface.get_text();
}

static void set_text(TextSurface& text_surface, std::optional<std::string> text) {
  text_surface.set_text(text.value_or(""));
}

static void set_text_key(lua_State* l, TextSurface& text_surface, const std::string& key) {
  if (!CurrentQuest::string_exists(key)) {
    LuaTools::arg_error(l, 2, std::string("No value with key '") + key
        + "' in strings.dat for language '"
        + CurrentQuest::get_language() + "'"
    );
  }
  text_surface.set_text(CurrentQuest::get_string(key));
}

static LuaBind::OnStack get_size(lua_State* l, TextSurface& text_surface) {
  lua_pushinteger(l, text_surface.get_width());
  lua_pushinteger(l, text_surface.get_height());
  return { 2 };
}

/**
 * \brief Initializes the text surface features provided to Lua.
 */
void LuaContext::register_text_surface_module() {

  // Functions of sol.text_surface.
  std::vector<luaL_Reg> functions = {
      { "create", LUA_TO_C_BIND(text_surface_create) }
  };

  // Methods of the text_surface type.
  std::vector<luaL_Reg> methods = {
      { "get_horizontal_alignment", LUA_TO_C_BIND(get_horizontal_alignment) },
      { "set_horizontal_alignment", LUA_TO_C_BIND(set_horizontal_alignment) },
      { "get_vertical_alignment", LUA_TO_C_BIND(get_vertical_alignment) },
      { "set_vertical_alignment", LUA_TO_C_BIND(set_vertical_alignment) },
      { "get_font", LUA_TO_C_BIND(get_font) },
      { "set_font", LUA_TO_C_BIND(set_font) },
      { "get_rendering_mode", LUA_TO_C_BIND(get_rendering_mode) },
      { "set_rendering_mode", LUA_TO_C_BIND(set_rendering_mode) },
      { "get_color", LUA_TO_C_BIND(get_color) },
      { "set_color", LUA_TO_C_BIND(set_color) },
      { "get_font_size", LUA_TO_C_BIND(get_font_size) },
      { "set_font_size", LUA_TO_C_BIND(set_font_size) },
      { "get_text", LUA_TO_C_BIND(get_text) },
      { "set_text", LUA_TO_C_BIND(set_text) },
      { "set_text_key", LUA_TO_C_BIND(set_text_key) },
      { "get_size", LUA_TO_C_BIND(get_size) },
      { "draw", LUA_TO_C_BIND(drawable_draw) },
      { "draw_region", LUA_TO_C_BIND(drawable_draw_region) },
      { "get_blend_mode", LUA_TO_C_BIND(&Drawable::get_blend_mode) },
      { "set_blend_mode", LUA_TO_C_BIND(&Drawable::set_blend_mode) },
      { "fade_in", LUA_TO_C_BIND(drawable_fade_in) },
      { "fade_out", LUA_TO_C_BIND(drawable_fade_out) },
      { "get_xy", LUA_TO_C_BIND(drawable_get_xy) },
      { "set_xy", LUA_TO_C_BIND(drawable_set_xy) },
      { "get_movement", LUA_TO_C_BIND(&Drawable::get_movement) },
      { "stop_movement", LUA_TO_C_BIND(&Drawable::stop_movement) }
  };

  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    methods.insert(methods.end(), {
      { "set_shader", LUA_TO_C_BIND(&Drawable::set_shader) },
      { "get_shader", LUA_TO_C_BIND(&Drawable::get_shader) },
      { "set_color_modulation", LUA_TO_C_BIND(drawable_set_color_modulation) },
      { "get_color_modulation", LUA_TO_C_BIND(drawable_get_color_modulation) },
      { "get_opacity", LUA_TO_C_BIND(drawable_get_opacity) },
      { "set_opacity", LUA_TO_C_BIND(drawable_set_opacity) },
      { "set_rotation", LUA_TO_C_BIND(&Drawable::set_rotation) },
      { "get_rotation", LUA_TO_C_BIND(&Drawable::get_rotation) },
      { "set_scale", LUA_TO_C_BIND(drawable_set_scale) },
      { "get_scale", LUA_TO_C_BIND(drawable_get_scale) },
      { "set_transformation_origin", LUA_TO_C_BIND(drawable_set_transformation_origin) },
      { "get_transformation_origin", LUA_TO_C_BIND(drawable_get_transformation_origin) },
    });

    functions.insert(functions.end(), {
       { "get_predicted_size", LUA_TO_C_BIND(get_predicted_size) }
    });
  }

  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    methods.insert(methods.end(), {
      { "get_letter_spacing", LUA_TO_C_BIND(get_letter_spacing) },
      { "set_letter_spacing", LUA_TO_C_BIND(set_letter_spacing) },
    });
  }

  const std::vector<luaL_Reg> metamethods = {
      { "__gc", LUA_TO_C_BIND(drawable_meta_gc) },
      { "__newindex", userdata_meta_newindex_as_table },
      { "__index", userdata_meta_index_as_table }
  };

  register_type(text_surface_module_name, functions, methods, metamethods);
}

/**
 * \brief Returns whether a value is a userdata of type text surface.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return true if the value at this index is a text surface.
 */
bool LuaContext::is_text_surface(lua_State* l, int index) {
  return is_userdata(l, index, text_surface_module_name);
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * text surface and returns it.
 * \param l a Lua context
 * \param index an index in the stack
 * \return the text surface
 */
std::shared_ptr<TextSurface> LuaContext::check_text_surface(lua_State* l, int index) {
  return std::static_pointer_cast<TextSurface>(check_userdata(
      l, index, text_surface_module_name
  ));
}

/**
 * \brief Pushes a text surface userdata onto the stack.
 * \param l a Lua context
 * \param text_surface a text surface
 */
void LuaContext::push_text_surface(lua_State* l, TextSurface& text_surface) {
  push_userdata(l, text_surface);
}

}
