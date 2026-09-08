local map = ...
local game = map:get_game()

-- #2057: enemy:hurt() silently did nothing on an enemy that was made
-- indefinitely invincible with enemy:set_invincible() (equivalent to the
-- historic enemy:set_invincible(), i.e. set_no_attack_consequences()).
-- This broke legacy (<= 1.6 api) quests using this pattern for scripted
-- boss kills, such as Zelda Solarus DX's Drakomos.

function map:on_opening_transition_finished()

  local enemy = map:get_entity("enemy")
  enemy:set_life(10)

  -- Indefinite invincibility must not prevent a scripted enemy:hurt() call
  -- from taking effect, for backward compatibility with quests made before
  -- enemy:set_invincible()'s duration parameter existed.
  enemy:set_invincible(true, 0)
  assert(enemy:is_invincible())
  enemy:hurt(3)
  assert_equal(enemy:get_life(), 7)

  -- The brief post-hit invulnerability window must still block an immediate
  -- second scripted hurt.
  enemy:hurt(1)
  assert_equal(enemy:get_life(), 7)

  sol.timer.start(map, 600, function()

    -- A timed invincibility explicitly requested by the script must still
    -- block enemy:hurt(), unlike the indefinite/legacy case above.
    enemy:set_invincible(true, 5000)
    assert(enemy:is_invincible())
    enemy:hurt(1)
    assert_equal(enemy:get_life(), 7)

    enemy:set_invincible(false)
    enemy:hurt(2)
    assert_equal(enemy:get_life(), 5)

    sol.main.exit()
  end)
end
