local map = ...
local game = map:get_game()

local function check_property(actual_key, actual_value, expected_key, expected_value)
  assert_equal(actual_key, expected_key)
  assert_equal(actual_value, expected_value)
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

  -- get_properties() reports each value with its own type.
  local properties = sensor_1:get_properties()
  assert_equal(#properties, 4)
  check_property(properties[1].key, properties[1].value, "default_type_prop", "a string")
  check_property(properties[2].key, properties[2].value, "true_prop", true)
  check_property(properties[3].key, properties[3].value, "false_prop", false)
  check_property(properties[4].key, properties[4].value, "number_prop", 3.5)
end

local function check_set_properties()

  -- set_properties() accepts a mix of string, boolean and number values.
  sensor_1:set_properties({
    { key = "prop_a", value = "some text" },
    { key = "prop_b", value = true },
    { key = "prop_c", value = false },
    { key = "prop_d", value = -8.5 },
  })
  local properties = sensor_1:get_properties()
  assert_equal(#properties, 4)
  check_property(properties[1].key, properties[1].value, "prop_a", "some text")
  check_property(properties[2].key, properties[2].value, "prop_b", true)
  check_property(properties[3].key, properties[3].value, "prop_c", false)
  check_property(properties[4].key, properties[4].value, "prop_d", -8.5)
end

function map:on_started()

  check_string_type()
  check_boolean_type()
  check_number_type()
  check_new_properties()
  check_invalid_types()
  check_get_properties()
  check_set_properties()

  sol.main.exit()
end
