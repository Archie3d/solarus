local map = ...
local game = map:get_game()

-- Tests separator:get_scrolling_speed() / separator:set_scrolling_speed().

local vertical_activating_date, vertical_activated_date
local horizontal_activating_date, horizontal_activated_date

function map:on_opening_transition_finished()

  -- Default speed (backward-compatible with the previously hardcoded one).
  assert_equal(vertical_separator:get_scrolling_speed(), 1000)
  assert_equal(horizontal_separator:get_scrolling_speed(), 1000)

  -- Invalid speeds are rejected.
  assert_equal(pcall(function() vertical_separator:set_scrolling_speed(0) end), false)
  assert_equal(pcall(function() vertical_separator:set_scrolling_speed(-100) end), false)
  assert_equal(pcall(function() vertical_separator:set_scrolling_speed(0 / 0) end), false)  -- NaN.
  assert_equal(pcall(function() vertical_separator:set_scrolling_speed(1 / 0) end), false)  -- Infinity.
  assert_equal(vertical_separator:get_scrolling_speed(), 1000)  -- Unchanged.

  -- A valid speed is applied and readable back.
  vertical_separator:set_scrolling_speed(1000000)
  assert_equal(vertical_separator:get_scrolling_speed(), 1000000)

  -- Start walking right, towards the fast vertical separator.
  game:simulate_command_pressed("right")

  sol.timer.start(map, 10000, function()
    assert(false, "separator scrolling speed test timed out")
  end)
end

function vertical_separator:on_activating()
  vertical_activating_date = sol.main.get_elapsed_time()
end

function vertical_separator:on_activated()

  vertical_activated_date = sol.main.get_elapsed_time()
  local duration = vertical_activated_date - vertical_activating_date

  -- At 1,000,000 px/s, crossing the 320-pixel-wide screen finishes within
  -- a single frame: this should look instant.
  assert(duration < 50, "Fast separator crossing took " .. duration .. " ms")

  -- Now go cross the second separator, still at the default speed.
  game:simulate_command_released("right")
  game:simulate_command_pressed("down")
end

function horizontal_separator:on_activating()
  horizontal_activating_date = sol.main.get_elapsed_time()
end

function horizontal_separator:on_activated()

  horizontal_activated_date = sol.main.get_elapsed_time()
  local duration = horizontal_activated_date - horizontal_activating_date

  -- At the default speed of 1000 px/s, crossing the 240-pixel-tall screen
  -- should take roughly 240 ms, i.e. clearly longer than the fast crossing
  -- above.
  assert(duration > 150, "Default-speed separator crossing took only " .. duration .. " ms")

  game:simulate_command_released("down")
  sol.main.exit()
end
