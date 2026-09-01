-- Test for bug #1251: freezing the hero and then pushing it into bad ground
-- (a hole, lava, or deep water) with a movement must not crash the engine,
-- and must not silently hand control back to the player (e.g. by jumping
-- straight to the "swimming" state) before the environmental reaction
-- (falling/plunging) has even played.
local map = ...
local hero = map:get_hero()

local states_seen = {}

function hero:on_state_changed(state)
  table.insert(states_seen, state)
end

-- Freezes the hero at (x, 104) and pushes it to the right with a straight
-- movement far enough to reach the bad ground tile placed further right.
local function push_hero_into(x, distance, on_done)

  states_seen = {}
  hero:set_position(x, 104)
  hero:freeze()
  assert_equal(hero:get_state(), "frozen")

  local movement = sol.movement.create("straight")
  movement:set_speed(200)
  movement:set_angle(0)  -- Rightwards.
  movement:set_max_distance(distance)
  movement:set_smooth(false)
  movement:start(hero)

  sol.timer.start(map, 1500, on_done)
end

function map:on_opening_transition_finished()

  -- Phase 1: hole (tile at x=96-112).
  push_hero_into(40, 80, function()
    assert_equal(states_seen[1], "frozen")
    assert_equal(states_seen[2], "falling",
        "hero should start falling into the hole right away, while frozen")

    -- Phase 2: lava (tile at x=160-192).
    push_hero_into(120, 100, function()
      assert_equal(states_seen[1], "frozen")
      assert_equal(states_seen[2], "plunging",
          "hero should start plunging into lava right away, while frozen")

      -- Phase 3: deep water without the swim ability (tile at x=224-256).
      push_hero_into(200, 100, function()
        assert_equal(states_seen[1], "frozen")
        assert_equal(states_seen[2], "plunging",
            "hero should start plunging into deep water right away, while frozen")

        -- Phase 4: deep water, this time with the swim ability. Even though
        -- the hero could swim, it must still plunge first while frozen
        -- instead of being handed control back immediately (regression
        -- check for #1251: previously this jumped straight to "swimming").
        map:get_game():set_ability("swim", 1)
        push_hero_into(200, 100, function()
          assert_equal(states_seen[1], "frozen")
          assert_equal(states_seen[2], "plunging",
              "hero should plunge first while frozen, even with the swim ability")
          sol.main.exit()
        end)
      end)
    end)
  end)
end
