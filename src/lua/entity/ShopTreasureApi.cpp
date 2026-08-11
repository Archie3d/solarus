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
#include "solarus/core/CurrentQuest.h"
#include "solarus/core/Equipment.h"
#include "solarus/core/EquipmentItem.h"
#include "solarus/core/Game.h"
#include "solarus/core/Savegame.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/Hero.h"
#include "solarus/entities/ShopTreasure.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type shop treasure.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is a shop treasure.
 */
bool LuaContext::is_shop_treasure(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::SHOP_TREASURE));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * shop treasure and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The shop treasure.
 */
std::shared_ptr<ShopTreasure> LuaContext::check_shop_treasure(lua_State* l, int index) {
  return std::static_pointer_cast<ShopTreasure>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::SHOP_TREASURE)
  ));
}

/**
 * \brief Pushes a shop treasure userdata onto the stack.
 * \param l A Lua context.
 * \param shop_treasure A shop treasure.
 */
void LuaContext::push_shop_treasure(lua_State* l, ShopTreasure& shop_treasure) {
  push_userdata(l, shop_treasure);
}

/**
 * \brief Notifies Lua that the hero interacts with a shop treasure.
 *
 * Lua then manages the dialogs shown to the player.
 *
 * \param shop_treasure A shop treasure.
 */
void LuaContext::notify_shop_treasure_interaction(ShopTreasure& shop_treasure, Hero& /*hero*/) {

  push_shop_treasure(current_l, shop_treasure);
  lua_pushcclosure(current_l, l_shop_treasure_description_dialog_finished, 1);
  const ScopedLuaRef& callback_ref = create_ref();

  shop_treasure.get_game().start_dialog(
      shop_treasure.get_dialog_id(),
      ScopedLuaRef(),
      callback_ref
  );
}

/**
 * \brief Callback function executed after the description dialog of
 * a shop treasure.
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::l_shop_treasure_description_dialog_finished(lua_State* l) {

  return state_boundary_handle(l, [&] {

    // The description message has just finished.
    // The shop treasure is the first upvalue.
    ShopTreasure& shop_treasure = *check_shop_treasure(l, lua_upvalueindex(1));
    Game& game = shop_treasure.get_game();

    if (shop_treasure.is_being_removed()) {
      // The shop treasure was removed during the dialog.
      return 0;
    }

    lua_pushinteger(l, shop_treasure.get_price());
    const ScopedLuaRef& price_ref = LuaTools::create_ref(l);

    push_shop_treasure(l, shop_treasure);
    lua_pushcclosure(l, l_shop_treasure_question_dialog_finished, 1);
    ScopedLuaRef callback_ref = LuaTools::create_ref(l);

    game.start_dialog("_shop.question", price_ref, callback_ref);

    return 0;
  });
}

/**
 * \brief Callback function executed after the question dialog of
 * a shop treasure.
 * \param l The Lua context that is calling this function.
 * \return Number of values to return to Lua.
 */
int LuaContext::l_shop_treasure_question_dialog_finished(lua_State* l) {

  return state_boundary_handle(l, [&] {
    LuaContext& lua_context = get();

    // The "do you want to buy?" question has just been displayed.
    // The shop treasure is the first upvalue.
    ShopTreasure& shop_treasure = *check_shop_treasure(l, lua_upvalueindex(1));

    if (shop_treasure.is_being_removed()) {
      // The shop treasure was removed during the dialog.
      return 0;
    }

    // The first parameter is the answer.
    bool wants_to_buy = lua_isboolean(l, 1) && lua_toboolean(l, 1);

    Game& game = shop_treasure.get_game();
    if (wants_to_buy) {

      // The player wants to buy the item.
      Equipment& equipment = game.get_equipment();
      const Treasure& treasure = shop_treasure.get_treasure();
      EquipmentItem& item = treasure.get_item(equipment);

      if (!treasure.is_obtainable(equipment)) {
        // This treasure is not allowed.
        if (!shop_treasure.get_cannot_buy_sound_id().empty()) {
          Sound::play_on_map(shop_treasure.get_cannot_buy_sound_id());
        }
      }
      else if (equipment.get_money() < shop_treasure.get_price()) {
        // Not enough money.
        if (!shop_treasure.get_cannot_buy_sound_id().empty()) {
          Sound::play_on_map(shop_treasure.get_cannot_buy_sound_id());
        }
        game.start_dialog("_shop.not_enough_money", ScopedLuaRef(), ScopedLuaRef());
      }
      else if (item.has_amount() && item.get_amount() >= item.get_max_amount()) {
        // The player already has the maximum amount of this item.
        if (!shop_treasure.get_cannot_buy_sound_id().empty()) {
          Sound::play_on_map(shop_treasure.get_cannot_buy_sound_id());
        }
        game.start_dialog("_shop.amount_full", ScopedLuaRef(), ScopedLuaRef());
      }
      else {

        bool can_buy = lua_context.shop_treasure_on_buying(shop_treasure);
        if (can_buy) {

          // Give the treasure.
          equipment.remove_money(shop_treasure.get_price());

          game.get_hero()->start_treasure(treasure, ScopedLuaRef());
          if (treasure.is_saved()) {
            shop_treasure.remove_from_map();
            game.get_savegame().set_boolean(treasure.get_savegame_variable(), true);
          }
          lua_context.shop_treasure_on_bought(shop_treasure);
        }
      }
    }
    return 0;
  });
}

