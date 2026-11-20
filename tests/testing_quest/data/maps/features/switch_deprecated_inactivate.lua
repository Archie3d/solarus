local map = ...

function map:on_opening_transition_finished()

  -- Replacement methods.
  assert_equal(solid_switch:get_deactivate_when_leaving(), false)
  solid_switch:set_deactivate_when_leaving(true)
  assert_equal(solid_switch:get_deactivate_when_leaving(), true)
  solid_switch:set_deactivate_when_leaving(false)
  assert_equal(solid_switch:get_deactivate_when_leaving(), false)
  solid_switch:set_deactivate_when_leaving()
  assert_equal(solid_switch:get_deactivate_when_leaving(), true)

  -- Deprecated methods still work and share the same state.
  solid_switch:set_deactivate_when_leaving(false)
  assert_equal(solid_switch:get_inactivate_when_leaving(), false)
  solid_switch:set_inactivate_when_leaving(true)
  assert_equal(solid_switch:get_deactivate_when_leaving(), true)
  assert_equal(solid_switch:get_inactivate_when_leaving(), true)
  solid_switch:set_inactivate_when_leaving(false)
  assert_equal(solid_switch:get_deactivate_when_leaving(), false)
  solid_switch:set_inactivate_when_leaving()
  assert_equal(solid_switch:get_deactivate_when_leaving(), true)

  -- The deprecated event is still called if on_deactivated() is not defined.
  local old_count = 0
  local new_count = 0
  function solid_switch:on_inactivated(entity)
    old_count = old_count + 1
  end
  solid_switch:activate()
  solid_switch:deactivate()
  assert_equal(old_count, 1)
  assert_equal(new_count, 0)

  -- When both events are defined, only the new one is called.
  function solid_switch:on_deactivated(entity)
    new_count = new_count + 1
  end
  solid_switch:activate()
  solid_switch:deactivate()
  assert_equal(old_count, 1)
  assert_equal(new_count, 1)

  -- The deprecated property inactivate_when_leaving is still accepted
  -- when creating a switch.
  local properties = {
    layer = 0, x = 200, y = 100, subtype = "walkable", needs_block = false,
  }
  local new_switch = map:create_switch(properties)
  assert_equal(new_switch:get_deactivate_when_leaving(), false)

  properties.deactivate_when_leaving = true
  new_switch = map:create_switch(properties)
  assert_equal(new_switch:get_deactivate_when_leaving(), true)

  properties.deactivate_when_leaving = nil
  properties.inactivate_when_leaving = true
  new_switch = map:create_switch(properties)
  assert_equal(new_switch:get_deactivate_when_leaving(), true)

  -- Sprites of quests older than 2.2 have an animation "inactivated"
  -- instead of "deactivated".
  local legacy_switch = map:create_switch{
    layer = 0, x = 232, y = 100, subtype = "solid", needs_block = false,
    sprite = "entities/switch_toggle_legacy",
  }
  local legacy_sprite = legacy_switch:get_sprite()
  assert_equal(legacy_sprite:get_animation(), "inactivated")
  legacy_switch:activate()
  assert_equal(legacy_sprite:get_animation(), "activated")
  legacy_switch:deactivate()
  assert_equal(legacy_sprite:get_animation(), "inactivated")

  local sprite = solid_switch:get_sprite()
  assert_equal(sprite:get_animation(), "deactivated")
  solid_switch:activate()
  assert_equal(sprite:get_animation(), "activated")
  solid_switch:deactivate()
  assert_equal(sprite:get_animation(), "deactivated")

  sol.main.exit()
end
