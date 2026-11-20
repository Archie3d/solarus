local map = ...
local game = map:get_game()

function map:on_started()
  game:set_ability("sword", 1)
end

function map:on_opening_transition_finished()

  local hero = map:get_hero()
  local interaction_count = 0
  local interaction_hero = nil
  local activated_count = 0
  local inactivated_count = 0

  function solid_switch:on_activated()
    activated_count = activated_count + 1
  end

  function solid_switch:on_inactivated()
    inactivated_count = inactivated_count + 1
  end

  local function press_action()
    game:simulate_command_pressed("action")
    game:simulate_command_released("action")
  end

  -- Align the hero with the solid switch, then walk to it without hitting it.
  hero:set_position(24, 42)
  hero:set_direction(0)
  game:simulate_command_pressed("right")
  sol.timer.start(map, 300, function()
    game:simulate_command_released("right")

    -- Without an on_interaction() event, there is no action icon
    -- and nothing happens.
    assert_equal(game:get_command_effect("action"), nil)
    press_action()
    assert_equal(solid_switch:is_activated(), false)

    -- Define the event: it is now a lever.
    function solid_switch:on_interaction(entity)
      interaction_count = interaction_count + 1
      interaction_hero = entity
      if self:is_activated() then
        self:deactivate()
      else
        self:activate()
      end
    end

    -- Step back and face the switch again so that the icon gets updated.
    game:simulate_command_pressed("left")
    sol.timer.start(map, 200, function()
      game:simulate_command_released("left")
      game:simulate_command_pressed("right")
      sol.timer.start(map, 300, function()
        game:simulate_command_released("right")

        assert_equal(game:get_command_effect("action"), "look")
        assert_equal(interaction_count, 0)

        -- The action command triggers the event, with the hero.
        press_action()
        assert_equal(interaction_count, 1)
        assert_equal(interaction_hero, hero)
        assert_equal(solid_switch:is_activated(), true)
        assert_equal(activated_count, 1)
        assert_equal(inactivated_count, 0)

        -- It also works on a locked switch: the script decides.
        solid_switch:set_locked(true)
        press_action()
        assert_equal(interaction_count, 2)
        assert_equal(solid_switch:is_activated(), false)
        assert_equal(activated_count, 1)
        assert_equal(inactivated_count, 1)

        sol.main.exit()
      end)
    end)
  end)
end