/**
 * \brief Implementation of shop_treasure:get_cannot_buy_sound().
 */
static std::optional<std::string> get_cannot_buy_sound(ShopTreasure& shop_treasure) {
  const std::string& sound_id = shop_treasure.get_cannot_buy_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of shop_treasure:set_cannot_buy_sound().
 */
static void set_cannot_buy_sound(ShopTreasure& shop_treasure, std::optional<std::string> sound_id_arg) {
  shop_treasure.set_cannot_buy_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of shop_treasure:get_treasure().
 */
static LuaBind::OnStack get_treasure(lua_State* l, ShopTreasure& shop_treasure) {
  const Treasure& treasure = shop_treasure.get_treasure();

  LuaContext::push_item(l, treasure.get_item(shop_treasure.get_game().get_equipment()));
  lua_pushinteger(l, treasure.get_variant());
  if (!treasure.is_saved()) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_string(l, treasure.get_savegame_variable());
  }
  return { 3 };
}

/**
 * \brief Implementation of shop_treasure:get_price().
 */
static int get_price(ShopTreasure& shop_treasure) {
  return shop_treasure.get_price();
}

/**
 * \brief Implementation of shop_treasure:get_price_font().
 */
static std::optional<std::string> get_price_font(ShopTreasure& shop_treasure) {
  const std::string& font = shop_treasure.get_price_font_id();
  return font.empty() ? std::nullopt : std::make_optional(font);
}

/**
 * \brief Implementation of shop_treasure:get_dialog_id().
 */
static const std::string& get_dialog_id(ShopTreasure& shop_treasure) {
  return shop_treasure.get_dialog_id();
}

/**
 * \brief Calls the on_buying() method of a Lua shop treasure.
 *
 * Does nothing if the method is not defined.
 *
 * \param shop_treasure A shop treasure.
 * \return \c true if the player is allowed to buy the treasure.
 */
bool LuaContext::shop_treasure_on_buying(ShopTreasure& shop_treasure) {

  if (!userdata_has_field(shop_treasure, "on_buying")) {
    return true;
  }

  //TODO make this on main
  check_callback_thread();

  push_shop_treasure(current_l, shop_treasure);
  bool result = on_buying();
  lua_pop(current_l, 1);
  return result;
}

/**
 * \brief Calls the on_bought() method of a Lua shop treasure.
 *
 * Does nothing if the method is not defined.
 *
 * \param shop_treasure A shop treasure.
 */
void LuaContext::shop_treasure_on_bought(ShopTreasure& shop_treasure) {

  if (!userdata_has_field(shop_treasure, "on_bought")) {
    return;
  }

  run_on_main([this, &shop_treasure](lua_State* l){
    push_shop_treasure(l, shop_treasure);
    on_bought();
    lua_pop(l, 1);
  });
}

/**
 * \brief Registers the shop treasure entity type in Lua.
 * \param common_methods Methods common to all entities.
 * \param metamethods Metamethods common to all entities.
 */
void LuaContext::register_shop_treasure_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> shop_treasure_methods = {};

  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    shop_treasure_methods.insert(shop_treasure_methods.end(), {
      { "get_cannot_buy_sound", LUA_TO_C_BIND(get_cannot_buy_sound) },
      { "set_cannot_buy_sound", LUA_TO_C_BIND(set_cannot_buy_sound) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 1 })) {
    shop_treasure_methods.insert(shop_treasure_methods.end(), {
      { "get_treasure", LUA_TO_C_BIND(get_treasure) },
      { "get_price", LUA_TO_C_BIND(get_price) },
      { "get_price_font", LUA_TO_C_BIND(get_price_font) },
      { "get_dialog_id", LUA_TO_C_BIND(get_dialog_id) },
    });
  }

  shop_treasure_methods.insert(shop_treasure_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::SHOP_TREASURE),
      {},
      shop_treasure_methods,
      metamethods
  );
}

}  // namespace Solarus
