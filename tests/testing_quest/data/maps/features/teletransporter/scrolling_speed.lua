local map = ...
local game = map:get_game()

-- Tests teletransporter:get_scrolling_speed() / teletransporter:set_scrolling_speed().

function map:on_opening_transition_finished()

  -- Default speed (backward-compatible with the previously hardcoded one).
  assert_equal(teletransporter:get_scrolling_speed(), 500)

  -- Invalid speeds are rejected.
  assert_equal(pcall(function() teletransporter:set_scrolling_speed(0) end), false)
  assert_equal(pcall(function() teletransporter:set_scrolling_speed(-100) end), false)
  assert_equal(pcall(function() teletransporter:set_scrolling_speed(0 / 0) end), false)  -- NaN.
  assert_equal(pcall(function() teletransporter:set_scrolling_speed(1 / 0) end), false)  -- Infinity.
  assert_equal(teletransporter:get_scrolling_speed(), 500)  -- Unchanged.

  -- A valid speed is applied and readable back.
  teletransporter:set_scrolling_speed(1000000)
  assert_equal(teletransporter:get_scrolling_speed(), 1000000)

  -- Other transition styles keep their own independent scrolling speed value:
  -- changing it has no effect unless the transition style is scrolling.
  teletransporter:set_transition("fade")
  assert_equal(teletransporter:get_scrolling_speed(), 1000000)
  teletransporter:set_transition("scrolling")

  sol.main.exit()
end
