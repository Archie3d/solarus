local map = ...
local game = map:get_game()

function map:on_opening_transition_finished()

  -- By default enemies are not invincible.
  assert(not enemy:is_invincible())

  -- set_invincible(true) with no duration means indefinitely invincible.
  enemy:set_invincible(true, 0)
  assert(enemy:is_invincible())

  sol.timer.start(map, 100, function()
    assert(enemy:is_invincible())

    -- set_invincible(false) removes invincibility immediately.
    enemy:set_invincible(false)
    assert(not enemy:is_invincible())

    -- set_invincible(true) with a duration expires after the given time.
    enemy:set_invincible(true, 50)
    assert(enemy:is_invincible())

    sol.timer.start(sol.main, 100, function()
      assert(not enemy:is_invincible())

      -- set_invincible() with no arguments defaults to true with 500ms duration.
      enemy:set_invincible()
      assert(enemy:is_invincible())

      sol.timer.start(sol.main, 600, function()
        assert(not enemy:is_invincible())

        -- Invincibility is paused correctly when the game is suspended.
        enemy:set_invincible(true, 200)
        game:set_suspended(true)
        sol.timer.start(sol.main, 400, function()
          assert(enemy:is_invincible())
          game:set_suspended(false)
        end)
        sol.timer.start(sol.main, 450, function()
          assert(enemy:is_invincible())
        end)
        sol.timer.start(sol.main, 700, function()
          assert(not enemy:is_invincible())
          sol.main.exit()
        end)
      end)
    end)
  end)
end
