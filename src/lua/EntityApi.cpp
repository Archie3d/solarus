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
#include "solarus/audio/Sound.h"
#include "solarus/core/AbilityInfo.h"
#include "solarus/core/CurrentQuest.h"
#include "solarus/core/Debug.h"
#include "solarus/core/Geometry.h"
#include "solarus/core/Equipment.h"
#include "solarus/core/EquipmentItem.h"
#include "solarus/core/Game.h"
#include "solarus/core/Map.h"
#include "solarus/core/QuestDatabase.h"
#include "solarus/core/Savegame.h"
#include "solarus/core/Timer.h"
#include "solarus/entities/Block.h"
#include "solarus/entities/CarriedObject.h"
#include "solarus/entities/Chest.h"
#include "solarus/entities/CustomEntity.h"
#include "solarus/entities/Destination.h"
#include "solarus/entities/Destructible.h"
#include "solarus/entities/DynamicTile.h"
#include "solarus/entities/Door.h"
#include "solarus/entities/Enemy.h"
#include "solarus/entities/Entities.h"
#include "solarus/entities/EntityData.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/GroundInfo.h"
#include "solarus/entities/Hero.h"
#include "solarus/entities/Jumper.h"
#include "solarus/entities/Npc.h"
#include "solarus/entities/Sensor.h"
#include "solarus/entities/Separator.h"
#include "solarus/entities/Stairs.h"
#include "solarus/entities/Stream.h"
#include "solarus/entities/StreamAction.h"
#include "solarus/entities/Switch.h"
#include "solarus/entities/Teletransporter.h"
#include "solarus/entities/Tileset.h"
#include "solarus/graphics/Sprite.h"
#include "solarus/hero/CustomState.h"
#include "solarus/hero/HeroSprites.h"
#include "solarus/lua/ExportableToLuaPtr.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include "solarus/movements/Movement.h"
#include <algorithm>
#include <sstream>

