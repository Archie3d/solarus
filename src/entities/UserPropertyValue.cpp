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
#include "solarus/entities/UserPropertyValue.h"

namespace Solarus {

/**
 * \brief Creates a value of type string, initially empty.
 */
UserPropertyValue::UserPropertyValue():
    type(Type::STRING),
    string_value(),
    boolean_value(false),
    number_value(0.0) {
}

/**
 * \brief Creates a value of type string.
 * \param value The value.
 */
UserPropertyValue::UserPropertyValue(const std::string& value):
    type(Type::STRING),
    string_value(value),
    boolean_value(false),
    number_value(0.0) {
}

/**
 * \brief Creates a value of type string.
 *
 * This overload makes sure that string literal parameters
 * won't get converted to bool.
 *
 * \param value The value.
 */
UserPropertyValue::UserPropertyValue(const char* value):
    UserPropertyValue(std::string(value)) {
}

/**
 * \brief Creates a value of type boolean.
 * \param value The value.
 */
UserPropertyValue::UserPropertyValue(bool value):
    type(Type::BOOLEAN),
    string_value(),
    boolean_value(value),
    number_value(0.0) {
}

/**
 * \brief Creates a value of type number.
 * \param value The value.
 */
UserPropertyValue::UserPropertyValue(double value):
    type(Type::NUMBER),
    string_value(),
    boolean_value(false),
    number_value(value) {
}

/**
 * \brief Returns the type of this value.
 * \return The value type.
 */
UserPropertyValue::Type UserPropertyValue::get_type() const {
  return type;
}

/**
 * \brief Returns whether this value is a string.
 * \return \c true if this value is a string.
 */
bool UserPropertyValue::is_string() const {
  return type == Type::STRING;
}

/**
 * \brief Returns the string value.
 *
 * This value must be a string.
 *
 * \return The string value.
 */
const std::string& UserPropertyValue::get_string() const {

  SOLARUS_REQUIRE(is_string(), "This user property value is not a string");
  return string_value;
}

/**
 * \brief Returns whether this value is a boolean.
 * \return \c true if this value is a boolean.
 */
bool UserPropertyValue::is_boolean() const {
  return type == Type::BOOLEAN;
}

/**
 * \brief Returns the boolean value.
 *
 * This value must be a boolean.
 *
 * \return The boolean value.
 */
bool UserPropertyValue::get_boolean() const {

  SOLARUS_REQUIRE(is_boolean(), "This user property value is not a boolean");
  return boolean_value;
}

/**
 * \brief Returns whether this value is a number.
 * \return \c true if this value is a number.
 */
bool UserPropertyValue::is_number() const {
  return type == Type::NUMBER;
}

/**
 * \brief Returns the number value.
 *
 * This value must be a number.
 *
 * \return The number value.
 */
double UserPropertyValue::get_number() const {

  SOLARUS_REQUIRE(is_number(), "This user property value is not a number");
  return number_value;
}

/**
 * \brief Returns whether two values are equal.
 * \param other The value to compare.
 * \return \c true if both values are equal.
 */
bool UserPropertyValue::operator==(const UserPropertyValue& other) const {

  if (type != other.type) {
    return false;
  }

  switch (type) {
    case Type::STRING:
      return string_value == other.string_value;
    case Type::BOOLEAN:
      return boolean_value == other.boolean_value;
    case Type::NUMBER:
      return number_value == other.number_value;
  }

  return false;
}

/**
 * \brief Returns whether two values are different.
 * \param other The value to compare.
 * \return \c true if both values are different.
 */
bool UserPropertyValue::operator!=(const UserPropertyValue& other) const {
  return !(*this == other);
}

}  // namespace Solarus
