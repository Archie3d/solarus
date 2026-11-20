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
#ifndef SOLARUS_USER_PROPERTY_VALUE_H
#define SOLARUS_USER_PROPERTY_VALUE_H

#include "solarus/core/Common.h"
#include <string>

namespace Solarus {

/**
 * \brief Value of a user-defined custom property of a map entity.
 *
 * User properties can currently hold a string, a boolean, a number,
 * a direction4 (an integer between 0 and 3), a direction8
 * (an integer between 0 and 7), an enemy (an enemy breed name), an item
 * (an equipment item name), a sprite (a sprite animation set name),
 * a dialog (a dialog id) or an enum
 * (a string chosen among a quest-defined list of values) value.
 * A property with no explicit type is a string.
 *
 * This type is intentionally lightweight and independent from both
 * EntityData (map data file format) and Entity (runtime object), so that
 * both can share the same representation without depending on each other.
 */
class SOLARUS_API UserPropertyValue {

  public:

    /**
     * \brief Type of a user property value.
     */
    enum class Type {
        STRING,
        BOOLEAN,
        NUMBER,
        DIRECTION4,
        DIRECTION8,
        ENEMY,
        ITEM,
        SPRITE,
        DIALOG,
        ENUM
    };

    UserPropertyValue();
    UserPropertyValue(const std::string& value);
    UserPropertyValue(const char* value);
    UserPropertyValue(bool value);
    UserPropertyValue(double value);

    static UserPropertyValue make_direction4(int direction);
    static UserPropertyValue make_direction8(int direction);
    static UserPropertyValue make_enemy(const std::string& breed);
    static UserPropertyValue make_item(const std::string& item_name);
    static UserPropertyValue make_sprite(const std::string& sprite_id);
    static UserPropertyValue make_dialog(const std::string& dialog_id);
    static UserPropertyValue make_enum(const std::string& value);
    static bool is_valid_direction4(int direction);
    static bool is_valid_direction8(int direction);
    static bool is_valid_dialog_id(const std::string& dialog_id);

    Type get_type() const;
    bool is_string() const;
    const std::string& get_string() const;
    bool is_boolean() const;
    bool get_boolean() const;
    bool is_number() const;
    double get_number() const;
    bool is_direction4() const;
    int get_direction4() const;
    bool is_direction8() const;
    int get_direction8() const;
    bool is_enemy() const;
    const std::string& get_enemy() const;
    bool is_item() const;
    const std::string& get_item() const;
    bool is_sprite() const;
    const std::string& get_sprite() const;
    bool is_dialog() const;
    const std::string& get_dialog() const;
    bool is_enum() const;
    const std::string& get_enum() const;

    bool operator==(const UserPropertyValue& other) const;
    bool operator!=(const UserPropertyValue& other) const;

  private:

    UserPropertyValue(Type type, int direction);
    UserPropertyValue(Type type, const std::string& value);

    Type type;
    std::string string_value;
    bool boolean_value;
    double number_value;

};

}  // namespace Solarus

#endif
