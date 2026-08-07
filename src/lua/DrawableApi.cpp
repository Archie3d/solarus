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
#include "solarus/graphics/Drawable.h"
#include "solarus/graphics/Surface.h"
#include "solarus/graphics/TransitionFade.h"
#include "solarus/lua/ExportableToLuaPtr.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include <lua.hpp>

/* This file contains common code for all drawable types known by Lua,
 * i.e. surfaces, text surfaces and sprites.
 */

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of a type.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return true if the value at this index is a drawable.
 */
bool LuaContext::is_drawable(lua_State* l, int index) {
  return is_surface(l, index)
      || is_text_surface(l, index)
      || is_sprite(l, index);
}

/**
 * \brief Check that the userdata at the specified index is a drawable
 * object (surface, text surface of sprite) and returns it.
 * \param l a Lua context
 * \param index an index in the stack
 * \return The drawable.
 */
DrawablePtr LuaContext::check_drawable(lua_State* l, int index) {

  if (is_drawable(l, index)) {
    const ExportableToLuaPtr& userdata = *(static_cast<ExportableToLuaPtr*>(
      lua_touserdata(l, index)
    ));
    return std::static_pointer_cast<Drawable>(userdata);
  }
  else {
    LuaTools::type_error(l, index, "drawable");
  }
}

/**
 * \brief Returns whether a drawable object was created by this script.
 * \param drawable A drawable object.
 * \return true if the drawable object was created by this script.
 */
bool LuaContext::has_drawable(const DrawablePtr& drawable) {

  return drawables.find(drawable) != drawables.end();
}

/**
 * \brief Registers a drawable object created by Lua.
 * \param drawable a drawable object
 */
void LuaContext::add_drawable(const DrawablePtr& drawable) {

  SOLARUS_REQUIRE(!has_drawable(drawable),
      "This drawable object is already registered");

  drawables.insert(drawable);
}

/**
 * \brief Unregisters a drawable object created by Lua.
 * \param drawable a drawable object
 */
void LuaContext::remove_drawable(const DrawablePtr& drawable) {

  SOLARUS_REQUIRE(has_drawable(drawable),
      "This drawable object was not created by Lua");

  drawables_to_remove.insert(drawable);
}

/**
 * \brief Cleanups all drawable objects registered.
 */
void LuaContext::destroy_drawables() {

  drawables.clear();
  drawables_to_remove.clear();
}

/**
 * \brief Updates all drawable objects created by this script.
 */
void LuaContext::update_drawables() {

  // Update all drawables.
  for (const DrawablePtr& drawable: drawables) {
    if (has_drawable(drawable)) {
      drawable->update();
    }
  }

  // Remove the ones that should be removed.
  for (const DrawablePtr& drawable: drawables_to_remove) {
    drawables.erase(drawable);
  }
  drawables_to_remove.clear();
}

/*
 * Simple pass-through methods (get_blend_mode, set_blend_mode, get_shader,
 * set_shader, get_rotation, set_rotation, get_movement, stop_movement) are
 * not defined here: they are bound directly to Drawable's own methods where
 * they are registered, e.g. LUA_TO_C_BIND(&Drawable::get_blend_mode). Only
 * the methods that need repackaging (optional arguments, Point/Scale/Color
 * types LuaBind doesn't know natively, etc.) have a wrapper below.
 */

/**
 * \brief Implementation of drawable:draw().
 * \param drawable The drawable object to draw.
 * \param dst_surface The destination surface.
 * \param x X coordinate to draw at, or nullopt for 0.
 * \param y Y coordinate to draw at, or nullopt for 0.
 */
void LuaContext::drawable_draw(
    Drawable& drawable,
    Surface& dst_surface,
    std::optional<int> x,
    std::optional<int> y
) {
  drawable.draw(
      dst_surface.shared_from_this_cast<Surface>(),
      x.value_or(0),
      y.value_or(0)
  );
}

/**
 * \brief Implementation of drawable:draw_region().
 * \param drawable The drawable object to draw.
 * \param region_x X coordinate of the region to draw.
 * \param region_y Y coordinate of the region to draw.
 * \param region_width Width of the region to draw.
 * \param region_height Height of the region to draw.
 * \param dst_surface The destination surface.
 * \param x X coordinate to draw at, or nullopt for 0.
 * \param y Y coordinate to draw at, or nullopt for 0.
 */
void LuaContext::drawable_draw_region(
    Drawable& drawable,
    int region_x,
    int region_y,
    int region_width,
    int region_height,
    Surface& dst_surface,
    std::optional<int> x,
    std::optional<int> y
) {
  Rectangle region(region_x, region_y, region_width, region_height);
  region = region.get_intersection(drawable.get_region());
  Point dst_position(x.value_or(0), y.value_or(0));
  drawable.draw_region(
      region,
      dst_surface.shared_from_this_cast<Surface>(),
      dst_position
  );
}

/**
 * \brief Implementation of drawable:get_color_modulation().
 *
 * Colors are represented as a { r, g, b, a } table, a format LuaBind cannot
 * check or push automatically, so this stays hand-written.
 *
 * \param l The Lua state.
 * \param drawable The drawable to query.
 * \return Number of values to return to Lua.
 */
LuaBind::OnStack LuaContext::drawable_get_color_modulation(lua_State* l, Drawable& drawable) {

  const Color& color = drawable.get_color_modulation();
  push_color(l, color);
  return { 1 };
}

