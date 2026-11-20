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
#include "solarus/audio/AudioContext.h"
#include "solarus/core/AbilityInfo.h"
#include "solarus/core/CurrentQuest.h"
#include "solarus/core/Debug.h"
#include "solarus/core/Equipment.h"
#include "solarus/core/EquipmentItem.h"
#include "solarus/core/Game.h"
#include "solarus/core/MainLoop.h"
#include "solarus/core/QuestFiles.h"
#include "solarus/core/Savegame.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

/**
 * Name of the Lua table representing the game module.
 */
const std::string LuaContext::game_module_name = "sol.game";

static void add_audio_effect(lua_State* l) {
  lua_remove(l, 1);  // Remove self (the game object) from the stack.
  auto context = AudioContext::get_context(AudioContext::GAME);
  LuaContext::lua_add_audio_effect(l, *context);
}

static void set_audio_effect(lua_State* l) {
  lua_remove(l, 1);  // Remove self (the game object) from the stack.
  auto context = AudioContext::get_context(AudioContext::GAME);
  LuaContext::lua_set_audio_effect(l, *context);
}

static void remove_audio_effect(lua_State* l) {
  lua_remove(l, 1);  // Remove self (the game object) from the stack.
  auto context = AudioContext::get_context(AudioContext::GAME);
  LuaContext::lua_remove_audio_effect(l, *context);
}

static void remove_all_audio_effects() {
  auto context = AudioContext::get_context(AudioContext::GAME);
  LuaContext::lua_remove_all_audio_effects(*context);
}

/**
 * \brief Returns whether a value is a userdata of type game.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return true if the value at this index is a game.
 */
bool LuaContext::is_game(lua_State* l, int index) {
  return is_userdata(l, index, game_module_name);
}

/**
 * \brief Checks that the userdata at the specified index of the stack is a
 * game and returns it.
 * \param l a Lua context
 * \param index an index in the stack
 * \return the game
 */
std::shared_ptr<Savegame> LuaContext::check_game(lua_State* l, int index) {
  return std::static_pointer_cast<Savegame>(check_userdata(
      l, index, game_module_name
  ));
}

/**
 * \brief Pushes a game userdata onto the stack.
 * \param l A Lua context.
 * \param game A game.
 */
void LuaContext::push_game(lua_State* l, Savegame& game) {
  push_userdata(l, game);
}

/**
 * \brief Implementation of sol.game.exists().
 */
static bool game_exists(LuaContext& ctx, const std::string& file_name) {

  if (QuestFiles::get_quest_write_dir().empty()) {
    LuaTools::error(ctx.get_internal_state(), "Cannot check savegame: no write directory was specified in quest.dat");
  }

  return QuestFiles::data_file_exists(file_name) &&
      !QuestFiles::data_file_is_dir(file_name);
}

/**
 * \brief Implementation of sol.game.delete().
 */
static void game_delete(lua_State* l) {

  const std::string& file_name = LuaTools::check_string(l, 1);

  if (QuestFiles::get_quest_write_dir().empty()) {
    LuaTools::error(l, "Cannot delete savegame: no write directory was specified in quest.dat");
  }

  if (!QuestFiles::data_file_exists(file_name)) {
    // Nothing to delete.
    return;
  }

  if (!QuestFiles::data_file_delete(file_name)) {
    LuaTools::error(l, "Failed to delete savegame file '" + file_name + "'");
  }
}

/**
 * \brief Implementation of sol.game.load().
 */
static std::shared_ptr<Savegame> game_load(LuaContext& ctx, const std::string& file_name) {

  if (QuestFiles::get_quest_write_dir().empty()) {
    LuaTools::error(ctx.get_internal_state(), "Cannot load savegame: no write directory was specified in quest.dat");
  }

  std::shared_ptr<Savegame> savegame = std::make_shared<Savegame>(
      ctx.get_main_loop(), file_name
  );
  if (!savegame->initialize()) {
    LuaTools::arg_error(ctx.get_internal_state(), 1, "Invalid savegame file: '" + file_name + "'");
  }

  return savegame;
}

/**
 * \brief Implementation of game:save().
 */
static void save(lua_State* l, Savegame& savegame) {

  if (QuestFiles::get_quest_write_dir().empty()) {
    LuaTools::error(l, "Cannot save game: no write directory was specified in quest.dat");
  }

  const Game* game = savegame.get_game();
  if (game != nullptr) {
    game->get_controls().save(savegame);
  }
  savegame.save();
}

/**
 * \brief Implementation of game:start().
 */
static void start(lua_State* l, Savegame& savegame) {

  if (CurrentQuest::get_resources(ResourceType::MAP).empty()) {
    LuaTools::error(l, "Cannot start game: there is no map in this quest");
  }

  Game* game = savegame.get_game();
  if (game != nullptr) {
    // A game is already running with this savegame: restart it.
    game->restart();
  }
  else {
    // Create a new game to run.
    MainLoop& main_loop = savegame.get_lua_context().get_main_loop();
    if (main_loop.get_game() != nullptr) {
      // Stop any previous game.
      main_loop.get_game()->stop();
    }
    Game* new_game = new Game(main_loop, savegame.shared_from_this_cast<Savegame>());
    main_loop.set_game(new_game);
  }
}

/**
 * \brief Implementation of game:is_started().
 */
static bool is_started(Savegame& savegame) {
  return savegame.get_game() != nullptr;
}

/**
 * \brief Implementation of game:is_suspended().
 */
static bool is_suspended(Savegame& savegame) {
  Game* game = savegame.get_game();
  return game != nullptr && game->is_suspended();
}

/**
 * \brief Implementation of game:set_suspended().
 */
static void set_suspended(Savegame& savegame, std::optional<bool> suspended) {
  Game* game = savegame.get_game();
  if (game != nullptr) {
    game->set_suspended_by_script(suspended.value_or(true));
  }
}

/**
 * \brief Implementation of game:is_paused().
 */
static bool is_paused(Savegame& savegame) {
  Game* game = savegame.get_game();
  return game != nullptr && game->is_paused();
}

/**
 * \brief Implementation of game:set_paused().
 */
static void set_paused(Savegame& savegame, std::optional<bool> paused) {
  Game* game = savegame.get_game();
  if (game != nullptr) {
    game->set_paused(paused.value_or(true));
  }
}

/**
 * \brief Implementation of game:is_pause_allowed().
 */
static bool is_pause_allowed(Savegame& savegame) {
  Game* game = savegame.get_game();
  return game != nullptr && game->is_pause_allowed();
}

/**
 * \brief Implementation of game:set_pause_allowed().
 */