namespace Solarus {

namespace {

/**
 * \brief Returns the Lua metatable names of each entity type.
 * \return The Lua metatable name of each entity type.
 */
const std::map<EntityType, std::string>& get_entity_internal_type_names() {

  static std::map<EntityType, std::string> result;
  if (result.empty()) {
    for (const auto& kvp : EnumInfoTraits<EntityType>::names) {
      std::string internal_type_name = std::string("sol.") + kvp.second;
      result.emplace(kvp.first, internal_type_name);
    }
  }

  return result;
}
/**
 * \brief Returns a set of the Lua metatable names of all entity types.
 * \return The Lua metatable name of all entity types.
 */
const std::set<std::string>& get_entity_internal_type_names_set() {

  static std::set<std::string> result;
  if (result.empty()) {
    for (const auto& kvp : EnumInfoTraits<EntityType>::names) {
      result.insert(LuaContext::get_entity_internal_type_name(kvp.first));
    }
  }

  return result;
}

}

/**
 * \brief Returns whether a value is a userdata of type entity.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return true if the value at this index is a entity.
 */
bool LuaContext::is_entity(lua_State* l, int index) {

  // We could return is_hero() || is_tile() || is_dynamic_tile() || ...
  // but this would be tedious, costly and error prone.

  void* udata = lua_touserdata(l, index);
  if (udata == nullptr) {
    // This is not a userdata.
    return false;
  }

  if (!lua_getmetatable(l, index)) {
    // The userdata has no metatable.
    return false;
  }

  // Get the name of the Solarus type from this userdata.
  lua_pushstring(l, "__solarus_type");
  lua_rawget(l, -2);
  if (!lua_isstring(l, -1)) {
    // This is probably a userdata from some library other than Solarus.
    lua_pop(l, 2);
    return false;
  }

  // Check if the type name is one of the entity type names.
  const std::string& type_name = lua_tostring(l, -1);
  lua_pop(l, 2);

  return get_entity_internal_type_names_set().find(type_name) != get_entity_internal_type_names_set().end();
}

/**
 * \brief Checks that the userdata at the specified index of the stack is an
 * entity and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The entity.
 */
EntityPtr LuaContext::check_entity(lua_State* l, int index) {

  if (is_entity(l, index)) {
    const ExportableToLuaPtr& userdata = *(static_cast<ExportableToLuaPtr*>(
      lua_touserdata(l, index)
    ));
    return std::static_pointer_cast<Entity>(userdata);
  }
  else {
    LuaTools::type_error(l, index, "entity");
  }
}

/**
 * \brief Pushes an entity userdata onto the stack.
 *
 * If the entity or its map does not exist anymore, pushes nil.
 *
 * \param l A Lua context.
 * \param entity An entity.
 */
void LuaContext::push_entity(lua_State* l, Entity& entity) {

  push_userdata(l, entity);
}

/**
 * \brief Returns the Lua metatable name corresponding to a type of map entity.
 * \param entity_type A type of map entity.
 * \return The corresponding Lua metatable name, e.g. "sol.enemy".
 */
const std::string& LuaContext::get_entity_internal_type_name(
    EntityType entity_type) {

  const std::map<EntityType, std::string>& names = get_entity_internal_type_names();
  const auto& it = names.find(entity_type);
  SOLARUS_ASSERT(it != names.end(), "Missing entity internal type name");

  return it->second;
}

/**
 * \brief Closure of an iterator over a list of sprites and their names.
 *
 * This closure expects 3 upvalues in this order:
 * - An array of { name, sprite } pairs.
 * - The size of the array (for performance).
 * - The current index in the array.
 *
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::l_named_sprite_iterator_next(lua_State* l) {

  return state_boundary_handle(l, [&] {

    // Get upvalues.
    const int table_index = lua_upvalueindex(1);
    const int size = static_cast<int>(lua_tointeger(l, lua_upvalueindex(2)));
    int index = static_cast<int>(lua_tointeger(l, lua_upvalueindex(3)));

    if (index > size) {
      // Finished.
      return 0;
    }

    // Get the next value.
    lua_rawgeti(l, table_index, index);   // pair
    lua_rawgeti(l, -1, 1);                // pair name
    lua_rawgeti(l, -2, 2);                // pair name sprite

    // Increment index.
    ++index;
    lua_pushinteger(l, index);
    lua_replace(l, lua_upvalueindex(3));

    return 2;
  });
}

/**
 * \brief Pushes a list of sprites and their names as an iterator onto the stack.
 *
 * The iterator is pushed onto the stack as one value of type function.
 *
 * \param l A Lua context.
 * \param sprites A list of sprites and their names. The iterator preserves their order.
 */
void LuaContext::push_named_sprite_iterator(
    lua_State* l,
    const std::vector<Entity::NamedSprite>& sprites
) {
  // Create a Lua table with the list of name-sprite pairs, preserving their order.
  int i = 0;
  lua_newtable(l);
                                                 // sprites
  for (const Entity::NamedSprite& named_sprite: sprites) {
    if (named_sprite.removed) {
      continue;
    }
    ++i;
    lua_newtable(l);                             // sprites pair
    push_string(l, named_sprite.name);           // sprites pair name
    lua_rawseti(l, -2, 1);                       // sprites pair
    push_sprite(l, *named_sprite.sprite);        // sprites pair sprite
    lua_rawseti(l, -2, 2);                       // sprites pair

    lua_rawseti(l, -2, i);                       // sprites
  }

  lua_pushinteger(l, i);
  lua_pushinteger(l, 1);
  // 3 upvalues: sprites table, size, current index.

  lua_pushcclosure(l, l_named_sprite_iterator_next, 3);
}

/**
 * \brief Calls the draw override function of an entity.
 * \param draw_override The draw override function.
 * \param entity The entity to draw.
 * \param camera The camera where to draw the entity.
 */
void LuaContext::do_entity_draw_override_function(
    const ScopedLuaRef& draw_override,
    Entity& entity,
    Camera& camera
) {
  push_ref(current_l, draw_override);
  push_entity(current_l, entity);
  push_camera(current_l, camera);

  if (CurrentQuest::is_format_at_most({1, 6})) {
    // Pre Solarus 2.0 behavior: screen coordinates are expected.
    // In 2.0 we should draw on the camera surface in map coordinates.
    camera.reset_view();
  }
  call_function(2, 0, "entity draw override");

  if (CurrentQuest::is_format_at_most({1, 6})) {
    camera.apply_view();
  }
}

/**
 * \brief Implementation of entity:get_type().
 * \param entity The entity to query.
 * \return The Lua name of the entity type.
 */
static std::string get_type(Entity& entity) {
  return enum_to_name(entity.get_type());
}

/**
 * \brief Implementation of entity:get_map().
 * \param entity The entity to query.
 * \return The map the entity belongs to, or nullptr if it is not on a map.
 */
static Map* get_map(Entity& entity) {
  if (!entity.is_on_map()) {
    return nullptr;
  }
  return &entity.get_map();
}

/**
 * \brief Implementation of entity:get_game().
 * \param entity The entity to query.
 * \return The current game, or nullptr if the entity is not on a map.
 */
static Savegame* get_game(Entity& entity) {
  if (!entity.is_on_map()) {
    return nullptr;
  }
  return &entity.get_game().get_savegame();
}

/**
 * \brief Implementation of entity:get_name().
 * \param entity The entity to query.
 * \return The name of the entity, or nullopt if it has no name.
 */
static std::optional<std::string> get_name(Entity& entity) {
  const std::string& name = entity.get_name();
  if (name.empty()) {
    return std::nullopt;
  }
  return name;
}

/**
 * \brief Implementation of entity:set_name().
 * \param l The Lua state.
 * \param entity The entity to rename.
 */
static void set_name(lua_State* l, Entity& entity) {

  if (lua_gettop(l) == 1) {
    LuaTools::type_error(l, 2, "string or nil");
  }
  const std::string& name = LuaTools::opt_string(l, 2, "");

  if (!entity.is_on_map()) {
    entity.set_name(name);
  } else {
    // Let the map rename the entity to ensure uniqueness.
    entity.get_map().get_entities().set_entity_name(
        entity.shared_from_this_cast<Entity>(), name);
  }
}

/**
 * \brief Implementation of entity:exists().
 * \param entity The entity to query.
 * \return \c true if the entity still exists.
 */
static bool exists(Entity& entity) {
  return !entity.is_being_removed();
}

/**
 * \brief Implementation of entity:remove().
 * \param entity The entity to remove.
 */
static void remove(Entity& entity) {
  entity.remove_from_map();
}

/**
 * \brief Implementation of entity:is_enabled().
 * \param entity The entity to query.
 * \return \c true if the entity is enabled.
 */
static bool is_enabled(Entity& entity) {
  return entity.is_enabled();
}

/**
 * \brief Implementation of entity:set_enabled().
 * \param entity The entity to update.
 * \param enabled_arg \c true to enable it (default \c true).
 */
static void set_enabled(Entity& entity, std::optional<bool> enabled_arg) {
  entity.set_enabled(enabled_arg.value_or(true));
}

/**
 * \brief Implementation of entity:get_size().
 * \param entity The entity to query.
 * \return The width and height of the entity.
 */
static std::tuple<int, int> get_size(Entity& entity) {
  return { entity.get_width(), entity.get_height() };
}

/**
 * \brief Implementation of entity:set_size().
 * \param l The Lua state.
 * \param entity The entity to update.
 * \param width The new width.
 * \param height The new height.
 */
void LuaContext::entity_api_set_size(lua_State* l, Entity& entity, int width, int height) {

  if (width <= 0) {
    std::ostringstream oss;
    oss << "Invalid width: " << width << ": should be positive";
    LuaTools::arg_error(l, 2, oss.str());
  }
  if (height <= 0) {
    std::ostringstream oss;
    oss << "Invalid height: " << height << ": should be positive";
    LuaTools::arg_error(l, 3, oss.str());
  }

  entity.set_size(width, height);
  entity.notify_position_changed();
}

/**
 * \brief Implementation of entity:get_origin().
 * \param entity The entity to query.
 * \return The origin point of the entity.
 */
static std::tuple<int, int> get_origin(Entity& entity) {
  const Point& origin = entity.get_origin();
  return { origin.x, origin.y };
}

/**
 * \brief Implementation of entity:set_origin().
 * \param entity The entity to update.
 * \param x X coordinate of the origin point.
 * \param y Y coordinate of the origin point.
 */
void LuaContext::entity_api_set_origin(Entity& entity, int x, int y) {
  entity.set_origin(x, y);
  entity.notify_position_changed();
}

/**
 * \brief Implementation of entity:get_position().
 * \param entity The entity to query.
 * \return The x, y and layer of the entity.
 */
static std::tuple<int, int, int> get_position(Entity& entity) {
  return { entity.get_x(), entity.get_y(), entity.get_layer() };
}

/**
 * \brief Implementation of entity:set_position().
 * \param l The Lua state.
 * \param entity The entity to update.
 * \param x X coordinate to set.
 * \param y Y coordinate to set.
 */
static void set_position(lua_State* l, Entity& entity, int x, int y) {

  int layer = LuaTools::opt_layer(l, 4, entity.get_map(), entity.get_layer());

  entity.set_xy(x, y);
  if (entity.is_on_map()) {
    Entities& entities = entity.get_map().get_entities();
    entities.set_entity_layer(entity, layer);
  } else {
    entity.set_layer(layer);
  }
  entity.notify_position_changed();
}

/**
 * \brief Implementation of entity:get_center_position().
 * \param entity The entity to query.
 * \return The x, y and layer of the center of the entity.
 */
static std::tuple<int, int, int> get_center_position(Entity& entity) {
  const Point& center_point = entity.get_center_point();
  return { center_point.x, center_point.y, entity.get_layer() };
}

/**
 * \brief Implementation of entity:get_facing_position().
 * \param entity The entity to query.
 * \return The x, y and layer of the facing point of the entity.
 */
static std::tuple<int, int, int> get_facing_position(Entity& entity) {
  const Point& facing_point = entity.get_facing_point();
  return { facing_point.x, facing_point.y, entity.get_layer() };
}

/**
 * \brief Implementation of entity:get_facing_entity().
 * \param entity The entity to query.
 * \return The entity it is facing, or nullptr if there is none.
 */
static Entity* get_facing_entity(Entity& entity) {
  return entity.get_facing_entity();
}

/**
 * \brief Implementation of entity:get_ground_position().
 * \param entity The entity to query.
 * \return The x, y and layer of the ground point of the entity.
 */
static std::tuple<int, int, int> get_ground_position(Entity& entity) {
  const Point& ground_point = entity.get_ground_point();
  return { ground_point.x, ground_point.y, entity.get_layer() };
}

/**
 * \brief Implementation of entity:get_ground_below().
 * \param entity The entity to query.
 * \return The name of the ground below the entity.
 */
static Ground get_ground_below(Entity& entity) {
  return entity.get_ground_below();
}

/**
 * \brief Implementation of entity:get_bounding_box().
 * \param entity The entity to query.
 * \return The x, y, width and height of the bounding box of the entity.
 */
static std::tuple<int, int, int, int> get_bounding_box(Entity& entity) {
  const Rectangle& bounding_box = entity.get_bounding_box();
  return { bounding_box.get_x(), bounding_box.get_y(), bounding_box.get_width(), bounding_box.get_height() };
}

/**
 * \brief Implementation of entity:get_max_bounding_box().
 * \param entity The entity to query.
 * \return The x, y, width and height of the maximum bounding box of the entity.
 */
static std::tuple<int, int, int, int> get_max_bounding_box(Entity& entity) {
  const Rectangle& max_bounding_box = entity.get_max_bounding_box();
  return { max_bounding_box.get_x(), max_bounding_box.get_y(), max_bounding_box.get_width(), max_bounding_box.get_height() };
}

/**
 * \brief Implementation of entity:get_layer().
 * \param entity The entity to query.
 * \return The layer of the entity.
 */
static int get_layer(Entity& entity) {
  return entity.get_layer();
}

/**
 * \brief Implementation of entity:set_layer().
 * \param l The Lua state.
 * \param entity The entity to update.
 */
static void set_layer(lua_State* l, Entity& entity) {

  int layer = LuaTools::check_layer(l, 2, entity.get_map());

  if (entity.is_on_map()) {
    Entities& entities = entity.get_map().get_entities();
    entities.set_entity_layer(entity, layer);
  } else {
    entity.set_layer(layer);
  }
  entity.notify_position_changed();
}

/**
 * \brief Implementation of entity:overlaps().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return \c true if it overlaps the given entity or rectangle.
 */
static bool overlaps(lua_State* l, Entity& entity) {

  bool result = false;
  if (LuaContext::is_entity(l, 2)) {
    Entity& other_entity = *LuaContext::check_entity(l, 2);
    std::string collision_mode_name = LuaTools::opt_string(l, 3, "overlapping");
    SpritePtr entity_sprite;
    SpritePtr other_entity_sprite;

    CollisionMode collision_mode = CollisionMode::COLLISION_NONE;
    if (collision_mode_name == "overlapping") {
      collision_mode = CollisionMode::COLLISION_OVERLAPPING;
    }
    else if (collision_mode_name == "containing") {
      collision_mode = CollisionMode::COLLISION_CONTAINING;
    }
    else if (collision_mode_name == "origin") {
      collision_mode = CollisionMode::COLLISION_ORIGIN;
    }
    else if (collision_mode_name == "facing") {
      collision_mode = CollisionMode::COLLISION_FACING;
    }
    else if (collision_mode_name == "touching") {
      collision_mode = CollisionMode::COLLISION_TOUCHING;
    }
    else if (collision_mode_name == "center") {
      collision_mode = CollisionMode::COLLISION_CENTER;
    }
    else if (collision_mode_name == "sprite") {
      collision_mode = CollisionMode::COLLISION_SPRITE;
      if (!lua_isnoneornil(l, 4)) {
        entity_sprite = LuaContext::check_sprite(l, 4);
      }
      if (!lua_isnoneornil(l, 5)) {
        other_entity_sprite = LuaContext::check_sprite(l, 5);
      }
    }
    else {
      LuaTools::arg_error(l, 3,
          std::string("Invalid name '") + collision_mode_name + "'"
      );
    }

    result = entity.test_collision(other_entity, collision_mode, entity_sprite, other_entity_sprite);
  }
  else if (lua_isnumber(l, 2)) {
    int x = LuaTools::check_int(l, 2);
    int y = LuaTools::check_int(l, 3);
    int width = LuaTools::opt_int(l, 4, 1);
    int height = LuaTools::opt_int(l, 5, 1);
    result = entity.overlaps(Rectangle(x, y, width, height));
  }
  else {
    LuaTools::type_error(l, 2, "entity or integer");
  }

  return result;
}

/**
 * \brief Implementation of entity:snap_to_grid().
 * \param entity The entity to update.
 */
static void snap_to_grid(Entity& entity) {
  entity.set_aligned_to_grid();
}

/**
 * \brief Implementation of entity:get_distance().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return The distance in pixels.
 */
static int get_distance(lua_State* l, Entity& entity) {

  if (lua_gettop(l) >= 3) {
    int x = LuaTools::check_number(l, 2);
    int y = LuaTools::check_number(l, 3);
    return entity.get_distance(x, y);
  }

  const Entity& other_entity = *LuaContext::check_entity(l, 2);
  return entity.get_distance(other_entity);
}

/**
 * \brief Implementation of entity:get_angle().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return The angle in radians.
 */
static double get_angle(lua_State* l, Entity& entity) {

  if (lua_gettop(l) >= 3) {
    int x = LuaTools::check_number(l, 2);
    int y = LuaTools::check_number(l, 3);
    return entity.get_angle(x, y);
  }

  const Entity& other_entity = *LuaContext::check_entity(l, 2);
  return entity.get_angle(other_entity);
}

/**
 * \brief Implementation of entity:get_direction4_to().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return The direction between 0 and 3.
 */
static int get_direction4_to(lua_State* l, Entity& entity) {

  double angle;
  if (lua_gettop(l) >= 3) {
    int x = LuaTools::check_number(l, 2);
    int y = LuaTools::check_number(l, 3);
    angle = entity.get_angle(x, y);
  }
  else {
    const Entity& other_entity = *LuaContext::check_entity(l, 2);
    angle = entity.get_angle(other_entity);
  }

  // Convert from radians.
  int direction4 = (angle + Geometry::PI_OVER_4) / Geometry::PI_OVER_2;

  // Normalize.
  direction4 = (direction4 + 4) % 4;

  return direction4;
}

/**
 * \brief Implementation of entity:get_direction8_to().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return The direction between 0 and 7.
 */
static int get_direction8_to(lua_State* l, Entity& entity) {

  double angle;
  if (lua_gettop(l) >= 3) {
    int x = LuaTools::check_number(l, 2);
    int y = LuaTools::check_number(l, 3);
    angle = entity.get_angle(x, y);
  }
  else {
    const Entity& other_entity = *LuaContext::check_entity(l, 2);
    angle = entity.get_angle(other_entity);
  }

  // Convert from radians.
  int direction8 = (angle + Geometry::PI_OVER_4 / 2) / Geometry::PI_OVER_4;

  // Normalize.
  direction8 = (direction8 + 8) % 8;

  return direction8;
}

/**
 * \brief Implementation of entity:bring_to_front().
 * \param entity The entity to update.
 */
static void bring_to_front(Entity& entity) {
  if (entity.is_on_map()) {
    entity.get_map().get_entities().bring_to_front(entity);
  }
}

/**
 * \brief Implementation of entity:bring_to_back().
 * \param entity The entity to update.
 */
static void bring_to_back(Entity& entity) {
  if (entity.is_on_map()) {
    entity.get_map().get_entities().bring_to_back(entity);
  }
}

/**
 * \brief Implementation of entity:is_drawn_in_y_order().
 * \param entity The entity to query.
 * \return \c true if it is drawn in y order.
 */
bool LuaContext::entity_api_is_drawn_in_y_order(Entity& entity) {
  return entity.is_drawn_in_y_order();
}

/**
 * \brief Implementation of entity:set_drawn_in_y_order().
 * \param entity The entity to update.
 * \param y_order_arg \c true to draw it in y order (default \c true).
 */
void LuaContext::entity_api_set_drawn_in_y_order(Entity& entity, std::optional<bool> y_order_arg) {
  entity.set_drawn_in_y_order(y_order_arg.value_or(true));
}

/**
 * \brief Implementation of entity:get_sprite().
 * \param entity The entity to query.
 * \param sprite_name_arg Name of the sprite to get, or nil for the default one.
 * \return The corresponding sprite, or nil if there is none.
 */
static SpritePtr get_sprite(Entity& entity, std::optional<std::string> sprite_name_arg) {
  return entity.get_sprite(sprite_name_arg.value_or(""));
}

/**
 * \brief Implementation of entity:get_sprites().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return An iterator over the sprites of the entity.
 */
static LuaBind::OnStack get_sprites(lua_State* l, Entity& entity) {

  const std::vector<Entity::NamedSprite> named_sprites = entity.get_named_sprites();
  LuaContext::push_named_sprite_iterator(l, named_sprites);
  return { 1 };
}

/**
 * \brief Implementation of entity:create_sprite().
 * \param l The Lua state.
 * \param entity The entity to update.
 * \param animation_set_id Animation set of the sprite to create.
 * \param sprite_name_arg Name to identify the sprite, or nil.
 * \return The sprite created.
 */
SpritePtr LuaContext::entity_api_create_sprite(
    lua_State* l,
    Entity& entity,
    const std::string& animation_set_id,
    std::optional<std::string> sprite_name_arg
) {
  const std::string& sprite_name = sprite_name_arg.value_or("");

  if (!sprite_name.empty() &&
      entity.get_sprite(sprite_name) != nullptr) {
    LuaTools::arg_error(l, 3, "This entity already has a sprite named '" + sprite_name + "'");
  }

  const SpritePtr& sprite = entity.create_sprite(animation_set_id, sprite_name);
  sprite->enable_pixel_collisions();

  // If the entity is already on a map, notify the sprite that the tileset is there.
  if (entity.is_on_map()){
    const Map& map = entity.get_map();
    sprite->set_tileset(map.get_tileset());
  }

  if (entity.is_suspended()) {
    sprite->set_suspended(true);
  }

  return sprite;
}

/**
 * \brief Implementation of entity:remove_sprite().
 * \param l The Lua state.
 * \param entity The entity to update.
 */
void LuaContext::entity_api_remove_sprite(lua_State* l, Entity& entity) {

  if (lua_gettop(l) >= 2) {
    Sprite& sprite = *check_sprite(l, 2);
    bool success = entity.remove_sprite(sprite);
    if (!success) {
      LuaTools::arg_error(l, 2, "This sprite does not belong to this entity");
    }
  }
  else {
    const SpritePtr& sprite = entity.get_sprite();
    if (sprite == nullptr) {
      LuaTools::error(l, "This entity has no sprite");
    }
    entity.remove_sprite(*sprite);
  }
}

/**
 * \brief Implementation of entity:bring_sprite_to_front().
 * \param l The Lua state.
 * \param entity The entity to update.
 * \param sprite The sprite to bring to front.
 */
static void bring_sprite_to_front(lua_State* l, Entity& entity, Sprite& sprite) {

  bool success = entity.bring_sprite_to_front(sprite);
  if (!success) {
    LuaTools::arg_error(l, 2, "This sprite does not belong to this entity");
  }
}

/**
 * \brief Implementation of entity:bring_sprite_to_back().
 * \param l The Lua state.
 * \param entity The entity to update.
 * \param sprite The sprite to bring to back.
 */
static void bring_sprite_to_back(lua_State* l, Entity& entity, Sprite& sprite) {

  bool success = entity.bring_sprite_to_back(sprite);
  if (!success) {
    LuaTools::arg_error(l, 2, "This sprite does not belong to this entity");
  }
}

/**
 * \brief Implementation of entity:is_visible().
 * \param entity The entity to query.
 * \return \c true if it is visible.
 */
static bool is_visible(Entity& entity) {
  return entity.is_visible();
}

/**
 * \brief Implementation of entity:set_visible().
 * \param entity The entity to update.
 * \param visible_arg \c true to make it visible (default \c true).
 */
static void set_visible(Entity& entity, std::optional<bool> visible_arg) {
  entity.set_visible(visible_arg.value_or(true));
}

/**
 * \brief Implementation of entity:get_draw_override().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return Its draw override function, or nil if it has none.
 */
static LuaBind::OnStack get_draw_override(lua_State* l, Entity& entity) {

  ScopedLuaRef draw_override = entity.get_draw_override();
  if (draw_override.is_empty()) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_ref(l, draw_override);
  }
  return { 1 };
}

