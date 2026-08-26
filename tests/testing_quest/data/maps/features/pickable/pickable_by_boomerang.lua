local map = ...
local game = map:get_game()

function map:on_opening_transition_finished()

  -- API: default is true
  assert_equal(pickable_1:is_pickable_by("boomerang"), true)

  -- API: setter and getter round-trip
  pickable_1:set_pickable_by("boomerang", false)
  assert_equal(pickable_1:is_pickable_by("boomerang"), false)
  pickable_1:set_pickable_by("boomerang", true)
  assert_equal(pickable_1:is_pickable_by("boomerang"), true)

  -- Functional: boomerang does not attract the pickable when boomerang pickup is disabled
  pickable_1:set_pickable_by("boomerang", false)
  hero:start_boomerang(100, 200, "boomerang1", "entities/boomerang1")

  sol.timer.start(map, 3000, function()
    assert(pickable_1 ~= nil, "Boomerang should not collect pickable when boomerang pickup is disabled")

    -- Functional: boomerang attracts and collects the pickable when boomerang pickup is enabled
    pickable_1:set_pickable_by("boomerang", true)
    hero:start_boomerang(100, 200, "boomerang1", "entities/boomerang1")

    sol.timer.start(map, 3000, function()
      assert(pickable_1 == nil, "Boomerang should collect pickable when boomerang pickup is enabled")
      sol.main.exit()
    end)
  end)
end
