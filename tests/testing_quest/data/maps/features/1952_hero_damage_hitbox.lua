-- Feature #1952: the hero has a damage hitbox distinct from its obstacle
-- bounding box, customizable with hero:set_hitbox_size() and
-- hero:set_hitbox_offset().
--
-- The hero and the test enemy are both 16x16 with origin (8, 13), so their
-- bounding boxes span [x - 8, x + 8) x [y - 13, y + 3), and the box center
-- ends up at (x, y - 5). Being hurt knocks the hero back for up to 200ms
-- (see HurtState), so every phase below re-pins the hero's position before
-- checking anything.

local map = ...
local game = map:get_game()

function map:on_started()
  enemy:set_enabled(false)
end

function map:on_opening_transition_finished()

  enemy:set_attacking_collision_mode("overlapping")

  local max_life = hero:get_max_life()

  local function reset_hero()
    enemy:set_enabled(false)
    hero:set_invincible(false)
    hero:set_life(max_life)
    hero:set_position(100, 100)
    hero:set_direction(1)
  end

  -- 1) Regression check: with no hitbox customization, the damage hitbox is
  -- the bounding box, so an enemy overlapping its edge hurts the hero exactly
  -- like before this feature.
  reset_hero()
  enemy:set_position(114, 100) -- Overlaps the right edge of the hero's box.
  enemy:set_enabled(true)

  sol.timer.start(map, 300, function()
    assert(hero:get_life() < max_life, "Default hitbox: the hero should have been hurt")

    -- 2) Shrink the hitbox and re-center it (the default when no offset is
    -- set): the same enemy position now only overlaps the outer bounding
    -- box, not the smaller centered hitbox, so the hero is not hurt.
    hero:set_hitbox_size(4, 4)
    reset_hero()
    enemy:set_position(114, 100)
    enemy:set_enabled(true)

    sol.timer.start(map, 300, function()
      assert_equal(hero:get_life(), max_life)
      local width, height = hero:get_hitbox_size()
      assert_equal(width, 4)
      assert_equal(height, 4)

      -- 3) Move the enemy to fully overlap the hero (same position): the
      -- shrunk, centered hitbox is overlapped too, so the hero is hurt again.
      reset_hero()
      enemy:set_position(100, 100)
      enemy:set_enabled(true)

      sol.timer.start(map, 300, function()
        assert(hero:get_life() < max_life, "Shrunk hitbox: the hero should have been hurt at the center")

        -- 4) Offset the hitbox away from the enemy: even though the enemy
        -- still fully overlaps the hero's bounding box, the (still small)
        -- hitbox has moved out of reach, so the hero is not hurt.
        hero:set_hitbox_offset(20, 0)
        reset_hero()
        enemy:set_position(100, 100)
        enemy:set_enabled(true)

        sol.timer.start(map, 300, function()
          assert_equal(hero:get_life(), max_life)
          local dx, dy = hero:get_hitbox_offset()
          assert_equal(dx, 20)
          assert_equal(dy, 0)

          sol.main.exit()
        end)
      end)
    end)
  end)
end
