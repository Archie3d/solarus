local map = ...

-- #1307: A straight movement with a speed > 1000 (e.g. 1001) could not be
-- stopped with movement:stop(): the movement did stop moving its target,
-- but movement:get_speed() (and its internal motion state) kept reporting
-- the old, nonzero speed forever after, since stop() only detached the
-- movement from its target without resetting its own state.
-- This also checks that the movement never runs away past the point where
-- stop() was requested, regardless of the speed used.

function map:on_opening_transition_finished()

  local gfx = sol.surface.create(16, 16)

  local movement = sol.movement.create("straight")
  movement:set_ignore_obstacles(true)
  movement:set_smooth(false)
  movement:set_angle(0)
  movement:set_speed(1001)

  local stopped_at = nil
  local moves_after_stop = 0

  function movement:on_position_changed()
    local x = self:get_xy()

    if x >= 50 then
      if stopped_at == nil then
        stopped_at = x
        movement:stop()
      else
        moves_after_stop = moves_after_stop + 1
      end
    end
  end

  movement:start(gfx)

  sol.timer.start(map, 500, function()
    assert(stopped_at ~= nil, "movement never reached x = 50")
    assert(moves_after_stop == 0,
        "movement kept moving after stop() was called: stopped_at=" .. stopped_at ..
        " moves_after_stop=" .. moves_after_stop)
    assert_equal(movement:get_speed(), 0)
    sol.main.exit()
  end)
end
