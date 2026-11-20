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
 * \brief Creates a value of type direction4 or direction8.
 * \param type Type::DIRECTION4 or Type::DIRECTION8.
 * \param direction The direction value.
 */
UserPropertyValue::UserPropertyValue(Type type, int direction):
    type(type),
    string_value(),
    boolean_value(false),
    number_value(direction) {
}

/**
 * \brief Creates a value of type enemy, item, sprite, dialog or enum.
 * \param type Type::ENEMY, Type::ITEM, Type::SPRITE, Type::DIALOG or Type::ENUM.
 * \param value The enemy breed, item name, sprite id, dialog id or enum value.
 */
UserPropertyValue::UserPropertyValue(Type type, const std::string& value):
    type(type),
    string_value(value),
    boolean_value(false),
    number_value(0.0) {
}

/**
 * \brief Creates a value of type direction4.
 * \param direction The direction, between 0 (East) and 3 (South).
 * \return The corresponding value.
 */
UserPropertyValue UserPropertyValue::make_direction4(int direction) {

  SOLARUS_REQUIRE(is_valid_direction4(direction), "Invalid direction4 value");
  return UserPropertyValue(Type::DIRECTION4, direction);
}

/**
 * \brief Creates a value of type direction8.
 * \param direction The direction, between 0 (East) and 7 (South-East).
 * \return The corresponding value.
 */
UserPropertyValue UserPropertyValue::make_direction8(int direction) {

  SOLARUS_REQUIRE(is_valid_direction8(direction), "Invalid direction8 value");
  return UserPropertyValue(Type::DIRECTION8, direction);
}

/**
 * \brief Creates a value of type enemy.
 * \param breed The enemy breed.
 * \return The corresponding value.
 */
UserPropertyValue UserPropertyValue::make_enemy(const std::string& breed) {

  return UserPropertyValue(Type::ENEMY, breed);
}

/**
 * \brief Creates a value of type item.
 * \param item_name The equipment item name.
 * \return The corresponding value.
 */
UserPropertyValue UserPropertyValue::make_item(const std::string& item_name) {

  return UserPropertyValue(Type::ITEM, item_name);
}

/**
 * \brief Creates a value of type sprite.
 * \param sprite_id The sprite animation set id.
 * \return The corresponding value.
 */
UserPropertyValue UserPropertyValue::make_sprite(const std::string& sprite_id) {

  return UserPropertyValue(Type::SPRITE, sprite_id);
}

/**
 * \brief Creates a value of type dialog.
 * \param dialog_id The dialog id.
 * \return The corresponding value.
 */
UserPropertyValue UserPropertyValue::make_dialog(const std::string& dialog_id) {

  return UserPropertyValue(Type::DIALOG, dialog_id);
}

/**
 * \brief Creates a value of type enum.
 * \param value The enum value.
 * \return The corresponding value.
 */
UserPropertyValue UserPropertyValue::make_enum(const std::string& value) {

  return UserPropertyValue(Type::ENUM, value);
}

/**
 * \brief Returns whether a value is a valid direction4.
 * \param direction The value to check.
 * \return \c true if it is between 0 and 3.
 */
bool UserPropertyValue::is_valid_direction4(int direction) {
  return direction >= 0 && direction <= 3;
}

/**
 * \brief Returns whether a value is a valid direction8.
 * \param direction The value to check.
 * \return \c true if it is between 0 and 7.
 */
bool UserPropertyValue::is_valid_direction8(int direction) {
  return direction >= 0 && direction <= 7;
}

/**
 * \brief Returns whether a string is syntactically a valid dialog id.
 *
 * This only checks the syntax: the dialog is not required to exist, because
 * dialogs are specific to a language.
 *
 * \param dialog_id The string to check.
 * \return \c true if it is not empty and neither starts nor ends with a dot.
 */
