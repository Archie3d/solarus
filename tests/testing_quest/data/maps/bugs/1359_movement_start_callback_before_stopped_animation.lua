local map = ...
local game = map:get_game()

local success = false

function map:on_opening_transition_finished()

  local sprite = npc_1:get_sprite()

  local movement = sol.movement.create("path")
  movement:set_path{4, 4, 4}
  movement:start(npc_1, function()
    -- Regression test for #1359: the movement:start() callback used to be
    -- called before the engine set the NPC's sprite back to its "stopped"
    -- animation, so any animation set here was immediately overridden.
    sprite:set_animation("hurt")

    later(function()
      assert_equal(sprite:get_animation(), "hurt")
      success = true
    end)
  end)

  sol.timer.start(map, 5000, function()
    assert(success, "movement callback did not run or its animation was overridden")
    sol.main.exit()
  end)
end
