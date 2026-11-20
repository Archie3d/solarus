local map = ...
local game = map:get_game()

local function check_typed_property(property, expected_key, expected_value, expected_type)
  assert_equal(property.key, expected_key)
  assert_equal(property.value, expected_value)
  assert_equal(property.type, expected_type)
end

local function check_string_type()

  -- A property with no explicit type in the map file is a string.
  assert_equal(sensor_1:get_property("default_type_prop"), "a string")
end

local function check_boolean_type()

  -- Properties with an explicit boolean type are real Lua booleans.
  assert_equal(sensor_1:get_property("true_prop"), true)
  assert_equal(sensor_1:get_property("false_prop"), false)

  -- A boolean property can be changed to another boolean value.
  sensor_1:set_property("true_prop", false)
  assert_equal(sensor_1:get_property("true_prop"), false)
  sensor_1:set_property("true_prop", true)
  assert_equal(sensor_1:get_property("true_prop"), true)
end

local function check_number_type()

  -- Properties with an explicit number type are real Lua numbers.
  assert_equal(sensor_1:get_property("number_prop"), 3.5)

  -- A number property can be changed to another number value, integer
  -- or float, positive or negative.
  sensor_1:set_property("number_prop", 42)
  assert_equal(sensor_1:get_property("number_prop"), 42)
  sensor_1:set_property("number_prop", -12.75)
  assert_equal(sensor_1:get_property("number_prop"), -12.75)

  -- Restore the original value so later checks see a stable set of properties.
  sensor_1:set_property("number_prop", 3.5)
  assert_equal(sensor_1:get_property("number_prop"), 3.5)
end

local function check_direction4_type()

  -- Properties with an explicit direction4 type are plain Lua numbers.
  assert_equal(sensor_1:get_property("direction4_prop"), 2)

  -- Updating an existing direction4 property with a bare number keeps it
  -- a direction4 (sticky typing): no cast argument needed.
  sensor_1:set_property("direction4_prop", 0)
  assert_equal(sensor_1:get_property("direction4_prop"), 0)
  sensor_1:set_property("direction4_prop", 3)
  assert_equal(sensor_1:get_property("direction4_prop"), 3)

  -- Out-of-range values are rejected and the property is left unchanged.
  local success = pcall(function()
    sensor_1:set_property("direction4_prop", 4)
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("direction4_prop"), 3)

  success = pcall(function()
    sensor_1:set_property("direction4_prop", -1)
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("direction4_prop"), 3)

  -- Restore the original value so later checks see a stable set of properties.
  sensor_1:set_property("direction4_prop", 2)
  assert_equal(sensor_1:get_property("direction4_prop"), 2)
end

local function check_direction8_type()

  -- Properties with an explicit direction8 type are plain Lua numbers.
  assert_equal(sensor_1:get_property("direction8_prop"), 5)

  -- Updating an existing direction8 property with a bare number keeps it
  -- a direction8 (sticky typing): no cast argument needed.
  sensor_1:set_property("direction8_prop", 0)
  assert_equal(sensor_1:get_property("direction8_prop"), 0)
  sensor_1:set_property("direction8_prop", 7)
  assert_equal(sensor_1:get_property("direction8_prop"), 7)

  -- Out-of-range values are rejected and the property is left unchanged.
  local success = pcall(function()
    sensor_1:set_property("direction8_prop", 8)
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("direction8_prop"), 7)

  success = pcall(function()
    sensor_1:set_property("direction8_prop", -1)
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("direction8_prop"), 7)

  -- Restore the original value so later checks see a stable set of properties.
  sensor_1:set_property("direction8_prop", 5)
  assert_equal(sensor_1:get_property("direction8_prop"), 5)
end

local function check_enemy_type()

  -- Properties with an explicit enemy type are plain Lua strings.
  assert_equal(sensor_1:get_property("enemy_prop"), "slime_green")

  -- Updating an existing enemy property with a bare string keeps it
  -- an enemy (sticky typing): no cast argument needed.
  sensor_1:set_property("enemy_prop", "bugs/1179_on_restarted_called_twice")
  assert_equal(sensor_1:get_property("enemy_prop"), "bugs/1179_on_restarted_called_twice")
  sensor_1:set_property("enemy_prop", "slime_green")
  assert_equal(sensor_1:get_property("enemy_prop"), "slime_green")

  -- An unknown breed is rejected and the property is left unchanged.
  local success = pcall(function()
    sensor_1:set_property("enemy_prop", "no_such_breed")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("enemy_prop"), "slime_green")