static void set_pause_allowed(Savegame& savegame, std::optional<bool> pause_allowed) {
  Game* game = savegame.get_game();
  if (game != nullptr) {
    game->set_pause_allowed(pause_allowed.value_or(true));
  }
}

/**
 * \brief Implementation of game:get_deep_water_ground_damage().
 */
static int get_deep_water_ground_damage(Savegame& savegame) {
  Game* game = savegame.get_game();
  return game != nullptr ? game->get_deep_water_ground_damage() : 0;
}

/**
 * \brief Implementation of game:set_deep_water_ground_damage().
 */
static void set_deep_water_ground_damage(lua_State* l, Savegame& savegame) {

  int damage = LuaTools::check_int(l, 2);
  if (damage < 0) {
    LuaTools::arg_error(l, 2, "Invalid damage value: must be positive or zero");
  }

  Game* game = savegame.get_game();
  if (game != nullptr) {
    game->set_deep_water_ground_damage(damage);
  }
}

/**
 * \brief Implementation of game:get_lava_ground_damage().
 */
static int get_lava_ground_damage(Savegame& savegame) {
  Game* game = savegame.get_game();
  return game != nullptr ? game->get_lava_ground_damage() : 0;
}

/**
 * \brief Implementation of game:set_lava_ground_damage().
 */
static void set_lava_ground_damage(lua_State* l, Savegame& savegame) {

  int damage = LuaTools::check_int(l, 2);
  if (damage < 0) {
    LuaTools::arg_error(l, 2, "Invalid damage value: must be positive or zero");
  }

  Game* game = savegame.get_game();
  if (game != nullptr) {
    game->set_lava_ground_damage(damage);
  }
}

/**
 * \brief Implementation of game:get_ice_ground_acceleration().
 */
static double get_ice_ground_acceleration(Savegame& savegame) {
  Game* game = savegame.get_game();
  return game != nullptr ? game->get_ice_ground_acceleration() : 0.0;
}

/**
 * \brief Implementation of game:set_ice_ground_acceleration().
 */
static void set_ice_ground_acceleration(lua_State* l, Savegame& savegame) {

  double acceleration = LuaTools::check_number(l, 2);
  if (acceleration < 0) {
    LuaTools::arg_error(l, 2, "Invalid acceleration value: must be positive or zero");
  }

  Game* game = savegame.get_game();
  if (game != nullptr) {
    game->set_ice_ground_acceleration(acceleration);
  }
}

/**
 * \brief Implementation of game:get_ice_ground_deceleration().
 */
static double get_ice_ground_deceleration(Savegame& savegame) {
  Game* game = savegame.get_game();
  return game != nullptr ? game->get_ice_ground_deceleration() : 0.0;
}

/**
 * \brief Implementation of game:set_ice_ground_deceleration().
 */
static void set_ice_ground_deceleration(lua_State* l, Savegame& savegame) {

  double deceleration = LuaTools::check_number(l, 2);
  if (deceleration < 0) {
    LuaTools::arg_error(l, 2, "Invalid deceleration value: must be positive or zero");
  }

  Game* game = savegame.get_game();
  if (game != nullptr) {
    game->set_ice_ground_deceleration(deceleration);
  }
}

/**
 * \brief Implementation of game:is_dialog_enabled().
 */
static bool is_dialog_enabled(Savegame& savegame) {
  Game* game = savegame.get_game();
  return game != nullptr && game->is_dialog_enabled();
}

/**
 * \brief Implementation of game:start_dialog().
 */
static void game_api_start_dialog(lua_State* l, Savegame& savegame) {

  const std::string& dialog_id = LuaTools::check_string(l, 2);
  ScopedLuaRef info_ref;
  ScopedLuaRef callback_ref;

  const std::string& language = CurrentQuest::get_language();
  if (language.empty()) {
    LuaTools::error(l, "Cannot start dialog: no language was set");
  }

  if (!CurrentQuest::dialog_exists(dialog_id)) {
    LuaTools::arg_error(l, 2, std::string("No such dialog: '") + dialog_id + "'");
  }

  Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "Cannot start dialog: this game is not running");
  }

  if (game->is_dialog_enabled()) {
    LuaTools::error(l, "Cannot start dialog: another dialog is already active");
  }

  if (lua_gettop(l) >= 3) {

    LuaContext& lua_context = LuaContext::get();
    int callback_index = 3;
    if (lua_type(l, 3) != LUA_TFUNCTION) {
      // There is an info parameter.
      lua_pushvalue(l, 3);
      info_ref = lua_context.create_ref();
      ++callback_index;
    }

    callback_ref = LuaTools::opt_function(l, callback_index);
  }
  game->start_dialog(dialog_id, info_ref, callback_ref);
}

/**
 * \brief Implementation of game:stop_dialog().
 */
static void game_api_stop_dialog(lua_State* l, Savegame& savegame) {

  Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "Cannot stop dialog: this game is not running");
  }

  if (!game->is_dialog_enabled()) {
    LuaTools::error(l, "Cannot stop dialog: no dialog is active");
  }

  // Optional parameter: status.
  ScopedLuaRef status_ref;
  if (lua_gettop(l) >= 2) {
    lua_settop(l, 2);
    status_ref = LuaContext::get().create_ref();
  }

  LuaContext::get().run_on_main([game,status_ref](lua_State*){
    game->stop_dialog(status_ref);
  });
}

/**
 * \brief Implementation of game:is_game_over_enabled().
 */
static bool is_game_over_enabled(Savegame& savegame) {
  Game* game = savegame.get_game();
  return game != nullptr && game->is_showing_game_over();
}

/**
 * \brief Implementation of game:start_game_over().
 */
static void game_api_start_game_over(lua_State* l, Savegame& savegame) {

  HeroPtr hero;
  if (lua_gettop(l) >= 2) {
    hero = LuaContext::check_hero(l, 2);
  }

  Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "Cannot start game-over: this game is not running");
  }
  if (game->is_showing_game_over()) {
    LuaTools::error(l, "The game-over sequence is already active");
  }

  game->start_game_over(hero);
}

/**
 * \brief Implementation of game:stop_game_over().
 */
static void game_api_stop_game_over(lua_State* l, Savegame& savegame) {

  HeroPtr hero;
  if (lua_gettop(l) >= 2) {
    hero = LuaContext::check_hero(l, 2);
  }

  Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "Cannot stop game-over: this game is not running");
  }
  if (!game->is_showing_game_over()) {
    LuaTools::error(l, "The game-over sequence is not active");
  }

  game->stop_game_over(hero);
}

