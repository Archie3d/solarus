local map = ...
local game = map:get_game()

function map:on_opening_transition_finished()

  -- Bug #1358: an enemy above a hole with "flying" obstacle behavior did
  -- not fall anymore after switching back to "normal" obstacle behavior
  -- while still above the hole (e.g. landing a jump on a hole tile).
  -- The ground below the enemy is cached and only re-evaluated when it
  -- actually changes, but the ground here was already a hole while the
  -- enemy was flying over it, so nothing re-evaluated the reaction when
  -- the obstacle behavior changed back to normal.
  assert(enemy:exists())
  assert(enemy:get_life() > 0)
  assert_equal(enemy:get_obstacle_behavior(), "flying")

  enemy:set_obstacle_behavior("normal")

  assert(enemy:get_life() <= 0)
  sol.main.exit()
end