end

local function check_item_type()

  -- Properties with an explicit item type are plain Lua strings.
  assert_equal(sensor_1:get_property("item_prop"), "sword")

  -- Updating an existing item property with a bare string keeps it
  -- an item (sticky typing): no cast argument needed.
  sensor_1:set_property("item_prop", "bomb")
  assert_equal(sensor_1:get_property("item_prop"), "bomb")
  sensor_1:set_property("item_prop", "sword")
  assert_equal(sensor_1:get_property("item_prop"), "sword")

  -- An unknown item name is rejected and the property is left unchanged.
  local success = pcall(function()
    sensor_1:set_property("item_prop", "no_such_item")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("item_prop"), "sword")
end

local function check_sprite_type()

  -- Properties with an explicit sprite type are plain Lua strings.
  assert_equal(sensor_1:get_property("sprite_prop"), "entities/bomb")

  -- Updating an existing sprite property with a bare string keeps it
  -- a sprite (sticky typing): no cast argument needed.
  sensor_1:set_property("sprite_prop", "entities/items")
  assert_equal(sensor_1:get_property("sprite_prop"), "entities/items")
  sensor_1:set_property("sprite_prop", "entities/bomb")
  assert_equal(sensor_1:get_property("sprite_prop"), "entities/bomb")

  -- An unknown sprite id is rejected and the property is left unchanged.
  local success = pcall(function()
    sensor_1:set_property("sprite_prop", "no_such_sprite")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("sprite_prop"), "entities/bomb")
end

local function check_dialog_type()

  -- Properties with an explicit dialog type are plain Lua strings.
  assert_equal(sensor_1:get_property("dialog_prop"), "npc.old_man.hello")

  -- Updating an existing dialog property with a bare string keeps it
  -- a dialog (sticky typing): no cast argument needed.
  -- The existence of the dialog is not checked since it depends on the
  -- language.
  sensor_1:set_property("dialog_prop", "npc.old_man.bye")
  assert_equal(sensor_1:get_property("dialog_prop"), "npc.old_man.bye")
  sensor_1:set_property("dialog_prop", "npc.old_man.hello")
  assert_equal(sensor_1:get_property("dialog_prop"), "npc.old_man.hello")

  -- A syntactically invalid dialog id is rejected and the property is
  -- left unchanged.
  for _, invalid_id in ipairs({ "", ".starts_with_dot", "ends_with_dot." }) do
    local success = pcall(function()
      sensor_1:set_property("dialog_prop", invalid_id)
    end)
    assert_equal(success, false)
    assert_equal(sensor_1:get_property("dialog_prop"), "npc.old_man.hello")
  end
end

local function check_enum_type()

  -- Properties with an explicit enum type are plain Lua strings.
  assert_equal(sensor_1:get_property("enum_prop"), "red")

  -- Updating an existing enum property with a bare string keeps it
  -- an enum (sticky typing): no cast argument needed.
  sensor_1:set_property("enum_prop", "green")
  assert_equal(sensor_1:get_property("enum_prop"), "green")
  sensor_1:set_property("enum_prop", "red")
  assert_equal(sensor_1:get_property("enum_prop"), "red")

  -- A value not declared for this property's key is rejected.
  local success = pcall(function()
    sensor_1:set_property("enum_prop", "purple")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("enum_prop"), "red")
end

local function check_new_enum_properties()

  -- A new property can be created as an enum by passing the explicit
  -- type as a third argument.
  assert_equal(sensor_1:get_property("brand_new_enum"), nil)
  sensor_1:set_property("brand_new_enum", "alpha", "enum")
  assert_equal(sensor_1:get_property("brand_new_enum"), "alpha")

  -- Without the cast argument, a brand new property is a plain string.
  sensor_1:set_property("brand_new_string_not_enum", "alpha")
  assert_equal(sensor_1:get_property("brand_new_string_not_enum"), "alpha")
  -- It stays a plain string afterwards too (no sticky typing without
  -- an existing enum property).
  sensor_1:set_property("brand_new_string_not_enum", "beta")
  assert_equal(sensor_1:get_property("brand_new_string_not_enum"), "beta")

  -- An invalid type name is rejected.
  local success = pcall(function()
    sensor_1:set_property("brand_new_enum", "alpha", "not_a_type")
  end)
  assert_equal(success, false)

  -- A value not declared for this property's key is rejected, even with
  -- an explicit type.
  success = pcall(function()
    sensor_1:set_property("brand_new_enum_invalid", "not_declared", "enum")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("brand_new_enum_invalid"), nil)

  -- An enum property can be explicitly retyped back to a plain
  -- boolean/number by passing a non-string value (no cast needed).
  sensor_1:set_property("brand_new_enum", 42)
  assert_equal(sensor_1:get_property("brand_new_enum"), 42)

  -- Clean up so later checks see a stable set of properties.
  sensor_1:set_property("brand_new_enum", nil)
  sensor_1:set_property("brand_new_string_not_enum", nil)
  assert_equal(sensor_1:get_property("brand_new_enum"), nil)
  assert_equal(sensor_1:get_property("brand_new_string_not_enum"), nil)
