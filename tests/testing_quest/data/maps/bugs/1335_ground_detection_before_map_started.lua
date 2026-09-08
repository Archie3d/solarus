local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_started()

  -- Simulate a quest disabling a ground-modifying entity
  -- (e.g. drying up a water area) as soon as the map starts.
  local water = map:get_entity("water")
  water:set_enabled(false)

  later(function()
    -- By now, the map has fully started (on_started() already ran) and the
    -- hero's ground and state should have been re-evaluated already:
    -- it must not be stuck in a swimming/plunging animation caused by the
    -- ground being detected before the water was disabled (bug #1335).
    assert_equal(hero:get_state(), "free")
    sol.main.exit()
  end)
end
