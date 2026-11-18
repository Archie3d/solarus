-- #1603: the callback of controls:capture_bindings() receives the captured
-- input and its type.
local map = ...
local game = map:get_game()

function map:on_opening_transition_finished()

  local controls = game:get_controls()

  -- Callback with arguments.
  controls:capture_bindings("action", function(input, input_type)
    assert_equal(input, "j")
    assert_equal(input_type, "keyboard")
    -- The binding is already applied when the callback is called.
    assert_equal(controls:get_keyboard_binding("action"), "j")

    -- Callbacks that ignore the arguments still work, through the game alias.
    local called = false
    game:capture_command_binding("attack", function()
      called = true
      assert_equal(controls:get_keyboard_binding("attack"), "k")

      -- Callback can roll back the binding.
      controls:set_keyboard_binding("attack", "c")
      assert_equal(controls:get_keyboard_binding("attack"), "c")
      sol.main.exit()
    end)
    later(function()
      sol.input.simulate_key_pressed("k")
    end)
  end)

  later(function()
    sol.input.simulate_key_pressed("j")
  end)
end