end

local function check_new_enemy_properties()

  -- A new property can be created as an enemy by passing the explicit
  -- type as a third argument.
  assert_equal(sensor_1:get_property("brand_new_enemy"), nil)
  sensor_1:set_property("brand_new_enemy", "slime_green", "enemy")
  assert_equal(sensor_1:get_property("brand_new_enemy"), "slime_green")

  -- Without the cast argument, a brand new property is a plain string.
  sensor_1:set_property("brand_new_string_not_enemy", "slime_green")
  assert_equal(sensor_1:get_property("brand_new_string_not_enemy"), "slime_green")
  -- It stays a plain string afterwards too (no sticky typing without
  -- an existing enemy property).
  sensor_1:set_property("brand_new_string_not_enemy", "bugs/1179_on_restarted_called_twice")
  assert_equal(sensor_1:get_property("brand_new_string_not_enemy"), "bugs/1179_on_restarted_called_twice")

  -- An invalid type name is rejected.
  local success = pcall(function()
    sensor_1:set_property("brand_new_enemy", "slime_green", "not_a_type")
  end)
  assert_equal(success, false)

  -- An unknown breed with an explicit type is rejected.
  success = pcall(function()
    sensor_1:set_property("brand_new_enemy_invalid", "no_such_breed", "enemy")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("brand_new_enemy_invalid"), nil)

  -- An enemy property can be explicitly retyped back to a plain
  -- boolean/number by passing a non-string value (no cast needed).
  sensor_1:set_property("brand_new_enemy", 42)
  assert_equal(sensor_1:get_property("brand_new_enemy"), 42)

  -- Clean up so later checks see a stable set of properties.
  sensor_1:set_property("brand_new_enemy", nil)
  sensor_1:set_property("brand_new_string_not_enemy", nil)
  assert_equal(sensor_1:get_property("brand_new_enemy"), nil)
  assert_equal(sensor_1:get_property("brand_new_string_not_enemy"), nil)
end

local function check_new_item_properties()

  -- A new property can be created as an item by passing the explicit
  -- type as a third argument.
  assert_equal(sensor_1:get_property("brand_new_item"), nil)
  sensor_1:set_property("brand_new_item", "sword", "item")
  assert_equal(sensor_1:get_property("brand_new_item"), "sword")

  -- Without the cast argument, a brand new property is a plain string.
  sensor_1:set_property("brand_new_string_not_item", "sword")
  assert_equal(sensor_1:get_property("brand_new_string_not_item"), "sword")
  -- It stays a plain string afterwards too (no sticky typing without
  -- an existing item property).
  sensor_1:set_property("brand_new_string_not_item", "bomb")
  assert_equal(sensor_1:get_property("brand_new_string_not_item"), "bomb")

  -- An invalid type name is rejected.
  local success = pcall(function()
    sensor_1:set_property("brand_new_item", "sword", "not_a_type")
  end)
  assert_equal(success, false)

  -- An unknown item name with an explicit type is rejected.
  success = pcall(function()
    sensor_1:set_property("brand_new_item_invalid", "no_such_item", "item")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("brand_new_item_invalid"), nil)

  -- An item property can be explicitly retyped back to a plain
  -- boolean/number by passing a non-string value (no cast needed).
  sensor_1:set_property("brand_new_item", 42)
  assert_equal(sensor_1:get_property("brand_new_item"), 42)

  -- Clean up so later checks see a stable set of properties.
  sensor_1:set_property("brand_new_item", nil)
  sensor_1:set_property("brand_new_string_not_item", nil)
  assert_equal(sensor_1:get_property("brand_new_item"), nil)
  assert_equal(sensor_1:get_property("brand_new_string_not_item"), nil)
