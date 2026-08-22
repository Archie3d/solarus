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
#include "solarus/entities/DynamicTile.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/GroundInfo.h"
#include "solarus/entities/Tileset.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type dynamic tile.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a dynamic tile.
 */
bool LuaContext::is_dynamic_tile(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::DYNAMIC_TILE));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * dynamic tile and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The dynamic tile.
 */
std::shared_ptr<DynamicTile> LuaContext::check_dynamic_tile(lua_State* l, int index) {
  return std::static_pointer_cast<DynamicTile>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::DYNAMIC_TILE)
  ));
}

/**
 * \brief Pushes a dynamic tile userdata onto the stack.
 * \param l A Lua context.
 * \param dynamic_tile A dynamic tile.
 */
void LuaContext::push_dynamic_tile(lua_State* l, DynamicTile& dynamic_tile) {
  push_userdata(l, dynamic_tile);
}

/**
 * \brief Implementation of dynamic_tile:get_pattern_id().
 * \param dynamic_tile The dynamic tile to query.
 * \return Id of the tile pattern.
 */
static const std::string& get_pattern_id(DynamicTile& dynamic_tile) {
  return dynamic_tile.get_tile_pattern_id();
}

/**
 * \brief Implementation of dynamic_tile:get_modified_ground().
 * \param dynamic_tile The dynamic tile to query.
 * \return The ground defined by this dynamic tile.
 */
static Ground get_modified_ground(DynamicTile& dynamic_tile) {
  return dynamic_tile.get_modified_ground();
}

/**
 * \brief Implementation of dynamic_tile:get_tileset().
 * \param dynamic_tile The dynamic tile to query.
 * \return Id of the tileset of the pattern, or nullopt if it is the
 * tileset of the map.
 */
static std::optional<std::string> get_tileset(DynamicTile& dynamic_tile) {
  const Tileset* tileset = dynamic_tile.get_tileset();
  if (tileset == nullptr) {
    return std::nullopt;
  }
  return tileset->get_id();
}

/**
 * \brief Implementation of dynamic_tile:set_tileset().
 * \param dynamic_tile The dynamic tile to update.
 * \param tileset_id Id of the tileset to use, or nullopt to use the one
 * of the map.
 */
static void set_tileset(DynamicTile& dynamic_tile, std::optional<std::string> tileset_id) {
  if (tileset_id.has_value()) {
    dynamic_tile.set_tileset(tileset_id.value());
  }
  else {
    dynamic_tile.set_tileset(nullptr);
  }
}

/**
 * \brief Implementation of dynamic_tile:get_flip_x().
 * \param dynamic_tile The dynamic tile to query.
 * \return \c true if the pattern is drawn flipped horizontally.
 */
static bool get_flip_x(DynamicTile& dynamic_tile) {
  return dynamic_tile.is_flipped_x();
}

/**
 * \brief Implementation of dynamic_tile:set_flip_x().
 * \param dynamic_tile The dynamic tile to update.
 * \param flip_x_arg Whether to flip the pattern horizontally, or nullopt
 * which becomes true.
 */
static void set_flip_x(DynamicTile& dynamic_tile, std::optional<bool> flip_x_arg) {
  dynamic_tile.set_flipped_x(flip_x_arg.value_or(true));
}

/**
 * \brief Implementation of dynamic_tile:get_flip_y().
 * \param dynamic_tile The dynamic tile to query.
 * \return \c true if the pattern is drawn flipped vertically.
 */
static bool get_flip_y(DynamicTile& dynamic_tile) {
  return dynamic_tile.is_flipped_y();
}

/**
 * \brief Implementation of dynamic_tile:set_flip_y().
 * \param dynamic_tile The dynamic tile to update.
 * \param flip_y_arg Whether to flip the pattern vertically, or nullopt
 * which becomes true.
 */
static void set_flip_y(DynamicTile& dynamic_tile, std::optional<bool> flip_y_arg) {
  dynamic_tile.set_flipped_y(flip_y_arg.value_or(true));
}

/**
 * \brief Implementation of dynamic_tile:get_rotation().
 * \param dynamic_tile The dynamic tile to query.
 * \return The rotation of the pattern in degrees, clockwise: one of
 * 0, 90, 180, 270.
 */
static int get_rotation(DynamicTile& dynamic_tile) {
  return dynamic_tile.get_rotation();
}

/**
 * \brief Implementation of dynamic_tile:set_rotation().
 * \param l The Lua context that is calling this function.
 * \param dynamic_tile The dynamic tile to update.
 * \param rotation The rotation to apply, in degrees clockwise: any
 * multiple of 90 in [-360, 360].
 */
static void set_rotation(lua_State* l, DynamicTile& dynamic_tile, int rotation) {
  if (rotation < -360 || rotation > 360 || rotation % 90 != 0) {
    LuaTools::error(l, "Invalid rotation: should be a multiple of 90 between -360 and 360");
  }
  dynamic_tile.set_rotation(rotation);
}

/**
 * \brief Registers the dynamic tile entity type to Lua.
 */
void LuaContext::register_dynamic_tile_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> dynamic_tile_methods = {
    { "get_pattern_id", LUA_TO_C_BIND(get_pattern_id) },
    { "get_modified_ground", LUA_TO_C_BIND(get_modified_ground) },
    { "get_tileset", LUA_TO_C_BIND(get_tileset) },
    { "set_tileset", LUA_TO_C_BIND(set_tileset) },
    { "get_flip_y", LUA_TO_C_BIND(get_flip_y) },
    { "set_flip_y", LUA_TO_C_BIND(set_flip_y) },
  };

  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    dynamic_tile_methods.insert(dynamic_tile_methods.end(), {
      { "get_flip_x", LUA_TO_C_BIND(get_flip_x) },
      { "set_flip_x", LUA_TO_C_BIND(set_flip_x) },
      { "get_flip_y", LUA_TO_C_BIND(get_flip_y) },
      { "set_flip_y", LUA_TO_C_BIND(set_flip_y) },
      { "get_rotation", LUA_TO_C_BIND(get_rotation) },
      { "set_rotation", LUA_TO_C_BIND(set_rotation) },
    });
  }

  dynamic_tile_methods.insert(dynamic_tile_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::DYNAMIC_TILE),
    {},
    dynamic_tile_methods,
    metamethods
  );
}

}  // namespace Solarus