bool UserPropertyValue::is_valid_dialog_id(const std::string& dialog_id) {
  return !dialog_id.empty() && dialog_id.front() != '.' && dialog_id.back() != '.';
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
 * \brief Returns whether this value is a direction4.
 * \return \c true if this value is a direction4.
 */
bool UserPropertyValue::is_direction4() const {
  return type == Type::DIRECTION4;
}

/**
 * \brief Returns the direction4 value.
 *
 * This value must be a direction4.
 *
 * \return The direction, between 0 (East) and 3 (South).
 */
int UserPropertyValue::get_direction4() const {

  SOLARUS_REQUIRE(is_direction4(), "This user property value is not a direction4");
  return static_cast<int>(number_value);
}

/**
 * \brief Returns whether this value is a direction8.
 * \return \c true if this value is a direction8.
 */
bool UserPropertyValue::is_direction8() const {
  return type == Type::DIRECTION8;
}

/**
 * \brief Returns the direction8 value.
 *
 * This value must be a direction8.
 *
 * \return The direction, between 0 (East) and 7 (South-East).
 */
int UserPropertyValue::get_direction8() const {

  SOLARUS_REQUIRE(is_direction8(), "This user property value is not a direction8");
  return static_cast<int>(number_value);
}

/**
 * \brief Returns whether this value is an enemy breed.
 * \return \c true if this value is an enemy breed.
 */
bool UserPropertyValue::is_enemy() const {
  return type == Type::ENEMY;
}

/**
 * \brief Returns the enemy breed value.
 *
 * This value must be an enemy breed.
 *
 * \return The enemy breed.
 */
const std::string& UserPropertyValue::get_enemy() const {

  SOLARUS_REQUIRE(is_enemy(), "This user property value is not an enemy breed");
  return string_value;
}

/**
 * \brief Returns whether this value is an equipment item name.
 * \return \c true if this value is an equipment item name.
 */
bool UserPropertyValue::is_item() const {
  return type == Type::ITEM;
}

/**
 * \brief Returns the equipment item name value.
 *
 * This value must be an equipment item name.
 *
 * \return The equipment item name.
 */
const std::string& UserPropertyValue::get_item() const {

  SOLARUS_REQUIRE(is_item(), "This user property value is not an equipment item name");
  return string_value;
}

/**
 * \brief Returns whether this value is a sprite id.
 * \return \c true if this value is a sprite id.
 */
bool UserPropertyValue::is_sprite() const {
  return type == Type::SPRITE;
}

/**
 * \brief Returns the sprite id value.
 *
 * This value must be a sprite id.
 *
 * \return The sprite id.
 */
const std::string& UserPropertyValue::get_sprite() const {

  SOLARUS_REQUIRE(is_sprite(), "This user property value is not a sprite id");
  return string_value;
}

/**
 * \brief Returns whether this value is a dialog id.
 * \return \c true if this value is a dialog id.
 */
bool UserPropertyValue::is_dialog() const {
  return type == Type::DIALOG;
}

/**
 * \brief Returns the dialog id value.
 *
 * This value must be a dialog id.
 *
 * \return The dialog id.
 */
const std::string& UserPropertyValue::get_dialog() const {

  SOLARUS_REQUIRE(is_dialog(), "This user property value is not a dialog id");
  return string_value;
}

/**
 * \brief Returns whether this value is an enum value.
 * \return \c true if this value is an enum value.
 */
bool UserPropertyValue::is_enum() const {
  return type == Type::ENUM;
}

/**
 * \brief Returns the enum value.
 *
 * This value must be an enum value.
 *
 * \return The enum value.
 */
const std::string& UserPropertyValue::get_enum() const {

  SOLARUS_REQUIRE(is_enum(), "This user property value is not an enum value");
  return string_value;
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
    case Type::ENEMY:
    case Type::ITEM:
    case Type::SPRITE:
    case Type::DIALOG:
    case Type::ENUM:
      return string_value == other.string_value;
    case Type::BOOLEAN:
      return boolean_value == other.boolean_value;
    case Type::NUMBER:
      return number_value == other.number_value;
    case Type::DIRECTION4:
    case Type::DIRECTION8:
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
