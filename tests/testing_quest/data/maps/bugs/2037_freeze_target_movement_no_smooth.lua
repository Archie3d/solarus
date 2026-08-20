local map = ...

-- #2037: a target movement with smooth disabled could freeze the engine
-- forever when it happened to reach its target position and its max
-- distance in the same update (StraightMovement::update_non_smooth_xy()
-- kept re-triggering TargetMovement::check_target_reached() on an
-- already-stopped movement instead of doing nothing, which made
-- StraightMovement::update()'s catch-up loop spin without ever exiting).
function map:on_opening_transition_finished()
  local movement = sol.movement.create("target")
  movement:set_ignore_obstacles()
  movement:set_smooth(false)
  movement:set_target(96, 96)
  movement:set_speed(64)
  movement:start(obj)

  -- obj starts at (152, 141) and moves at 64 px/s, so it needs a bit more
  -- than 1.1s of simulated time to reach the target: give it a generous
  -- margin before checking. If the freeze regresses, this timer (and the
  -- rest of the simulation) never runs again and the test just hangs
  -- instead of failing cleanly, which is itself a symptom worth noticing.
  sol.timer.start(map, 2000, function()
    assert_equal_position(obj, 96, 96)
    sol.main.exit()
  end)
end
