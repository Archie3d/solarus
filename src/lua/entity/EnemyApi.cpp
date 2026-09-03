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
#include "solarus/entities/Enemy.h"
#include "solarus/entities/GroundInfo.h"
#include "solarus/entities/Entities.h"
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/entities/Hero.h"
#include "solarus/graphics/Sprite.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include <sstream>

namespace Solarus {

/**
 * \brief Returns whether a value is a userdata of type enemy.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return \c true if the value at this index is an enemy.
 */
bool LuaContext::is_enemy(lua_State* l, int index) {
  return is_userdata(l, index, get_entity_internal_type_name(EntityType::ENEMY));
}

/**
 * \brief Checks that the userdata at the specified index of the stack is an
 * enemy and returns it.
 * \param l A Lua context.
 * \param index An index in the stack.
 * \return The enemy.
 */
std::shared_ptr<Enemy> LuaContext::check_enemy(lua_State* l, int index) {
  return std::static_pointer_cast<Enemy>(check_userdata(
      l, index, get_entity_internal_type_name(EntityType::ENEMY)
  ));
}

/**
 * \brief Pushes an enemy userdata onto the stack.
 * \param l A Lua context.
 * \param enemy An enemy.
 */
void LuaContext::push_enemy(lua_State* l, Enemy& enemy) {
  push_userdata(l, enemy);
}

/**
 * \brief Implementation of enemy:get_breed().
 */
static const std::string& get_breed(Enemy& enemy) {
  return enemy.get_breed();
}

/**
 * \brief Implementation of enemy:get_life().
 */
static int get_life(Enemy& enemy) {
  return enemy.get_life();
}

/**
 * \brief Implementation of enemy:set_life().
 */
static void set_life(Enemy& enemy, int life) {
  enemy.set_life(life);
}

/**
 * \brief Implementation of enemy:add_life().
 */
static void add_life(Enemy& enemy, int points) {
  enemy.set_life(enemy.get_life() + points);
}

/**
 * \brief Implementation of enemy:remove_life().
 */
static void remove_life(Enemy& enemy, int points) {
  enemy.set_life(enemy.get_life() - points);
}

/**
 * \brief Implementation of enemy:get_damage().
 */
static int get_damage(Enemy& enemy) {
  return enemy.get_damage();
}

/**
 * \brief Implementation of enemy:set_damage().
 */
static void set_damage(Enemy& enemy, int damage) {
  enemy.set_damage(damage);
}

/**
 * \brief Implementation of enemy:is_pushed_back_when_hurt().
 */
static bool is_pushed_back_when_hurt(Enemy& enemy) {
  return enemy.get_pushed_back_when_hurt();
}

/**
 * \brief Implementation of enemy:set_pushed_back_when_hurt().
 * \param push_back_arg Either the new value or nullopt which becomes true.
 */
static void set_pushed_back_when_hurt(Enemy& enemy, std::optional<bool> push_back_arg) {
  bool push_back = push_back_arg.value_or(true);
  enemy.set_pushed_back_when_hurt(push_back);
}

/**
 * \brief Implementation of enemy:get_push_hero_on_sword().
 */
static bool get_push_hero_on_sword(Enemy& enemy) {
  return enemy.get_push_hero_on_sword();
}

/**
 * \brief Implementation of enemy:set_push_hero_on_sword().
 * \param push_arg Either the new value or nullopt which becomes true.
 */
static void set_push_hero_on_sword(Enemy& enemy, std::optional<bool> push_arg) {
  bool push = push_arg.value_or(true);
  enemy.set_push_hero_on_sword(push);
}

/**
 * \brief Implementation of enemy:get_can_hurt_hero_running().
 */
static bool get_can_hurt_hero_running(Enemy& enemy) {
  return enemy.get_can_hurt_hero_running();
}

/**
 * \brief Implementation of enemy:set_can_hurt_hero_running().
 * \param can_hurt_hero_running_arg Either the new value or nullopt which
 * becomes true.
 */
static void set_can_hurt_hero_running(Enemy& enemy, std::optional<bool> can_hurt_hero_running_arg) {
  bool can_hurt_hero_running = can_hurt_hero_running_arg.value_or(true);
  enemy.set_can_hurt_hero_running(can_hurt_hero_running);
}

/**
 * \brief Implementation of enemy:get_hurt_style().
 */
static Enemy::HurtStyle get_hurt_style(Enemy& enemy) {
  return enemy.get_hurt_style();
}

/**
 * \brief Implementation of enemy:set_hurt_style().
 */
static void set_hurt_style(Enemy& enemy, Enemy::HurtStyle hurt_style) {
  enemy.set_hurt_style(hurt_style);
}

/**
 * \brief Implementation of enemy:get_dying_sprite_id().
 * \return The dying sprite id, or nullopt if none is set.
 */
static std::optional<std::string> get_dying_sprite_id(Enemy& enemy) {
  const std::string& dying_sprite_id = enemy.get_dying_sprite_id();
  return dying_sprite_id.empty() ? std::nullopt : std::make_optional(dying_sprite_id);
}

/**
 * \brief Implementation of enemy:set_dying_sprite_id().
 * \param dying_sprite_id_arg Either the new value or nullopt which clears
 * the dying sprite id.
 */
static void set_dying_sprite_id(Enemy& enemy, std::optional<std::string> dying_sprite_id_arg) {
  enemy.set_dying_sprite_id(dying_sprite_id_arg.value_or(""));
}

/**
 * \brief Implementation of enemy:get_can_attack().
 */
static bool get_can_attack(Enemy& enemy) {
  return enemy.get_can_attack();
}

/**
 * \brief Implementation of enemy:set_can_attack().
 * \param can_attack_arg Either the new value or nullopt which becomes true.
 */
static void set_can_attack(Enemy& enemy, std::optional<bool> can_attack_arg) {
  bool can_attack = can_attack_arg.value_or(true);
  enemy.set_can_attack(can_attack);
}

/**
 * \brief Implementation of enemy:get_minimum_shield_needed().
 */
static int get_minimum_shield_needed(Enemy& enemy) {
  return enemy.get_minimum_shield_needed();
}

/**
 * \brief Implementation of enemy:set_minimum_shield_needed().
 */
static void set_minimum_shield_needed(Enemy& enemy, int shield_level) {
  enemy.set_minimum_shield_needed(shield_level);
}

/**
 * \brief Implementation of enemy:get_attack_consequence().
 *
 * Kept partially raw: the return value is a number, a string or a function
 * depending on the reaction type.
 */
static LuaBind::OnStack get_attack_consequence(lua_State* l, Enemy& enemy, EnemyAttack attack) {
  const EnemyReaction::Reaction& reaction = enemy.get_attack_consequence(attack, nullptr);
  if (reaction.type == EnemyReaction::ReactionType::HURT) {
    // Return the life damage.
    lua_pushinteger(l, reaction.life_lost);
  }
  else if (reaction.type == EnemyReaction::ReactionType::LUA_CALLBACK) {
    // Return the callback.
    reaction.callback.push(l);
  }
  else {
    // Return a string.
    LuaContext::push_string(l, enum_to_name(reaction.type));
  }
  return { 1 };
}

/**
 * \brief Implementation of enemy:set_attack_consequence().
 *
 * Kept partially raw: the third argument may be a number, a string or a
 * function.
 */
static void set_attack_consequence(lua_State* l, Enemy& enemy, EnemyAttack attack) {
  if (lua_isnumber(l, 3)) {
    int life_points = LuaTools::check_int(l, 3);
    if (life_points < 0) {
      std::ostringstream oss;
      oss << "Invalid life points number for attack consequence: '"
          << life_points << "'";
      LuaTools::arg_error(l, 3, oss.str());
    }
    enemy.set_attack_consequence(attack, EnemyReaction::ReactionType::HURT, life_points);
  }
  else if (lua_isstring(l, 3)) {
    EnemyReaction::ReactionType reaction = LuaTools::check_enum<EnemyReaction::ReactionType>(l, 3);
    enemy.set_attack_consequence(attack, reaction);
  }
  else if (lua_isfunction(l, 3)) {
    ScopedLuaRef callback = LuaTools::check_function(l, 3);
    enemy.set_attack_consequence(attack, EnemyReaction::ReactionType::LUA_CALLBACK, 0, callback);
  }
  else {
    LuaTools::type_error(l, 3, "number, string or function");
  }
}

/**
 * \brief Implementation of enemy:get_attack_consequence_sprite().
 *
 * Kept partially raw: the return value is a number, a string or a function
 * depending on the reaction type.
 */
static LuaBind::OnStack get_attack_consequence_sprite(lua_State* l, Enemy& enemy, Sprite& sprite, EnemyAttack attack) {
  const EnemyReaction::Reaction& reaction = enemy.get_attack_consequence(attack, &sprite);
  if (reaction.type == EnemyReaction::ReactionType::HURT) {
    lua_pushinteger(l, reaction.life_lost);
  }
  else if (reaction.type == EnemyReaction::ReactionType::LUA_CALLBACK) {
    reaction.callback.push(l);
  }
  else {
    LuaContext::push_string(l, enum_to_name(reaction.type));
  }
  return { 1 };
}

/**
 * \brief Implementation of enemy:set_attack_consequence_sprite().
 *
 * Kept partially raw: the fourth argument may be a number, a string or a
 * function.
 */
static void set_attack_consequence_sprite(lua_State* l, Enemy& enemy, Sprite& sprite, EnemyAttack attack) {
  if (lua_isnumber(l, 4)) {
    int life_points = LuaTools::check_int(l, 4);
    if (life_points < 0) {
      std::ostringstream oss;
      oss << "Invalid life points number for attack consequence: '"
          << life_points << "'";
      LuaTools::arg_error(l, 4, oss.str());
    }
    enemy.set_attack_consequence_sprite(sprite, attack, EnemyReaction::ReactionType::HURT, life_points);
  }
  else if (lua_isstring(l, 4)) {
    EnemyReaction::ReactionType reaction = LuaTools::check_enum<EnemyReaction::ReactionType>(l, 4);
    enemy.set_attack_consequence_sprite(sprite, attack, reaction);
  }
  else if (lua_isfunction(l, 4)) {
    ScopedLuaRef callback = LuaTools::check_function(l, 4);
    enemy.set_attack_consequence_sprite(sprite, attack, EnemyReaction::ReactionType::LUA_CALLBACK, 0, callback);
  }
  else {
    LuaTools::type_error(l, 4, "number, string or function");
  }
}

/**
 * \brief Implementation of enemy:set_default_attack_consequences().
 */
static void set_default_attack_consequences(Enemy& enemy) {
  enemy.set_default_attack_consequences();
}

/**
 * \brief Implementation of enemy:set_default_attack_consequences_sprite().
 */
static void set_default_attack_consequences_sprite(Enemy& enemy, Sprite& sprite) {
  enemy.set_default_attack_consequences_sprite(sprite);
}

/**
 * \brief Implementation of enemy:get_savegame_variable().
 * \return The savegame variable, or nullopt if this enemy is not saved.
 */
static std::optional<std::string> get_savegame_variable(Enemy& enemy) {
  if (!enemy.is_saved()) {
    return std::nullopt;
  }
  return enemy.get_savegame_variable();
}

/**
 * \brief Implementation of enemy:is_invincible().
 */
static bool is_invincible(Enemy& enemy) {
  return enemy.is_invulnerable();
}

/**
 * \brief Implementation of enemy:set_invincible().
 * \param invincible_arg Either the new value or nullopt which becomes true.
 * \param duration_arg Either the duration in milliseconds or nullopt which
 * becomes 0 (unlimited duration).
 */
static void set_invincible(Enemy& enemy, std::optional<bool> invincible_arg, std::optional<int> duration_arg) {
  bool invincible = invincible_arg.value_or(true);
  uint32_t duration = static_cast<uint32_t>(duration_arg.value_or(0));
  enemy.set_invincible(invincible, duration);
}

/**
 * \brief Implementation of enemy:set_invincible_sprite().
 *
 * \deprecated Since Solarus 2.1. Use enemy:set_no_attack_consequences_sprite() instead.
 */
static void set_invincible_sprite(LuaContext& context, Enemy& enemy, Sprite& sprite) {
  context.warning_deprecated_removal(
      { 2, 1 },
      { 2, 4 },
      "enemy:set_invincible_sprite()",
      "Use enemy:set_no_attack_consequences_sprite() instead.");
  enemy.set_no_attack_consequences_sprite(sprite);
}

/**
 * \brief Implementation of enemy:set_no_attack_consequences().
 */
static void set_no_attack_consequences(Enemy& enemy) {
  enemy.set_no_attack_consequences();
}

/**
 * \brief Implementation of enemy:set_no_attack_consequences_sprite().
 */
static void set_no_attack_consequences_sprite(Enemy& enemy, Sprite& sprite) {
  enemy.set_no_attack_consequences_sprite(sprite);
}

/**
 * \brief Implementation of enemy:get_treasure().
 */
static LuaBind::OnStack get_treasure(lua_State* l, Enemy& enemy) {
  const Treasure& treasure = enemy.get_treasure();

  if (treasure.get_item_name().empty()) {
    // No treasure: return nil.
    lua_pushnil(l);
    return { 1 };
  }

  LuaContext::push_string(l, treasure.get_item_name());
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
 * \brief Implementation of enemy:set_treasure().
 */
static void set_treasure(
    lua_State* l,
    Enemy& enemy,
    std::optional<std::string> item_name_arg,
    std::optional<int> variant_arg,
    std::optional<std::string> savegame_variable_arg
) {
  const std::string& item_name = item_name_arg.value_or("");
  const int variant = variant_arg.value_or(1);
  const std::string& savegame_variable = savegame_variable_arg.value_or("");

  if (!savegame_variable.empty()
      && !LuaTools::is_valid_lua_identifier(savegame_variable)) {
    LuaTools::arg_error(l, 4,
        std::string("savegame variable identifier expected, got '")
    + savegame_variable + "'");
  }

  enemy.set_treasure(Treasure(item_name, variant, savegame_variable));
}

/**
 * \brief Implementation of enemy:is_traversable().
 */
static bool is_traversable(Enemy& enemy) {
  return enemy.is_traversable();
}

/**
 * \brief Implementation of enemy:set_traversable().
 * \param traversable_arg Either the new value or nullopt which becomes true.
 */
static void set_traversable(Enemy& enemy, std::optional<bool> traversable_arg) {
  bool traversable = traversable_arg.value_or(true);
  enemy.set_traversable(traversable);
}

/**
 * \brief Implementation of enemy:get_attacking_collision_mode().
 */
static CollisionMode get_attacking_collision_mode(Enemy& enemy) {
  return enemy.get_attacking_collision_mode();
}

/**
 * \brief Implementation of enemy:set_attacking_collision_mode().
 *
 * Kept partially raw: the accepted collision mode names exclude "none" and
 * "custom".
 */
static void set_attacking_collision_mode(lua_State* l, Enemy& enemy) {
  CollisionMode attacking_collision_mode = LuaTools::check_enum<CollisionMode>(l, 2,
      EnumInfoTraits<CollisionMode>::names_no_none_no_custom
  );
  enemy.set_attacking_collision_mode(attacking_collision_mode);
}

/**
 * \brief Implementation of enemy:get_obstacle_behavior().
 */
static Enemy::ObstacleBehavior get_obstacle_behavior(Enemy& enemy) {
  return enemy.get_obstacle_behavior();
}

/**
 * \brief Implementation of enemy:set_obstacle_behavior().
 */
static void set_obstacle_behavior(Enemy& enemy, Enemy::ObstacleBehavior behavior) {
  enemy.set_obstacle_behavior(behavior);
}

/**
 * \brief Implementation of enemy:can_traverse_ground().
 */
static bool can_traverse_ground(Enemy& enemy, Ground ground) {
  return enemy.can_traverse_ground(ground);
}

/**
 * \brief Implementation of enemy:set_can_traverse_ground().
 */
static void set_can_traverse_ground(Enemy& enemy, Ground ground, bool traversable) {
  enemy.set_can_traverse_ground(ground, traversable);
}

/**
 * \brief Implementation of enemy:get_immobilization_duration().
 */
static int get_immobilization_duration(Enemy& enemy) {
  return enemy.get_immobilization_duration();
}

/**
 * \brief Implementation of enemy:set_immobilization_duration().
 */
static void set_immobilization_duration(Enemy& enemy, int duration) {
  enemy.set_immobilization_duration(duration);
}

/**
 * \brief Implementation of enemy:get_attack_failure_sound().
 */
static std::optional<std::string> get_attack_failure_sound(Enemy& enemy) {
  const std::string& sound_id = enemy.get_attack_failure_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of enemy:set_attack_failure_sound().
 */
static void set_attack_failure_sound(Enemy& enemy, std::optional<std::string> sound_id_arg) {
  enemy.set_attack_failure_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of enemy:get_falling_sound().
 */
static std::optional<std::string> get_falling_sound(Enemy& enemy) {
  const std::string& sound_id = enemy.get_falling_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of enemy:set_falling_sound().
 */
static void set_falling_sound(Enemy& enemy, std::optional<std::string> sound_id_arg) {
  enemy.set_falling_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of enemy:get_sinking_sound().
 */
static std::optional<std::string> get_sinking_sound(Enemy& enemy) {
  const std::string& sound_id = enemy.get_sinking_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of enemy:set_sinking_sound().
 */
static void set_sinking_sound(Enemy& enemy, std::optional<std::string> sound_id_arg) {
  enemy.set_sinking_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of enemy:get_dying_sound().
 */
static std::optional<std::string> get_dying_sound(Enemy& enemy) {
  const std::string& sound_id = enemy.get_dying_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of enemy:set_dying_sound().
 */
static void set_dying_sound(Enemy& enemy, std::optional<std::string> sound_id_arg) {
  enemy.set_dying_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of enemy:get_exploding_sound().
 */
static std::optional<std::string> get_exploding_sound(Enemy& enemy) {
  const std::string& sound_id = enemy.get_exploding_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of enemy:set_exploding_sound().
 */
static void set_exploding_sound(Enemy& enemy, std::optional<std::string> sound_id_arg) {
  enemy.set_exploding_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of enemy:get_hurt_sound().
 */
static std::optional<std::string> get_hurt_sound(Enemy& enemy) {
  const std::string& sound_id = enemy.get_hurt_sound_id();
  return sound_id.empty() ? std::nullopt : std::make_optional(sound_id);
}

/**
 * \brief Implementation of enemy:set_hurt_sound().
 */
static void set_hurt_sound(Enemy& enemy, std::optional<std::string> sound_id_arg) {
  enemy.set_hurt_sound_id(sound_id_arg.value_or(""));
}

/**
 * \brief Implementation of enemy:restart().
 */
static void restart(Enemy& enemy) {
  enemy.restart();
}

/**
 * \brief Implementation of enemy:hurt().
 */
static void hurt(Enemy& enemy, int life_points) {
  if (enemy.is_in_normal_state()) { //TODO check if default hero is okay...
    Hero& hero = enemy.get_default_hero();

    // Overriding the reaction of the script attack is what allows this
    // call to lift an indefinite invincibility set by enemy:set_invincible()
    // (equivalent to the historic enemy:set_invincible(), i.e.
    // set_no_attack_consequences()), exactly like an explicit
    // enemy:set_attack_consequence() call would (see set_attack_consequence()).
    // It must therefore happen before the is_invulnerable() check below,
    // so that legacy quests relying on enemy:hurt() to always take effect
    // keep working. A timed invincibility or the brief post-hit
    // invulnerability window are left untouched and still block the attack.
    enemy.set_attack_consequence(EnemyAttack::SCRIPT, EnemyReaction::ReactionType::HURT, life_points);
    if (!enemy.is_invulnerable()) {
      enemy.try_hurt(EnemyAttack::SCRIPT, hero, nullptr);
    }
  }
}

/**
 * \brief Implementation of enemy:is_immobilized().
 */
static bool is_immobilized(Enemy& enemy) {
  return enemy.is_immobilized();
}

/**
 * \brief Implementation of enemy:immobilize().
 */
static void immobilize(Enemy& enemy) {
  if (enemy.is_invulnerable()) {
    return;
  }

  if (enemy.is_in_normal_state() || enemy.is_immobilized()) { //TODO check if default hero is okay
    Hero& hero = enemy.get_default_hero();
    enemy.set_attack_consequence(EnemyAttack::SCRIPT, EnemyReaction::ReactionType::IMMOBILIZED, 0);
    enemy.try_hurt(EnemyAttack::SCRIPT, hero, nullptr);
  }
}

/**
 * \brief Implementation of enemy:create_enemy().
 */
static EntityPtr create_enemy(lua_State* l, Enemy& enemy) {
  LuaTools::check_type(l, 2, LUA_TTABLE);
  const std::string& name = LuaTools::opt_string_field(l, 2, "name", "");
  int layer = LuaTools::opt_layer_field(l, 2, "layer", enemy.get_map(), enemy.get_layer());
  int x = LuaTools::opt_int_field(l, 2, "x", 0);
  int y = LuaTools::opt_int_field(l, 2, "y", 0);
  int direction = LuaTools::opt_int_field(l, 2, "direction", 3);
  const std::string& breed = LuaTools::check_string_field(l, 2, "breed");
  const std::string& savegame_variable = LuaTools::opt_string_field(l, 2, "savegame_variable", "");
  const std::string& treasure_name = LuaTools::opt_string_field(l, 2, "treasure_name", "");
  int treasure_variant = LuaTools::opt_int_field(l, 2, "treasure_variant", 1);
  const std::string& treasure_savegame_variable = LuaTools::opt_string_field(l, 2, "treasure_savegame_variable", "");

  if (!savegame_variable.empty()
      && !LuaTools::is_valid_lua_identifier(savegame_variable)) {
    LuaTools::arg_error(l, 2, std::string(
        "Bad field 'savegame_variable' (invalid savegame variable identifier '")
    + savegame_variable + "'");
  }

  if (!treasure_savegame_variable.empty()
      && !LuaTools::is_valid_lua_identifier(treasure_savegame_variable)) {
    LuaTools::arg_error(l, 2, std::string(
        "Bad field 'treasure_savegame_variable' (invalid savegame variable identifier '")
    + treasure_savegame_variable + "'");
  }

  // Make x and y relative to the existing enemy.
  x += enemy.get_x();
  y += enemy.get_y();

  // Create the new enemy.
  Map& map = enemy.get_map();

  if (!map.is_loaded()) {
    LuaTools::error(l, "Cannot create enemy: this map is not running");
  }

  Game& game = map.get_game();
  const EntityPtr& entity = Enemy::create(
      game,
      breed,
      savegame_variable,
      name,
      layer,
      { x, y },
      direction,
      Treasure(treasure_name, treasure_variant, treasure_savegame_variable)
  );

  if (entity == nullptr) {
    // The enemy is saved as already dead.
    return nullptr;
  }

  map.get_entities().add_entity(entity);

  return entity;
}

/**
 * \brief Registers the enemy entity type in Lua.
 * \param common_methods Methods common to all entities.
 * \param metamethods Metamethods common to all entities.
 */
void LuaContext::register_enemy_entity(
  const std::vector<luaL_Reg>& common_methods,
  const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> enemy_methods = {
    { "get_breed", LUA_TO_C_BIND(get_breed) },
    { "get_life", LUA_TO_C_BIND(get_life) },
    { "set_life", LUA_TO_C_BIND(set_life) },
    { "add_life", LUA_TO_C_BIND(add_life) },
    { "remove_life", LUA_TO_C_BIND(remove_life) },
    { "get_damage", LUA_TO_C_BIND(get_damage) },
    { "set_damage", LUA_TO_C_BIND(set_damage) },
    { "is_pushed_back_when_hurt", LUA_TO_C_BIND(is_pushed_back_when_hurt) },
    { "set_pushed_back_when_hurt", LUA_TO_C_BIND(set_pushed_back_when_hurt) },
    { "get_push_hero_on_sword", LUA_TO_C_BIND(get_push_hero_on_sword) },
    { "set_push_hero_on_sword", LUA_TO_C_BIND(set_push_hero_on_sword) },
    { "get_can_hurt_hero_running", LUA_TO_C_BIND(get_can_hurt_hero_running) },
    { "set_can_hurt_hero_running", LUA_TO_C_BIND(set_can_hurt_hero_running) },
    { "get_hurt_style", LUA_TO_C_BIND(get_hurt_style) },
    { "set_hurt_style", LUA_TO_C_BIND(set_hurt_style) },
    { "get_can_attack", LUA_TO_C_BIND(get_can_attack) },
    { "set_can_attack", LUA_TO_C_BIND(set_can_attack) },
    { "get_minimum_shield_needed", LUA_TO_C_BIND(get_minimum_shield_needed) },
    { "set_minimum_shield_needed", LUA_TO_C_BIND(set_minimum_shield_needed) },
    { "get_attack_consequence", LUA_TO_C_BIND(get_attack_consequence) },
    { "set_attack_consequence", LUA_TO_C_BIND(set_attack_consequence) },
    { "get_attack_consequence_sprite", LUA_TO_C_BIND(get_attack_consequence_sprite) },
    { "set_attack_consequence_sprite", LUA_TO_C_BIND(set_attack_consequence_sprite) },
    { "set_default_attack_consequences", LUA_TO_C_BIND(set_default_attack_consequences) },
    { "set_default_attack_consequences_sprite", LUA_TO_C_BIND(set_default_attack_consequences_sprite) },
    { "is_invincible", LUA_TO_C_BIND(is_invincible) },
    { "set_invincible", LUA_TO_C_BIND(set_invincible) },
    { "set_invincible_sprite", LUA_TO_C_BIND(set_invincible_sprite) },
    { "set_no_attack_consequences", LUA_TO_C_BIND(set_no_attack_consequences) },
    { "set_no_attack_consequences_sprite", LUA_TO_C_BIND(set_no_attack_consequences_sprite) },
    { "has_layer_independent_collisions", LUA_TO_C_BIND(entity_api_has_layer_independent_collisions) },
    { "set_layer_independent_collisions", LUA_TO_C_BIND(entity_api_set_layer_independent_collisions) },
    { "get_treasure", LUA_TO_C_BIND(get_treasure) },
    { "set_treasure", LUA_TO_C_BIND(set_treasure) },
    { "is_traversable", LUA_TO_C_BIND(is_traversable) },
    { "set_traversable", LUA_TO_C_BIND(set_traversable) },
    { "get_obstacle_behavior", LUA_TO_C_BIND(get_obstacle_behavior) },
    { "set_obstacle_behavior", LUA_TO_C_BIND(set_obstacle_behavior) },
    { "get_immobilization_duration", LUA_TO_C_BIND(get_immobilization_duration) },
    { "set_immobilization_duration", LUA_TO_C_BIND(set_immobilization_duration) },
    { "restart", LUA_TO_C_BIND(restart) },
    { "hurt", LUA_TO_C_BIND(hurt) },
    { "immobilize", LUA_TO_C_BIND(immobilize) },
    { "create_enemy", LUA_TO_C_BIND(create_enemy) },
  };
  if (CurrentQuest::is_format_at_most({ 1, 5 })) {
    enemy_methods.insert(enemy_methods.end(), {
      // Available to all entities since 1.6.
      { "set_size", LUA_TO_C_BIND(entity_api_set_size) },
      { "set_origin", LUA_TO_C_BIND(entity_api_set_origin) },
      { "create_sprite", LUA_TO_C_BIND(entity_api_create_sprite) },
      { "remove_sprite", LUA_TO_C_BIND(entity_api_remove_sprite) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 1, 6 })) {
    enemy_methods.insert(enemy_methods.end(), {
      { "get_dying_sprite_id", LUA_TO_C_BIND(get_dying_sprite_id) },
      { "set_dying_sprite_id", LUA_TO_C_BIND(set_dying_sprite_id) },
      { "is_immobilized", LUA_TO_C_BIND(is_immobilized) },
      { "get_attacking_collision_mode", LUA_TO_C_BIND(get_attacking_collision_mode) },
      { "set_attacking_collision_mode", LUA_TO_C_BIND(set_attacking_collision_mode) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 0 })) {
    enemy_methods.insert(enemy_methods.end(), {
      { "get_savegame_variable", LUA_TO_C_BIND(get_savegame_variable) },
      { "get_attack_failure_sound", LUA_TO_C_BIND(get_attack_failure_sound) },
      { "set_attack_failure_sound", LUA_TO_C_BIND(set_attack_failure_sound) },
      { "get_falling_sound", LUA_TO_C_BIND(get_falling_sound) },
      { "set_falling_sound", LUA_TO_C_BIND(set_falling_sound) },
      { "get_sinking_sound", LUA_TO_C_BIND(get_sinking_sound) },
      { "set_sinking_sound", LUA_TO_C_BIND(set_sinking_sound) },
      { "get_dying_sound", LUA_TO_C_BIND(get_dying_sound) },
      { "set_dying_sound", LUA_TO_C_BIND(set_dying_sound) },
      { "get_exploding_sound", LUA_TO_C_BIND(get_exploding_sound) },
      { "set_exploding_sound", LUA_TO_C_BIND(set_exploding_sound) },
      { "get_hurt_sound", LUA_TO_C_BIND(get_hurt_sound) },
      { "set_hurt_sound", LUA_TO_C_BIND(set_hurt_sound) },
    });
  }
  if (CurrentQuest::is_format_at_least({ 2, 2 })) {
    enemy_methods.insert(enemy_methods.end(), {
      { "can_traverse_ground", LUA_TO_C_BIND(can_traverse_ground) },
      { "set_can_traverse_ground", LUA_TO_C_BIND(set_can_traverse_ground) },
    });
  }

  enemy_methods.insert(enemy_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
    get_entity_internal_type_name(EntityType::ENEMY),
    {},
    enemy_methods,
    metamethods
  );
}

}  // namespace Solarus