/**
 * \brief Implementation of entity:set_draw_override().
 * \param entity The entity to update.
 * \param draw_override_arg The new draw override function, or nil to unset it.
 */
static void set_draw_override(Entity& entity, std::optional<LuaBind::Callback> draw_override_arg) {
  entity.set_draw_override(draw_override_arg.value_or(LuaBind::Callback()));
}

/**
 * \brief Implementation of entity:get_weight().
 * \param entity The entity to query.
 * \return Its weight.
 */
int LuaContext::entity_api_get_weight(Entity& entity) {
  return entity.get_weight();
}

/**
 * \brief Implementation of entity:set_weight().
 * \param entity The entity to update.
 * \param weight The new weight.
 */
void LuaContext::entity_api_set_weight(Entity& entity, int weight) {
  entity.set_weight(weight);
}

/**
 * \brief Implementation of entity:get_controlling_stream().
 * \param entity The entity to query.
 * \return The stream currently controlling it, or nullptr if there is none.
 */
static Stream* get_controlling_stream(Entity& entity) {
  StreamAction* stream_action = entity.get_stream_action();
  if (stream_action == nullptr) {
    return nullptr;
  }
  return &stream_action->get_stream();
}

/**
 * \brief Implementation of entity:get_movement().
 * \param entity The entity to query.
 * \return Its movement, or nullptr if it has none.
 */
static std::shared_ptr<Movement> get_movement(Entity& entity) {
  return entity.get_movement();
}

/**
 * \brief Implementation of entity:stop_movement().
 * \param entity The entity to update.
 */
static void stop_movement(Entity& entity) {
  entity.clear_movement();
}

/**
 * \brief Implementation of
 * pickable:has_layer_independent_collisions() and
 * enemy:has_layer_independent_collisions().
 * \param entity The entity to query.
 * \return \c true if it has layer-independent collisions.
 */
bool LuaContext::entity_api_has_layer_independent_collisions(Entity& entity) {
  return entity.has_layer_independent_collisions();
}

/**
 * \brief Implementation of
 * pickable:set_layer_independent_collisions() and
 * enemy:set_layer_independent_collisions().
 * \param entity The entity to update.
 * \param independent_arg \c true to enable layer-independent collisions
 * (default \c true).
 */
void LuaContext::entity_api_set_layer_independent_collisions(Entity& entity, std::optional<bool> independent_arg) {
  entity.set_layer_independent_collisions(independent_arg.value_or(true));
}

/**
 * \brief Implementation of entity:test_obstacles().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \param dx_arg X translation to apply to the bounding box, if any.
 * \param dy_arg Y translation to apply to the bounding box, if any.
 * \return \c true if this translated bounding box overlaps an obstacle.
 */
static bool test_obstacles(lua_State* l, Entity& entity, std::optional<int> dx_arg, std::optional<int> dy_arg) {

  int dx = dx_arg.value_or(0);
  int dy = dy_arg.value_or(0);
  int layer = entity.get_layer();
  if (lua_gettop(l) >= 4) {
    layer = LuaTools::check_layer(l, 4, entity.get_map());
  }

  Rectangle bounding_box = entity.get_bounding_box();
  bounding_box.add_xy(dx, dy);

  return entity.get_map().test_collision_with_obstacles(layer, bounding_box, entity);
}

/**
 * \brief Implementation of entity:get_optimization_distance().
 * \param entity The entity to query.
 * \return Its optimization distance.
 */
static int get_optimization_distance(Entity& entity) {
  return entity.get_optimization_distance();
}

/**
 * \brief Implementation of entity:set_optimization_distance().
 * \param entity The entity to update.
 * \param distance The new optimization distance.
 */
static void set_optimization_distance(Entity& entity, int distance) {
  entity.set_optimization_distance(distance);
}

/**
 * \brief Implementation of entity:is_in_same_region().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return \c true if the given point or entity is in the same region.
 */
