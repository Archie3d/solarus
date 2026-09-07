-- Test for bug #764: explosions could hurt the hero multiple times if the
-- game was paused while an explosion was still active and overlapping.
local map = ...
local game = map:get_game()
local hero = game:get_hero()

local hit_count = 0

function hero:on_taking_damage(damage)
  hit_count = hit_count + 1
  return true  -- only the hit count matters here, not the damage amount
end

local function create_explosion_on_hero()
  local x, y, layer = hero:get_position()
  return map:create_explosion({x = x, y = y, layer = layer})
end

-- Creates one explosion on the hero, lets it land its single legitimate
-- hit, then pauses the game for longer than the invincibility duration
-- (which should not matter, since paused time must not count towards it),
-- resumes, and checks that no extra hit slipped in around the pause and
-- resume. Waits until invincibility from this hit is over before calling
-- on_done, so callers can chain several explosions like a bomb chain
-- reaction.
local function hurt_and_pause(expected_hits, on_done)

  create_explosion_on_hero()

  later(function()
    assert_equal(hit_count, expected_hits)
    assert(hero:is_invincible(), "hero should be invincible right after being hurt")

    game:set_paused(true)

    sol.timer.start(sol.main, 3000, function()
      game:set_paused(false)

      sol.timer.start(sol.main, 500, function()
        assert_equal(hit_count, expected_hits,
            "hero was hurt an extra time around a pause/resume " ..
            "(expected " .. expected_hits .. ", got " .. hit_count .. ")")

        -- Wait for invincibility to end before the caller reuses the hero.
        local function wait_not_invincible()
          if hero:is_invincible() then
            sol.timer.start(sol.main, 200, wait_not_invincible)
          else
            on_done()
          end
        end
        wait_not_invincible()
      end)
    end)
  end)
end

function map:on_opening_transition_finished()

  -- Run the same single-explosion-then-pause check three times in a row,
  -- to also cover a chain of several explosions rather than just one.
  hurt_and_pause(1, function()
    hurt_and_pause(2, function()
      hurt_and_pause(3, function()
        sol.main.exit()
      end)
    end)
  end)
end
