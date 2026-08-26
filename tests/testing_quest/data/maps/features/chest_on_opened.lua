local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  -- Test 1: on_opened fires with item, variant and nil savegame_var for a non-saved treasure.
  local test1_called = false
  function chest_with_treasure:on_opened(item, variant, savegame_var, h)
    test1_called = true
    assert(item ~= nil, "item should not be nil")
    assert_equal(item:get_name(), "bomb")
    assert_equal(variant, 1)
    assert_equal(savegame_var, nil)
    assert_equal(h, hero)
    hero:unfreeze()
    return true
  end

  game:simulate_command_pressed("action")

  sol.timer.start(map, 500, function()
    assert(test1_called, "on_opened was not called for chest_with_treasure")

    -- Test 2: on_opened includes the savegame variable when the treasure is saved.
    hero:set_position(56, 45, 0)
    hero:set_direction(1)

    local test2_called = false
    function chest_with_saved_treasure:on_opened(item, variant, savegame_var, h)
      test2_called = true
      assert(item ~= nil, "item should not be nil")
      assert_equal(item:get_name(), "bomb")
      assert_equal(variant, 1)
      assert_equal(savegame_var, "bomb_chest_saved")
      assert_equal(h, hero)
      hero:unfreeze()
      return true
    end

    later(function()
      game:simulate_command_pressed("action")

      sol.timer.start(map, 500, function()
        assert(test2_called, "on_opened was not called for chest_with_saved_treasure")

        -- Test 3: on_opened fires with nil args for an empty chest.
        hero:set_position(88, 45, 0)
        hero:set_direction(1)

        local test3_called = false
        function empty_chest:on_opened(item, variant, savegame_var, h)
          test3_called = true
          assert_equal(item, nil)
          assert_equal(variant, nil)
          assert_equal(savegame_var, nil)
          assert_equal(h, hero)
          hero:unfreeze()
          return true
        end

        later(function()
          game:simulate_command_pressed("action")

          sol.timer.start(map, 500, function()
            assert(test3_called, "on_opened was not called for empty_chest")
            sol.main.exit()
          end)
        end)
      end)
    end)
  end)
end
