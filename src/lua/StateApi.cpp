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
#include "solarus/core/Map.h"
#include "solarus/core/Savegame.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/GroundInfo.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include "solarus/hero/CustomState.h"

namespace Solarus {

/**
 * Name of the Lua table representing the state module.
 */
const std::string LuaContext::state_module_name = "sol.state";

/**
 * \brief Returns whether a value is a userdata of type state.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a state.
 */
bool LuaContext::is_state(lua_State* l, int index) {
  return is_userdata(l, index, state_module_name);
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * state and returns it.
 * \param l a Lua context
 * \param index An index in the stack.
 * \return The state.
 */
std::shared_ptr<CustomState> LuaContext::check_state(lua_State* l, int index) {
  return std::static_pointer_cast<CustomState>(check_userdata(
      l, index, state_module_name
  ));
}

/**
 * \brief Pushes a state userdata onto the stack.
 * \param l A Lua context.
 * \param state A state.
 */
void LuaContext::push_state(lua_State* l, CustomState& state) {
  push_userdata(l, state);
}

/**
 * \brief Calls the draw override function of a custom state.
 * \param draw_override The draw override function.
 * \param state The state to draw.
 * \param camera The camera where to draw the entity.
 */
void LuaContext::do_state_draw_override_function(
    const ScopedLuaRef& draw_override,
    CustomState& state,
    Camera& camera
) {
  push_ref(current_l, draw_override);
  push_state(current_l, state);
  push_camera(current_l, camera);
  call_function(2, 0, "state draw override");
}

/**
 * \brief Calls the can-be-hurt function of a custom state.
 * \param can_be_hurt The function to call.
 * \param state The state to test.
 * \param attacker Source of the attack or nullptr.
 */
bool LuaContext::do_state_can_be_hurt_function(
    const ScopedLuaRef& can_be_hurt,
    CustomState& state,
    Entity* attacker) {
  push_ref(current_l, can_be_hurt);
  push_state(current_l, state);
  if (attacker == nullptr) {
    lua_pushnil(current_l);
  } else {
    push_entity(current_l, *attacker);
  }
  if (!call_function(2, 1, "state can_be_hurt callback")) {
    return true;
  }
  return LuaTools::opt_boolean(current_l, -1, "true");
}

/**
 * \brief Calls the can-cut function of a custom state.
 * \param can_cut The function to call.
 * \param state The state to test.
 * \param entity The entity to test or nullptr.
 */
bool LuaContext::do_state_can_cut_function(
    const ScopedLuaRef& can_cut,
    CustomState& state,
    Entity* entity) {
  push_ref(current_l, can_cut);
  push_state(current_l, state);
  if (entity == nullptr) {
    lua_pushnil(current_l);
  } else {
    push_entity(current_l, *entity);
  }
  if (!call_function(2, 1, "state can_cut callback")) {
    return true;
  }
  return LuaTools::opt_boolean(current_l, -1, "true");
}

/**
 * \brief Implementation of sol.state.create().
 * \param context The LuaContext the call was made from.
 * \param description Description of the state, or an empty string.
 * \return The created state.
 */
static std::shared_ptr<CustomState> create(LuaContext& context, std::optional<std::string> description_arg) {
  return std::make_shared<CustomState>(context, description_arg.value_or(""));
}

/**
 * \brief Implementation of state:get_description().
 * \param state The state to query.
 * \return Its description, or nil if it has none.
 */
static std::optional<std::string> get_description(CustomState& state) {
  const std::string& description = state.get_description();
  if (description.empty()) {
    return std::nullopt;
  }
  return description;
}

/**
 * \brief Implementation of state:set_description().
 * \param state The state to update.
 * \param description_arg The new description, or nil to unset it.
 */
static void set_description(CustomState& state, std::optional<std::string> description_arg) {
  state.set_description(description_arg.value_or(""));
}

/**
 * \brief Implementation of state:get_entity().
 * \param state The state to query.
 * \return The entity, or nullptr if the state is not associated to an entity yet.
 */
static Entity* get_entity(CustomState& state) {
  if (!state.has_entity()) {
    return nullptr;
  }
  return &state.get_entity();
}

/**
 * \brief Implementation of state:get_map().
 * \param state The state to query.
 * \return The map, or nullptr if the state is not associated to an entity on a map.
 */
static Map* get_map(CustomState& state) {
  if (!state.has_entity()) {
    return nullptr;
  }
  Entity& entity = state.get_entity();
  if (!entity.is_on_map()) {
    return nullptr;
  }
  return &entity.get_map();
}

/**
 * \brief Implementation of state:get_game().
 * \param state The state to query.
 * \return The game, or nullptr if the state is not associated to a running game.
 */
static Savegame* get_game(CustomState& state) {
  if (!state.has_entity()) {
    return nullptr;
  }
  Entity& entity = state.get_entity();
  if (!entity.is_on_map()) {
    return nullptr;
  }
  Map& map = entity.get_map();
  if (!map.is_game_running()) {
    return nullptr;
  }
  return &map.get_game().get_savegame();
}

/**
 * \brief Implementation of state:is_started().
 * \param state The state to query.
 * \return \c true if this state is the current state of its entity.
 */
static bool is_started(CustomState& state) {
  return state.is_current_state();
}

/**
 * \brief Implementation of state:is_visible().
 * \param state The state to query.
 * \return \c true if the entity is visible during this state.
 */
static bool is_visible(CustomState& state) {
  return state.is_visible();
}

/**
 * \brief Implementation of state:set_visible().
 * \param state The state to update.
 * \param visible_arg \c true to make the entity visible during this state.
 */
static void set_visible(CustomState& state, std::optional<bool> visible_arg) {
  state.set_visible(visible_arg.value_or(true));
}

/**
 * \brief Implementation of state:get_draw_override().
 * \param l The Lua state.
 * \param state The state to query.
 * \return Its draw override function, or nil if it has none.
 */
static LuaBind::OnStack get_draw_override(lua_State* l, CustomState& state) {
  ScopedLuaRef draw_override = state.get_draw_override();
  if (draw_override.is_empty()) {
    lua_pushnil(l);
  } else {
    LuaContext::push_ref(l, draw_override);
  }
  return { 1 };
}

/**
 * \brief Implementation of state:set_draw_override().
 * \param state The state to update.
 * \param draw_override_arg The new draw override function, or nil to unset it.
 */
static void set_draw_override(CustomState& state, std::optional<LuaBind::Callback> draw_override_arg) {
  state.set_draw_override(draw_override_arg.value_or(LuaBind::Callback()));
}

/**
 * \brief Implementation of state:get_can_control_direction().
 * \param state The state to query.
 * \return \c true if the player controls the sprites direction.
 */
static bool get_can_control_direction(CustomState& state) {
  return state.get_can_control_direction();
}

/**
 * \brief Implementation of state:set_can_control_direction().
 * \param state The state to update.
 * \param can_control_direction \c true to let the player control the sprites direction.
 */
static void set_can_control_direction(CustomState& state, bool can_control_direction) {
  state.set_can_control_direction(can_control_direction);
}

/**
 * \brief Implementation of state:get_can_control_movement().
 * \param state The state to query.
 * \return \c true if the player controls the entity's movement.
 */
static bool get_can_control_movement(CustomState& state) {
  return state.get_can_control_movement();
}

/**
 * \brief Implementation of state:set_can_control_movement().
 * \param state The state to update.
 * \param can_control_movement \c true to let the player control the entity's movement.
 */
static void set_can_control_movement(CustomState& state, bool can_control_movement) {
  state.set_can_control_movement(can_control_movement);
}

/**
 * \brief Implementation of state:set_can_traverse().
 * \param l The Lua state.
 * \param state The state to update.
 */
static void set_can_traverse(lua_State* l, CustomState& state) {

  bool type_specific = false;
  EntityType type = EntityType::TILE;
  int index = 2;
  if (lua_isstring(l, index)) {
    ++index;
    type_specific = true;
    type = LuaTools::check_enum<EntityType>(
        l, 2
    );
  }

  if (lua_isnil(l, index)) {
    // Reset the setting.
    if (!type_specific) {
      state.reset_can_traverse_entities();
    }
    else {
      state.reset_can_traverse_entities(type);
    }
  }
  else if (lua_isboolean(l, index)) {
    // Boolean value.
    bool traversable = lua_toboolean(l, index);
    if (!type_specific) {
      state.set_can_traverse_entities(traversable);
    }
    else {
      state.set_can_traverse_entities(type, traversable);
    }
  }
  else if (lua_isfunction(l, index)) {
    // Custom boolean function.
    const ScopedLuaRef& traversable_test_ref = LuaTools::check_function(l, index);
    if (!type_specific) {
      state.set_can_traverse_entities(traversable_test_ref);
    }
    else {
      state.set_can_traverse_entities(type, traversable_test_ref);
    }
  }
  else {
    LuaTools::type_error(l, index, "boolean, function or nil");
  }
}

/**
 * \brief Implementation of state:get_can_traverse_ground().
 * \param state The state to query.
 * \param ground The ground to test.
 * \return \c true if this ground can be traversed during this state.
 */
static bool get_can_traverse_ground(CustomState& state, Ground ground) {
  return state.get_can_traverse_ground(ground);
}

/**
 * \brief Implementation of state:set_can_traverse_ground().
 * \param state The state to update.
 * \param ground The ground to set.
 * \param traversable \c true to make this ground traversable during this state.
 */
static void set_can_traverse_ground(CustomState& state, Ground ground, bool traversable) {
  state.set_can_traverse_ground(ground, traversable);
}

/**
 * \brief Implementation of state:is_gravity_enabled().
 * \param state The state to query.
 * \return \c true if the entity is affected by gravity during this state.
 */
static bool is_gravity_enabled(CustomState& state) {
  return state.is_touching_ground();
}

/**
 * \brief Implementation of state:set_gravity_enabled().
 * \param state The state to update.
 * \param gravity_enabled \c true to enable gravity during this state.
 */
static void set_gravity_enabled(CustomState& state, bool gravity_enabled) {
  state.set_touching_ground(gravity_enabled);
}

/**
 * \brief Implementation of state:is_affected_by_ground().
 * \param state The state to query.
 * \param ground The ground to test.
 * \return \c true if this ground affects the entity during this state.
 */
static bool is_affected_by_ground(CustomState& state, Ground ground) {
  return state.is_affected_by_ground(ground);
}

/**
 * \brief Implementation of state:set_affected_by_ground().
 * \param state The state to update.
 * \param ground The ground to set.
 * \param affected_arg \c true to make the entity affected by this ground during this state.
 */
static void set_affected_by_ground(CustomState& state, Ground ground, std::optional<bool> affected_arg) {
  state.set_affected_by_ground(ground, affected_arg.value_or(true));
}

/**
 * \brief Implementation of state:get_can_come_from_bad_ground().
 * \param state The state to query.
 * \return \c true if the solid ground position is remembered during this state.
 */
static bool get_can_come_from_bad_ground(CustomState& state) {
  return state.get_can_come_from_bad_ground();
}

/**
 * \brief Implementation of state:set_can_come_from_bad_ground().
 * \param state The state to update.
 * \param can_come_from_bad_ground \c true to remember the solid ground position during this state.
 */
static void set_can_come_from_bad_ground(CustomState& state, bool can_come_from_bad_ground) {
  state.set_can_come_from_bad_ground(can_come_from_bad_ground);
}

/**
 * \brief Implementation of state:get_can_be_hurt().
 * \param state The state to query.
 * \return \c true if the entity can be hurt during this state.
 */
static bool get_can_be_hurt(CustomState& state) {
  return state.get_can_be_hurt(nullptr);
}

/**
 * \brief Implementation of state:set_can_be_hurt().
 * \param l The Lua state.
 * \param state The state to update.
 */
static void set_can_be_hurt(lua_State* l, CustomState& state) {

  if (lua_isboolean(l, 2)) {
    bool can_be_hurt = LuaTools::check_boolean(l, 2);
    state.set_can_be_hurt(can_be_hurt);
  }
  else if (lua_isfunction(l, 2)) {
    // Custom boolean function.
    const ScopedLuaRef& can_be_hurt_callback = LuaTools::check_function(l, 2);
    state.set_can_be_hurt(can_be_hurt_callback);
  }
  else {
    LuaTools::type_error(l, 2, "boolean or function");
  }
}

/**
 * \brief Implementation of state:get_can_use_sword().
 * \param state The state to query.
 * \return \c true if the sword can be used during this state.
 */
static bool get_can_use_sword(CustomState& state) {
  return state.get_can_start_sword();
}

/**
 * \brief Implementation of state:set_can_use_sword().
 * \param state The state to update.
 * \param can_use_sword \c true to allow using the sword during this state.
 */
static void set_can_use_sword(CustomState& state, bool can_use_sword) {
  state.set_can_start_sword(can_use_sword);
}

/**
 * \brief Implementation of state:get_can_cut().
 * \param state The state to query.
 * \return \c true if destructibles can be cut during this state.
 */
static bool get_can_cut(CustomState& state) {
  return state.get_can_cut(nullptr);
}

/**
 * \brief Implementation of state:set_can_cut().
 * \param l The Lua state.
 * \param state The state to update.
 */
static void set_can_cut(lua_State* l, CustomState& state) {

  if (lua_isboolean(l, 2)) {
    bool can_cut = LuaTools::check_boolean(l, 2);
    state.set_can_cut(can_cut);
  }
  else if (lua_isfunction(l, 2)) {
    // Custom boolean function.
    const ScopedLuaRef& can_cut_callback = LuaTools::check_function(l, 2);
    state.set_can_cut(can_cut_callback);
  }
  else {
    LuaTools::type_error(l, 2, "boolean or function");
  }
}

/**
 * \brief Implementation of state:get_can_use_shield().
 * \param state The state to query.
 * \return \c true if the shield can be used during this state.
 */
static bool get_can_use_shield(CustomState& state) {
  return state.get_can_use_shield();
}

/**
 * \brief Implementation of state:set_can_use_shield().
 * \param state The state to update.
 * \param can_use_shield \c true to allow using the shield during this state.
 */
static void set_can_use_shield(CustomState& state, bool can_use_shield) {
  state.set_can_use_shield(can_use_shield);
}

/**
 * \brief Implementation of state:get_can_use_item().
 * \param l The Lua state.
 * \param state The state to query.
 * \param item_id_arg Id of the item to test, or nil to test items in general.
 * \return \c true if this item (or items in general) can be used during this state.
 */
static bool get_can_use_item(lua_State* l, CustomState& state, std::optional<std::string> item_id_arg) {

  std::string item_id;
  if (item_id_arg.has_value()) {
    item_id = *item_id_arg;
    if (!CurrentQuest::resource_exists(ResourceType::ITEM, item_id)) {
      LuaTools::arg_error(l, 2, "No such item: '" + item_id + "'");
    }
  }

  return state.get_can_start_item(item_id);
}

/**
 * \brief Implementation of state:set_can_use_item().
 * \param l The Lua state.
 * \param state The state to update.
 */
static void set_can_use_item(lua_State* l, CustomState& state) {

  std::string item_id;
  int index = 2;
  if (lua_isstring(l, 2)) {
    ++index;
    item_id = LuaTools::check_string(l, 2);
    if (!CurrentQuest::resource_exists(ResourceType::ITEM, item_id)) {
      LuaTools::arg_error(l, 2, "No such item: '" + item_id + "'");
    }
  }
  else if (!lua_isboolean(l, 2)) {
    LuaTools::type_error(l, 2, "string or boolean");
  }
  bool can_use_item = LuaTools::check_boolean(l, index);

  state.set_can_start_item(item_id, can_use_item);
}

/**
 * \brief Implementation of state:get_can_interact().
 * \param state The state to query.
 * \return \c true if interacting with the facing entity is allowed during this state.
 */
static bool get_can_interact(CustomState& state) {
  return state.get_can_interact();
}

/**
 * \brief Implementation of state:set_can_interact().
 * \param state The state to update.
 * \param can_interact \c true to allow interacting with the facing entity during this state.
 */
static void set_can_interact(CustomState& state, bool can_interact) {
  state.set_can_interact(can_interact);
}

/**
 * \brief Implementation of state:get_can_grab().
 * \param state The state to query.
 * \return \c true if grabbing is allowed during this state.
 */
static bool get_can_grab(CustomState& state) {
  return state.get_can_grab();
}

/**
 * \brief Implementation of state:set_can_grab().
 * \param state The state to update.
 * \param can_grab \c true to allow grabbing during this state.
 */
static void set_can_grab(CustomState& state, bool can_grab) {
  state.set_can_grab(can_grab);
}

/**
 * \brief Implementation of state:get_can_push().
 * \param state The state to query.
 * \return \c true if pushing is allowed during this state.
 */
static bool get_can_push(CustomState& state) {
  return state.get_can_push();
}

/**
 * \brief Implementation of state:set_can_push().
 * \param state The state to update.
 * \param can_push \c true to allow pushing during this state.
 */
static void set_can_push(CustomState& state, bool can_push) {
  state.set_can_push(can_push);
}

/**
 * \brief Implementation of state:get_pushing_delay().
 * \param state The state to query.
 * \return Delay before pushing, in milliseconds.
 */
static int get_pushing_delay(CustomState& state) {
  return state.get_pushing_delay();
}

/**
 * \brief Implementation of state:set_pushing_delay().
 * \param l The Lua state.
 * \param state The state to update.
 * \param pushing_delay The new delay before pushing, in milliseconds.
 */
static void set_pushing_delay(lua_State* l, CustomState& state, int pushing_delay) {

  if (pushing_delay < 0) {
    LuaTools::arg_error(l, 2, "Pushing delay should be positive or zero");
  }
  state.set_pushing_delay(static_cast<uint32_t>(pushing_delay));
}

/**
 * \brief Implementation of state:get_can_pick_treasure().
 * \param state The state to query.
 * \return \c true if treasures can be picked during this state.
 */
static bool get_can_pick_treasure(CustomState& state) {
  return state.get_can_pick_treasure();
}

/**
 * \brief Implementation of state:set_can_pick_treasure().
 * \param state The state to update.
 * \param can_pick_treasure \c true to allow picking treasures during this state.
 */
static void set_can_pick_treasure(CustomState& state, bool can_pick_treasure) {
  state.set_can_pick_treasure(can_pick_treasure);
}

/**
 * \brief Implementation of state:get_can_use_teletransporter().
 * \param state The state to query.
 * \return \c true if teletransporters can be used during this state.
 */
static bool get_can_use_teletransporter(CustomState& state) {
  return state.get_can_take_teletransporter();
}

/**
 * \brief Implementation of state:set_can_use_teletransporter().
 * \param state The state to update.
 * \param can_take_teletransporter \c true to allow using teletransporters during this state.
 */
static void set_can_use_teletransporter(CustomState& state, bool can_take_teletransporter) {
  state.set_can_take_teletransporter(can_take_teletransporter);
}

/**
 * \brief Implementation of state:get_can_use_switch().
 * \param state The state to query.
 * \return \c true if switches can be used during this state.
 */
static bool get_can_use_switch(CustomState& state) {
  return state.get_can_take_switch();
}

/**
 * \brief Implementation of state:set_can_use_switch().
 * \param state The state to update.
 * \param can_take_switch \c true to allow using switches during this state.
 */
static void set_can_use_switch(CustomState& state, bool can_take_switch) {
  state.set_can_take_switch(can_take_switch);
}

/**
 * \brief Implementation of state:get_can_use_stream().
 * \param state The state to query.
 * \return \c true if streams can be used during this state.
 */
static bool get_can_use_stream(CustomState& state) {
  return state.get_can_take_stream();
}

/**
 * \brief Implementation of state:set_can_use_stream().
 * \param state The state to update.
 * \param can_take_stream \c true to allow using streams during this state.
 */
static void set_can_use_stream(CustomState& state, bool can_take_stream) {
  state.set_can_take_stream(can_take_stream);
}

/**
 * \brief Implementation of state:get_can_use_stairs().
 * \param state The state to query.
 * \return \c true if stairs can be used during this state.
 */
static bool get_can_use_stairs(CustomState& state) {
  return state.get_can_take_stairs();
}

/**
 * \brief Implementation of state:set_can_use_stairs().
 * \param state The state to update.
 * \param can_take_stairs \c true to allow using stairs during this state.
 */
static void set_can_use_stairs(CustomState& state, bool can_take_stairs) {
  state.set_can_take_stairs(can_take_stairs);
}

/**
 * \brief Implementation of state:get_can_use_jumper().
 * \param state The state to query.
 * \return \c true if jumpers can be used during this state.
 */
static bool get_can_use_jumper(CustomState& state) {
  return state.get_can_take_jumper();
}

/**
 * \brief Implementation of state:set_can_use_jumper().
 * \param state The state to update.
 * \param can_take_jumper \c true to allow using jumpers during this state.
 */
static void set_can_use_jumper(CustomState& state, bool can_take_jumper) {
  state.set_can_take_jumper(can_take_jumper);
}

/**
 * \brief Implementation of state:get_jumper_delay().
 * \param state The state to query.
 * \return Delay before a jumper activates, in milliseconds.
 */
static int get_jumper_delay(CustomState& state) {
  return state.get_jumper_delay();
}

/**
 * \brief Implementation of state:set_jumper_delay().
 * \param l The Lua state.
 * \param state The state to update.
 * \param jumper_delay The new delay before a jumper activates, in milliseconds.
 */
static void set_jumper_delay(lua_State* l, CustomState& state, int jumper_delay) {

  if (jumper_delay < 0) {
    LuaTools::arg_error(l, 2, "Jumper delay should be positive or zero");
  }
  state.set_jumper_delay(static_cast<uint32_t>(jumper_delay));
}

/**
 * \brief Implementation of state:get_carried_object_action().
 * \param state The state to query.
 * \return What happens to an object carried in the previous state.
 */
static CarriedObject::Behavior get_carried_object_action(CustomState& state) {
  return state.get_previous_carried_object_behavior();
}

/**
 * \brief Implementation of state:set_carried_object_action().
 * \param state The state to update.
 * \param behavior What should happen to an object carried in the previous state.
 */
static void set_carried_object_action(CustomState& state, CarriedObject::Behavior behavior) {
  state.set_previous_carried_object_behavior(behavior);
}

/**
 * \brief Initializes the state features provided to Lua.
 */
void LuaContext::register_state_module() {

  if (!CurrentQuest::is_format_at_least({ 1, 6 })) {
    return;
  }

  // Functions of sol.state.
  const std::vector<luaL_Reg> functions = {
      { "create", LUA_TO_C_BIND(create) },
  };

  // Methods of the state type.
  const std::vector<luaL_Reg> methods = {
    { "get_description", LUA_TO_C_BIND(get_description) },
    { "set_description", LUA_TO_C_BIND(set_description) },
    { "get_entity", LUA_TO_C_BIND(get_entity) },
    { "get_map", LUA_TO_C_BIND(get_map) },
    { "get_game", LUA_TO_C_BIND(get_game) },
    { "is_started", LUA_TO_C_BIND(is_started) },
    { "is_visible", LUA_TO_C_BIND(is_visible) },
    { "set_visible", LUA_TO_C_BIND(set_visible) },
    { "get_draw_override", LUA_TO_C_BIND(get_draw_override) },
    { "set_draw_override", LUA_TO_C_BIND(set_draw_override) },
    { "get_can_control_direction", LUA_TO_C_BIND(get_can_control_direction) },
    { "set_can_control_direction", LUA_TO_C_BIND(set_can_control_direction) },
    { "get_can_control_movement", LUA_TO_C_BIND(get_can_control_movement) },
    { "set_can_control_movement", LUA_TO_C_BIND(set_can_control_movement) },
    { "set_can_traverse", LUA_TO_C_BIND(set_can_traverse) },
    { "get_can_traverse_ground", LUA_TO_C_BIND(get_can_traverse_ground) },
    { "set_can_traverse_ground", LUA_TO_C_BIND(set_can_traverse_ground) },
    { "is_gravity_enabled", LUA_TO_C_BIND(is_gravity_enabled) },
    { "set_gravity_enabled", LUA_TO_C_BIND(set_gravity_enabled) },
    { "is_affected_by_ground", LUA_TO_C_BIND(is_affected_by_ground) },
    { "set_affected_by_ground", LUA_TO_C_BIND(set_affected_by_ground) },
    { "get_can_come_from_bad_ground", LUA_TO_C_BIND(get_can_come_from_bad_ground) },
    { "set_can_come_from_bad_ground", LUA_TO_C_BIND(set_can_come_from_bad_ground) },
    { "get_can_be_hurt", LUA_TO_C_BIND(get_can_be_hurt) },
    { "set_can_be_hurt", LUA_TO_C_BIND(set_can_be_hurt) },
    { "get_can_use_sword", LUA_TO_C_BIND(get_can_use_sword) },
    { "set_can_use_sword", LUA_TO_C_BIND(set_can_use_sword) },
    { "get_can_cut", LUA_TO_C_BIND(get_can_cut) },
    { "set_can_cut", LUA_TO_C_BIND(set_can_cut) },
    { "get_can_use_shield", LUA_TO_C_BIND(get_can_use_shield) },
    { "set_can_use_shield", LUA_TO_C_BIND(set_can_use_shield) },
    { "get_can_use_item", LUA_TO_C_BIND(get_can_use_item) },
    { "set_can_use_item", LUA_TO_C_BIND(set_can_use_item) },
    { "get_can_interact", LUA_TO_C_BIND(get_can_interact) },
    { "set_can_interact", LUA_TO_C_BIND(set_can_interact) },
    { "get_can_grab", LUA_TO_C_BIND(get_can_grab) },
    { "set_can_grab", LUA_TO_C_BIND(set_can_grab) },
    { "get_can_push", LUA_TO_C_BIND(get_can_push) },
    { "set_can_push", LUA_TO_C_BIND(set_can_push) },
    { "get_pushing_delay", LUA_TO_C_BIND(get_pushing_delay) },
    { "set_pushing_delay", LUA_TO_C_BIND(set_pushing_delay) },
    { "get_can_pick_treasure", LUA_TO_C_BIND(get_can_pick_treasure) },
    { "set_can_pick_treasure", LUA_TO_C_BIND(set_can_pick_treasure) },
    { "get_can_use_teletransporter", LUA_TO_C_BIND(get_can_use_teletransporter) },
    { "set_can_use_teletransporter", LUA_TO_C_BIND(set_can_use_teletransporter) },
    { "get_can_use_switch", LUA_TO_C_BIND(get_can_use_switch) },
    { "set_can_use_switch", LUA_TO_C_BIND(set_can_use_switch) },
    { "get_can_use_stream", LUA_TO_C_BIND(get_can_use_stream) },
    { "set_can_use_stream", LUA_TO_C_BIND(set_can_use_stream) },
    { "get_can_use_stairs", LUA_TO_C_BIND(get_can_use_stairs) },
    { "set_can_use_stairs", LUA_TO_C_BIND(set_can_use_stairs) },
    { "get_can_use_jumper", LUA_TO_C_BIND(get_can_use_jumper) },
    { "set_can_use_jumper", LUA_TO_C_BIND(set_can_use_jumper) },
    { "get_jumper_delay", LUA_TO_C_BIND(get_jumper_delay) },
    { "set_jumper_delay", LUA_TO_C_BIND(set_jumper_delay) },
    { "get_carried_object_action", LUA_TO_C_BIND(get_carried_object_action) },
    { "set_carried_object_action", LUA_TO_C_BIND(set_carried_object_action) },
  };

  const std::vector<luaL_Reg> metamethods = {
      { "__gc", userdata_meta_gc },
      { "__newindex", userdata_meta_newindex_as_table },
      { "__index", userdata_meta_index_as_table }
  };

  register_type(state_module_name, functions, methods, metamethods);
}

/**
 * \brief Calls the on_started() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state The custom state that has just started.
 * \param previous_state_name Name of the previous state.
 * \param previous_state The previous state object if it was a custom one.
 */
void LuaContext::state_on_started(
    CustomState& state,
    const std::string& previous_state_name,
    CustomState* previous_state) {

  if (!userdata_has_field(state, "on_started")) {
    return;
  }

  push_state(current_l, state);
  on_started(previous_state_name, previous_state);
  lua_pop(current_l, 1);
}

/**
 * \brief Calls the on_finished() method of a custom state if it is defined.
 *
 * Also stops timers associated to the state.
 *
 * \param state The custom state that has just finished.
 * \param next_state_name Name of the next state.
 * \param next_state The next state object if it is a custom one.
 */
void LuaContext::state_on_finished(
    CustomState& state,
    const std::string& next_state_name,
    CustomState* next_state) {

  run_on_main([this, &state, next_state_name, next_state](lua_State* l) {
    push_state(l, state);
    if (userdata_has_field(state, "on_finished")) {
      on_finished(next_state_name, next_state);
    }
    remove_timers(-1);  // Stop timers associated to this state.
    lua_pop(current_l, 1);
  });
}

/**
 * \brief Calls the on_update() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 */
void LuaContext::state_on_update(CustomState& state) {

  if (!userdata_has_field(state, "on_update")) {
    return;
  }

  run_on_main([this, &state](lua_State* l) {
    push_state(l, state);
    on_update();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_suspended() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param suspended \c true if the state is suspended.
 */
void LuaContext::state_on_suspended(CustomState& state, bool suspended) {

  if (!userdata_has_field(state, "on_suspended")) {
    return;
  }
  run_on_main([this, &state, suspended](lua_State* l) {
    push_state(l, state);
    on_suspended(suspended);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_pre_draw() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param camera The camera where to draw the entity.
 */
void LuaContext::state_on_pre_draw(CustomState& state, Camera& camera) {

  if (!userdata_has_field(state, "on_pre_draw")) {
    return;
  }
  run_on_main([this, &state, &camera](lua_State* l) {
    push_state(l, state);
    on_pre_draw(camera);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_post_draw() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param camera The camera where to draw the entity.
 */
void LuaContext::state_on_post_draw(CustomState& state, Camera& camera) {

  if (!userdata_has_field(state, "on_post_draw")) {
    return;
  }
  run_on_main([this, &state, &camera](lua_State* l) {
    push_state(l, state);
    on_post_draw(camera);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_map_started() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param map The map.
 * \param destination Destination entity where the hero is placed or nullptr.
 */
void LuaContext::state_on_map_started(
    CustomState& state, Map& map, const std::shared_ptr<Destination>& destination) {

  if (!userdata_has_field(state, "on_map_started")) {
    return;
  }
  run_on_main([this, &state, &map, &destination](lua_State* l) {
    push_state(l, state);
    on_map_started(map, destination);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_map_opening_transition_finished() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param map The map.
 * \param destination Destination entity where the hero is placed or nullptr.
 */
void LuaContext::state_on_map_opening_transition_finished(
    CustomState& state, Map& map, const std::shared_ptr<Destination>& destination) {

  if (!userdata_has_field(state, "on_map_opening_transition_finished")) {
    return;
  }
  run_on_main([this, &state, &map, &destination](lua_State* l) {
    push_state(l, state);
    on_map_opening_transition_finished(map, destination);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_map_finished() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 */
void LuaContext::state_on_map_finished(CustomState& state) {

  if (!userdata_has_field(state, "on_map_finished")) {
    return;
  }
  run_on_main([this, &state](lua_State* l) {
    push_state(l, state);
    on_map_finished();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_position_changed() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param xy The new coordinates.
 * \param layer The new layer.
 */
void LuaContext::state_on_position_changed(CustomState& state, const Point& xy, int layer) {

  if (!userdata_has_field(state, "on_position_changed")) {
    return;
  }
  run_on_main([this, &state, xy, layer](lua_State* l) {
    push_state(l, state);
    on_position_changed(xy, layer);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the state_on_ground_below_changed() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param ground_below The new ground below the entity.
 */
void LuaContext::state_on_ground_below_changed(CustomState& state, Ground ground_below) {

  if (!userdata_has_field(state, "on_ground_below_changed")) {
    return;
  }

  run_on_main([this, &state, ground_below](lua_State* l){
    push_state(l, state);
    on_ground_below_changed(ground_below);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_obstacle_reached() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param movement The movement that reached an obstacle.
 */
void LuaContext::state_on_obstacle_reached(CustomState& state, Movement& movement) {

  if (!userdata_has_field(state, "on_obstacle_reached")) {
    return;
  }
  run_on_main([this, &state, &movement](lua_State* l) {
    push_state(l, state);
    on_obstacle_reached(movement);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_movement_started() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param movement The movement that has just started.
 */
void LuaContext::state_on_movement_started(CustomState& state, Movement& movement) {

  if (!userdata_has_field(state, "on_movement_started")) {
    return;
  }

  run_on_main([this, &state, &movement](lua_State* l) {
    push_state(l, state);
    on_movement_started(movement);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_movement_changed() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param movement The movement of the entity.
 */
void LuaContext::state_on_movement_changed(CustomState& state, Movement& movement) {

  if (!userdata_has_field(state, "on_movement_changed")) {
    return;
  }

  run_on_main([this, &state, &movement](lua_State* l) {
    push_state(l, state);
    on_movement_changed(movement);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_movement_finished() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 */
void LuaContext::state_on_movement_finished(CustomState& state) {

  if (!userdata_has_field(state, "on_movement_finished")) {
    return;
  }

  run_on_main([this, &state](lua_State* l) {
    push_state(l, state);
    on_movement_finished();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_attacked_enemy() method of a Lua custom state.
 *
 * Does nothing if the method is not defined.
 *
 * \param state A custom state.
 * \param The enemy that was attacked.
 * \param enemy_sprite Sprite that was attacked if any.
 * \param attack How the enemy was attacked.
 * \param reaction How the enemy reacted to the attack.
 */
void LuaContext::state_on_attacked_enemy(
    CustomState& state,
    Enemy& enemy,
    Sprite* enemy_sprite,
    EnemyAttack attack,
    const EnemyReaction::Reaction& reaction
) {
  if (!userdata_has_field(state, "on_attacked_enemy")) {
    return;
  }

  run_on_main([this, &state, &enemy, &enemy_sprite, &attack, &reaction](lua_State* l) {
    push_state(l, state);
    on_attacked_enemy(enemy, enemy_sprite, attack, reaction);
    lua_pop(l, 1);
  });
}

/**
 * \brief Notifies a Lua custom state that an input event has just occurred.
 *
 * The appropriate callback in the state is triggered if it exists.
 * Also notifies the menus of the state if the state itself does not handle the
 * event.
 *
 * \param event The input event to handle.
 * \param state A custom state.
 * \return \c true if the event was handled and should stop being propagated.
 */
bool LuaContext::state_on_input(CustomState& state, const InputEvent& event) {

  push_state(current_l, state);
  bool handled = on_input(event);
  if (!handled) {
    handled = menus_on_input(-1, event);
  }
  lua_pop(current_l, 1);
  return handled;
}

/**
 * \brief Calls the on_command_pressed() method of a Lua custom state.
 *
 * Also notifies the menus of the state if the state itself does not handle the
 * event.
 *
 * \param state A state.
 * \param command The command pressed.
 * \return \c true if the event was handled and should stop being propagated.
 */
bool LuaContext::state_on_command(CustomState& state, const ControlEvent& event) {

  bool handled = false;
  push_state(current_l, state);
  if (userdata_has_field(state, event.event_name())) {
    handled = on_command(event);
  }
  if (!handled) {
    handled = menus_on_command(-1, event);
  }
  lua_pop(current_l, 1);
  return handled;
}

}
