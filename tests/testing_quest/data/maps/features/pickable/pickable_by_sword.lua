local map = ...
local game = map:get_game()

function map:on_started()
  game:set_ability("sword", 1)
end

function map:on_opening_transition_finished()

  -- API: default is true
  assert_equal(pickable_1:is_pickable_by("sword"), true)

  -- API: setter and getter round-trip
  pickable_1:set_pickable_by("sword", false)
  assert_equal(pickable_1:is_pickable_by("sword"), false)
  pickable_1:set_pickable_by("sword", true)
  assert_equal(pickable_1:is_pickable_by("sword"), true)

  -- API: unknown method raises an error
  assert_error({pickable_1.is_pickable_by, pickable_1, "unknown"})
  assert_error({pickable_1.set_pickable_by, pickable_1, "unknown", true})

  -- Functional: sword does not collect the pickable when sword pickup is disabled
  pickable_1:set_pickable_by("sword", false)
  game:simulate_command_pressed("attack")
  game:simulate_command_released("attack")

  sol.timer.start(map, 2000, function()
    assert(pickable_1 ~= nil, "Sword should not collect pickable when sword pickup is disabled")

    -- Functional: sword collects the pickable when sword pickup is enabled
    pickable_1:set_pickable_by("sword", true)
    game:simulate_command_pressed("attack")
    game:simulate_command_released("attack")

    sol.timer.start(map, 2000, function()
      assert(pickable_1 == nil, "Sword should collect pickable when sword pickup is enabled")
      sol.main.exit()
    end)
  end)
end