/**
 * \brief Implementation of game:get_map().
 */
static LuaBind::OnStack game_api_get_map(lua_State* l, Savegame& savegame) {

  Game* game = savegame.get_game();
  if (game == nullptr || !game->has_current_map()) {
    lua_pushnil(l);
  }
  else {
    Map& map = game->get_default_map();
    LuaContext::push_map(l, map);
  }
  return { 1 };
}

/**
 * \brief Implementation of game:get_hero().
 */
static LuaBind::OnStack game_api_get_hero(lua_State* l, Savegame& savegame) {

  Game* game = savegame.get_game();
  if (game == nullptr) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_hero(l, *game->get_hero());
  }
  return { 1 };
}

/**
 * \brief Implementation of game:get_value().
 */
static LuaBind::OnStack game_api_get_value(lua_State* l, Savegame& savegame) {

  const std::string& key = LuaTools::check_string(l, 2);

  if (!LuaTools::is_valid_lua_identifier(key)) {
    LuaTools::arg_error(l, 3,
                        std::string("Invalid savegame variable '") + key
                        + "': the name should only contain alphanumeric characters or '_',"
                        + " cannot start with a digit and should not be a keyword");
  }

  if (savegame.is_boolean(key)) {
    lua_pushboolean(l, savegame.get_boolean(key));
  }
  else if (savegame.is_integer(key)) {
    lua_pushinteger(l, savegame.get_integer(key));
  }
  else if (savegame.is_string(key)) {
    lua_pushstring(l, savegame.get_string(key).c_str());
  }
  else {
    lua_pushnil(l);
  }

  return { 1 };
}

/**
 * \brief Implementation of game:set_value().
 */
static void game_api_set_value(lua_State* l, Savegame& savegame) {

  const std::string& key = LuaTools::check_string(l, 2);

  if (key[0] == '_') {
    LuaTools::arg_error(l, 3,
        std::string("Invalid savegame variable '") + key
        + "': names prefixed by '_' are reserved for built-in variables");
  }

  if (!LuaTools::is_valid_lua_identifier(key)) {
    LuaTools::arg_error(l, 3,
                        std::string("Invalid savegame variable '") + key
                        + "': the name should only contain alphanumeric characters or '_',"
                        + " cannot start with a digit and should not be a keyword");
  }

  switch (lua_type(l, 3)) {

  case LUA_TBOOLEAN:
    savegame.set_boolean(key, lua_toboolean(l, 3));
    break;

  case LUA_TNUMBER:
    savegame.set_integer(key, static_cast<int>(lua_tointeger(l, 3)));
    break;

  case LUA_TSTRING:
    savegame.set_string(key, lua_tostring(l, 3));
    break;

  case LUA_TNIL:
    savegame.unset(key);
    break;

  default:
    LuaTools::type_error(l, 3, "string, number or boolean");
  }
}

/**
 * \brief Implementation of game:get_values()
 */
static LuaBind::OnStack game_api_get_values(lua_State* l, Savegame& savegame) {

  const auto& saved_values = savegame.get_saved_values();
  lua_createtable(l, 0, static_cast<int>(saved_values.size()));
  for (auto & pair : saved_values) {
    switch (pair.second.type) {
    case Savegame::SavedValue::VALUE_STRING:
      lua_pushlstring(l, pair.second.string_data.c_str(),
                         pair.second.string_data.size());
      break;
    case Savegame::SavedValue::VALUE_INTEGER:
      lua_pushinteger(l, pair.second.int_data);
      break;
    case Savegame::SavedValue::VALUE_BOOLEAN:
      lua_pushboolean(l, pair.second.int_data);
      break;
    }
    lua_setfield(l, -2, pair.first.c_str());
  }
  return { 1 };
}

/**
 * \brief Implementation of game:get_starting_location().
 */
static LuaBind::OnStack game_api_get_starting_location(lua_State* l, Savegame& savegame) {

  const std::string& starting_map = savegame.get_string(Savegame::KEY_STARTING_MAP);
  const std::string& starting_point = savegame.get_string(Savegame::KEY_STARTING_POINT);

  if (starting_map.empty()) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_string(l, savegame.get_string(Savegame::KEY_STARTING_MAP));
  }
  if (starting_point.empty()) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_string(l, savegame.get_string(Savegame::KEY_STARTING_POINT));
  }
  return { 2 };
}

/**
 * \brief Implementation of game:set_starting_location().
 */
static void set_starting_location(Savegame& savegame, const std::string& map_id, std::optional<std::string> destination_name) {
  savegame.set_string(Savegame::KEY_STARTING_MAP, map_id);
  savegame.set_string(Savegame::KEY_STARTING_POINT, destination_name.value_or(""));
}

/**
 * \brief Implementation of game:get_transition_style().
 */
static std::string get_transition_style(Savegame& savegame) {
  return enum_to_name(savegame.get_default_transition_style());
}

/**
 * \brief Implementation of game:set_transition_style().
 */
static void set_transition_style(Savegame& savegame, Transition::Style transition_style) {
  savegame.set_default_transition_style(transition_style);
}

/**
 * \brief Implementation of game:get_life().
 */
static int get_life(Savegame& savegame) {
  return savegame.get_equipment()->get_life();
}

/**
 * \brief Implementation of game:set_life().
 */
static void set_life(Savegame& savegame, int life) {
  savegame.get_equipment()->set_life(life);
}

/**
 * \brief Implementation of game:add_life().
 */
static void add_life(lua_State* l, Savegame& savegame) {
  int life = LuaTools::check_int(l, 2);

  if (life < 0) {
    LuaTools::arg_error(l, 2, "Invalid life value: must be positive or zero");
  }

  savegame.get_equipment()->add_life(life);
}

/**
 * \brief Implementation of game:remove_life().
 */
static void remove_life(lua_State* l, Savegame& savegame) {
  int life = LuaTools::check_int(l, 2);

  if (life < 0) {
    LuaTools::arg_error(l, 2, "Invalid life value: must be positive or zero");
  }

  savegame.get_equipment()->remove_life(life);
}

/**
 * \brief Implementation of game:get_max_life().
 */
static int get_max_life(Savegame& savegame) {
  return savegame.get_equipment()->get_max_life();
}

/**
 * \brief Implementation of game:set_max_life().
 */
static void set_max_life(lua_State* l, Savegame& savegame) {
  int life = LuaTools::check_int(l, 2);

  if (life <= 0) {
    LuaTools::arg_error(l, 2, "Invalid life value: max life must be strictly positive");
  }

  savegame.get_equipment()->set_max_life(life);
}

