local map = ...
local game = map:get_game()

function map:on_opening_transition_finished()

  -- API: default is true
  assert_equal(pickable_1:is_pickable_by("hookshot"), true)

  -- API: setter and getter round-trip
  pickable_1:set_pickable_by("hookshot", false)
  assert_equal(pickable_1:is_pickable_by("hookshot"), false)
  pickable_1:set_pickable_by("hookshot", true)
  assert_equal(pickable_1:is_pickable_by("hookshot"), true)

  -- Functional: hookshot does not attract the pickable when hookshot pickup is disabled
  pickable_1:set_pickable_by("hookshot", false)
  hero:start_hookshot()

  sol.timer.start(map, 3000, function()
    assert(pickable_1 ~= nil, "Hookshot should not collect pickable when hookshot pickup is disabled")

    -- Functional: hookshot attracts and collects the pickable when hookshot pickup is enabled
    pickable_1:set_pickable_by("hookshot", true)
    hero:start_hookshot()

    sol.timer.start(map, 3000, function()
      assert(pickable_1 == nil, "Hookshot should collect pickable when hookshot pickup is enabled")
      sol.main.exit()
    end)
  end)
end
