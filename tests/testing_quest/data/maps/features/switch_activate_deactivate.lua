local map = ...
local game = map:get_game()

function map:on_started()
  game:set_ability("sword", 1)
end

function map:on_opening_transition_finished()

  local activated_count = 0
  local inactivated_count = 0
  local last_activator = "none"

  function solid_switch:on_activated(entity)
    activated_count = activated_count + 1
    last_activator = entity
  end

  function solid_switch:on_inactivated(entity)
    inactivated_count = inactivated_count + 1
    last_activator = entity
  end

  -- switch:activate() triggers the event, with no entity.
  assert_equal(solid_switch:is_activated(), false)
  solid_switch:activate()
  assert_equal(solid_switch:is_activated(), true)
  assert_equal(activated_count, 1)
  assert_equal(last_activator, nil)

  -- Activating an already activated switch does nothing.
  last_activator = "none"
  solid_switch:activate()
  assert_equal(solid_switch:is_activated(), true)
  assert_equal(activated_count, 1)
  assert_equal(last_activator, "none")

  -- switch:deactivate() triggers the event, with no entity.
  solid_switch:deactivate()
  assert_equal(solid_switch:is_activated(), false)
  assert_equal(inactivated_count, 1)
  assert_equal(last_activator, nil)

  -- Deactivating an already inactivated switch does nothing.
  solid_switch:deactivate()
  assert_equal(solid_switch:is_activated(), false)
  assert_equal(inactivated_count, 1)

  -- Unlike set_activated(), the events are triggered.
  solid_switch:set_activated(true)
  assert_equal(solid_switch:is_activated(), true)
  assert_equal(activated_count, 1)
  solid_switch:set_activated(false)
  assert_equal(inactivated_count, 1)

  -- activate() and deactivate() work on a locked switch.
  solid_switch:set_locked(true)
  solid_switch:activate()
  assert_equal(solid_switch:is_activated(), true)
  assert_equal(activated_count, 2)
  solid_switch:deactivate()
  assert_equal(solid_switch:is_activated(), false)
  assert_equal(inactivated_count, 2)

  -- A locked switch still ignores other entities.
  game:simulate_command_pressed("attack")
  game:simulate_command_released("attack")
  sol.timer.start(map, 2000, function()
    assert_equal(solid_switch:is_activated(), false)
    assert_equal(activated_count, 2)

    -- Once unlocked, the sword can activate it again.
    solid_switch:set_locked(false)
    game:simulate_command_pressed("attack")
    game:simulate_command_released("attack")
    sol.timer.start(map, 2000, function()
      assert_equal(solid_switch:is_activated(), true)
      assert_equal(activated_count, 3)
      assert_equal(last_activator, nil)

      sol.main.exit()
    end)
  end)
end
