local map = ...
local game = map:get_game()

function map:on_started()

  assert_equal(pickable:get_layer(), 2)
end

function map:on_opening_transition_finished()

  -- The pickable is disabled and sitting on traversable ground on layer 2.
  -- It must not fall through to the lowest layer just because ground
  -- checks were never run for it while disabled.
  assert_equal(pickable:get_layer(), 2)

  later(function()

    assert_equal(pickable:get_layer(), 2)

    pickable:set_enabled(true)

    later(function()

      -- Now that ground checks resume, the pickable must still be on its
      -- actual (traversable) ground, not already fallen to layer 0.
      assert_equal(pickable:get_layer(), 2)
      sol.main.exit()
    end)
  end)
end