static bool is_in_same_region(lua_State* l, Entity& entity) {

  switch (lua_type(l, 2)) {
  case LUA_TNUMBER: {
    int x = LuaTools::check_int(l, 2);
    int y = LuaTools::check_int(l, 3);
    return entity.is_in_same_region(Point(x, y));
  }
  case LUA_TUSERDATA: {
    const Entity& other_entity = *LuaContext::check_entity(l, 2);
    return entity.is_in_same_region(other_entity);
  }
  default:
    LuaTools::type_error(l, 2, "integer or userdata");
  }
}

/**
 * \brief Implementation of hero:get_state() and camera:get_state().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return The name of its state, and the custom state object if the state
 * is a custom one.
 */
LuaBind::OnStack LuaContext::entity_api_get_state(lua_State* l, Entity& entity) {

  const std::string& state_name = entity.get_state_name();
  if (state_name.empty()) {
    lua_pushnil(l);
    return { 1 };
  }

  push_string(l, state_name);
  if (state_name == "custom") {
    CustomState& state = *std::static_pointer_cast<CustomState>(entity.get_state());
    push_state(l, state);
    return { 2 };
  }
  return { 1 };
}

/**
 * \brief Pushes a user property value onto the Lua stack.
 * \param l The Lua state.
 * \param value The value to push.
 */
static void push_user_property_value(lua_State* l, const UserPropertyValue& value) {

  switch (value.get_type()) {

    case UserPropertyValue::Type::STRING:
      LuaContext::push_string(l, value.get_string());
      break;

    case UserPropertyValue::Type::BOOLEAN:
      lua_pushboolean(l, value.get_boolean());
      break;

    case UserPropertyValue::Type::NUMBER:
      lua_pushnumber(l, value.get_number());
      break;

    case UserPropertyValue::Type::DIRECTION4:
      lua_pushinteger(l, value.get_direction4());
      break;

    case UserPropertyValue::Type::DIRECTION8:
      lua_pushinteger(l, value.get_direction8());
      break;

    case UserPropertyValue::Type::ENEMY:
      LuaContext::push_string(l, value.get_enemy());
      break;

    case UserPropertyValue::Type::ITEM:
      LuaContext::push_string(l, value.get_item());
      break;

    case UserPropertyValue::Type::SPRITE:
      LuaContext::push_string(l, value.get_sprite());
      break;

    case UserPropertyValue::Type::DIALOG:
      LuaContext::push_string(l, value.get_dialog());
      break;

    case UserPropertyValue::Type::ENUM:
      LuaContext::push_string(l, value.get_enum());
      break;
  }
}

/**
 * \brief Returns the name of a user property value type, as used by the
 * Lua API (\c "string", \c "boolean", \c "number", \c "direction4",
 * \c "direction8", \c "enemy", \c "item", \c "sprite", \c "dialog" or \c "enum").
 * \param type The type.
 * \return Its Lua-facing name.
 */
static std::string get_user_property_type_name(UserPropertyValue::Type type) {

  switch (type) {
    case UserPropertyValue::Type::STRING:
      return "string";
    case UserPropertyValue::Type::BOOLEAN:
      return "boolean";
    case UserPropertyValue::Type::NUMBER:
      return "number";
    case UserPropertyValue::Type::DIRECTION4:
      return "direction4";
    case UserPropertyValue::Type::DIRECTION8:
      return "direction8";
    case UserPropertyValue::Type::ENEMY:
      return "enemy";
    case UserPropertyValue::Type::ITEM:
      return "item";
    case UserPropertyValue::Type::SPRITE:
      return "sprite";
    case UserPropertyValue::Type::DIALOG:
      return "dialog";
    case UserPropertyValue::Type::ENUM:
      return "enum";
  }

  return "string";  // Unreachable.
}

/**
 * \brief Checks that a string is the breed of an existing enemy resource.
 * \param l The Lua state.
 * \param arg_index Index of the Lua argument this breed comes from, for the
 * error message.
 * \param breed The breed to check.
 */
static void check_enemy_breed(lua_State* l, int arg_index, const std::string& breed) {

  const QuestDatabase& database = CurrentQuest::get_database();
  if (!database.resource_exists(ResourceType::ENEMY, breed)) {
    LuaTools::arg_error(l, arg_index, "No such enemy breed: '" + breed + "'");
  }
}

/**
 * \brief Checks that a string is the name of an existing equipment item
 * resource.
 * \param l The Lua state.
 * \param arg_index Index of the Lua argument this item name comes from,
 * for the error message.
 * \param item_name The item name to check.
 */
static void check_item_name(lua_State* l, int arg_index, const std::string& item_name) {

  const QuestDatabase& database = CurrentQuest::get_database();
  if (!database.resource_exists(ResourceType::ITEM, item_name)) {
    LuaTools::arg_error(l, arg_index, "No such item: '" + item_name + "'");
  }
}

/**
 * \brief Checks that a string is the id of an existing sprite resource.
 * \param l The Lua state.
 * \param arg_index Index of the Lua argument this sprite id comes from,
 * for the error message.
 * \param sprite_id The sprite id to check.
 */
static void check_sprite_id(lua_State* l, int arg_index, const std::string& sprite_id) {

  const QuestDatabase& database = CurrentQuest::get_database();
  if (!database.resource_exists(ResourceType::SPRITE, sprite_id)) {
    LuaTools::arg_error(l, arg_index, "No such sprite: '" + sprite_id + "'");
  }
}

/**
 * \brief Checks that a string belongs to the declared list of values of a
 * user property enum.
 * \param l The Lua state.
 * \param arg_index Index of the Lua argument this value comes from, for the
 * error message.
 * \param key Key of the property this enum value belongs to.
 * \param value The value to check.
 */
static void check_enum_value(lua_State* l, int arg_index, const std::string& key, const std::string& value) {

  const QuestDatabase& database = CurrentQuest::get_database();
  const std::vector<std::string>& values = database.get_enum_values(key);
  if (std::find(values.begin(), values.end(), value) == values.end()) {
    LuaTools::arg_error(l, arg_index, "No such value '" + value + "' for enum property '" + key + "'");
  }
}

/**
 * \brief Reads a user property value from the Lua stack.
 *
 * Accepts a string, a boolean or a number.
 *
 * \param l The Lua state.
 * \param index Index of the value in the Lua stack.
 * \return The corresponding value.
 */
static UserPropertyValue check_user_property_value(lua_State* l, int index) {

  switch (lua_type(l, index)) {

    case LUA_TSTRING:
      return UserPropertyValue(LuaTools::check_string(l, index));

    case LUA_TBOOLEAN:
      return UserPropertyValue(lua_toboolean(l, index) != 0);

    case LUA_TNUMBER:
      return UserPropertyValue(LuaTools::check_number(l, index));

    default:
      LuaTools::type_error(l, index, "string, boolean or number");
      return UserPropertyValue();  // Unreachable.
  }
}

/**
 * \brief Checks that a string is a syntactically valid dialog id.
 *
 * The existence of the dialog is not checked, because dialogs are specific
 * to a language that may not be set yet.
 *
 * \param l The Lua state.
 * \param arg_index Index of the Lua argument this dialog id comes from,
 * for the error message.
 * \param dialog_id The dialog id to check.
 */
static void check_dialog_id(lua_State* l, int arg_index, const std::string& dialog_id) {

  if (!UserPropertyValue::is_valid_dialog_id(dialog_id)) {
    LuaTools::arg_error(l, arg_index, "Invalid dialog id: '" + dialog_id + "'");
  }
}

/**
 * \brief Reads a user property value from the Lua stack for
 * entity:set_property().
 *
 * Accepts a string, a boolean or a number for the value argument at
 * \c value_index.
 *
 * If the optional \c type_index argument is present, it must be the
 * string \c "direction4", \c "direction8", \c "enemy", \c "item",
 * \c "sprite", \c "dialog" or \c "enum": in this case, the value at
 * \c value_index must respectively be a plain integer in the corresponding
 * range (0 to 3, or 0 to 7), the breed of an existing enemy resource, the
 * name of an existing equipment item resource, the id of an existing sprite
 * resource, a syntactically valid dialog id, or a value declared for the
 * \c enum property \c key.
 *
 * Otherwise, if \c entity already has a property \c key of type
 * direction4, direction8, enemy, item, sprite, dialog or enum, and the value
 * at \c value_index has a matching Lua type (a plain number for
 * direction4/direction8, a string for enemy/item/sprite/dialog/enum), then the
 * existing type is preserved ("sticky" typing) instead of downgrading the
 * property to a plain number or string.
 *
 * \param l The Lua state.
 * \param value_index Index of the value in the Lua stack.
 * \param type_index Index of the optional type name in the Lua stack.
 * \param entity The entity that owns this property.
 * \param key Key of the property being set.
 * \return The corresponding value.
 */