/**
 * \brief Implementation of drawable:set_color_modulation().
 * \param l The Lua state.
 * \param drawable The drawable to update.
 */
void LuaContext::drawable_set_color_modulation(lua_State* l, Drawable& drawable) {

  const Color& color = LuaTools::check_color(l, 2);
  drawable.set_color_modulation(color);
}

/**
 * \brief Implementation of drawable:get_opacity().
 * \param drawable The drawable to query.
 * \return The opacity.
 */
int LuaContext::drawable_get_opacity(Drawable& drawable) {
  return drawable.get_opacity();
}

/**
 * \brief Implementation of drawable:set_opacity().
 * \param drawable The drawable to update.
 * \param opacity The opacity to set.
 */
void LuaContext::drawable_set_opacity(Drawable& drawable, int opacity) {
  drawable.set_opacity(static_cast<uint8_t>(opacity));
}

/**
 * \brief Implementation of drawable:fade_in().
 *
 * The optional second argument may be the delay or the callback, so the
 * argument count and types need to be inspected manually.
 *
 * \param l The Lua state.
 * \param drawable The drawable to fade in.
 */
void LuaContext::drawable_fade_in(lua_State* l, Drawable& drawable) {

  uint32_t delay = 20;
  ScopedLuaRef callback_ref;

  if (lua_gettop(l) >= 2) {
    // the second argument can be the delay or the callback
    int index = 2;
    if (lua_isnumber(l, index)) {
      delay = lua_tonumber(l, index);
      index++;
    }
    // the next argument (if any) is the callback
    callback_ref = LuaTools::opt_function(l, index);
  }

  TransitionFade* transition(new TransitionFade(
      Transition::Direction::OPENING
  ));
  transition->clear_color();
  transition->set_delay(delay);
  drawable.start_transition(
      std::unique_ptr<Transition>(transition),
      callback_ref
  );
}

/**
 * \brief Implementation of drawable:fade_out().
 * \param l The Lua state.
 * \param drawable The drawable to fade out.
 */
void LuaContext::drawable_fade_out(lua_State* l, Drawable& drawable) {

  uint32_t delay = 20;
  ScopedLuaRef callback_ref;

  if (lua_gettop(l) >= 2) {
    // the second argument can be the delay or the callback
    int index = 2;
    if (lua_isnumber(l, index)) {
      delay = lua_tonumber(l, index);
      index++;
    }
    // the next argument (if any) is the callback
    callback_ref = LuaTools::opt_function(l, index);
  }

  TransitionFade* transition(new TransitionFade(
      Transition::Direction::CLOSING
  ));
  transition->clear_color();
  transition->set_delay(delay);
  drawable.start_transition(
      std::unique_ptr<Transition>(transition),
      callback_ref
  );
}

/**
 * \brief Implementation of drawable:get_xy().
 * \param drawable The drawable to query.
 * \return The x and y coordinates of the drawable.
 */
std::tuple<int, int> LuaContext::drawable_get_xy(Drawable& drawable) {
  const Point& xy = drawable.get_xy();
  return { xy.x, xy.y };
}

/**
 * \brief Implementation of drawable:set_xy().
 * \param drawable The drawable to update.
 * \param x X coordinate to set.
 * \param y Y coordinate to set.
 */
void LuaContext::drawable_set_xy(Drawable& drawable, int x, int y) {
  drawable.set_xy(Point(x, y));
}

/**
 * \brief Implementation of drawable:set_scale().
 * \param drawable The drawable to update.
 * \param x Horizontal scale factor.
 * \param y Vertical scale factor.
 */
void LuaContext::drawable_set_scale(Drawable& drawable, double x, double y) {
  drawable.set_scale(Scale(x, y));
}

/**
 * \brief Implementation of drawable:get_scale().
 * \param drawable The drawable to query.
 * \return The horizontal and vertical scale factors.
 */
std::tuple<double, double> LuaContext::drawable_get_scale(Drawable& drawable) {
  const Scale& s = drawable.get_scale();
  return { s.x, s.y };
}

/**
 * \brief Implementation of drawable:set_transformation_origin().
 * \param drawable The drawable to update.
 * \param x X coordinate of the transformation origin.
 * \param y Y coordinate of the transformation origin.
 */
void LuaContext::drawable_set_transformation_origin(Drawable& drawable, double x, double y) {
  drawable.set_transformation_origin(Point(x, y));
}

/**
 * \brief Implementation of drawable:get_transformation_origin().
 * \param drawable The drawable to query.
 * \return The x and y coordinates of the transformation origin.
 */
std::tuple<double, double> LuaContext::drawable_get_transformation_origin(Drawable& drawable) {
  const Point& o = drawable.get_transformation_origin();
  return { static_cast<double>(o.x), static_cast<double>(o.y) };
}

/**
 * \brief Finalizer of types sprite, surface and text surface.
 * \param l The Lua state.
 * \param drawable The drawable being destroyed.
 */
void LuaContext::drawable_meta_gc(lua_State* l, Drawable& drawable) {

  LuaContext& lua_context = get();
  DrawablePtr drawable_ptr = drawable.shared_from_this_cast<Drawable>();

  if (lua_context.has_drawable(drawable_ptr)) {
    // This drawable was created from Lua.
    lua_context.remove_drawable(drawable_ptr);
  }
  userdata_meta_gc(l);
}

}

