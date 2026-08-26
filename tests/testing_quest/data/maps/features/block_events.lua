local map = ...
local game = map:get_game()

function map:on_opening_transition_finished()

  -- Test 1: on_moving fires when the hero starts pushing a block.
  local on_moving_called = false
  local on_moved_called = false

  function block:on_moving()
    on_moving_called = true
  end

  function block:on_moved()
    assert(on_moving_called, "on_moving should have been called before on_moved")
    on_moved_called = true
  end

  game:simulate_command_pressed("right")

  sol.timer.start(map, 2000, function()
    game:simulate_command_released("right")
    assert(on_moving_called, "on_moving was not called")
    assert(on_moved_called, "on_moved was not called")
    sol.main.exit()
  end)
end
