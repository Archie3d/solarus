local map = ...

function map:on_opening_transition_finished()

  -- "entities/explosion" has 9 frames and a default frame_delay of 100ms.
  local sprite = sol.sprite.create("entities/explosion")
  sprite:set_animation("explosion")
  assert_equal(sprite:get_frame(), 0)

  -- Half the default delay elapses: the frame must not have changed yet.
  sol.timer.start(sol.main, 50, function()
    assert_equal(sprite:get_frame(), 0)

    -- Lower the delay well below the remaining time of the current frame
    -- (50ms remaining under the old 100ms delay). The new delay must apply
    -- to the current frame right away instead of waiting for the previously
    -- scheduled frame change (see #856).
    sprite:set_frame_delay(20)

    sol.timer.start(sol.main, 30, function()
      assert_equal(sprite:get_frame(), 1)
      sol.main.exit()
    end)
  end)
end
