local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  -- The hero must be facing the locked chest.
  assert_equal(game:get_command_effect("action"), "open")

  -- Test 1: on_open_failed fires when the hero cannot open the chest.
  local open_failed_called = false
  function locked_chest:on_open_failed(h)
    open_failed_called = true
    assert_equal(h, hero)
  end

  game:simulate_command_pressed("action")
  assert(open_failed_called, "on_open_failed was not called")

  -- Test 2: defining on_open_failed suppresses the default dialog.
  assert(not game:is_dialog_enabled(), "dialog should not start when on_open_failed is defined")

  -- Test 3: without on_open_failed, the default dialog starts.
  locked_chest.on_open_failed = nil

  game:simulate_command_pressed("action")
  assert(game:is_dialog_enabled(), "dialog should start when on_open_failed is not defined")

  sol.main.exit()
end