end

local function check_new_sprite_properties()

  -- A new property can be created as a sprite by passing the explicit
  -- type as a third argument.
  assert_equal(sensor_1:get_property("brand_new_sprite"), nil)
  sensor_1:set_property("brand_new_sprite", "entities/bomb", "sprite")
  assert_equal(sensor_1:get_property("brand_new_sprite"), "entities/bomb")

  -- Without the cast argument, a brand new property is a plain string.
  sensor_1:set_property("brand_new_string_not_sprite", "entities/bomb")
  assert_equal(sensor_1:get_property("brand_new_string_not_sprite"), "entities/bomb")
  -- It stays a plain string afterwards too (no sticky typing without
  -- an existing sprite property).
  sensor_1:set_property("brand_new_string_not_sprite", "entities/items")
  assert_equal(sensor_1:get_property("brand_new_string_not_sprite"), "entities/items")

  -- An invalid type name is rejected.
  local success = pcall(function()
    sensor_1:set_property("brand_new_sprite", "entities/bomb", "not_a_type")
  end)
  assert_equal(success, false)

  -- An unknown sprite id with an explicit type is rejected.
  success = pcall(function()
    sensor_1:set_property("brand_new_sprite_invalid", "no_such_sprite", "sprite")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("brand_new_sprite_invalid"), nil)

  -- A sprite property can be explicitly retyped back to a plain
  -- boolean/number by passing a non-string value (no cast needed).
  sensor_1:set_property("brand_new_sprite", 42)
  assert_equal(sensor_1:get_property("brand_new_sprite"), 42)

  -- Clean up so later checks see a stable set of properties.
  sensor_1:set_property("brand_new_sprite", nil)
  sensor_1:set_property("brand_new_string_not_sprite", nil)
  assert_equal(sensor_1:get_property("brand_new_sprite"), nil)
  assert_equal(sensor_1:get_property("brand_new_string_not_sprite"), nil)
end

local function check_new_dialog_properties()

  -- A new property can be created as a dialog by passing the explicit
  -- type as a third argument.
  assert_equal(sensor_1:get_property("brand_new_dialog"), nil)
  sensor_1:set_property("brand_new_dialog", "npc.old_man.hello", "dialog")
  assert_equal(sensor_1:get_property("brand_new_dialog"), "npc.old_man.hello")

  -- Without the cast argument, a brand new property is a plain string.
  sensor_1:set_property("brand_new_string_not_dialog", "npc.old_man.hello")
  assert_equal(sensor_1:get_property("brand_new_string_not_dialog"), "npc.old_man.hello")
  -- It stays a plain string afterwards too (no sticky typing without
  -- an existing dialog property): it is not validated as a dialog id.
  sensor_1:set_property("brand_new_string_not_dialog", "")
  assert_equal(sensor_1:get_property("brand_new_string_not_dialog"), "")

  -- An invalid type name is rejected.
  local success = pcall(function()
    sensor_1:set_property("brand_new_dialog", "npc.old_man.hello", "not_a_type")
  end)
  assert_equal(success, false)

  -- An invalid dialog id with an explicit type is rejected.
  success = pcall(function()
    sensor_1:set_property("brand_new_dialog_invalid", ".invalid", "dialog")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("brand_new_dialog_invalid"), nil)

  -- A dialog property can be explicitly retyped back to a plain
  -- number by passing a non-string value (no cast needed).
  sensor_1:set_property("brand_new_dialog", 42)
  assert_equal(sensor_1:get_property("brand_new_dialog"), 42)

  -- Clean up so later checks see a stable set of properties.
  sensor_1:set_property("brand_new_dialog", nil)
  sensor_1:set_property("brand_new_string_not_dialog", nil)
  assert_equal(sensor_1:get_property("brand_new_dialog"), nil)
  assert_equal(sensor_1:get_property("brand_new_string_not_dialog"), nil)
end