static UserPropertyValue check_property_value_for_set(
    lua_State* l,
    int value_index,
    int type_index,
    const Entity& entity,
    const std::string& key
) {
  if (!lua_isnoneornil(l, type_index)) {
    const std::string& type_name = LuaTools::check_string(l, type_index);

    if (type_name == "direction4") {
      int direction = LuaTools::check_int(l, value_index);
      if (!UserPropertyValue::is_valid_direction4(direction)) {
        LuaTools::arg_error(l, value_index, "Invalid direction4 value: '" + std::to_string(direction) + "'");
      }
      return UserPropertyValue::make_direction4(direction);
    }

    if (type_name == "direction8") {
      int direction = LuaTools::check_int(l, value_index);
      if (!UserPropertyValue::is_valid_direction8(direction)) {
        LuaTools::arg_error(l, value_index, "Invalid direction8 value: '" + std::to_string(direction) + "'");
      }
      return UserPropertyValue::make_direction8(direction);
    }

    if (type_name == "enemy") {
      const std::string& breed = LuaTools::check_string(l, value_index);
      check_enemy_breed(l, value_index, breed);
      return UserPropertyValue::make_enemy(breed);
    }

    if (type_name == "item") {
      const std::string& item_name = LuaTools::check_string(l, value_index);
      check_item_name(l, value_index, item_name);
      return UserPropertyValue::make_item(item_name);
    }

    if (type_name == "sprite") {
      const std::string& sprite_id = LuaTools::check_string(l, value_index);
      check_sprite_id(l, value_index, sprite_id);
      return UserPropertyValue::make_sprite(sprite_id);
    }

    if (type_name == "dialog") {
      const std::string& dialog_id = LuaTools::check_string(l, value_index);
      check_dialog_id(l, value_index, dialog_id);
      return UserPropertyValue::make_dialog(dialog_id);
    }

    if (type_name == "enum") {
      const std::string& value = LuaTools::check_string(l, value_index);
      check_enum_value(l, value_index, key, value);
      return UserPropertyValue::make_enum(value);
    }

    LuaTools::arg_error(l, type_index,
        "Invalid property type: '" + type_name + "' (should be 'direction4', 'direction8', 'enemy', 'item', 'sprite', 'dialog' or 'enum')");
  }

  if (lua_type(l, value_index) == LUA_TNUMBER && entity.has_user_property(key)) {
    // No explicit type given: preserve an existing direction4/direction8
    // type instead of silently turning the property into a plain number.
    const UserPropertyValue& existing = entity.get_user_property_value(key);
    if (existing.is_direction4() || existing.is_direction8()) {
      int direction = LuaTools::check_int(l, value_index);
      const bool valid = existing.is_direction4() ?
          UserPropertyValue::is_valid_direction4(direction) :
          UserPropertyValue::is_valid_direction8(direction);
      if (!valid) {
        LuaTools::arg_error(l, value_index, "Invalid " + get_user_property_type_name(existing.get_type()) +
            " value: '" + std::to_string(direction) + "'");
      }
      return existing.is_direction4() ?
          UserPropertyValue::make_direction4(direction) :
          UserPropertyValue::make_direction8(direction);
    }
  }

  if (lua_type(l, value_index) == LUA_TSTRING && entity.has_user_property(key)) {
    // No explicit type given: preserve an existing enemy, item, sprite,
    // dialog or enum type instead of silently turning the property into a plain string.
    const UserPropertyValue& existing = entity.get_user_property_value(key);
    if (existing.is_enemy()) {
      const std::string& breed = LuaTools::check_string(l, value_index);
      check_enemy_breed(l, value_index, breed);
      return UserPropertyValue::make_enemy(breed);
    }
    if (existing.is_item()) {
      const std::string& item_name = LuaTools::check_string(l, value_index);
      check_item_name(l, value_index, item_name);
      return UserPropertyValue::make_item(item_name);
    }
    if (existing.is_sprite()) {
      const std::string& sprite_id = LuaTools::check_string(l, value_index);
      check_sprite_id(l, value_index, sprite_id);
      return UserPropertyValue::make_sprite(sprite_id);
    }
    if (existing.is_dialog()) {
      const std::string& dialog_id = LuaTools::check_string(l, value_index);
      check_dialog_id(l, value_index, dialog_id);
      return UserPropertyValue::make_dialog(dialog_id);
    }
    if (existing.is_enum()) {
      const std::string& value = LuaTools::check_string(l, value_index);
      check_enum_value(l, value_index, key, value);
      return UserPropertyValue::make_enum(value);
    }
  }

  return check_user_property_value(l, value_index);
}

/**
 * \brief Reads a user property value from a <tt>{ key, value, type }</tt>
 * Lua table, for entity:set_properties().
 *
 * If the table has no \c type field, the type is inferred from the
 * \c value field's Lua type (string, boolean or number), like
 * entity:set_property() without an explicit type. If \c type is present
 * and is \c "direction4" or \c "direction8", \c value must be a plain
 * integer in the corresponding range (0 to 3, or 0 to 7). If \c type is
 * \c "enemy", \c value must be the breed of an existing enemy resource.
 * If \c type is \c "item", \c value must be the name of an existing
 * equipment item resource.
 * If \c type is \c "sprite", \c value must be the id of an existing
 * sprite resource.
 * If \c type is \c "dialog", \c value must be a syntactically valid
 * dialog id.
 * If \c type is \c "enum", \c value must be a value declared for the
 * property \c key. An explicit \c type of \c "string", \c "boolean" or
 * \c "number" is also accepted and simply matches the inferred type.
 *
 * \param l The Lua state.
 * \param table_index Index of the <tt>{ key, value, type }</tt> table.
 * \param key Key of the property being set.
 * \return The corresponding value.
 */
static UserPropertyValue check_user_properties_table_value(lua_State* l, int table_index, const std::string& key) {

  const std::string& type_name = LuaTools::opt_string_field(l, table_index, "type", "");

  if (type_name == "direction4" || type_name == "direction8") {
    int direction = LuaTools::check_int_field(l, table_index, "value");
    if (type_name == "direction4") {
      if (!UserPropertyValue::is_valid_direction4(direction)) {
        LuaTools::field_error(l, table_index, "value",
            "Invalid direction4 value: '" + std::to_string(direction) + "'");
      }
      return UserPropertyValue::make_direction4(direction);
    }
    if (!UserPropertyValue::is_valid_direction8(direction)) {
      LuaTools::field_error(l, table_index, "value",
          "Invalid direction8 value: '" + std::to_string(direction) + "'");
    }
    return UserPropertyValue::make_direction8(direction);
  }

  if (type_name == "enemy") {
    const std::string& breed = LuaTools::check_string_field(l, table_index, "value");
    const QuestDatabase& database = CurrentQuest::get_database();
    if (!database.resource_exists(ResourceType::ENEMY, breed)) {
      LuaTools::field_error(l, table_index, "value", "No such enemy breed: '" + breed + "'");
    }
    return UserPropertyValue::make_enemy(breed);
  }

  if (type_name == "item") {
    const std::string& item_name = LuaTools::check_string_field(l, table_index, "value");
    const QuestDatabase& database = CurrentQuest::get_database();
    if (!database.resource_exists(ResourceType::ITEM, item_name)) {
      LuaTools::field_error(l, table_index, "value", "No such item: '" + item_name + "'");
    }
    return UserPropertyValue::make_item(item_name);
  }

  if (type_name == "sprite") {
    const std::string& sprite_id = LuaTools::check_string_field(l, table_index, "value");
    const QuestDatabase& database = CurrentQuest::get_database();
    if (!database.resource_exists(ResourceType::SPRITE, sprite_id)) {
      LuaTools::field_error(l, table_index, "value", "No such sprite: '" + sprite_id + "'");
    }
    return UserPropertyValue::make_sprite(sprite_id);
  }

  if (type_name == "dialog") {
    const std::string& dialog_id = LuaTools::check_string_field(l, table_index, "value");
    if (!UserPropertyValue::is_valid_dialog_id(dialog_id)) {
      LuaTools::field_error(l, table_index, "value", "Invalid dialog id: '" + dialog_id + "'");
    }
    return UserPropertyValue::make_dialog(dialog_id);
  }

  if (type_name == "enum") {
    const std::string& value = LuaTools::check_string_field(l, table_index, "value");
    const QuestDatabase& database = CurrentQuest::get_database();
    const std::vector<std::string>& values = database.get_enum_values(key);
    if (std::find(values.begin(), values.end(), value) == values.end()) {
      LuaTools::field_error(l, table_index, "value", "No such value '" + value + "' for enum property '" + key + "'");
    }
    return UserPropertyValue::make_enum(value);
  }

  if (!type_name.empty() && type_name != "string" && type_name != "boolean" && type_name != "number") {
    LuaTools::field_error(l, table_index, "type", "Invalid property type: '" + type_name + "'");
  }

  lua_getfield(l, table_index, "value");
  const UserPropertyValue& value = check_user_property_value(l, -1);
  lua_pop(l, 1);
  return value;
}

/**
 * \brief Implementation of entity:get_property().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \param key Key of the property to get.
 * \return The value of this property (a string, a boolean or a number), or nil if it is not set.
 */
static LuaBind::OnStack get_property(lua_State* l, Entity& entity, const std::string& key) {

  if (!entity.has_user_property(key)) {
    lua_pushnil(l);
    return { 1 };
  }

  push_user_property_value(l, entity.get_user_property_value(key));
  return { 1 };
}

/**
 * \brief Implementation of entity:set_property().
 * \param l The Lua state.
 * \param entity The entity to update.
 * \param key Key of the property to set.
 */
static void set_property(lua_State* l, Entity& entity, const std::string& key) {

  if (lua_isnil(l, 3)) {
    entity.remove_user_property(key);
    return;
  }

  if (!EntityData::is_user_property_key_valid(key)) {
    LuaTools::arg_error(l, 2, "Invalid property key: '" + key + "'");
  }

  const UserPropertyValue& value = check_property_value_for_set(l, 3, 4, entity, key);
  entity.set_user_property_value(key, value);
}

/**
 * \brief Implementation of entity:get_properties().
 * \param l The Lua state.
 * \param entity The entity to query.
 * \return An array of { key, value, type } tables.
 */
static LuaBind::OnStack get_properties(lua_State* l, Entity& entity) {

  const std::vector<Entity::UserProperty>& properties = entity.get_user_properties();
  lua_createtable(l, static_cast<int>(properties.size()), 0);
  int i = 1;
  for (const Entity::UserProperty& property : properties) {
    lua_createtable(l, 0, 3);
    LuaContext::push_string(l, property.first);
    lua_setfield(l, -2, "key");
    push_user_property_value(l, property.second);
    lua_setfield(l, -2, "value");
    LuaContext::push_string(l, get_user_property_type_name(property.second.get_type()));
    lua_setfield(l, -2, "type");
    lua_rawseti(l, -2, i);
    ++i;
  }

  return { 1 };
}

/**
 * \brief Implementation of entity:set_properties().
 * \param l The Lua state.
 * \param entity The entity to update.
 */
static LuaBind::OnStack set_properties(lua_State* l, Entity& entity) {

  LuaTools::check_type(l, 2, LUA_TTABLE);

  entity.set_user_properties({});
  lua_pushnil(l);
  while (lua_next(l, 2) != 0) {
    LuaTools::check_type(l, -1, LUA_TTABLE);
    const std::string& key = LuaTools::check_string_field(l, -1, "key");
    const UserPropertyValue& value = check_user_properties_table_value(l, -1, key);
    if (entity.has_user_property(key)) {
      LuaTools::error(l, "Duplicate property '" + key + "'");
    }
    if (!EntityData::is_user_property_key_valid(key)) {
      LuaTools::error(l, "Invalid property key: '" + key + "'");
    }
    entity.set_user_property_value(key, value);
    lua_pop(l, 1);
  }

  return { 1 };
}

