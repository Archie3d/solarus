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
#include "solarus/core/QuestDatabase.h"
#include "solarus/core/QuestFiles.h"
#include "solarus/lua/LuaTools.h"
#include <ostream>
#include <sstream>

namespace Solarus {

const std::string EnumInfoTraits<ResourceType>::pretty_name = "resource type";

const EnumInfo<ResourceType>::names_type EnumInfoTraits<ResourceType>::names = {
    { ResourceType::MAP, "map" },
    { ResourceType::TILESET, "tileset" },
    { ResourceType::SPRITE, "sprite" },
    { ResourceType::MUSIC, "music" },
    { ResourceType::SOUND, "sound" },
    { ResourceType::ITEM, "item" },
    { ResourceType::ENEMY, "enemy" },
    { ResourceType::ENTITY, "entity" },
    { ResourceType::LANGUAGE, "language" },
    { ResourceType::FONT, "font" },
    { ResourceType::SHADER, "shader" }
};

namespace {

/**
 * \brief Implementation of the resource() function.
 * \param l The Lua state of the quest database file.
 * \return Number of values to return to Lua.
 */
int l_resource_element(lua_State* l) {

  return LuaTools::exception_boundary_handle(l, [&] {

    lua_getfield(l, LUA_REGISTRYINDEX, "database");
    QuestDatabase& database = *(static_cast<QuestDatabase*>(
        lua_touserdata(l, -1)
    ));
    lua_pop(l, 1);

    ResourceType resource_type =
        LuaTools::check_enum<ResourceType>(l, 1);
    const std::string& id = LuaTools::check_string_field(l, 2, "id");
    const std::string& description =
        LuaTools::opt_string_field(l, 2, "description", "");

    database.add(resource_type, id, description);

    return 0;
  });
}

/**
 * \brief Implementation of the file() function.
 * \param l The Lua state of the quest database file.
 * \return Number of values to return to Lua.
 */
int l_file(lua_State* l) {

  return LuaTools::exception_boundary_handle(l, [&] {

    lua_getfield(l, LUA_REGISTRYINDEX, "database");
    QuestDatabase& database = *(static_cast<QuestDatabase*>(
        lua_touserdata(l, -1)
    ));
    lua_pop(l, 1);

    const std::string& path = LuaTools::check_string_field(l, 1, "path");
    const std::string& author = LuaTools::opt_string_field(l, 1, "author", "");
    const std::string& license = LuaTools::opt_string_field(l, 1, "license", "");

    database.set_file_info(path, { author, license });

    return 0;
  });
}

/**
 * \brief Implementation of the user_property_enum() function.
 * \param l The Lua state of the quest database file.
 * \return Number of values to return to Lua.
 */
int l_user_property_enum(lua_State* l) {

  return LuaTools::exception_boundary_handle(l, [&] {

    lua_getfield(l, LUA_REGISTRYINDEX, "database");
    QuestDatabase& database = *(static_cast<QuestDatabase*>(
        lua_touserdata(l, -1)
    ));
    lua_pop(l, 1);

    const std::string& key = LuaTools::check_string_field(l, 1, "key");

    std::vector<std::string> values;
    lua_getfield(l, 1, "values");
    LuaTools::check_type(l, -1, LUA_TTABLE);
    const int length = static_cast<int>(lua_objlen(l, -1));
    for (int i = 1; i <= length; ++i) {
      lua_rawgeti(l, -1, i);
      values.push_back(LuaTools::check_string(l, -1));
      lua_pop(l, 1);
    }
    lua_pop(l, 1);

    database.set_enum_values(key, values);

    return 0;
  });
}

}  // Anonymous namespace.

/**
 * \brief Creates an empty quest database object.
 */
QuestDatabase::QuestDatabase() {

  for (size_t i = 0 ; i < EnumInfoTraits<ResourceType>::names.size(); ++i) {
    resource_maps.emplace(static_cast<ResourceType>(i), ResourceMap());
  }
}

/**
 * \brief Removes all resource elements and file information.
 */
void QuestDatabase::clear() {

  for (size_t i = 0; i < EnumInfoTraits<ResourceType>::names.size(); ++i) {
    resource_maps[static_cast<ResourceType>(i)].clear();
  }

  files.clear();
  enums.clear();
}

/**
 * \brief Returns whether there exists a resource element with the specified id.
 * \param resource_type A type of resource.
 * \param id The id to look for.
 * \return \c true if there exists an element with the specified id in this
 * resource type.
 */
bool QuestDatabase::resource_exists(ResourceType resource_type, const std::string& id) const {

  const ResourceMap& resource = get_resource_elements(resource_type);
  return resource.find(id) != resource.end();
}

/**
 * \brief Returns the list of element ids of the specified resource type.
 * \param resource_type A type of resource.
 * \return The ids of all declared element of this type
 */
const QuestDatabase::ResourceMap& QuestDatabase::get_resource_elements(
    ResourceType resource_type) const {

  return resource_maps.find(resource_type)->second;
}

/**
 * \brief Returns the list of element IDs of the specified resource type.
 * \param resource_type A type of resource.
 * \return The ids of all declared element of this type
 */
QuestDatabase::ResourceMap& QuestDatabase::get_resource_elements(
    ResourceType resource_type) {

  return resource_maps.find(resource_type)->second;
}

/**
 * \brief Adds a resource element to the list.
 * \param resource_type A type of resource.
 * \param id Id of the element to add.
 * \param description Description the element to add.
 * \return \c true if the element was added, \c false if an element with
 * this id already exists.
 */
bool QuestDatabase::add(
    ResourceType resource_type,
    const std::string& id,
    const std::string& description
) {
  ResourceMap& resource = get_resource_elements(resource_type);
  auto result = resource.emplace(id, description);
  return result.second;
}

/**
 * \brief Removes a resource element from the list.
 * \param resource_type A type of resource.
 * \param id Id of the element to remove.
 * \return \c true if the element was removed, \c false if such an element
 * did not exist.
 */
bool QuestDatabase::remove(
    ResourceType resource_type,
    const std::string& id
) {
  ResourceMap& resource = get_resource_elements(resource_type);
  return resource.erase(id) > 0;
}

/**
 * \brief Changes the id of a resource element from the list.
 * \param resource_type A type of resource.
 * \param old_id Id of the element to change.
 * \param new_id The new id to set.
 * \return \c true in case of success, \c false if the old id does not
 * exist or if the new id already exists.
 */
bool QuestDatabase::rename(
    ResourceType resource_type,
    const std::string& old_id,
    const std::string& new_id
) {
  if (!resource_exists(resource_type, old_id)) {
    return false;
  }
  if (resource_exists(resource_type, new_id)) {
    return false;
  }
  const std::string& description = get_description(resource_type, old_id);
  remove(resource_type, old_id);
  add(resource_type, new_id, description);
  return true;
}

/**
 * \brief Returns the description of a resource element.
 * \param resource_type A type of resource.
 * \param id Id of the element to get.
 * \return description The element description.
 * Returns an empty string if the element does not exist.
 */
std::string QuestDatabase::get_description(
    ResourceType resource_type,
    const std::string& id
) const {

  const ResourceMap& resource = get_resource_elements(resource_type);

  const auto& it = resource.find(id);
  if (it == resource.end()) {
    return "";
  }
  return it->second;
}

/**
 * \brief Sets the description of a resource element.
 * \param resource_type A type of resource.
 * \param id Id of the element to modify.
 * \param description The new description.
 * \return \c true in case of success, \c false if such an element does not
 * exist.
 */
bool QuestDatabase::set_description(
    ResourceType resource_type,
    const std::string& id,
    const std::string& description
) {
  if (!resource_exists(resource_type, id)) {
    return false;
  }

  ResourceMap& resource = get_resource_elements(resource_type);
  resource[id] = description;
  return true;
}

/**
 * \brief Returns the file information of the given path.
 * \param path A file or directory.
 * \return The file information or an empty object.
 */
const QuestDatabase::FileInfo& QuestDatabase::get_file_info(const std::string& path) const {

  const auto& it = files.find(path);
  if (it == files.end()) {
    static const FileInfo empty_info;
    return empty_info;
  }
  return it->second;
}

/**
 * \brief Sets the file information of the given path.
 * \param path A file or directory.
 * \param file_info The file information to set.
 */
void QuestDatabase::set_file_info(const std::string& path, const FileInfo& file_info) {

  if (file_info.is_empty()) {
    files.erase(path);
    return;
  }

  files[path] = file_info;
}

/**
 * \brief Returns whether there exists file information for the given path.
 * \param path A file or directory.
 * \return \c true if there are file information for this path.
 */
bool QuestDatabase::has_file_info(const std::string& path) const {

  return files.find(path) != files.end();
}

/**
 * \brief Removes the file information of the given path if any.
 * \param path A file or directory.
 */
void QuestDatabase::clear_file_info(const std::string& path) {

  files.erase(path);
}

/**
 * \brief Returns the file information of all files.
 * \return The file information of all files.
 */
std::map<std::string, QuestDatabase::FileInfo> QuestDatabase::get_all_file_info() const {
  return files;
}

/**
 * \brief Returns whether a user property enum is defined for the given key.
 * \param key A user property key.
 * \return \c true if at least one value is declared for this key.
 */
bool QuestDatabase::enum_exists(const std::string& key) const {

  return enums.find(key) != enums.end();
}

/**
 * \brief Returns the declared values of a user property enum.
 * \param key A user property key.
 * \return The values declared for this key, or an empty vector if none.
 */
const std::vector<std::string>& QuestDatabase::get_enum_values(const std::string& key) const {

  const auto& it = enums.find(key);
  if (it == enums.end()) {
    static const std::vector<std::string> empty;
    return empty;
  }
  return it->second;
}

/**
 * \brief Sets the declared values of a user property enum.
 * \param key A user property key.
 * \param values The values to declare for this key.
 * An empty vector removes the enum entry.
 */
void QuestDatabase::set_enum_values(const std::string& key, const std::vector<std::string>& values) {

  if (values.empty()) {
    enums.erase(key);
    return;
  }

  enums[key] = values;
}

/**
 * \brief Changes the key of a user property enum.
 * \param old_key Key of the enum to rename.
 * \param new_key The new key to set.
 * \return \c true in case of success, \c false if the old key does not
 * exist or if the new key already has its own declared values.
 */
bool QuestDatabase::rename_enum(const std::string& old_key, const std::string& new_key) {

  if (!enum_exists(old_key)) {
    return false;
  }
  if (enum_exists(new_key)) {
    return false;
  }

  enums[new_key] = enums[old_key];
  enums.erase(old_key);
  return true;
}

/**
 * \copydoc LuaData::import_from_lua
 */
bool QuestDatabase::import_from_lua(lua_State* l) {

  lua_pushlightuserdata(l, this);
  lua_setfield(l, LUA_REGISTRYINDEX, "database");

  // We register only one C function for all resource types.
  lua_register(l, "resource", l_resource_element);
  for (const auto& kvp: EnumInfoTraits<ResourceType>::names) {
    std::ostringstream oss;
    oss << "function " << kvp.second << "(t) resource('"
      << kvp.second << "', t) end";
    luaL_dostring(l, oss.str().c_str());
  }

  lua_register(l, "file", l_file);
  lua_register(l, "user_property_enum", l_user_property_enum);

  if (lua_pcall(l, 0, 0, 0) != 0) {
    Debug::error(std::string("Failed to load quest resource list 'project_db.dat': ") + lua_tostring(l, -1));
    lua_pop(l, 1);
    return false;
  }

  return true;
}

/**
 * \copydoc LuaData::export_to_lua
 */
bool QuestDatabase::export_to_lua(std::ostream& out) const {

  // Save each resource.
  for (const auto& kvp: EnumInfoTraits<ResourceType>::names) {

    const ResourceMap& resource = get_resource_elements(kvp.first);
    for (const auto& element: resource) {

      const std::string& id = element.first;
      const std::string& description = element.second;

      if (description.empty()) {
        out << kvp.second
            << "{ id = \""
            << escape_string(id)
            << "\" }\n";
      } else {
        out << kvp.second
            << "{ id = \""
            << escape_string(id)
            << "\", description = \""
            << escape_string(description)
            << "\" }\n";
      }
    }
    out << "\n";
  }

  // Save file information.
  for (const auto& kvp : files) {
    const std::string& path = kvp.first;
    const FileInfo& info = kvp.second;
    if (info.is_empty()) {
      continue;
    }
    out << "file{ path = \""
        << escape_string(path)
        << "\",";
    if (!info.author.empty()) {
      out << " author = \""
        << escape_string(info.author)
        << "\",";
    }
    if (!info.license.empty()) {
      out << " license = \""
        << escape_string(info.license)
        << "\"";
    }
    out << " }\n";
  }

  // Save user property enums.
  for (const auto& kvp : enums) {
    const std::string& key = kvp.first;
    const std::vector<std::string>& values = kvp.second;

    out << "user_property_enum{ key = \""
        << escape_string(key)
        << "\", values = { ";
    for (size_t i = 0; i < values.size(); ++i) {
      if (i > 0) {
        out << ", ";
      }
      out << "\"" << escape_string(values[i]) << "\"";
    }
    out << " } }\n";
  }

  return true;
}

}