local function check_new_direction_properties()

  -- A new property can be created as a direction4/direction8 by passing
  -- the explicit type as a third argument.
  assert_equal(sensor_1:get_property("brand_new_direction4"), nil)
  sensor_1:set_property("brand_new_direction4", 1, "direction4")
  assert_equal(sensor_1:get_property("brand_new_direction4"), 1)

  -- Without the cast argument, a brand new property is a plain number.
  sensor_1:set_property("brand_new_number_not_direction", 1)
  assert_equal(sensor_1:get_property("brand_new_number_not_direction"), 1)
  -- It stays a plain number afterwards too (no sticky typing without
  -- an existing direction property).
  sensor_1:set_property("brand_new_number_not_direction", 4)
  assert_equal(sensor_1:get_property("brand_new_number_not_direction"), 4)

  -- An invalid type name is rejected.
  local success = pcall(function()
    sensor_1:set_property("brand_new_direction4", 1, "direction5")
  end)
  assert_equal(success, false)

  -- An out-of-range value with an explicit type is rejected.
  success = pcall(function()
    sensor_1:set_property("brand_new_direction8", 8, "direction8")
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("brand_new_direction8"), nil)

  -- A direction property can be explicitly retyped back to a plain
  -- string/boolean/number by passing a non-number value (no cast needed).
  sensor_1:set_property("brand_new_direction4", "now a string")
  assert_equal(sensor_1:get_property("brand_new_direction4"), "now a string")

  -- Clean up so later checks see a stable set of properties.
  sensor_1:set_property("brand_new_direction4", nil)
  sensor_1:set_property("brand_new_number_not_direction", nil)
  assert_equal(sensor_1:get_property("brand_new_direction4"), nil)
  assert_equal(sensor_1:get_property("brand_new_number_not_direction"), nil)
end

local function check_new_properties()

  -- A new property can be created with a boolean value directly.
  assert_equal(sensor_1:get_property("brand_new_flag"), nil)
  sensor_1:set_property("brand_new_flag", true)
  assert_equal(sensor_1:get_property("brand_new_flag"), true)

  -- A new property can be created with a number value directly.
  assert_equal(sensor_1:get_property("brand_new_number"), nil)
  sensor_1:set_property("brand_new_number", 7)
  assert_equal(sensor_1:get_property("brand_new_number"), 7)

  -- A property can switch between string, boolean and number over its lifetime.
  sensor_1:set_property("brand_new_flag", "now a string")
  assert_equal(sensor_1:get_property("brand_new_flag"), "now a string")
  sensor_1:set_property("brand_new_flag", false)
  assert_equal(sensor_1:get_property("brand_new_flag"), false)
  sensor_1:set_property("brand_new_flag", 3.14)
  assert_equal(sensor_1:get_property("brand_new_flag"), 3.14)
  sensor_1:set_property("brand_new_flag", nil)
  assert_equal(sensor_1:get_property("brand_new_flag"), nil)

  -- Clean up so later checks see a stable set of properties.
  sensor_1:set_property("brand_new_number", nil)
  assert_equal(sensor_1:get_property("brand_new_number"), nil)
end

local function check_invalid_types()

  -- Only strings, booleans, numbers and nil are accepted as property values.
  local success = pcall(function()
    sensor_1:set_property("bad_prop", { })
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("bad_prop"), nil)

  success = pcall(function()
    sensor_1:set_property("bad_prop", print)
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("bad_prop"), nil)
end