/**
 * \brief Implementation of game:add_max_life().
 */
static void add_max_life(lua_State* l, Savegame& savegame) {
  int life = LuaTools::check_int(l, 2);

  if (life < 0) {
    LuaTools::arg_error(l, 2, "Invalid life value: must be positive or zero");
  }

  const EquipmentPtr& equipment = savegame.get_equipment();
  equipment->set_max_life(equipment->get_max_life() + life);
}

/**
 * \brief Implementation of game:get_money().
 */
static int get_money(Savegame& savegame) {
  return savegame.get_equipment()->get_money();
}

/**
 * \brief Implementation of game:set_money().
 */
static void set_money(Savegame& savegame, int money) {
  savegame.get_equipment()->set_money(money);
}

/**
 * \brief Implementation of game:add_money().
 */
static void add_money(lua_State* l, Savegame& savegame) {
  int money = LuaTools::check_int(l, 2);

  if (money < 0) {
    LuaTools::arg_error(l, 2, "Invalid money value: must be positive or zero");
  }

  savegame.get_equipment()->add_money(money);
}

/**
 * \brief Implementation of game:remove_money().
 */
static void remove_money(lua_State* l, Savegame& savegame) {
  int money = LuaTools::check_int(l, 2);

  if (money < 0) {
    LuaTools::arg_error(l, 2, "Invalid money value: must be positive or zero");
  }

  savegame.get_equipment()->remove_money(money);
}

/**
 * \brief Implementation of game:get_max_money().
 */
static int get_max_money(Savegame& savegame) {
  return savegame.get_equipment()->get_max_money();
}

/**
 * \brief Implementation of game:set_max_money().
 */
static void set_max_money(lua_State* l, Savegame& savegame) {
  int money = LuaTools::check_int(l, 2);

  if (money < 0) {
    LuaTools::arg_error(l, 2, "Invalid money value: must be positive or zero");
  }

  savegame.get_equipment()->set_max_money(money);
}

/**
 * \brief Implementation of game:get_magic().
 */
static int get_magic(Savegame& savegame) {
  return savegame.get_equipment()->get_magic();
}

/**
 * \brief Implementation of game:set_magic().
 */
static void set_magic(Savegame& savegame, int magic) {
  savegame.get_equipment()->set_magic(magic);
}

/**
 * \brief Implementation of game:add_magic().
 */
static void add_magic(lua_State* l, Savegame& savegame) {
  int magic = LuaTools::check_int(l, 2);

  if (magic < 0) {
    LuaTools::arg_error(l, 2, "Invalid magic points value: must be positive or zero");
  }

  savegame.get_equipment()->add_magic(magic);
}

/**
 * \brief Implementation of game:remove_magic().
 */
static void remove_magic(lua_State* l, Savegame& savegame) {
  int magic = LuaTools::check_int(l, 2);

  if (magic < 0) {
    LuaTools::arg_error(l, 2, "Invalid magic points value: must be positive or zero");
  }

  savegame.get_equipment()->remove_magic(magic);
}

/**
 * \brief Implementation of game:get_max_magic().
 */
static int get_max_magic(Savegame& savegame) {
  return savegame.get_equipment()->get_max_magic();
}

/**
 * \brief Implementation of game:set_max_magic().
 */
static void set_max_magic(lua_State* l, Savegame& savegame) {
  int magic = LuaTools::check_int(l, 2);

  if (magic < 0) {
    LuaTools::arg_error(l, 2, "Invalid magic points value: must be positive or zero");
  }

  savegame.get_equipment()->set_max_magic(magic);
}

/**
 * \brief Implementation of game:has_ability().
 */
static bool has_ability(Savegame& savegame, Ability ability) {
  return savegame.get_equipment()->has_ability(ability);
}

/**
 * \brief Implementation of game:get_ability().
 */
static int get_ability(Savegame& savegame, Ability ability) {

  int ability_level = savegame.get_equipment()->get_ability(ability);

  if (ability == Ability::SWORD_KNOWLEDGE) {
    LuaContext::get().warning_deprecated_removal(
        { 2, 0 },
        { 2, 4 },
        "game:get_ability(\"sword_knowledge\")",
        "Use the more general \"sword_spin_attack\" ability instead.");
    const int spin_attack_level = savegame.get_equipment()->get_ability(Ability::SWORD_SPIN_ATTACK);
    ability_level = (spin_attack_level == 2) ? 1 : 0;
  }

  return ability_level;
}

/**
 * \brief Implementation of game:set_ability().
 */
static void set_ability(Savegame& savegame, Ability ability, int level) {

  if (ability == Ability::SWORD_KNOWLEDGE) {
    LuaContext::get().warning_deprecated_removal(
        { 2, 0 },
        { 2, 4 },
        "game:set_ability(\"sword_knowledge\")",
        "Use the more general \"sword_spin_attack\" ability instead.");
    ability = Ability::SWORD_SPIN_ATTACK;
    level = (level == 1) ? 2 : 1;
  }

  savegame.get_equipment()->set_ability(ability, level);
}

/**
 * \brief Implementation of game:get_item().
 */
static LuaBind::OnStack get_item(lua_State* l, Savegame& savegame) {

  const std::string& item_name = LuaTools::check_string(l, 2);

  if (!savegame.get_equipment()->item_exists(item_name)) {
    LuaTools::error(l, std::string("No such item: '") + item_name + "'");
  }

  LuaContext::push_item(l, savegame.get_equipment()->get_item(item_name));
  return { 1 };
}

/**
 * \brief Implementation of game:has_item().
 */
static bool has_item(lua_State* l, Savegame& savegame) {

  const std::string& item_name = LuaTools::check_string(l, 2);

  const EquipmentPtr& equipment = savegame.get_equipment();
  if (!equipment->item_exists(item_name)) {
    LuaTools::error(l, std::string("No such item: '") + item_name + "'");
  }

  if (!equipment->get_item(item_name).is_saved()) {
    LuaTools::error(l, std::string("Item '") + item_name + "' is not saved");
  }

  return equipment->get_item(item_name).get_variant() > 0;
}

/**
 * \brief Implementation of game:get_item_assigned().
 */
static LuaBind::OnStack get_item_assigned(lua_State* l, Savegame& savegame) {

  int slot = LuaTools::check_int(l, 2);

  if (slot < 1 || slot > Equipment::MAX_ITEM_SLOTS) {
    LuaTools::arg_error(l, 2, "The item slot should be between 1 and " + std::to_string(Equipment::MAX_ITEM_SLOTS));
  }

  EquipmentItem* item = savegame.get_equipment()->get_item_assigned(slot);

  if (item == nullptr) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_item(l, *item);
  }
  return { 1 };
}

