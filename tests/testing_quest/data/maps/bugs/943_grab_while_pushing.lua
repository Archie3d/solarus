local map = ...
local game = map:get_game()

-- The game entirely handles the action command itself (this is the
-- situation described in bug #943): the built-in grab behavior must
-- never kick in for this command, even while the hero is pushing a
-- block, since the script always considers the command as handled.
function game:on_command_pressed(command)
  return true
end

function map:on_opening_transition_finished()

  local hero = game:get_hero()
  game:set_ability("grab", 1)
  hero:set_push_delay(300)

  local action_reserved = false
  function hero:on_state_changed(state)
    if action_reserved then
      assert(state ~= "grabbing",
          "the hero grabbed the block even though the action command was already handled by the script")
    end
  end

  game:simulate_command_pressed("right")

  sol.timer.start(hero, 350, function()
    assert_equal(hero:get_state(), "pushing")

    game:simulate_command_pressed("action")
    action_reserved = true

    sol.timer.start(hero, 2000, function()
      sol.main.exit()
    end)
  end)
end