/**
 * \brief Calls the specified a Lua traversable test function.
 * \param traversable_test_ref Lua ref to a traversable test function.
 * \param userdata The object that is testing if it can traverse
 * or be traversed by another entity.
 * \param other_entity The other entity.
 * \return \c true if the traversable test function returned \c true.
 */
bool LuaContext::do_traversable_test_function(
    const ScopedLuaRef& traversable_test_ref,
    ExportableToLua& userdata,
    Entity& other_entity) {

  SOLARUS_REQUIRE(!traversable_test_ref.is_empty(),
      "Missing traversable test function ref"
  );

  // Call the test function.
  push_ref(current_l, traversable_test_ref);
  SOLARUS_REQUIRE(lua_isfunction(current_l, -1),
      "Traversable test is not a function"
  );
  push_userdata(current_l, userdata);
  push_entity(current_l, other_entity);
  if (!LuaTools::call_function(current_l, 2, 1, "traversable test function")) {
    // Error in the traversable test function.
    return false;
  }

  // See its result.
  bool traversable = lua_toboolean(current_l, -1);
  lua_pop(current_l, 1);

  return traversable;
}

/**
 * \brief Calls the specified a Lua collision test function.
 * \param collision_test_ref Lua ref to a collision test function.
 * \param custom_entity The custom entity that is testing the collision.
 * \param other_entity The entity to test a collision with.
 * \return \c true if the collision test function returned \c true.
 */
bool LuaContext::do_custom_entity_collision_test_function(
    const ScopedLuaRef& collision_test_ref,
    CustomEntity& custom_entity,
    Entity& other_entity
) {
  SOLARUS_REQUIRE(!collision_test_ref.is_empty(),
      "Missing collision test function"
  );

  // Call the test function.
  push_ref(current_l, collision_test_ref);
  SOLARUS_REQUIRE(lua_isfunction(current_l, -1),
      "Collision test is not a function"
  );
  push_custom_entity(current_l, custom_entity);
  push_entity(current_l, other_entity);
  if (!LuaTools::call_function(current_l, 2, 1, "collision test function")) {
    // Error in the collision test function.
    return false;
  }

  // See its result.
  bool collision = lua_toboolean(current_l, -1);
  lua_pop(current_l, 1);

  return collision;
}

/**
 * \brief Executes a callback after a custom entity detected a collision.
 * \param callback_ref Ref of the function to call.
 * \param custom_entity A custom entity that detected a collision.
 * \param other_entity The entity that was detected.
 */
void LuaContext::do_custom_entity_collision_callback(
    const ScopedLuaRef& callback_ref,
    CustomEntity& custom_entity,
    Entity& other_entity
) {
  SOLARUS_REQUIRE(!callback_ref.is_empty(),
      "Missing collision callback");

  push_ref(current_l, callback_ref);
  SOLARUS_REQUIRE(lua_isfunction(current_l, -1),
      "Collision callback is not a function");
  push_custom_entity(current_l, custom_entity);
  push_entity(current_l, other_entity);
  LuaTools::call_function(current_l, 2, 0, "collision callback");
}

/**
 * \brief Executes a callback after a custom entity detected a pixel-precise
 * collision.
 * \param callback_ref Ref of the function to call.
 * \param custom_entity A custom entity that detected a collision.
 * \param other_entity The entity that was detected.
 * \param custom_entity_sprite Sprite of the custom entity involved in the
 * collision.
 * \param other_entity_sprite Sprite of the detected entity involved in the
 * collision.
 */
void LuaContext::do_custom_entity_collision_callback(
    const ScopedLuaRef& callback_ref,
    CustomEntity& custom_entity,
    Entity& other_entity,
    Sprite& custom_entity_sprite,
    Sprite& other_entity_sprite) {

  SOLARUS_REQUIRE(!callback_ref.is_empty(),
      "Missing sprite collision callback"
  );

  push_ref(current_l, callback_ref);
  SOLARUS_REQUIRE(lua_isfunction(current_l, -1),
      "Sprite collision callback is not a function");
  push_custom_entity(current_l, custom_entity);
  push_entity(current_l, other_entity);
  push_sprite(current_l, custom_entity_sprite);
  push_sprite(current_l, other_entity_sprite);
  LuaTools::call_function(current_l, 4, 0, "collision callback");
}

/**
 * \brief Calls the on_update() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 */
void LuaContext::entity_on_update(Entity& entity) {

  // This particular method is tried so often that we want to optimize
  // the std::string construction.
  static const std::string method_name = "on_update";
  if (!userdata_has_field(entity, method_name)) {
    return;
  }

  push_entity(current_l, entity);
  on_update();
  lua_pop(current_l, 1);
}

/**
 * \brief Calls the on_suspended() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param suspended \c true if the entity is suspended.
 */
