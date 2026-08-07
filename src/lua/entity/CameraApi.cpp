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

/**
 * \brief Implementation of camera:get_position_on_screen().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_get_position_on_screen(lua_State* l) {

  return state_boundary_handle(l, [&] {
    const Camera& camera = *check_camera(l, 1);

    const Point& position_on_screen = camera.get_position_on_screen();

    lua_pushinteger(l, position_on_screen.x);
    lua_pushinteger(l, position_on_screen.y);

    return 2;
  });
}

/**
 * \brief Implementation of camera:set_position_on_screen().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_set_position_on_screen(lua_State* l) {

  return state_boundary_handle(l, [&] {
    Camera& camera = *check_camera(l, 1);
    int x = LuaTools::check_int(l, 2);
    int y = LuaTools::check_int(l, 3);

    camera.set_position_on_screen({ x, y });

    return 0;
  });
}

/**
 * \brief Implementation of camera:get_viewport().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_get_viewport(lua_State * l) {
  return state_boundary_handle(l, [&] {
    const Camera& camera = *check_camera(l, 1);

    const auto& viewport = camera.get_viewport();

    lua_pushnumber(l, viewport.left);
    lua_pushnumber(l, viewport.top);
    lua_pushnumber(l, viewport.width);
    lua_pushnumber(l, viewport.height);

    return 4;
  });
}

/**
 * \brief Implementation of camera:set_viewport().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_set_viewport(lua_State* l) {
  return state_boundary_handle(l, [&] {
    Camera& camera = *check_camera(l, 1);
    double x = LuaTools::check_number(l, 2);
    double y = LuaTools::check_number(l, 3);
    double w = LuaTools::check_number(l, 4);
    double h = LuaTools::check_number(l, 5);

    camera.set_viewport(FRectangle(x, y, w, h));

    return 0;
  });
}

/**
 * \brief Implementation of camera:set_zoom().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_set_zoom(lua_State* l) {
  return state_boundary_handle(l, [&] {
    Camera& camera = *check_camera(l, 1);
    double zx = LuaTools::check_number(l, 2);
    double zy = LuaTools::check_number(l, 3);

    camera.set_zoom(Scale(zx, zy));

    return 0;
  });
}

/**
 * \brief Implementation of camera:get_zoom().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_get_zoom(lua_State* l) {
  return state_boundary_handle(l, [&] {
    Camera& camera = *check_camera(l, 1);
    Scale s = camera.get_zoom();

    lua_pushnumber(l, static_cast<double>(s.x));
    lua_pushnumber(l, static_cast<double>(s.y));

    return 2;
  });
}

/**
 * \brief Implementation of camera:set_rotation().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_set_rotation(lua_State *l) {
  return state_boundary_handle(l, [&] {
    Camera& camera = *check_camera(l, 1);
    double r = LuaTools::check_number(l, 2);

    camera.set_rotation(static_cast<float>(r));

    return 0;
  });
}

/**
 * \brief Implementation of camera:get_rotation().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_get_rotation(lua_State* l) {
  return state_boundary_handle(l, [&] {
    Camera& camera = *check_camera(l, 1);
    double rot = static_cast<double>(camera.get_rotation());

    lua_pushnumber(l, rot);
    return 1;
  });
}

/**
 * \brief Implementation of camera:start_tracking().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_start_tracking(lua_State* l) {

  return state_boundary_handle(l, [&] {
    Camera& camera = *check_camera(l, 1);
    EntityPtr entity = check_entity(l, 2);

    camera.start_tracking(entity);

    return 0;
  });
}

/**
 * \brief Implementation of camera:start_manual().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_start_manual(lua_State* l) {

  return state_boundary_handle(l, [&] {
    Camera& camera = *check_camera(l, 1);

    camera.start_manual();

    return 0;
  });
}

/**
 * \brief Implementation of camera:get_position_to_track().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_get_position_to_track(lua_State* l) {

  return state_boundary_handle(l, [&] {
    const Camera& camera = *check_camera(l, 1);

    Point xy;
    if (lua_isnumber(l, 2)) {
      xy.x = LuaTools::check_int(l, 2);
      xy.y = LuaTools::check_int(l, 3);
    }
    else if (is_entity(l, 2)) {
      const Entity& entity = *check_entity(l, 2);
      xy = entity.get_center_point();
    }
    else {
      LuaTools::type_error(l, 2, "number or entity");
    }
    const Point& position_to_track = camera.get_position_to_track(xy);

    lua_pushinteger(l, position_to_track.x);
    lua_pushinteger(l, position_to_track.y);

    return 2;
  });
}

/**
 * \brief Implementation of camera:get_tracked_entity().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_get_tracked_entity(lua_State* l) {

  return state_boundary_handle(l, [&] {
    const Camera& camera = *check_camera(l, 1);

    EntityPtr entity = camera.get_tracked_entity();
    if (entity == nullptr) {
      lua_pushnil(l);
    }
    else {
      push_entity(l, *entity);
    }
    return 1;
  });
}

/**
 * \brief Implementation of camera:get_surface().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_get_surface(lua_State* l) {

  return state_boundary_handle(l, [&] {
    const Camera& camera = *check_camera(l, 1);

    SurfacePtr surface = camera.get_surface();
    if (surface == nullptr) {
      lua_pushnil(l);
    }
    else {
      push_surface(l, *surface);
    }
    return 1;
  });
}

/**
 * \brief Implementation of camera:teleport().
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::camera_api_teleport(lua_State *l) {
  return state_boundary_handle(l, [&] {
    CameraPtr camera_ptr = check_camera(l, 1);
    Camera& camera = *camera_ptr;
    Game& game = camera.get_game();

    std::string map_id = LuaTools::check_string(l, 2);
    std::string destination_id = LuaTools::check_string(l, 3);
    Transition::Style transition_style = LuaTools::opt_enum<Transition::Style>(
        l, 4, game.get_default_transition_style());

    game.teleport_camera(camera_ptr, map_id, destination_id, transition_style, nullptr);

    return 0;
  });
}

/**
 * \brief Registers the camera entity type to Lua.
 */
void LuaContext::register_camera_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> camera_methods = {
      { "get_position_on_screen", camera_api_get_position_on_screen },
      { "set_position_on_screen", camera_api_set_position_on_screen },
      { "get_state", entity_api_get_state },
      { "start_tracking", camera_api_start_tracking },
      { "start_manual", camera_api_start_manual },
      { "get_position_to_track", camera_api_get_position_to_track },
      { "get_tracked_entity", camera_api_get_tracked_entity },
      { "set_viewport", camera_api_set_viewport },
      { "get_viewport", camera_api_get_viewport },
      { "set_zoom", camera_api_set_zoom},
      { "get_zoom", camera_api_get_zoom},
      { "set_rotation", camera_api_set_rotation},
      { "get_rotation", camera_api_get_rotation},
      { "teleport", camera_api_teleport }
  };
  if (CurrentQuest::is_format_at_most({ 1, 5 })) {
    camera_methods.insert(camera_methods.end(), {
        // Available to all entities since 1.6.
        { "set_size", entity_api_set_size },
    });
  }

  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    camera_methods.insert(camera_methods.end(), {
        { "get_surface", camera_api_get_surface },
    });
  }

  camera_methods.insert(camera_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::CAMERA),
      {},
      camera_methods,
      metamethods
  );
}

}  // namespace Solarus