local function check_get_properties()

  -- get_properties() reports each value with its own type, including a
  -- "type" field that also distinguishes direction4/direction8 from a
  -- plain number, and enemy/item/sprite/dialog/enum from a plain string.
  local properties = sensor_1:get_properties()
  assert_equal(#properties, 11)
  check_typed_property(properties[1], "default_type_prop", "a string", "string")
  check_typed_property(properties[2], "true_prop", true, "boolean")
  check_typed_property(properties[3], "false_prop", false, "boolean")
  check_typed_property(properties[4], "number_prop", 3.5, "number")
  check_typed_property(properties[5], "direction4_prop", 2, "direction4")
  check_typed_property(properties[6], "direction8_prop", 5, "direction8")
  check_typed_property(properties[7], "enemy_prop", "slime_green", "enemy")
  check_typed_property(properties[8], "item_prop", "sword", "item")
  check_typed_property(properties[9], "sprite_prop", "entities/bomb", "sprite")
  check_typed_property(properties[10], "dialog_prop", "npc.old_man.hello", "dialog")
  check_typed_property(properties[11], "enum_prop", "red", "enum")
end

local function check_set_properties()

  -- set_properties() accepts a mix of string, boolean, number,
  -- direction4/direction8, enemy, item, sprite, dialog and enum values (the
  -- latter seven need an explicit "type" field since a bare number or string is
  -- ambiguous).
  sensor_1:set_properties({
    { key = "prop_a", value = "some text" },
    { key = "prop_b", value = true },
    { key = "prop_c", value = false },
    { key = "prop_d", value = -8.5 },
    { key = "prop_e", value = 1, type = "direction4" },
    { key = "prop_f", value = 6, type = "direction8" },
    { key = "prop_g", value = "slime_green", type = "enemy" },
    { key = "prop_h", value = "x", type = "enum" },
    { key = "prop_i", value = "sword", type = "item" },
    { key = "prop_j", value = "entities/bomb", type = "sprite" },
    { key = "prop_k", value = "npc.old_man.hello", type = "dialog" },
  })
  local properties = sensor_1:get_properties()
  assert_equal(#properties, 11)
  check_typed_property(properties[1], "prop_a", "some text", "string")
  check_typed_property(properties[2], "prop_b", true, "boolean")
  check_typed_property(properties[3], "prop_c", false, "boolean")
  check_typed_property(properties[4], "prop_d", -8.5, "number")
  check_typed_property(properties[5], "prop_e", 1, "direction4")
  check_typed_property(properties[6], "prop_f", 6, "direction8")
  check_typed_property(properties[7], "prop_g", "slime_green", "enemy")
  check_typed_property(properties[8], "prop_h", "x", "enum")
  check_typed_property(properties[9], "prop_i", "sword", "item")
  check_typed_property(properties[10], "prop_j", "entities/bomb", "sprite")
  check_typed_property(properties[11], "prop_k", "npc.old_man.hello", "dialog")

  -- An out-of-range direction value in set_properties() is rejected.
  local success = pcall(function()
    sensor_1:set_properties({
      { key = "prop_bad", value = 9, type = "direction8" },
    })
  end)
  assert_equal(success, false)

  -- An unknown enemy breed in set_properties() is rejected.
  success = pcall(function()
    sensor_1:set_properties({
      { key = "prop_bad", value = "no_such_breed", type = "enemy" },
    })
  end)
  assert_equal(success, false)

  -- An unknown item name in set_properties() is rejected.
  success = pcall(function()
    sensor_1:set_properties({
      { key = "prop_bad", value = "no_such_item", type = "item" },
    })
  end)
  assert_equal(success, false)

  -- An unknown sprite id in set_properties() is rejected.
  success = pcall(function()
    sensor_1:set_properties({
      { key = "prop_bad", value = "no_such_sprite", type = "sprite" },
    })
  end)
  assert_equal(success, false)

  -- An invalid dialog id in set_properties() is rejected.
  success = pcall(function()
    sensor_1:set_properties({
      { key = "prop_bad", value = "", type = "dialog" },
    })
  end)
  assert_equal(success, false)

  -- A value not declared for the property's key in set_properties() is
  -- rejected.
  success = pcall(function()
    sensor_1:set_properties({
      { key = "prop_bad", value = "not_declared", type = "enum" },
    })
  end)
  assert_equal(success, false)

  -- Restore the properties used by later checks.
  sensor_1:set_properties({
    { key = "default_type_prop", value = "a string" },
    { key = "true_prop", value = true, type = "boolean" },
    { key = "false_prop", value = false, type = "boolean" },
    { key = "number_prop", value = 3.5, type = "number" },
    { key = "direction4_prop", value = 2, type = "direction4" },
    { key = "direction8_prop", value = 5, type = "direction8" },
    { key = "enemy_prop", value = "slime_green", type = "enemy" },
    { key = "item_prop", value = "sword", type = "item" },
    { key = "sprite_prop", value = "entities/bomb", type = "sprite" },
    { key = "dialog_prop", value = "npc.old_man.hello", type = "dialog" },
    { key = "enum_prop", value = "red", type = "enum" },
  })
end

function map:on_started()

  check_string_type()
  check_boolean_type()
  check_number_type()
  check_direction4_type()
  check_direction8_type()
  check_enemy_type()
  check_item_type()
  check_sprite_type()
  check_dialog_type()
  check_enum_type()
  check_new_direction_properties()
  check_new_enemy_properties()
  check_new_item_properties()
  check_new_sprite_properties()
  check_new_dialog_properties()
  check_new_enum_properties()
  check_new_properties()
  check_invalid_types()
  check_get_properties()
  check_set_properties()

  sol.main.exit()
end