void LuaContext::entity_on_suspended(Entity& entity, bool suspended) {

  if (!userdata_has_field(entity, "on_suspended")) {
    return;
  }
  run_on_main([this, &entity, suspended](lua_State* l){
    push_entity(l, entity);
    on_suspended(suspended);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_created() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 */
void LuaContext::entity_on_created(Entity& entity) {

  if (!userdata_has_field(entity, "on_created")) {
    return;
  }
  run_on_main([this, &entity](lua_State* l){
    push_entity(l, entity);
    on_created();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_removed() method of a Lua map entity if it is defined.
 *
 * Also stops timers associated to the entity.
 *
 * \param entity A map entity.
 */
void LuaContext::entity_on_removed(Entity& entity) {
  run_on_main([this, &entity](lua_State* l){
    push_entity(l, entity);
    if (userdata_has_field(entity, "on_removed")) {
      on_removed();
    }
    remove_timers(-1);  // Stop timers associated to this entity.
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_enabled() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 */
void LuaContext::entity_on_enabled(Entity& entity) {

  if (!userdata_has_field(entity, "on_enabled")) {
    return;
  }
  run_on_main([this, &entity](lua_State* l){
    push_entity(l, entity);
    on_enabled();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_disabled() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 */
void LuaContext::entity_on_disabled(Entity& entity) {

  if (!userdata_has_field(entity, "on_disabled")) {
    return;
  }
  run_on_main([this, &entity](lua_State* l){
    push_entity(l, entity);
    on_disabled();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_pre_draw() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param camera The camera where to draw the entity.
 */
void LuaContext::entity_on_pre_draw(Entity& entity, Camera& camera) {

  if (!userdata_has_field(entity, "on_pre_draw")) {
    return;
  }
  run_on_main([this, &entity, &camera](lua_State* l){
    push_entity(l, entity);
    on_pre_draw(camera);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_post_draw() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param camera The camera where to draw the entity.
 */
void LuaContext::entity_on_post_draw(Entity& entity, Camera& camera) {

  if (!userdata_has_field(entity, "on_post_draw")) {
    return;
  }
  run_on_main([this, &entity, &camera](lua_State* l){
    push_entity(l, entity);
    on_post_draw(camera);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_position_changed() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param xy The new coordinates.
 * \param layer The new layer.
 */
void LuaContext::entity_on_position_changed(
    Entity& entity, const Point& xy, int layer) {

  if (!userdata_has_field(entity, "on_position_changed")) {
    return;
  }
  run_on_main([this, &entity, xy, layer](lua_State* l){
    push_entity(l, entity);
    on_position_changed(xy, layer);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_obstacle_reached() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param movement The movement that reached an obstacle.
 */
void LuaContext::entity_on_obstacle_reached(
    Entity& entity, Movement& movement) {

  if (!userdata_has_field(entity, "on_obstacle_reached")) {
    return;
  }
  run_on_main([this, &entity, &movement](lua_State* l) {
    push_entity(l, entity);
    on_obstacle_reached(movement);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_movement_started() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param movement The movement that has just started.
 */
void LuaContext::entity_on_movement_started(
    Entity& entity, Movement& movement) {

  if (!userdata_has_field(entity, "on_movement_started")) {
    return;
  }

  run_on_main([this, &entity, &movement](lua_State* l) {
    push_entity(l, entity);
    on_movement_started(movement);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_movement_changed() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param movement Its movement.
 */
void LuaContext::entity_on_movement_changed(
    Entity& entity, Movement& movement) {

  if (!userdata_has_field(entity, "on_movement_changed")) {
    return;
  }

  run_on_main([this, &entity, &movement](lua_State* l) {
    push_entity(l, entity);
    on_movement_changed(movement);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_movement_finished() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 */
void LuaContext::entity_on_movement_finished(Entity& entity) {

  if (!userdata_has_field(entity, "on_movement_finished")) {
    return;
  }

  run_on_main([this, &entity](lua_State* l) {
    push_entity(l, entity);
    on_movement_finished();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_interaction() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \return \c true if an interaction occurred.
 */
bool LuaContext::entity_on_interaction(Entity& entity, Hero& hero) {

  if (!userdata_has_field(entity, "on_interaction")) {
    return false;
  }

  //TODO make this on main
  check_callback_thread();

  push_entity(current_l, entity);
  bool exists = on_interaction(hero);
  lua_pop(current_l, 1);


  return exists;
}

/**
 * \brief Calls the on_interaction_item() method of a Lua map entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param item_used The equipment item used.
 * \return \c true if an interaction occurred.
 */
bool LuaContext::entity_on_interaction_item(
    Entity& entity, EquipmentItem& item_used) {

  if (!userdata_has_field(entity, "on_interaction_item")) {
    return false;
  }

   //TODO make this on main
  check_callback_thread();

  push_entity(current_l, entity);
  bool result = on_interaction_item(item_used);
  lua_pop(current_l, 1);
  return result;
}

/**
 * \brief Calls the on_state_changing() method of a Lua entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param state_state Name of the current state.
 * \param next_state_name Name of the state about to start.
 */
void LuaContext::entity_on_state_changing(
    Entity& entity, const std::string& state_name, const std::string& next_state_name) {

  if (is_entity_event_registered(entity.get_type(), "on_state_changing")) {
    run_on_main([this, &entity, state_name, next_state_name](lua_State*) {
      fire_entity_event(entity.get_type(), "on_state_changing", entity, state_name, next_state_name);
    });
    return;
  }

  if (!userdata_has_field(entity, "on_state_changing")) {
    return;
  }
  run_on_main([this, &entity, state_name, next_state_name](lua_State* l){
    push_entity(l, entity);
    on_state_changing(state_name, next_state_name);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_state_changed() method of a Lua entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity A map entity.
 * \param new_state_name A name describing the new state.
 */
void LuaContext::entity_on_state_changed(
    Entity& entity, const std::string& new_state_name) {

  if (is_entity_event_registered(entity.get_type(), "on_state_changed")) {
    run_on_main([this, &entity, new_state_name](lua_State*) {
      fire_entity_event(entity.get_type(), "on_state_changed", entity, new_state_name);
    });
    return;
  }

  if (!userdata_has_field(entity, "on_state_changed")) {
    return;
  }
  run_on_main([this, &entity, new_state_name](lua_State* l){
    push_entity(l, entity);
    on_state_changed(new_state_name);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_lifting() method of a Lua entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param entity The entity being lifted.
 * \param carrier Entity that is lifting the first one.
 * \param carried_object Carried object created to replace
 * the entity being lifted.
 */
void LuaContext::entity_on_lifting(
    Entity& entity,
    Entity& carrier,
    CarriedObject& carried_object
) {

  if (!userdata_has_field(entity, "on_lifting")) {
    return;
  }
  run_on_main([this, &entity, &carrier, &carried_object](lua_State* l){
    push_entity(l, entity);
    on_lifting(carrier, carried_object);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_taking_damage() method of a Lua hero.
 *
 * Does nothing if the method is not defined.
 *
 * \param hero The hero.
 * \param damage The damage to take.
 * \return \c true if the event is defined.
 */
bool LuaContext::hero_on_taking_damage(Hero& hero, int damage) {

  if (!userdata_has_field(hero, "on_taking_damage")) {
    return false;
  }
  //TODO make in main
  check_callback_thread();

  push_hero(current_l, hero);
  bool exists = on_taking_damage(damage);
  lua_pop(current_l, 1);
  return exists;
}

/**
 * \brief Calls the on_activated() method of a Lua destination.
 *
 * Does nothing if the method is not defined.
 *
 * \param destination A destination.
 */
void LuaContext::destination_on_activated(Destination& destination, Hero &hero) {

  if (!userdata_has_field(destination, "on_activated")) {
    return;
  }
  run_on_main([this, &destination, &hero](lua_State* l){
    push_entity(l, destination);
    on_activated(&hero);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_activated() method of a Lua teletransporter.
 *
 * Does nothing if the method is not defined.
 *
 * \param teletransporter A teletransporter.
 */
void LuaContext::teletransporter_on_activated(Teletransporter& teletransporter, Hero &hero) {

  if (!userdata_has_field(teletransporter, "on_activated")) {
    return;
  }
  run_on_main([this, &teletransporter, &hero](lua_State* l){
    push_teletransporter(l, teletransporter);
    on_activated(&hero);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_collision_fire() method of a Lua NPC.
 *
 * Does nothing if the method is not defined.
 *
 * \param npc An NPC.
 */
void LuaContext::npc_on_collision_fire(Npc& npc) {

  if (!userdata_has_field(npc, "on_collision_fire")) {
    return;
  }
  run_on_main([this, &npc](lua_State* l){
    push_npc(l, npc);
    on_collision_fire();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_activated() method of a Lua switch.
 *
 * Does nothing if the method is not defined.
 *
 * \param sw A switch.
 */
void LuaContext::switch_on_activated(Switch& sw, Entity* opt_entity) {

  if (!userdata_has_field(sw, "on_activated")) {
    return;
  }

  run_on_main([this, &sw, opt_entity](lua_State* l){
    push_switch(l, sw);
    on_activated(opt_entity);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_deactivated() method of a Lua switch.
 *
 * Falls back to the deprecated on_inactivated() method if on_deactivated()
 * is not defined. Does nothing if neither method is defined.
 *
 * \param sw A switch.
 * \param opt_entity The entity that deactivated the switch, or nullptr.
 */
void LuaContext::switch_on_deactivated(Switch& sw, Entity* opt_entity) {

  if (!userdata_has_field(sw, "on_deactivated") &&
      !userdata_has_field(sw, "on_inactivated")) {
    return;
  }

  run_on_main([this, &sw, opt_entity](lua_State* l){
    push_switch(l, sw);
    on_deactivated(opt_entity);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_left() method of a Lua switch.
 *
 * Does nothing if the method is not defined.
 *
 * \param sw A switch.
 */
void LuaContext::switch_on_left(Switch& sw, Entity &entity) {

  if (!userdata_has_field(sw, "on_left")) {
    return;
  }

  run_on_main([this, &sw, &entity](lua_State* l){
    push_switch(l, sw);
    on_left(&entity);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_activated() method of a Lua sensor.
 *
 * Does nothing if the method is not defined.
 *
 * \param sensor A sensor.
 */
void LuaContext::sensor_on_activated(Sensor& sensor, Hero& hero) {

  if (!userdata_has_field(sensor, "on_activated")) {
    return;
  }

  run_on_main([this, &sensor, &hero](lua_State* l){
    push_entity(l, sensor);
    on_activated(&hero);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_activated_repeat() method of a Lua sensor.
 *
 * Does nothing if the method is not defined.
 *
 * \param sensor A sensor.
 */
void LuaContext::sensor_on_activated_repeat(Sensor& sensor, Entity& entity) {

  if (!userdata_has_field(sensor, "on_activated_repeat")) {
    return;
  }
  run_on_main([this, &sensor, &entity](lua_State* l){
    push_entity(l, sensor);
    on_activated_repeat(entity);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_left() method of a Lua sensor.
 * \param sensor A sensor.
 */
void LuaContext::sensor_on_left(Sensor& sensor) {

  if (!userdata_has_field(sensor, "on_left")) {
    return;
  }
  run_on_main([this, &sensor](lua_State* l){
    push_entity(l, sensor);
    on_left(nullptr);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_collision_explosion() method of a Lua sensor.
 *
 * Does nothing if the method is not defined.
 *
 * \param sensor A sensor.
 */
void LuaContext::sensor_on_collision_explosion(Sensor& sensor) {

  if (!userdata_has_field(sensor, "on_collision_explosion")) {
    return;
  }
  run_on_main([this, &sensor](lua_State* l){
    push_entity(l, sensor);
    on_collision_explosion();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_activating() method of a Lua separator.
 *
 * Does nothing if the method is not defined.
 *
 * \param separator A separator.
 * \param direction4 Direction of the traversal.
 */
void LuaContext::separator_on_activating(Separator& separator, int direction4) {

  if (!userdata_has_field(separator, "on_activating")) {
    return;
  }
  run_on_main([this, &separator, direction4](lua_State* l){
    push_entity(l, separator);
    on_activating(direction4);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_activated() method of a Lua separator.
 *
 * Does nothing if the method is not defined.
 *
 * \param separator A separator.
 * \param direction4 Direction of the traversal.
 */
void LuaContext::separator_on_activated(Separator& separator, int direction4) {

  if (!userdata_has_field(separator, "on_activated")) {
    return;
  }
  run_on_main([this, &separator, direction4](lua_State* l){
    push_entity(l, separator);
    on_activated(direction4);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_restarted() method of a Lua enemy if it is defined.
 *
 * Also stops timers associated to the entity.
 *
 * \param enemy An enemy.
 */
void LuaContext::enemy_on_restarted(Enemy& enemy) {
  run_on_main([this, &enemy](lua_State* l){
    push_enemy(l, enemy);
    remove_timers(-1);  // Stop timers associated to this enemy.
    if (userdata_has_field(enemy, "on_restarted")) {
      on_restarted();
    }
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_collision_enemy() method of a Lua enemy.
 *
 * Does nothing if the method is not defined.
 *
 * \param enemy An enemy.
 * \param other_enemy Another enemy colliding with the first one.
 * \param other_sprite Colliding sprite of the other enemy.
 * \param this_sprite Colliding sprite of the first enemy.
 */
void LuaContext::enemy_on_collision_enemy(Enemy& enemy,
    Enemy& other_enemy, Sprite& other_sprite, Sprite& this_sprite) {

  if (!userdata_has_field(enemy, "on_collision_enemy")) {
    return;
  }
  run_on_main([&](lua_State* l){
    push_enemy(l, enemy);
    on_collision_enemy(other_enemy, other_sprite, this_sprite);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_custom_attack_received() method of a Lua enemy.
 *
 * Does nothing if the method is not defined.
 *
 * \param enemy An enemy.
 * \param attack The attack received.
 * \param sprite The sprite that receives the attack if any.
 */
void LuaContext::enemy_on_custom_attack_received(Enemy& enemy,
    EnemyAttack attack, Sprite* sprite) {

  if (!userdata_has_field(enemy, "on_custom_attack_received")) {
    return;
  }
  run_on_main([&, attack, sprite](lua_State* l){
    push_enemy(l, enemy);
    on_custom_attack_received(attack, sprite);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_hurt_by_sword() method of a Lua enemy if it is defined.
 * \param enemy An enemy.
 * \param hero The hero whose sword is hitting the enemy.
 * \param enemy_sprite Sprite of the enemy that gets hits.
 * \return \c true if the method is defined.
 */
bool LuaContext::enemy_on_hurt_by_sword(
    Enemy& enemy, Hero& hero, Sprite& enemy_sprite) {

  if (!userdata_has_field(enemy, "on_hurt_by_sword")) {
    return false;
  }

  //TODO make this on main
  check_callback_thread();

  push_enemy(current_l, enemy);
  bool exists = on_hurt_by_sword(hero, enemy_sprite);
  lua_pop(current_l, 1);
  return exists;
}

/**
 * \brief Calls the on_hurt() method of a Lua enemy if it is defined.
 *
 * Also stops timers associated to the enemy.
 *
 * \param enemy An enemy.
 * \param attack The attack received.
 */
void LuaContext::enemy_on_hurt(Enemy& enemy, EnemyAttack attack) {

  run_on_main([this, &enemy, attack](lua_State* l){
    push_enemy(l, enemy);
    remove_timers(-1);  // Stop timers associated to this enemy.
    if (userdata_has_field(enemy, "on_hurt")) {
      on_hurt(attack);
    }
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_dying() method of a Lua enemy if it is defined.
 *
 * Also stops timers associated to the enemy.
 *
 * \param enemy An enemy.
 */
void LuaContext::enemy_on_dying(Enemy& enemy) {
  run_on_main([this, &enemy](lua_State* l){
    push_enemy(l, enemy);
    remove_timers(-1);  // Stop timers associated to this enemy.
    if (userdata_has_field(enemy, "on_dying")) {
      on_dying();
    }
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_dead() method of a Lua enemy.
 *
 * Does nothing if the method is not defined.
 *
 * \param enemy An enemy.
 */
void LuaContext::enemy_on_dead(Enemy& enemy) {

  if (!userdata_has_field(enemy, "on_dead")) {
    return;
  }
  run_on_main([this, &enemy](lua_State* l){
    push_enemy(l, enemy);
    on_dead();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_immobilized() method of a Lua enemy if it is defined.
 *
 * Also stops timers associated to the enemy.
 *
 * \param enemy An enemy.
 */
void LuaContext::enemy_on_immobilized(Enemy& enemy) {
  run_on_main([this, &enemy](lua_State* l){
    push_enemy(l, enemy);
    remove_timers(-1);  // Stop timers associated to this enemy.
    if (userdata_has_field(enemy, "on_immobilized")) {
      on_immobilized();
    }
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_attacking_hero() method of a Lua enemy.
 *
 * Does nothing if the method is not defined.
 *
 * \param enemy An enemy.
 * \param hero The hero attacked.
 * \param attacker_sprite Enemy's sprite that caused the collision or nullptr.
 * \return \c true if the method is defined.
 */
bool LuaContext::entity_on_attacking_hero(Entity& enemy, Hero& hero, Sprite* attacker_sprite) {

  if (!userdata_has_field(enemy, "on_attacking_hero")) {
    return false;
  }

  // TODO make this on main
  check_callback_thread();

  push_entity(current_l, enemy);
  bool exists = on_attacking_hero(hero, attacker_sprite);
  lua_pop(current_l, 1);
  return exists;
}

/**
 * \brief Calls the on_ground_below_changed() method of a Lua custom entity.
 *
 * Does nothing if the method is not defined.
 *
 * \param custom_entity A custom entity.
 * \param ground_below The new ground below this entity.
 */
void LuaContext::custom_entity_on_ground_below_changed(
    CustomEntity& custom_entity, Ground ground_below) {

  if (!userdata_has_field(custom_entity, "on_ground_below_changed")) {
    return;
  }

  run_on_main([this, &custom_entity, ground_below](lua_State* l) {
    push_custom_entity(l, custom_entity);
    on_ground_below_changed(ground_below);
    lua_pop(l, 1);
  });
}

/**
 * \brief Initializes the map entity features provided to Lua.
 */
void LuaContext::register_entity_module() {

  // Methods common to all entity types.
  std::vector<luaL_Reg> common_methods = {
    { "get_type", LUA_TO_C_BIND(get_type) },
    { "get_map", LUA_TO_C_BIND(get_map) },
    { "get_game", LUA_TO_C_BIND(get_game) },
    { "get_name", LUA_TO_C_BIND(get_name) },
    { "exists", LUA_TO_C_BIND(exists) },
    { "remove", LUA_TO_C_BIND(remove) },
    { "is_enabled", LUA_TO_C_BIND(is_enabled) },
    { "set_enabled", LUA_TO_C_BIND(set_enabled) },
    { "get_size", LUA_TO_C_BIND(get_size) },
    { "get_origin", LUA_TO_C_BIND(get_origin) },
    { "get_position", LUA_TO_C_BIND(get_position) },
    { "set_position", LUA_TO_C_BIND(set_position) },
    { "get_center_position", LUA_TO_C_BIND(get_center_position) },
    { "get_facing_position", LUA_TO_C_BIND(get_facing_position) },
    { "get_facing_entity", LUA_TO_C_BIND(get_facing_entity) },
    { "get_ground_position", LUA_TO_C_BIND(get_ground_position) },
    { "get_ground_below", LUA_TO_C_BIND(get_ground_below) },
    { "get_bounding_box", LUA_TO_C_BIND(get_bounding_box) },
    { "get_max_bounding_box", LUA_TO_C_BIND(get_max_bounding_box) },
    { "overlaps", LUA_TO_C_BIND(overlaps) },
    { "get_distance", LUA_TO_C_BIND(get_distance) },
    { "get_angle", LUA_TO_C_BIND(get_angle) },
    { "get_direction4_to", LUA_TO_C_BIND(get_direction4_to) },
    { "get_direction8_to", LUA_TO_C_BIND(get_direction8_to) },
    { "snap_to_grid", LUA_TO_C_BIND(snap_to_grid) },
    { "bring_to_front", LUA_TO_C_BIND(bring_to_front) },
    { "bring_to_back", LUA_TO_C_BIND(bring_to_back) },
    { "is_drawn_in_y_order", LUA_TO_C_BIND(entity_api_is_drawn_in_y_order) },
    { "set_drawn_in_y_order", LUA_TO_C_BIND(entity_api_set_drawn_in_y_order) },
    { "get_optimization_distance", LUA_TO_C_BIND(get_optimization_distance) },
    { "set_optimization_distance", LUA_TO_C_BIND(set_optimization_distance) },
    { "is_in_same_region", LUA_TO_C_BIND(is_in_same_region) },
    { "test_obstacles", LUA_TO_C_BIND(test_obstacles) },
    { "get_sprite", LUA_TO_C_BIND(get_sprite) },
    { "get_sprites", LUA_TO_C_BIND(get_sprites) },
    { "create_sprite", LUA_TO_C_BIND(entity_api_create_sprite) },
    { "remove_sprite", LUA_TO_C_BIND(entity_api_remove_sprite) },
    { "bring_sprite_to_front", LUA_TO_C_BIND(bring_sprite_to_front) },
    { "bring_sprite_to_back", LUA_TO_C_BIND(bring_sprite_to_back) },
    { "is_visible", LUA_TO_C_BIND(is_visible) },
    { "set_visible", LUA_TO_C_BIND(set_visible) },
    { "get_movement", LUA_TO_C_BIND(get_movement) },
    { "stop_movement", LUA_TO_C_BIND(stop_movement) },
  };
  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    common_methods.insert(common_methods.end(), {
      { "get_layer", LUA_TO_C_BIND(get_layer) },
      { "set_layer", LUA_TO_C_BIND(set_layer) },
      { "set_size", LUA_TO_C_BIND(entity_api_set_size) },
      { "set_origin", LUA_TO_C_BIND(entity_api_set_origin) },
      { "get_draw_override", LUA_TO_C_BIND(get_draw_override) },
      { "set_draw_override", LUA_TO_C_BIND(set_draw_override) },
      { "get_weight", LUA_TO_C_BIND(entity_api_get_weight) },
      { "set_weight", LUA_TO_C_BIND(entity_api_set_weight) },
      { "get_controlling_stream", LUA_TO_C_BIND(get_controlling_stream) },
      { "get_property", LUA_TO_C_BIND(get_property) },
      { "set_property", LUA_TO_C_BIND(set_property) },
      { "get_properties", LUA_TO_C_BIND(get_properties) },
      { "set_properties", LUA_TO_C_BIND(set_properties) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    common_methods.insert(common_methods.end(), {
      { "set_name", LUA_TO_C_BIND(set_name) },
    });
  }

  // Metamethods of all entity types.
  std::vector<luaL_Reg> metamethods = {
    { "__gc", userdata_meta_gc },
    { "__newindex", userdata_meta_newindex_as_table },
    { "__index", userdata_meta_index_as_table },
  };

  // Methods of all entity types.
  register_hero_entity(common_methods, metamethods);
  register_camera_entity(common_methods, metamethods);
  register_destination_entity(common_methods, metamethods);
  register_teletransporter_entity(common_methods, metamethods);
  register_npc_entity(common_methods, metamethods);
  register_chest_entity(common_methods, metamethods);
  register_block_entity(common_methods, metamethods);
  register_switch_entity(common_methods, metamethods);
  register_stream_entity(common_methods, metamethods);
  register_door_entity(common_methods, metamethods);
  register_stairs_entity(common_methods, metamethods);
  register_pickable_entity(common_methods, metamethods);
  register_destructible_entity(common_methods, metamethods);
  register_carried_object_entity(common_methods, metamethods);
  register_dynamic_tile_entity(common_methods, metamethods);
  register_enemy_entity(common_methods, metamethods);
  register_jumper_entity(common_methods, metamethods);
  register_shop_treasure_entity(common_methods, metamethods);
  register_custom_entity_entity(common_methods, metamethods);
  register_sensor_entity(common_methods, metamethods);
  register_separator_entity(common_methods, metamethods);
  register_speaker_entity(common_methods, metamethods);

  // Also register all other types of entities that have no specific methods.
  register_type(get_entity_internal_type_name(EntityType::TILE), {}, common_methods, metamethods);
  register_type(get_entity_internal_type_name(EntityType::WALL), {}, common_methods, metamethods);
  register_type(get_entity_internal_type_name(EntityType::CRYSTAL), {}, common_methods, metamethods);
  register_type(get_entity_internal_type_name(EntityType::CRYSTAL_BLOCK), {}, common_methods, metamethods);
  register_type(get_entity_internal_type_name(EntityType::BOMB), {}, common_methods, metamethods);
  register_type(get_entity_internal_type_name(EntityType::EXPLOSION), {}, common_methods, metamethods);
  register_type(get_entity_internal_type_name(EntityType::FIRE), {}, common_methods, metamethods);
  register_type(get_entity_internal_type_name(EntityType::ARROW), {}, common_methods, metamethods);
  register_type(get_entity_internal_type_name(EntityType::HOOKSHOT), {}, common_methods, metamethods);
  register_type(get_entity_internal_type_name(EntityType::BOOMERANG), {}, common_methods, metamethods);
}

}

