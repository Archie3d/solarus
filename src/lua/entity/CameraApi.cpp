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
#include "solarus/core/Game.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type camera.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a camera.
 */
bool LuaContext::is_camera(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::CAMERA));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * camera and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The camera.
 */
std::shared_ptr<Camera> LuaContext::check_camera(lua_State* l, int index) {
  return std::static_pointer_cast<Camera>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::CAMERA)
  ));
}

/**
 * \brief Pushes a camera userdata onto the stack.
 * \param l A Lua context.
 * \param camera A camera.
 */
void LuaContext::push_camera(lua_State* l, Camera& camera) {
  push_userdata(l, camera);
}

// Methods:

namespace methods {

/**
 * \brief Implementation of camera:get_position_on_screen().
 * \param camera The camera to query.
 * \return The x and y coordinates of the camera on screen.
 */
static std::tuple<int, int> get_position_on_screen(Camera& camera) {
  const Point& position_on_screen = camera.get_position_on_screen();
  return { position_on_screen.x, position_on_screen.y };
}

/**
 * \brief Implementation of camera:set_position_on_screen().
 * \param camera The camera to update.
 * \param x X coordinate of the camera on screen.
 * \param y Y coordinate of the camera on screen.
 */
static void set_position_on_screen(Camera& camera, int x, int y) {
  camera.set_position_on_screen({ x, y });
}

/**
 * \brief Implementation of camera:get_viewport().
 * \param camera The camera to query.
 * \return The left, top, width and height of the viewport.
 */
static std::tuple<double, double, double, double> get_viewport(Camera& camera) {
  const FRectangle& viewport = camera.get_viewport();
  return { viewport.left, viewport.top, viewport.width, viewport.height };
}

/**
 * \brief Implementation of camera:set_viewport().
 * \param camera The camera to update.
 * \param x X coordinate of the viewport.
 * \param y Y coordinate of the viewport.
 * \param w Width of the viewport.
 * \param h Height of the viewport.
 */
static void set_viewport(Camera& camera, double x, double y, double w, double h) {
  camera.set_viewport(FRectangle(x, y, w, h));
}

/**
 * \brief Implementation of camera:set_zoom().
 * \param camera The camera to update.
 * \param zx Horizontal zoom factor.
 * \param zy Vertical zoom factor.
 */
static void set_zoom(Camera& camera, double zx, double zy) {
  camera.set_zoom(Scale(zx, zy));
}

/**
 * \brief Implementation of camera:get_zoom().
 * \param camera The camera to query.
 * \return The horizontal and vertical zoom factors.
 */
static std::tuple<double, double> get_zoom(Camera& camera) {
  const Scale& zoom = camera.get_zoom();
  return { static_cast<double>(zoom.x), static_cast<double>(zoom.y) };
}

/**
 * \brief Implementation of camera:set_rotation().
 * \param camera The camera to update.
 * \param rotation The new rotation.
 */
static void set_rotation(Camera& camera, double rotation) {
  camera.set_rotation(static_cast<float>(rotation));
}

/**
 * \brief Implementation of camera:get_rotation().
 * \param camera The camera to query.
 * \return The current rotation.
 */
static double get_rotation(Camera& camera) {
  return static_cast<double>(camera.get_rotation());
}

/**
 * \brief Implementation of camera:start_tracking().
 * \param camera The camera to update.
 * \param entity The entity to track.
 */
static void start_tracking(Camera& camera, Entity& entity) {
  camera.start_tracking(entity.shared_from_this_cast<Entity>());
}

/**
 * \brief Implementation of camera:start_manual().
 * \param camera The camera to update.
 */
static void start_manual(Camera& camera) {
  camera.start_manual();
}

/**
 * \brief Implementation of camera:get_position_to_track().
 * \param l The Lua state.
 * \param camera The camera to query.
 * \return Number of values to return to Lua.
 */
static LuaBind::OnStack get_position_to_track(lua_State* l, Camera& camera) {

  Point xy;
  if (lua_isnumber(l, 2)) {
    xy.x = LuaTools::check_int(l, 2);
    xy.y = LuaTools::check_int(l, 3);
  }
  else if (LuaContext::is_entity(l, 2)) {
    const Entity& entity = *LuaContext::check_entity(l, 2);
    xy = entity.get_center_point();
  }
  else {
    LuaTools::type_error(l, 2, "number or entity");
  }
  const Point& position_to_track = camera.get_position_to_track(xy);

  lua_pushinteger(l, position_to_track.x);
  lua_pushinteger(l, position_to_track.y);

  return { 2 };
}

/**
 * \brief Implementation of camera:get_tracked_entity().
 * \param camera The camera to query.
 * \return The tracked entity, or nullptr if the camera is manual.
 */
static EntityPtr get_tracked_entity(Camera& camera) {
  return camera.get_tracked_entity();
}

/**
 * \brief Implementation of camera:get_surface().
 * \param camera The camera to query.
 * \return The surface the camera draws its entities on.
 */
static SurfacePtr get_surface(Camera& camera) {
  return camera.get_surface();
}

/**
 * \brief Implementation of camera:teleport().
 * \param camera The camera to teleport.
 * \param map_id Id of the map to teleport the camera to.
 * \param destination_id Id of the destination to use, or an empty string
 * for the default one.
 * \param transition_style_arg Transition style to use, or nullopt to use
 * the game's default one.
 */
static void teleport(
    Camera& camera,
    const std::string& map_id,
    const std::string& destination_id,
    std::optional<Transition::Style> transition_style_arg
) {
  Game& game = camera.get_game();
  Transition::Style transition_style = transition_style_arg.value_or(game.get_default_transition_style());

  game.teleport_camera(
      camera.shared_from_this_cast<Camera>(), map_id, destination_id, transition_style, nullptr);
}

} // namespace methods

