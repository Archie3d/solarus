-- Test for game:get/set_deep_water_ground_damage() and game:get/set_lava_ground_damage().
local map = ...
local game = map:get_game()
local hero = game:get_hero()

-- Phase 1: custom deep water damage.
-- Phase 2: lava damage disabled (0), hero must still be pushed back to solid ground.
local phase
local life_before

function map:on_opening_transition_finished()

  -- Default values.
  assert_equal(game:get_deep_water_ground_damage(), 1)
  assert_equal(game:get_lava_ground_damage(), 4)

  -- Invalid values are rejected.
  assert_error({game.set_deep_water_ground_damage, game, -1})
  assert_error({game.set_lava_ground_damage, game, -1})

  game:set_life(game:get_max_life())

  game:set_deep_water_ground_damage(7)
  assert_equal(game:get_deep_water_ground_damage(), 7)

  phase = "water"
  life_before = game:get_life()
  game:simulate_command_pressed("right")
end

function hero:on_state_changed(state)

  if state ~= "back to solid ground" then
    return
  end

  if phase == "water" then
    game:simulate_command_released("right")
    assert_equal(life_before - game:get_life(), 7)

    game:set_lava_ground_damage(0)
    assert_equal(game:get_lava_ground_damage(), 0)

    phase = "lava"
    life_before = game:get_life()
    game:simulate_command_pressed("left")

  elseif phase == "lava" then
    game:simulate_command_released("left")
    -- No life should be lost, and the hero must not stay stuck plunging.
    assert_equal(game:get_life(), life_before)
    sol.main.exit()
  end
end
