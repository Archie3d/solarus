local map = ...
local game = map:get_game()

function map:on_started()
  game:set_ability("sword", 1)
end

function map:on_opening_transition_finished()

  local activated_count = 0
  local deactivated_count = 0

  function solid_switch:on_activated()
    activated_count = activated_count + 1
  end

  function solid_switch:on_deactivated()
    deactivated_count = deactivated_count + 1
  end

  -- API: default is false (backward-compatible: activation is final).
  assert_equal(solid_switch:get_can_be_deactivated(), false)

  -- API: setter and getter round-trip.
  solid_switch:set_can_be_deactivated(true)
  assert_equal(solid_switch:get_can_be_deactivated(), true)
  solid_switch:set_can_be_deactivated(false)
  assert_equal(solid_switch:get_can_be_deactivated(), false)

  local function attack()
    game:simulate_command_pressed("attack")
    game:simulate_command_released("attack")
  end

  -- Functional: hitting the switch a first time activates it.
  attack()
  sol.timer.start(map, 2000, function()
    assert_equal(solid_switch:is_activated(), true)
    assert_equal(activated_count, 1)
    assert_equal(deactivated_count, 0)

    -- Functional: by default (can_be_deactivated is false), hitting an
    -- already activated switch again does nothing: its state is final.
    attack()
    sol.timer.start(map, 2000, function()
      assert_equal(solid_switch:is_activated(), true)
      assert_equal(activated_count, 1)
      assert_equal(deactivated_count, 0)

      -- Functional: once can_be_deactivated is enabled, hitting the switch
      -- again toggles it off.
      solid_switch:set_can_be_deactivated(true)
      attack()
      sol.timer.start(map, 2000, function()
        assert_equal(solid_switch:is_activated(), false)
        assert_equal(activated_count, 1)
        assert_equal(deactivated_count, 1)

        -- Functional: hitting it again toggles it back on.
        attack()
        sol.timer.start(map, 2000, function()
          assert_equal(solid_switch:is_activated(), true)
          assert_equal(activated_count, 2)
          assert_equal(deactivated_count, 1)

          sol.main.exit()
        end)
      end)
    end)
  end)
end
