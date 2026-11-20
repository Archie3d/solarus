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
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include "solarus/entities/Block.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type block.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a block.
 */
bool LuaContext::is_block(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::BLOCK));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * block and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The block.
 */
std::shared_ptr<Block> LuaContext::check_block(lua_State* l, int index) {
  return std::static_pointer_cast<Block>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::BLOCK)
  ));
}

/**
 * \brief Pushes a block userdata onto the stack.
 * \param l A Lua context.
 * \param block A block.
 */
void LuaContext::push_block(lua_State* l, Block& block) {
  push_userdata(l, block);
}

// Methods:

namespace methods {

/**
 * \brief Implementation of block:reset().
 * \param block The block to reset.
 */
static void reset(Block& block) {
  block.reset();
}

/**
 * \brief Implementation of block:is_pushable().
 * \param block The block to query.
 * \return \c true if the block is pushable.
 */
static bool is_pushable(Block& block) {
  return block.is_pushable();
}

/**
 * \brief Implementation of block:set_pushable().
 * \param block The block to update.
 * \param pushable_arg Whether to make the block pushable, or nullopt which becomes true.
 */
static void set_pushable(Block& block, std::optional<bool> pushable_arg) {
  block.set_pushable(pushable_arg.value_or(true));
}

/**
 * \brief Implementation of block:is_pullable().
 * \param block The block to query.
 * \return \c true if the block is pullable.
 */
static bool is_pullable(Block& block) {
  return block.is_pullable();
}

/**
 * \brief Implementation of block:set_pullable().
 * \param block The block to update.
 * \param pullable_arg Whether to make the block pullable, or nullopt which becomes true.
 */
static void set_pullable(Block& block, std::optional<bool> pullable_arg) {
  block.set_pullable(pullable_arg.value_or(true));
}

/**
 * \brief Implementation of block:get_max_moves().
 * \param block The block to query.
 * \return The maximum number of moves, or nullopt if unlimited.
 */
static std::optional<int> get_max_moves(Block& block) {
  const int max_moves = block.get_max_moves();
  return (max_moves == -1) ? std::nullopt : std::make_optional(max_moves);
}

/**
 * \brief Implementation of block:set_max_moves().
 * Keeps lua_State* to validate the sign of the argument.
 */
static void set_max_moves(lua_State* l, Block& block) {
  if (lua_type(l, 2) != LUA_TNUMBER && lua_type(l, 2) != LUA_TNIL) {
    LuaTools::type_error(l, 2, "number or nil");
  }
  if (lua_isnumber(l, 2)) {
    const int max_moves = LuaTools::check_int(l, 2);
    if (max_moves < 0) {
      LuaTools::arg_error(l, 2, "max_moves should be 0, positive or nil");
    }
    block.set_max_moves(max_moves);
  }
  else {
    // nil means no maximum (-1 in C++).
    block.set_max_moves(-1);
  }
}

/**
 * \brief Implementation of block:get_direction().
 * \param block The block to query.
 * \return The current direction, or nullopt if any direction is allowed.
 */
static std::optional<int> get_direction(Block& block) {
  const int direction = block.get_direction();
  return (direction == -1) ? std::nullopt : std::make_optional(direction);
}

/**
 * \brief Implementation of block:get_required_push_ability().
 * \param block The block to query.
 * \return The level of the "push" ability required to push this block.
 */
static int get_required_push_ability(Block& block) {
  return block.get_required_push_ability();
}

/**
 * \brief Implementation of block:set_required_push_ability().
 * \param block The block to update.
 * \param required_push_ability The level of the "push" ability required to push this block.
 */
static void set_required_push_ability(Block& block, int required_push_ability) {
  block.set_required_push_ability(required_push_ability);
}

/**
 * \brief Implementation of block:get_maximum_moves() (deprecated).
 * \param context The Lua context.
 * \param block The block to query.
 * \return The maximum number of moves, or nullopt if unlimited.
 */
static std::optional<int> get_maximum_moves(LuaContext& context, Block& block) {
  context.warning_deprecated_removal(
      { 1, 6 },
      { 2, 4 },
      "block:get_maximum_moves()",
      "Use block:get_max_moves() instead.");
  const int max_moves = block.get_max_moves();
  return (max_moves == -1) ? std::nullopt : std::make_optional(max_moves);
}

/**
 * \brief Implementation of block:set_maximum_moves() (deprecated).
 * Keeps LuaContext& for the deprecation warning and derives lua_State* from it.
 */
static void set_maximum_moves(LuaContext& context, Block& block) {
  context.warning_deprecated_removal(
      { 1, 6 },
      { 2, 4 },
      "block:set_maximum_moves()",
      "Use block:set_max_moves() instead.");
  lua_State* l = context.get_internal_state();
  if (lua_type(l, 2) != LUA_TNUMBER && lua_type(l, 2) != LUA_TNIL) {
    LuaTools::type_error(l, 2, "number or nil");
  }
  if (lua_isnumber(l, 2)) {
    const int max_moves = LuaTools::check_int(l, 2);
    if (max_moves < 0) {
      LuaTools::arg_error(l, 2, "max_moves should be 0, positive or nil");
    }
    block.set_max_moves(max_moves);
  }
  else {
    block.set_max_moves(-1);
  }
}

/**
 * \brief Implementation of block:get_moving_sound().
 * \param block The block to query.
 * \return The moving sound id, or nullopt if none.
 */
static std::optional<std::string> get_moving_sound(Block& block) {
  const std::string& sound_id = block.get_moving_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of block:set_moving_sound().
 * \param block The block to update.
 * \param sound_id_arg The moving sound id, or nullopt to remove it.
 */
static void set_moving_sound(Block& block, std::optional<std::string> sound_id_arg) {
  block.set_moving_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of block:get_falling_sound().
 * \param block The block to query.
 * \return The falling sound id, or nullopt if none.
 */
static std::optional<std::string> get_falling_sound(Block& block) {
  const std::string& sound_id = block.get_falling_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of block:set_falling_sound().
 * \param block The block to update.
 * \param sound_id_arg The falling sound id, or nullopt to remove it.
 */
static void set_falling_sound(Block& block, std::optional<std::string> sound_id_arg) {
  block.set_falling_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of block:get_sinking_sound().
 * \param block The block to query.
 * \return The sinking sound id, or nullopt if none.
 */
static std::optional<std::string> get_sinking_sound(Block& block) {
  const std::string& sound_id = block.get_sinking_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of block:set_sinking_sound().
 * \param block The block to update.
 * \param sound_id_arg The sinking sound id, or nullopt to remove it.
 */
static void set_sinking_sound(Block& block, std::optional<std::string> sound_id_arg) {
  block.set_sinking_sound_id(sound_id_arg.value_or(""));
}

} // namespace methods

// Events:

namespace events {

/**
 * \brief Implementation of block:on_moving().
 */
static bool on_moving(LuaContext& ctx, Block& block) {
  return ctx.call_lua_event("on_moving", block);
}

/**
 * \brief Implementation of block:on_moved().
 */
static bool on_moved(LuaContext& ctx, Block& block) {
  return ctx.call_lua_event("on_moved", block);
}

} // namespace events

/**
 * \brief Registers the block entity type in Lua.
 * \param common_methods Methods common to all entities.
 * \param metamethods Metamethods common to all entities.
 */
void LuaContext::register_block_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> block_methods = {
    { "reset", LUA_TO_C_BIND(methods::reset) },
    { "is_pushable", LUA_TO_C_BIND(methods::is_pushable) },
    { "set_pushable", LUA_TO_C_BIND(methods::set_pushable) },
    { "is_pullable", LUA_TO_C_BIND(methods::is_pullable) },
    { "set_pullable", LUA_TO_C_BIND(methods::set_pullable) },
    { "get_maximum_moves", LUA_TO_C_BIND(methods::get_maximum_moves) },
    { "set_maximum_moves", LUA_TO_C_BIND(methods::set_maximum_moves) },
  };

  std::vector<EntityEventReg> block_events = {
    { "on_moving", C_TO_LUA_BIND(events::on_moving) },
    { "on_moved", C_TO_LUA_BIND(events::on_moved) },
  };

  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    block_methods.insert(block_methods.end(), {
      { "get_max_moves", LUA_TO_C_BIND(methods::get_max_moves) },
      { "set_max_moves", LUA_TO_C_BIND(methods::set_max_moves) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    block_methods.insert(block_methods.end(), {
      { "get_direction", LUA_TO_C_BIND(methods::get_direction) },
      { "get_moving_sound", LUA_TO_C_BIND(methods::get_moving_sound) },
      { "set_moving_sound", LUA_TO_C_BIND(methods::set_moving_sound) },
      { "get_falling_sound", LUA_TO_C_BIND(methods::get_falling_sound) },
      { "set_falling_sound", LUA_TO_C_BIND(methods::set_falling_sound) },
      { "get_sinking_sound", LUA_TO_C_BIND(methods::get_sinking_sound) },
      { "set_sinking_sound", LUA_TO_C_BIND(methods::set_sinking_sound) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    block_methods.insert(block_methods.end(), {
      { "get_required_push_ability", LUA_TO_C_BIND(methods::get_required_push_ability) },
      { "set_required_push_ability", LUA_TO_C_BIND(methods::set_required_push_ability) },
    });
  }

  block_methods.insert(block_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::BLOCK),
    {},
    block_methods,
    metamethods
  );

  register_entity_events(EntityType::BLOCK, block_events);
}

}  // namespace Solarus