// Events:

namespace events {

/**
 * \brief Implementation of camera:on_state_changing().
 */
static bool on_state_changing(LuaContext& ctx, Camera& camera, const std::string& state_name, const std::string& next_state_name) {
  return ctx.call_lua_event("on_state_changing", camera, state_name, next_state_name);
}

/**
 * \brief Implementation of camera:on_state_changed().
 */
static bool on_state_changed(LuaContext& ctx, Camera& camera, const std::string& new_state_name) {
  return ctx.call_lua_event("on_state_changed", camera, new_state_name);
}

} // namespace events

/**
 * \brief Registers the camera entity type to Lua.
 */
void LuaContext::register_camera_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> camera_methods = {
    { "get_position_on_screen", LUA_TO_C_BIND(methods::get_position_on_screen) },
    { "set_position_on_screen", LUA_TO_C_BIND(methods::set_position_on_screen) },
    { "get_state", LUA_TO_C_BIND(entity_api_get_state) },
    { "start_tracking", LUA_TO_C_BIND(methods::start_tracking) },
    { "start_manual", LUA_TO_C_BIND(methods::start_manual) },
    { "get_position_to_track", LUA_TO_C_BIND(methods::get_position_to_track) },
    { "get_tracked_entity", LUA_TO_C_BIND(methods::get_tracked_entity) },
    { "set_viewport", LUA_TO_C_BIND(methods::set_viewport) },
    { "get_viewport", LUA_TO_C_BIND(methods::get_viewport) },
    { "set_zoom", LUA_TO_C_BIND(methods::set_zoom) },
    { "get_zoom", LUA_TO_C_BIND(methods::get_zoom) },
    { "set_rotation", LUA_TO_C_BIND(methods::set_rotation) },
    { "get_rotation", LUA_TO_C_BIND(methods::get_rotation) },
    { "teleport", LUA_TO_C_BIND(methods::teleport) }
  };
  if (CurrentQuest::is_format_at_most({ 1, 5 })) {
    camera_methods.insert(camera_methods.end(), {
      // Available to all entities since 1.6.
      { "set_size", LUA_TO_C_BIND(entity_api_set_size) },
    });
  }

  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    camera_methods.insert(camera_methods.end(), {
      { "get_surface", LUA_TO_C_BIND(methods::get_surface) },
    });
  }

  camera_methods.insert(camera_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::CAMERA),
    {},
    camera_methods,
    metamethods
  );

  std::vector<EntityEventReg> camera_events = {
    { "on_state_changing", C_TO_LUA_BIND(events::on_state_changing) },
    { "on_state_changed", C_TO_LUA_BIND(events::on_state_changed) },
  };

  register_entity_events(EntityType::CAMERA, camera_events);
}

}  // namespace Solarus