/**
 * \brief Implementation of game:set_item_assigned().
 */
static void set_item_assigned(lua_State* l, Savegame& savegame) {

  int slot = LuaTools::check_int(l, 2);
  EquipmentItem* item = nullptr;
  if (!lua_isnil(l, 3)) {
    item = LuaContext::check_item(l, 3).get();
  }

  if (slot < 1 || slot > Equipment::MAX_ITEM_SLOTS) {
    LuaTools::arg_error(l, 2, "The item slot should be between 1 and " + std::to_string(Equipment::MAX_ITEM_SLOTS));
  }

  if (item != nullptr) {
    if (!item->is_assignable()) {
      LuaTools::arg_error(l, 3, "Item '" + item->get_name() + "' is not assignable");
    }
    if (!item->is_saved()) {
      LuaTools::arg_error(l, 3, "Item '" + item->get_name() + "' is not saved");
    }
    if (item->get_variant() == 0) {
      LuaTools::arg_error(l, 3, "The player does not have the item '" + item->get_name() + "'");
    }
  }

  savegame.get_equipment()->set_item_assigned(slot, item);
}

/**
 * \brief Implementation of game:get_attack_item().
 */
static LuaBind::OnStack get_attack_item(lua_State* l, Savegame& savegame) {

  EquipmentItem* item = savegame.get_equipment()->get_attack_item();

  if (item == nullptr) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_item(l, *item);
  }
  return { 1 };
}

/**
 * \brief Implementation of game:set_attack_item().
 */
static void set_attack_item(lua_State* l, Savegame& savegame) {

  EquipmentItem* item = nullptr;
  if (!lua_isnil(l, 2)) {
    item = LuaContext::check_item(l, 2).get();
  }

  if (item != nullptr) {
    if (item->get_variant() == 0) {
      LuaTools::arg_error(l, 2, "The player does not have the item '" + item->get_name() + "'");
    }
  }

  savegame.get_equipment()->set_attack_item(item);
}

/**
 * \brief Implementation of game:get_command_effect().
 */
static LuaBind::OnStack game_api_get_command_effect(lua_State* l, Savegame& savegame) {

  Command command = LuaContext::check_command(l, 2);

  Game* game = savegame.get_game();
  if (game == nullptr || std::holds_alternative<CustomId>(command)) {
    lua_pushnil(l);
  }
  else {
    std::string effect_name;
    auto string = game->get_controls().get_effect_string(command).value_or("");
    switch (ControlEvent::command_to_id(command)) {
      case CommandId::ACTION:
      case CommandId::ATTACK:
      case CommandId::PAUSE:
        effect_name = string;
        break;
      case CommandId::ITEM_1:
      case CommandId::ITEM_2:
      case CommandId::ITEM_3:
      case CommandId::ITEM_4:
      case CommandId::ITEM_5:
      case CommandId::ITEM_6:
      case CommandId::ITEM_7:
      case CommandId::ITEM_8:
      case CommandId::RIGHT:
      case CommandId::UP:
      case CommandId::LEFT:
      case CommandId::DOWN:
        effect_name = game->is_suspended() ? "" : string;
        break;
      default:
        Debug::die("Invalid game command");
    }

    if (effect_name.empty()) {
      lua_pushnil(l);
    }
    else {
      LuaContext::push_string(l, effect_name);
    }
  }

  return { 1 };
}

/**
 * \brief Implementation of game:get_command_keyboard_binding().
 */
static LuaBind::OnStack game_api_get_command_keyboard_binding(lua_State* l, Savegame& savegame) {

  Command command = LuaContext::check_command(l, 2);

  const Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "This game is not running");
  }

  const Controls& commands = game->get_controls();
  InputEvent::KeyboardKey key = commands.get_keyboard_binding(command);
  const std::string& key_name = enum_to_name(key);

  if (key_name.empty()) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_string(l, key_name);
  }
  return { 1 };
}

/**
 * \brief Implementation of game:set_command_keyboard_binding().
 */
static void game_api_set_command_keyboard_binding(lua_State* l, Savegame& savegame) {

  Command command = LuaContext::check_command(l, 2);
  if (lua_gettop(l) <= 2) {
    LuaTools::type_error(l, 3, "string or nil");
  }
  const std::string& key_name = LuaTools::opt_string(l, 3, "");

  Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "This game is not running");
  }

  Controls& commands = game->get_controls();
  InputEvent::KeyboardKey key = name_to_enum(key_name, InputEvent::KeyboardKey::NONE);
  if (!key_name.empty() && key == InputEvent::KeyboardKey::NONE) {
    LuaTools::arg_error(l, 3,
        std::string("Invalid keyboard key name: '") + key_name + "'");
  }
  commands.set_keyboard_binding(command, key);
}

/**
 * \brief Implementation of game:get_command_joypad_binding().
 */
static LuaBind::OnStack game_api_get_command_joypad_binding(lua_State* l, Savegame& savegame) {

  Command command = LuaContext::check_command(l, 2);

  const Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "This game is not running");
  }

  Controls& commands = savegame.get_game()->get_controls();
  auto binding = commands.get_joypad_binding(command);
  if (!binding || binding->is_invalid()) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_string(l, binding->to_string());
  }
  return { 1 };
}

/**
 * \brief Implementation of game:set_command_joypad_binding().
 */
static void game_api_set_command_joypad_binding(lua_State* l, Savegame& savegame) {

  Command command = LuaContext::check_command(l, 2);
  if (lua_gettop(l) <= 2) {
    LuaTools::type_error(l, 3, "string or nil");
  }
  const std::string& joypad_string = LuaTools::opt_string(l, 3, "");

  if (!joypad_string.empty() && !Controls::is_joypad_string_valid(joypad_string)) {
    LuaTools::arg_error(l, 3,
        std::string("Invalid joypad string: '") + joypad_string + "'");
  }

  Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "This game is not running");
  }

  Controls& commands = savegame.get_game()->get_controls();
  commands.set_joypad_binding(command, Controls::JoypadBinding(joypad_string));
}

/**
 * \brief Implementation of game:capture_command_binding().
 */
static void game_api_capture_command_binding(lua_State* l, Savegame& savegame) {

  Command command = LuaContext::check_command(l, 2);
  const ScopedLuaRef& callback_ref = LuaTools::opt_function(l, 3);

  Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "This game is not running");
  }
  Controls& commands = game->get_controls();
  commands.customize(command, callback_ref);
}

/**
 * \brief Implementation of game:is_command_pressed().
 */
