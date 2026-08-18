local map = ...
local game = map:get_game()

local function check_property(actual_key, actual_value, expected_key, expected_value)
  assert_equal(actual_key, expected_key)
  assert_equal(actual_value, expected_value)
end

function map:on_started()

  -- A property with no explicit type in the map file is a string.
  assert_equal(sensor_1:get_property("default_type_prop"), "a string")

  -- Properties with an explicit boolean type are real Lua booleans.
  assert_equal(sensor_1:get_property("true_prop"), true)
  assert_equal(sensor_1:get_property("false_prop"), false)

  -- A boolean property can be changed to another boolean value.
  sensor_1:set_property("true_prop", false)
  assert_equal(sensor_1:get_property("true_prop"), false)
  sensor_1:set_property("true_prop", true)
  assert_equal(sensor_1:get_property("true_prop"), true)

  -- A new property can be created with a boolean value directly.
  assert_equal(sensor_1:get_property("brand_new_flag"), nil)
  sensor_1:set_property("brand_new_flag", true)
  assert_equal(sensor_1:get_property("brand_new_flag"), true)

  -- A property can switch between string and boolean over its lifetime.
  sensor_1:set_property("brand_new_flag", "now a string")
  assert_equal(sensor_1:get_property("brand_new_flag"), "now a string")
  sensor_1:set_property("brand_new_flag", false)
  assert_equal(sensor_1:get_property("brand_new_flag"), false)
  sensor_1:set_property("brand_new_flag", nil)
  assert_equal(sensor_1:get_property("brand_new_flag"), nil)

  -- Only strings, booleans and nil are accepted as property values.
  local success = pcall(function()
    sensor_1:set_property("bad_prop", 42)
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("bad_prop"), nil)

  success = pcall(function()
    sensor_1:set_property("bad_prop", { })
  end)
  assert_equal(success, false)
  assert_equal(sensor_1:get_property("bad_prop"), nil)

  -- get_properties() reports each value with its own type.
  local properties = sensor_1:get_properties()
  assert_equal(#properties, 3)
  check_property(properties[1].key, properties[1].value, "default_type_prop", "a string")
  check_property(properties[2].key, properties[2].value, "true_prop", true)
  check_property(properties[3].key, properties[3].value, "false_prop", false)

  -- set_properties() accepts a mix of string and boolean values.
  sensor_1:set_properties({
    { key = "prop_a", value = "some text" },
    { key = "prop_b", value = true },
    { key = "prop_c", value = false },
  })
  properties = sensor_1:get_properties()
  assert_equal(#properties, 3)
  check_property(properties[1].key, properties[1].value, "prop_a", "some text")
  check_property(properties[2].key, properties[2].value, "prop_b", true)
  check_property(properties[3].key, properties[3].value, "prop_c", false)

  sol.main.exit()
end
