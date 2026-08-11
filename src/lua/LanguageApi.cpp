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
#include "solarus/core/QuestFiles.h"
#include "solarus/lua/LuaBind.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
#include <optional>
#include <vector>

namespace Solarus {

/**
 * Name of the Lua table representing the language module.
 */
const std::string LuaContext::language_module_name = "sol.language";

/**
 * \brief Pushes a dialog onto the stack.
 * \param l A Lua context.
 * \param dialog A dialog.
 */
void LuaContext::push_dialog(lua_State* l, const Dialog& dialog) {

  lua_newtable(l);

  // Dialog id.
  push_string(l, dialog.get_id());
  lua_setfield(l, -2, "id");

  // Text.
  push_string(l, dialog.get_text());
  lua_setfield(l, -2, "text");

  // User properties.
  const std::map<std::string, std::string>& properties =
      dialog.get_properties();
  for (const auto& kvp: properties) {
    push_string(l, kvp.second);
    lua_setfield(l, -2, kvp.first.c_str());
  }
}

/**
 * \brief Implementation of sol.language.get_language().
 * \return The current language code, or an empty optional if no language
 * is set.
 */
static std::optional<std::string> get_language() {

  const std::string& language = CurrentQuest::get_language();
  if (language.empty()) {
    return std::nullopt;
  }
  return language;
}

/**
 * \brief Implementation of sol.language.set_language().
 * \param l The Lua context that is calling this function.
 * \param language_code Code of the language to set.
 */
static void set_language(lua_State* l, const std::string& language_code) {

  if (!CurrentQuest::has_language(language_code)) {
    LuaTools::arg_error(l, 1, std::string("No such language: '") + language_code + "'");
  }
  CurrentQuest::set_language(language_code);
}

/**
 * \brief Implementation of sol.language.get_language_name().
 * \param l The Lua context that is calling this function.
 * \param language_code_arg Code of the language to get the name of, or
 * an empty optional to use the current language.
 * \return The human-readable name of the language.
 */
static std::string get_language_name(lua_State* l, const std::optional<std::string>& language_code_arg) {

  std::string language_code;
  if (language_code_arg.has_value()) {
    language_code = language_code_arg.value();
    if (!CurrentQuest::has_language(language_code)) {
      LuaTools::arg_error(l, 1, std::string("No such language: '") + language_code + "'");
    }
  }
  else {
    language_code = CurrentQuest::get_language();
    if (language_code.empty()) {
      LuaTools::error(l, "No language is set");
    }
  }

  return CurrentQuest::get_language_name(language_code);
}

/**
 * \brief Implementation of sol.language.get_languages().
 * \return The list of all language codes of the quest.
 */
static std::vector<std::string> get_languages() {

  const std::map<std::string, std::string>& languages =
      CurrentQuest::get_resources(ResourceType::LANGUAGE);

  std::vector<std::string> language_codes;
  language_codes.reserve(languages.size());
  for (const auto& kvp: languages) {
    language_codes.push_back(kvp.first);
  }
  return language_codes;
}

/**
 * \brief Implementation of sol.language.get_string().
 * \param l The Lua context that is calling this function.
 * \param key Key of the string to get.
 * \return The value of this string in the current language, or an empty
 * optional if there is no such string.
 */
static std::optional<std::string> get_string(lua_State* l, const std::string& key) {

  const std::string& language = CurrentQuest::get_language();
  if (language.empty()) {
    LuaTools::error(l, "No language was set");
  }

  if (!CurrentQuest::string_exists(key)) {
    return std::nullopt;
  }
  return CurrentQuest::get_string(key);
}

/**
 * \brief Implementation of sol.language.get_dialog().
 * \param l The Lua context that is calling this function.
 * \param dialog_id Id of the dialog to get.
 * \return 1 OnStack value: the dialog table, or nil if there is no such
 * dialog.
 */
static LuaBind::OnStack get_dialog(lua_State* l, const std::string& dialog_id) {

  const std::string& language = CurrentQuest::get_language();
  if (language.empty()) {
    LuaTools::error(l, "No language was set");
  }

  if (!CurrentQuest::dialog_exists(dialog_id)) {
    lua_pushnil(l);
  }
  else {
    LuaContext::push_dialog(l, CurrentQuest::get_dialog(dialog_id));
  }
  return { 1 };
}

/**
 * \brief Initializes the language features provided to Lua.
 */
void LuaContext::register_language_module() {

  const std::vector<luaL_Reg> functions = {
      { "get_language", LUA_TO_C_BIND(get_language) },
      { "set_language", LUA_TO_C_BIND(set_language) },
      { "get_language_name", LUA_TO_C_BIND(get_language_name) },
      { "get_languages", LUA_TO_C_BIND(get_languages) },
      { "get_string", LUA_TO_C_BIND(get_string) },
      { "get_dialog", LUA_TO_C_BIND(get_dialog) }
  };

  register_functions(language_module_name, functions);
}

}