static bool game_api_is_command_pressed(lua_State* l, Savegame& savegame) {

  Command command = LuaContext::check_command(l, 2);

  const Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "This game is not running");
  }

  const Controls& commands = savegame.get_game()->get_controls();
  return commands.is_command_pressed(command);
}

/**
 * \brief Implementation of game:get_commands_direction().
 */
static LuaBind::OnStack game_api_get_commands_direction(lua_State* l, Savegame& savegame) {

  const Game* game = savegame.get_game();
  if (game == nullptr) {
    return { 0 };
  }

  const Controls& commands = savegame.get_game()->get_controls();

  int wanted_direction8 = commands.get_wanted_direction8();
  if (wanted_direction8 == -1) {
    lua_pushnil(l);
  }
  else {
    lua_pushinteger(l, wanted_direction8);
  }

  return { 1 };
}

/**
 * \brief Implementation of game:simulate_command_pressed().
 */
static void game_api_simulate_command_pressed(lua_State* l, Savegame& savegame) {

  Command command = LuaContext::check_command(l, 2);

  Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "This game is not running");
  }
  game->simulate_command_pressed(command);
}

/**
 * \brief Implementation of game:simulate_command_released().
 */
static void game_api_simulate_command_released(lua_State* l, Savegame& savegame) {

  Command command = LuaContext::check_command(l, 2);

  Game* game = savegame.get_game();
  if (game == nullptr) {
    LuaTools::error(l, "This game is not running");
  }
  game->simulate_command_released(command);
}

/**
 * \brief Implementation of game:get_controls().
 */
static LuaBind::OnStack game_api_get_controls(lua_State* l, Savegame& savegame) {

  Controls& cmds = savegame.get_game()->get_controls();

  LuaContext::push_controls(l, cmds);
  return { 1 };
}

/**
 * \brief Implementation of game:set_controls().
 */
static void game_api_set_controls(lua_State* l, Savegame& savegame) {

  ControlsPtr cmds = LuaContext::check_controls(l, 2);

  savegame.get_game()->set_controls(cmds);
}

/**
 * \brief Implementation of game:get_legacy_controls_storage().
 */
static bool get_legacy_controls_storage(Savegame& savegame) {
  return savegame.get_legacy_controls_storage();
}

/**
 * \brief Implementation of game:set_legacy_controls_storage().
 */
static void set_legacy_controls_storage(Savegame& savegame, std::optional<bool> legacy_controls_storage) {
  savegame.set_legacy_controls_storage(legacy_controls_storage.value_or(true));
}

/**
 * \brief Implementation of game:create_camera().
 */
static LuaBind::OnStack game_api_create_camera(lua_State* l, Savegame& savegame) {

  Game* game = savegame.get_game();
  SOLARUS_REQUIRE(game, "Game is not started!");

  std::string cam_id = LuaTools::check_string(l, 2);
  std::string map_id = LuaTools::check_string(l, 3);
  std::string destination_name = LuaTools::opt_string(l, 4, "");
  Transition::Style transition_style = LuaTools::opt_enum<Transition::Style>(
      l, 5, game->get_default_transition_style());

  CameraPtr camera = game->create_camera(cam_id);

  game->teleport_camera(camera, map_id, destination_name, transition_style, nullptr);
  LuaContext::push_camera(l, *camera);

  return { 1 };
}

/**
 * \brief Implementation of game:remove_camera().
 */
static LuaBind::OnStack game_api_remove_camera(lua_State* l, Savegame& savegame) {

  CameraPtr camera = LuaContext::check_camera(l, 2);

  Game* game = savegame.get_game();
  SOLARUS_REQUIRE(game, "Game is not started!");

  Transition::Style transition_style = LuaTools::opt_enum<Transition::Style>(
      l, 3, game->get_default_transition_style());

  game->remove_camera(camera, transition_style);

  return { 1 };
}

/**
 * \brief Implementation of game:get_cameras().
 */
static LuaBind::OnStack game_api_get_cameras(lua_State* l, Savegame& savegame) {

  Game* game = savegame.get_game();
  SOLARUS_REQUIRE(game, "Game is not started!");

  LuaContext::push_userdata_iterator(l, game->get_cameras());

  return { 1 };
}

/**
 * \brief Implementation of game:get_maps().
 */
static LuaBind::OnStack game_api_get_maps(lua_State* l, Savegame& savegame) {

  Game* game = savegame.get_game();
  SOLARUS_REQUIRE(game, "Game is not started!");

  LuaContext::push_userdata_iterator(l, game->get_maps());

  return { 1 };
}

/**
 * \brief Calls the on_started() method of a Lua game.
 *
 * Does nothing if the method is not defined.
 *
 * \param game A game.
 */
void LuaContext::game_on_started(Game& game) {

  if (!userdata_has_field(game.get_savegame(), "on_started")) {
    return;
  }

  push_game(current_l, game.get_savegame());
  on_started();
  lua_pop(current_l, 1);
}

/**
 * \brief Calls the on_finished() method of a Lua game if it is defined.
 *
 * Also stops timers and menus associated to the game.
 *
 * \param game A game.
 */
void LuaContext::game_on_finished(Game& game) {

  push_game(current_l, game.get_savegame());
  if (userdata_has_field(game.get_savegame(), "on_finished")) {
    on_finished();
  }
  remove_timers(-1);  // Stop timers and menus associated to this game.
  remove_menus(-1);
  lua_pop(current_l, 1);
}

/**
 * \brief Calls the on_update() method of a Lua game if it is defined.
 *
 * Also calls the method on its menus.
 *
 * \param game A game.
 */
void LuaContext::game_on_update(Game& game) {

  push_game(current_l, game.get_savegame());
  // This particular method is tried so often that we want to optimize
  // the std::string construction.
  static const std::string method_name = "on_update";
  if (userdata_has_field(game.get_savegame(), method_name)) {
    on_update();
  }
  menus_on_update(-1);
  lua_pop(current_l, 1);
}

/**
 * \brief Calls the on_draw() method of a Lua game if it is defined.
 *
 * Also calls the method on its menus.
 *
 * \param game A game.
 * \param dst_surface The destination surface.
 */
void LuaContext::game_on_draw(Game& game, const SurfacePtr& dst_surface) {

  push_game(current_l, game.get_savegame());
  if (userdata_has_field(game.get_savegame(), "on_draw")) {
    on_draw(dst_surface);
  }
  menus_on_draw(-1, dst_surface);
  lua_pop(current_l, 1);
}

