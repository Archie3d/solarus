local map = ...

-- Default can_traverse_ground values for each obstacle_behavior.
local defaults_by_behavior = {
  normal = {
    deep_water = false,
    shallow_water = true,
    hole = false,
    lava = false,
    prickles = true,
    low_wall = false,
  },
  flying = {
    deep_water = true,
    shallow_water = true,
    hole = true,
    lava = true,
    prickles = true,
    low_wall = true,
  },
  swimming = {
    deep_water = true,
    shallow_water = true,
    hole = false,
    lava = false,
    prickles = true,
    low_wall = false,
  },
}

function map:on_opening_transition_finished()

  -- Test default values for each obstacle_behavior with a fresh enemy each time.
  for behavior, grounds in pairs(defaults_by_behavior) do
    enemy:set_obstacle_behavior(behavior)
    for ground, expected in pairs(grounds) do
      assert_equal(enemy:can_traverse_ground(ground), expected)
    end
  end

  -- Test that set_can_traverse_ground overrides the default.
  -- Use a fresh normal enemy (no prior overrides on these grounds).
  enemy:set_obstacle_behavior("normal")

  -- Normal enemy cannot traverse holes by default; override to allow it.
  assert_equal(enemy:can_traverse_ground("hole"), false)
  enemy:set_can_traverse_ground("hole", true)
  assert_equal(enemy:can_traverse_ground("hole"), true)

  -- Override is ground-specific: other grounds are unaffected.
  assert_equal(enemy:can_traverse_ground("lava"), false)

  -- Override survives an obstacle_behavior change (overrides are persistent).
  enemy:set_obstacle_behavior("flying")
  assert_equal(enemy:can_traverse_ground("hole"), true)  -- still overridden to true
  assert_equal(enemy:can_traverse_ground("lava"), true)  -- flying default, not overridden

  -- Restore to false overrides the flying default for that ground.
  enemy:set_can_traverse_ground("hole", false)
  assert_equal(enemy:can_traverse_ground("hole"), false)
  assert_equal(enemy:can_traverse_ground("lava"), true)  -- flying default unchanged

  -- A swimming enemy can be blocked from deep water via an override.
  enemy:set_obstacle_behavior("swimming")
  assert_equal(enemy:can_traverse_ground("deep_water"), true)
  enemy:set_can_traverse_ground("deep_water", false)
  assert_equal(enemy:can_traverse_ground("deep_water"), false)

  sol.main.exit()
end
