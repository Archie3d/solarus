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
#include "solarus/core/Debug.h"
#include "solarus/core/Equipment.h"
#include "solarus/core/EquipmentItem.h"
#include "solarus/core/EquipmentItemUsage.h"
#include "solarus/core/Game.h"
#include "solarus/core/Map.h"
#include "solarus/entities/Entities.h"
#include "solarus/entities/Hero.h"
#include "solarus/entities/Pickable.h"
#include "solarus/graphics/Sprite.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include "solarus/movements/Movement.h"

namespace Solarus {

static std::string get_name(EquipmentItem& item) {
  return item.get_name();
}

static LuaBind::OnStack get_game(lua_State* l, EquipmentItem& item) {
  LuaContext::push_game(l, item.get_savegame());
  return { 1 };
}

static LuaBind::OnStack get_map(lua_State* l, EquipmentItem& item) {
  Game* game = item.get_game();
  if (game != nullptr) {
    LuaContext::push_map(l, game->get_default_map());
  }
  else {
    lua_pushnil(l);
  }
  return { 1 };
}

static std::optional<std::string> get_savegame_variable(EquipmentItem& item) {
  const std::string& var = item.get_savegame_variable();
  if (var.empty()) {
    return std::nullopt;
  }
  return var;
}

static void set_savegame_variable(lua_State* l, EquipmentItem& item, std::optional<std::string> savegame_variable) {
  const std::string var = savegame_variable.value_or("");
  if (!var.empty() && !LuaTools::is_valid_lua_identifier(var)) {
    LuaTools::arg_error(l, 2,
        std::string("savegame variable identifier expected, got '") + var + "'");
  }
  item.set_savegame_variable(var);
}

static std::optional<std::string> get_amount_savegame_variable(EquipmentItem& item) {
  const std::string& var = item.get_amount_savegame_variable();
  if (var.empty()) {
    return std::nullopt;
  }
  return var;
}

static void set_amount_savegame_variable(lua_State* l, EquipmentItem& item, std::optional<std::string> amount_savegame_variable) {
  const std::string var = amount_savegame_variable.value_or("");
  if (!var.empty() && !LuaTools::is_valid_lua_identifier(var)) {
    LuaTools::arg_error(l, 2,
        std::string("savegame variable identifier expected, got '") + var + "'");
  }
  item.set_amount_savegame_variable(var);
}

static bool is_obtainable(EquipmentItem& item) {
  return item.is_obtainable();
}

static void set_obtainable(EquipmentItem& item, std::optional<bool> obtainable) {
  item.set_obtainable(obtainable.value_or(true));
}

static bool is_assignable(EquipmentItem& item) {
  return item.is_assignable();
}

static void set_assignable(EquipmentItem& item, std::optional<bool> assignable) {
  item.set_assignable(assignable.value_or(true));
}

static bool is_being_used(EquipmentItem& item) {
  return item.is_being_used();
}

static bool get_can_disappear(EquipmentItem& item) {
  return item.get_can_disappear();
}

static void set_can_disappear(EquipmentItem& item, std::optional<bool> can_disappear) {
  item.set_can_disappear(can_disappear.value_or(true));
}

static bool get_brandish_when_picked(EquipmentItem& item) {
  return item.get_brandish_when_picked();
}

static void set_brandish_when_picked(EquipmentItem& item, std::optional<bool> brandish_when_picked) {
  item.set_brandish_when_picked(brandish_when_picked.value_or(true));
}

static std::optional<std::string> get_shadow(EquipmentItem& item) {
  const std::string& shadow = item.get_shadow();
  if (shadow.empty()) {
    return std::nullopt;
  }
  return shadow;
}

static void set_shadow(EquipmentItem& item, std::optional<std::string> shadow) {
  item.set_shadow(shadow.value_or(""));
}

static std::optional<std::string> get_sound_when_picked(EquipmentItem& item) {
  const std::string& sound = item.get_sound_when_picked();
  if (sound.empty()) {
    return std::nullopt;
  }
  return sound;
}

static void set_sound_when_picked(EquipmentItem& item, std::optional<std::string> sound) {
  item.set_sound_when_picked(sound.value_or(""));
}

static std::optional<std::string> get_sound_when_brandished(EquipmentItem& item) {
  const std::string& sound = item.get_sound_when_brandished();
  if (sound.empty()) {
    return std::nullopt;
  }
  return sound;
}

static void set_sound_when_brandished(EquipmentItem& item, std::optional<std::string> sound) {
  item.set_sound_when_brandished(sound.value_or(""));
}

static bool has_variant(EquipmentItem& item, std::optional<int> variant) {
  return item.get_variant() >= variant.value_or(1);
}

static int get_variant(lua_State* l, EquipmentItem& item) {
  if (!item.is_saved()) {
    LuaTools::error(l, std::string("Item '") + item.get_name() + "' is not saved");
  }
  return item.get_variant();
}

static void set_variant(lua_State* l, EquipmentItem& item, int variant) {
  if (!item.is_saved()) {
    LuaTools::error(l, std::string("Item '") + item.get_name() + "' is not saved");
  }
  item.set_variant(variant);
}

static bool has_amount(lua_State* l, EquipmentItem& item) {
  if (lua_gettop(l) >= 2) {
    int amount = LuaTools::check_int(l, 2);
    if (!item.has_amount()) {
      LuaTools::error(l, std::string("Item '") + item.get_name() + "' has no amount");
    }
    return item.get_amount() >= amount;
  }
  return item.has_amount();
}

static std::optional<int> get_amount(EquipmentItem& item) {
  if (!item.has_amount()) {
    return std::nullopt;
  }
  return item.get_amount();
}

static void set_amount(lua_State* l, EquipmentItem& item, int amount) {
  if (!item.has_amount()) {
    LuaTools::error(l, std::string("Item '") + item.get_name() + "' has no amount");
  }
  item.set_amount(amount);
}

static void add_amount(lua_State* l, EquipmentItem& item, int amount) {
  if (!item.has_amount()) {
    LuaTools::error(l, std::string("Item '") + item.get_name() + "' has no amount");
  }
  if (amount < 0) {
    LuaTools::arg_error(l, 2, "Invalid amount value: must be positive or zero");
  }
  item.set_amount(item.get_amount() + amount);
}

static void remove_amount(lua_State* l, EquipmentItem& item, int amount) {
  if (!item.has_amount()) {
    LuaTools::error(l, std::string("Item '") + item.get_name() + "' has no amount");
  }
  if (amount < 0) {
    LuaTools::arg_error(l, 2, "Invalid amount value: must be positive or zero");
  }
  item.set_amount(item.get_amount() - amount);
}

static int get_max_amount(lua_State* l, EquipmentItem& item) {
  if (!item.has_amount()) {
    LuaTools::error(l, std::string("Item '") + item.get_name() + "' has no amount");
  }
  return item.get_max_amount();
}

static void set_max_amount(lua_State* l, EquipmentItem& item, int max_amount) {
  if (!item.has_amount()) {
    LuaTools::error(l, std::string("Item '") + item.get_name() + "' has no amount");
  }
  if (max_amount < 0) {
    LuaTools::arg_error(l, 2, "Invalid amount value: must be positive or zero");
  }
  item.set_max_amount(max_amount);
}

static void set_finished(EquipmentItem& item) {
  Hero& hero = *item.get_equipment().get_hero();
  if (hero.is_using_item()) {  // Do nothing if the script has already changed the hero's state.
    EquipmentItemUsage& item_usage = hero.get_item_being_used();
    item_usage.set_finished();
  }
}

/**
 * Name of the Lua table representing the item module.
 */
const std::string LuaContext::item_module_name = "sol.item";

/**
 * \brief Initializes the item features provided to Lua.
 */
void LuaContext::register_item_module() {

  const std::vector<luaL_Reg> methods = {
      { "get_name", LUA_TO_C_BIND(get_name) },
      { "get_game", LUA_TO_C_BIND(get_game) },
      { "get_map", LUA_TO_C_BIND(get_map) },
      { "get_savegame_variable", LUA_TO_C_BIND(get_savegame_variable) },
      { "set_savegame_variable", LUA_TO_C_BIND(set_savegame_variable) },
      { "get_amount_savegame_variable", LUA_TO_C_BIND(get_amount_savegame_variable) },
      { "set_amount_savegame_variable", LUA_TO_C_BIND(set_amount_savegame_variable) },
      { "is_obtainable", LUA_TO_C_BIND(is_obtainable) },
      { "set_obtainable", LUA_TO_C_BIND(set_obtainable) },
      { "is_assignable", LUA_TO_C_BIND(is_assignable) },
      { "set_assignable", LUA_TO_C_BIND(set_assignable) },
      { "is_being_used", LUA_TO_C_BIND(is_being_used) },
      { "get_can_disappear", LUA_TO_C_BIND(get_can_disappear) },
      { "set_can_disappear", LUA_TO_C_BIND(set_can_disappear) },
      { "get_brandish_when_picked", LUA_TO_C_BIND(get_brandish_when_picked) },
      { "set_brandish_when_picked", LUA_TO_C_BIND(set_brandish_when_picked) },
      { "get_shadow", LUA_TO_C_BIND(get_shadow) },
      { "set_shadow", LUA_TO_C_BIND(set_shadow) },
      { "get_sound_when_picked", LUA_TO_C_BIND(get_sound_when_picked) },
      { "set_sound_when_picked", LUA_TO_C_BIND(set_sound_when_picked) },
      { "get_sound_when_brandished", LUA_TO_C_BIND(get_sound_when_brandished) },
      { "set_sound_when_brandished", LUA_TO_C_BIND(set_sound_when_brandished) },
      { "has_variant", LUA_TO_C_BIND(has_variant) },
      { "get_variant", LUA_TO_C_BIND(get_variant) },
      { "set_variant", LUA_TO_C_BIND(set_variant) },
      { "has_amount", LUA_TO_C_BIND(has_amount) },
      { "get_amount", LUA_TO_C_BIND(get_amount) },
      { "set_amount", LUA_TO_C_BIND(set_amount) },
      { "add_amount", LUA_TO_C_BIND(add_amount) },
      { "remove_amount", LUA_TO_C_BIND(remove_amount) },
      { "get_max_amount", LUA_TO_C_BIND(get_max_amount) },
      { "set_max_amount", LUA_TO_C_BIND(set_max_amount) },
      { "set_finished", LUA_TO_C_BIND(set_finished) }
  };

  const std::vector<luaL_Reg> metamethods = {
      { "__gc", userdata_meta_gc },
      { "__newindex", userdata_meta_newindex_as_table },
      { "__index", userdata_meta_index_as_table },
  };

  register_type(item_module_name, {}, methods, metamethods);
}

/**
 * \brief Returns whether a value is a userdata of type item.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return true if the value at this index is an item.
 */
bool LuaContext::is_item(lua_State* l, int index) {
  return is_userdata(l, index, item_module_name);
}

/**
 * \brief Checks that the userdata at the specified index of the stack is an
 * equipment item and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The equipment item.
 */
std::shared_ptr<EquipmentItem> LuaContext::check_item(lua_State* l, int index) {
  return std::static_pointer_cast<EquipmentItem>(check_userdata(
      l, index, item_module_name
  ));
}

/**
 * \brief Pushes an equipment item userdata onto the stack.
 * \param l A Lua context.
 * \param item An item.
 */
void LuaContext::push_item(lua_State* l, EquipmentItem& item) {

  push_userdata(l, item);
}

/**
 * \brief Calls the on_started() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 */
void LuaContext::item_on_started(EquipmentItem& item) {

  if (!userdata_has_field(item, "on_started")) {
    return;
  }
  run_on_main([this,&item](lua_State* l){
    push_item(l, item);
    on_started();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_finished() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 */
void LuaContext::item_on_finished(EquipmentItem& item) {
  run_on_main([this,&item](lua_State* l){
    push_item(l, item);
    if (userdata_has_field(item, "on_finished")) {
      on_finished();
    }
    remove_timers(-1);  // Stop timers and menus associated to this item.
    remove_menus(-1);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_update() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 */
void LuaContext::item_on_update(EquipmentItem& item) {

  // This particular method is tried so often that we want to save optimize
  // the std::string construction.
  static const std::string method_name = "on_update";
  if (!userdata_has_field(item, method_name)) {
    return;
  }
  run_on_main([this,&item](lua_State* l){
    push_item(l, item);
    on_update();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_suspended() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param suspended true if the game is suspended.
 */
void LuaContext::item_on_suspended(EquipmentItem& item, bool suspended) {

  if (!userdata_has_field(item, "on_suspended")) {
    return;
  }
  run_on_main([this,&item,suspended](lua_State* l){
    push_item(l, item);
    on_suspended(suspended);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_created() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 */
void LuaContext::item_on_created(EquipmentItem& item) {

  if (!userdata_has_field(item, "on_created")) {
    return;
  }
  run_on_main([this,&item](lua_State* l){
    push_item(l, item);
    on_created();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_map_changed() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param map A map.
 */
void LuaContext::item_on_map_changed(EquipmentItem& item, Map& map, Camera& camera) {

  if (!userdata_has_field(item, "on_map_changed")) {
    return;
  }
  run_on_main([this,&item,&map,&camera](lua_State* l){
    push_item(l, item);
    on_map_changed(map, camera);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_pickable_created() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param pickable The instance of pickable item that has just appeared.
 */
void LuaContext::item_on_pickable_created(EquipmentItem& item,
    Pickable& pickable) {

  if (!userdata_has_field(item, "on_pickable_created")) {
    return;
  }

  run_on_main([this,&item,&pickable](lua_State* l){
    push_item(l, item);
    on_pickable_created(pickable);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_obtaining() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param treasure The treasure being obtained.
 */
void LuaContext::item_on_obtaining(EquipmentItem& item, const Treasure& treasure) {

  if (!userdata_has_field(item, "on_obtaining")) {
    return;
  }
  run_on_main([this,&item,&treasure](lua_State* l){
    push_item(l, item);
    on_obtaining(treasure);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_obtained() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param treasure The treasure just obtained.
 */
void LuaContext::item_on_obtained(EquipmentItem& item, const Treasure& treasure) {

  if (!userdata_has_field(item, "on_obtained")) {
    return;
  }
  run_on_main([this,&item,&treasure](lua_State* l){
    push_item(l, item);
    on_obtained(treasure);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_variant_changed() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param variant The possession state.
 */
void LuaContext::item_on_variant_changed(EquipmentItem& item, int variant) {

  if (!userdata_has_field(item, "on_variant_changed")) {
    return;
  }
  run_on_main([this,&item,variant](lua_State* l){
    push_item(l, item);
    on_variant_changed(variant);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_amount_changed() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param amount The amount of this item.
 */
void LuaContext::item_on_amount_changed(EquipmentItem& item, int amount) {

  if (!userdata_has_field(item, "on_amount_changed")) {
    return;
  }
  run_on_main([this,&item,amount](lua_State* l){
    push_item(l, item);
    on_amount_changed(amount);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_using() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param hero The hero that uses this item.
 */
void LuaContext::item_on_using(EquipmentItem& item, Hero& hero) {

  if (!userdata_has_field(item, "on_using")) {
    return;
  }
  run_on_main([this, &item, &hero](lua_State* l) {
    push_item(l, item);
    on_using(hero);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_ability_used() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param ability The ability just used.
 * \param hero The hero that uses the ability.
 */
void LuaContext::item_on_ability_used(EquipmentItem& item, Ability ability, Hero& hero) {

  if (!userdata_has_field(item, "on_ability_used")) {
    return;
  }
  run_on_main([this, &item, ability, &hero](lua_State* l){
    push_item(l, item);
    on_ability_used(ability, hero);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_npc_interaction() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param npc An NPC.
 */
void LuaContext::item_on_npc_interaction(EquipmentItem& item, Npc& npc) {

  if (!userdata_has_field(item, "on_npc_interaction")) {
    return;
  }
  run_on_main([this,&item,&npc](lua_State* l){
    push_item(l, item);
    on_npc_interaction(npc);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_npc_interaction_item() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item The equipment item linked to the NPC.
 * \param npc An NPC.
 * \param item_used The equipment item used.
 * \return true if an interaction occurred.
 */
bool LuaContext::item_on_npc_interaction_item(EquipmentItem& item, Npc& npc,
    EquipmentItem& item_used) {

  if (!userdata_has_field(item, "on_npc_interaction_item")) {
    return false;
  }

  //TODO make this on main

  push_item(current_l, item);
  bool result = on_npc_interaction_item(npc, item_used);
  lua_pop(current_l, 1);
  return result;
}

/**
 * \brief Calls the on_npc_collision_fire() method of a Lua equipment item.
 *
 * Does nothing if the method is not defined.
 *
 * \param item An equipment item.
 * \param npc An NPC.
 */
void LuaContext::item_on_npc_collision_fire(EquipmentItem& item, Npc& npc) {

  if (!userdata_has_field(item, "on_npc_collision_fire")) {
    return;
  }
  run_on_main([this,&item,&npc](lua_State* l){
    push_item(l, item);
    on_npc_collision_fire(npc);
    lua_pop(l, 1);
  });
}

}