/**
 * \brief Calls the on_map_changed() method of a Lua game.
 *
 * Does nothing if the method is not defined.
 *
 * \param game A game.
 * \param map The new active map.
 */
void LuaContext::game_on_map_changed(Game& game, Map& map, Camera& camera) {

  if (!userdata_has_field(game.get_savegame(), "on_map_changed")) {
    return;
  }

  run_on_main([this, &game, &map, &camera](lua_State* l){
    push_game(l, game.get_savegame());
    on_map_changed(map, camera);
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_world_changed() method of a Lua game.
 *
 * Does nothing if the method is not defined
 * or if the quest format is lower than 1.6.
 *
 * \param game A game.
 * \param previous_world The previous world or an empty string.
 * \param new_world The new world or an empty string.
 */
void LuaContext::game_on_world_changed(
    Game& game,
    const std::string& previous_world,
    const std::string& new_world
) {

  if (!CurrentQuest::is_format_at_least({ 1, 6 })) {
    return;
  }

  if (!userdata_has_field(game.get_savegame(), "on_world_changed")) {
    return;
  }

  push_game(current_l, game.get_savegame());
  on_world_changed(previous_world, new_world);
  lua_pop(current_l, 1);
}

/**
 * \brief Calls the on_paused() method of a Lua game.
 *
 * Does nothing if the method is not defined.
 *
 * \param game A game.
 */
void LuaContext::game_on_paused(Game& game) {

  if (!userdata_has_field(game.get_savegame(), "on_paused")) {
    return;
  }

  run_on_main([this,&game](lua_State* l){
    push_game(l, game.get_savegame());
    on_paused();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_unpaused() method of a Lua game.
 *
 * Does nothing if the method is not defined.
 *
 * \param game A game.
 */
void LuaContext::game_on_unpaused(Game& game) {

  if (!userdata_has_field(game.get_savegame(), "on_unpaused")) {
    return;
  }

  run_on_main([this,&game](lua_State* l){
    push_game(l, game.get_savegame());
    on_unpaused();
    lua_pop(l, 1);
  });
}

/**
 * \brief Calls the on_dialog_started() method of a Lua game.
 *
 * Does nothing if the method is not defined.
 *
 * \param game A game.
 * \param dialog The dialog just started.
 * \param info_ref Lua ref to the info parameter to pass to the method,
 * or an empty ref.
 * \return true if the game:on_dialog_started() method is defined.
 */
bool LuaContext::game_on_dialog_started(
    Game& game,
    const Dialog& dialog,
    const ScopedLuaRef& info_ref
) {
  if (!userdata_has_field(game.get_savegame(), "on_dialog_started")) {
    return false;
  }

  push_game(current_l, game.get_savegame());
  bool exists = on_dialog_started(dialog, info_ref);
  lua_pop(current_l, 1);

  return exists;
}

/**
 * \brief Calls the on_dialog_finished() method of a Lua game.
 *
 * Does nothing if the method is not defined.
 *
 * \param game A game.
 * \param dialog The dialog just finished.
 */
void LuaContext::game_on_dialog_finished(Game& game,
    const Dialog& dialog) {

  if (!userdata_has_field(game.get_savegame(), "on_dialog_finished")) {
    return;
  }

  push_game(current_l, game.get_savegame());
  on_dialog_finished(dialog);
  lua_pop(current_l, 1);
}

/**
 * \brief Calls the on_game_over_started() method of a Lua game.
 *
 * Does nothing if the method is not defined.
 *
 * \param game A game.
 * \return true if the game:on_game_over_started() method is defined.
 */
bool LuaContext::game_on_game_over_started(Game& game, const HeroPtr& hero) {

  if (!userdata_has_field(game.get_savegame(), "on_game_over_started")) {
    return false;
  }

  push_game(current_l, game.get_savegame());
  bool exists = on_game_over_started(hero);
  lua_pop(current_l, 1);

  return exists;
}

/**
 * \brief Calls the on_game_over_finished() method of a Lua game.
 *
 * Does nothing if the method is not defined.
 *
 * \param game A game.
 */
void LuaContext::game_on_game_over_finished(Game& game, const HeroPtr& hero) {

  if (!userdata_has_field(game.get_savegame(), "on_game_over_finished")) {
    return;
  }

  push_game(current_l, game.get_savegame());
  on_game_over_finished(hero);
  lua_pop(current_l, 1);
}

/**
 * \brief Notifies a Lua game that an input event has just occurred.
 *
 * The appropriate callback in the game is triggered if it exists.
 * Also notifies the menus of the game if the game itself does not handle the
 * event.
 *
 * \param game A game.
 * \param event The input event to handle.
 * \return \c true if the event was handled and should stop being propagated.
 */
bool LuaContext::game_on_input(Game& game, const InputEvent& event) {

  push_game(current_l, game.get_savegame());
  bool handled = on_input(event);
  if (!handled) {
    handled = menus_on_input(-1, event);
  }
  lua_pop(current_l, 1);
  return handled;
}

bool LuaContext::game_on_control(Game& game, const ControlEvent& event) {
  bool handled = false;
  push_game(current_l, game.get_savegame());
  if (userdata_has_field(game.get_savegame(), event.event_name())) {
    handled = on_command(event);
  }
  if (!handled) {
    handled = menus_on_command(-1, event);
  }
  lua_pop(current_l, 1);
  return handled;
}

/**
 * \brief Initializes the game features provided to Lua.
 */
void LuaContext::register_game_module() {

  // Functions of sol.game.
  const std::vector<luaL_Reg> functions = {
    { "exists", LUA_TO_C_BIND(game_exists) },
    { "delete", LUA_TO_C_BIND(game_delete) },
    { "load", LUA_TO_C_BIND(game_load) }
  };

  // Methods of the game type.
  std::vector<luaL_Reg> methods = {
    { "save", LUA_TO_C_BIND(save) },
    { "start", LUA_TO_C_BIND(start) },
    { "is_started", LUA_TO_C_BIND(is_started) },
    { "is_suspended", LUA_TO_C_BIND(is_suspended) },
    { "set_suspended", LUA_TO_C_BIND(set_suspended) },
    { "is_paused", LUA_TO_C_BIND(is_paused) },
    { "set_paused", LUA_TO_C_BIND(set_paused) },
    { "is_pause_allowed", LUA_TO_C_BIND(is_pause_allowed) },
    { "set_pause_allowed", LUA_TO_C_BIND(set_pause_allowed) },
    { "is_dialog_enabled", LUA_TO_C_BIND(is_dialog_enabled) },
    { "start_dialog", LUA_TO_C_BIND(game_api_start_dialog) },
    { "stop_dialog", LUA_TO_C_BIND(game_api_stop_dialog) },
    { "is_game_over_enabled", LUA_TO_C_BIND(is_game_over_enabled) },
    { "start_game_over", LUA_TO_C_BIND(game_api_start_game_over) },
    { "stop_game_over", LUA_TO_C_BIND(game_api_stop_game_over) },
    { "get_map", LUA_TO_C_BIND(game_api_get_map) },
    { "get_hero", LUA_TO_C_BIND(game_api_get_hero) },
    { "get_value", LUA_TO_C_BIND(game_api_get_value) },
    { "set_value", LUA_TO_C_BIND(game_api_set_value) },
    { "get_starting_location", LUA_TO_C_BIND(game_api_get_starting_location) },
    { "set_starting_location", LUA_TO_C_BIND(set_starting_location) },
    { "get_transition_style", LUA_TO_C_BIND(get_transition_style) },
    { "set_transition_style", LUA_TO_C_BIND(set_transition_style) },
    { "get_life", LUA_TO_C_BIND(get_life) },
    { "set_life", LUA_TO_C_BIND(set_life) },
    { "add_life", LUA_TO_C_BIND(add_life) },
    { "remove_life", LUA_TO_C_BIND(remove_life) },
    { "get_max_life", LUA_TO_C_BIND(get_max_life) },
    { "set_max_life", LUA_TO_C_BIND(set_max_life) },
    { "add_max_life", LUA_TO_C_BIND(add_max_life) },
    { "get_money", LUA_TO_C_BIND(get_money) },
    { "set_money", LUA_TO_C_BIND(set_money) },
    { "add_money", LUA_TO_C_BIND(add_money) },
    { "remove_money", LUA_TO_C_BIND(remove_money) },
    { "get_max_money", LUA_TO_C_BIND(get_max_money) },
    { "set_max_money", LUA_TO_C_BIND(set_max_money) },
    { "get_magic", LUA_TO_C_BIND(get_magic)},
    { "set_magic", LUA_TO_C_BIND(set_magic)},
    { "add_magic", LUA_TO_C_BIND(add_magic)},
    { "remove_magic", LUA_TO_C_BIND(remove_magic)},
    { "get_max_magic", LUA_TO_C_BIND(get_max_magic)},
    { "set_max_magic", LUA_TO_C_BIND(set_max_magic)},
    { "has_ability", LUA_TO_C_BIND(has_ability) },
    { "get_ability", LUA_TO_C_BIND(get_ability) },
    { "set_ability", LUA_TO_C_BIND(set_ability) },
    { "get_item", LUA_TO_C_BIND(get_item) },
    { "has_item", LUA_TO_C_BIND(has_item) },
    { "get_item_assigned", LUA_TO_C_BIND(get_item_assigned) },
    { "set_item_assigned", LUA_TO_C_BIND(set_item_assigned) },
    { "is_command_pressed", LUA_TO_C_BIND(game_api_is_command_pressed) },
    { "get_commands_direction", LUA_TO_C_BIND(game_api_get_commands_direction) },
    { "get_command_effect", LUA_TO_C_BIND(game_api_get_command_effect) },
    { "get_command_keyboard_binding", LUA_TO_C_BIND(game_api_get_command_keyboard_binding) },
    { "set_command_keyboard_binding", LUA_TO_C_BIND(game_api_set_command_keyboard_binding) },
    { "get_command_joypad_binding", LUA_TO_C_BIND(game_api_get_command_joypad_binding) },
    { "set_command_joypad_binding", LUA_TO_C_BIND(game_api_set_command_joypad_binding) },
    { "capture_command_binding", LUA_TO_C_BIND(game_api_capture_command_binding) },
    { "simulate_command_pressed", LUA_TO_C_BIND(game_api_simulate_command_pressed) },
    { "simulate_command_released", LUA_TO_C_BIND(game_api_simulate_command_released) },
  };

  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    methods.insert(methods.end(), {
      { "get_controls", LUA_TO_C_BIND(game_api_get_controls) },
      { "set_controls", LUA_TO_C_BIND(game_api_set_controls) },
      { "get_legacy_controls_storage", LUA_TO_C_BIND(get_legacy_controls_storage) },
      { "set_legacy_controls_storage", LUA_TO_C_BIND(set_legacy_controls_storage) },
      { "create_camera", LUA_TO_C_BIND(game_api_create_camera) },
      { "remove_camera", LUA_TO_C_BIND(game_api_remove_camera) },
      { "get_cameras", LUA_TO_C_BIND(game_api_get_cameras) },
      { "get_maps", LUA_TO_C_BIND(game_api_get_maps) },
      { "get_values", LUA_TO_C_BIND(game_api_get_values) },
    });
  }

  if (CurrentQuest::is_format_at_least({ 2, 1 })) {
    methods.insert(methods.end(), {
      { "add_audio_effect", LUA_TO_C_BIND(add_audio_effect) },
      { "set_audio_effect", LUA_TO_C_BIND(set_audio_effect) },
      { "remove_audio_effect", LUA_TO_C_BIND(remove_audio_effect) },
      { "remove_all_audio_effects", LUA_TO_C_BIND(remove_all_audio_effects) },
    });
  }

  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    methods.insert(methods.end(), {
      { "get_attack_item", LUA_TO_C_BIND(get_attack_item) },
      { "set_attack_item", LUA_TO_C_BIND(set_attack_item) },
      { "get_deep_water_ground_damage", LUA_TO_C_BIND(get_deep_water_ground_damage) },
      { "set_deep_water_ground_damage", LUA_TO_C_BIND(set_deep_water_ground_damage) },
      { "get_lava_ground_damage", LUA_TO_C_BIND(get_lava_ground_damage) },
      { "set_lava_ground_damage", LUA_TO_C_BIND(set_lava_ground_damage) },
      { "get_ice_ground_acceleration", LUA_TO_C_BIND(get_ice_ground_acceleration) },
      { "set_ice_ground_acceleration", LUA_TO_C_BIND(set_ice_ground_acceleration) },
      { "get_ice_ground_deceleration", LUA_TO_C_BIND(get_ice_ground_deceleration) },
      { "set_ice_ground_deceleration", LUA_TO_C_BIND(set_ice_ground_deceleration) },
    });
  }

  const std::vector<luaL_Reg> metamethods = {
    { "__gc", userdata_meta_gc },
    { "__newindex", userdata_meta_newindex_as_table },
    { "__index", userdata_meta_index_as_table },
  };

  register_type(game_module_name, functions, methods, metamethods);
}

}
