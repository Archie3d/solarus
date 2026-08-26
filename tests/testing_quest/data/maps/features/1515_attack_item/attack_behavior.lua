local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  local bombs = game:get_item("bombs_assignable")
  local bomb = game:get_item("bomb")

  local bombs_use_count = 0
  local bomb_use_count = 0

  function bombs:on_using()
    bombs_use_count = bombs_use_count + 1
    self:set_finished()
  end

  function bomb:on_using()
    bomb_use_count = bomb_use_count + 1
    self:set_finished()
  end

  bombs:set_variant(1)
  bomb:set_variant(1)

  -- No attack item and no sword: attack does nothing.
  game:simulate_command_pressed("attack")
  game:simulate_command_released("attack")
  assert_equal(hero:get_state(), "free")

  -- Game-level item: attack uses the game-level item.
  game:set_attack_item(bombs)
  game:simulate_command_pressed("attack")
  game:simulate_command_released("attack")
  assert_equal(bombs_use_count, 1)

  -- Wait for the item use to finish before the next test.
  later(function()
    assert_equal(hero:get_state(), "free")

    -- Hero-level item (no game-level): attack uses the hero item.
    game:set_attack_item(nil)
    hero:set_attack_item(bombs)
    game:simulate_command_pressed("attack")
    game:simulate_command_released("attack")
    assert_equal(bombs_use_count, 2)

    later(function()
      assert_equal(hero:get_state(), "free")

      -- Priority: hero-level wins over game-level.
      game:set_attack_item(bomb)
      hero:set_attack_item(bombs)
      game:simulate_command_pressed("attack")
      game:simulate_command_released("attack")
      assert_equal(bombs_use_count, 3)  -- hero item used
      assert_equal(bomb_use_count, 0)   -- game item not used

      later(function()
        -- After clearing hero override, game-level is used.
        hero:set_attack_item(nil)
        game:simulate_command_pressed("attack")
        game:simulate_command_released("attack")
        assert_equal(bomb_use_count, 1)

        sol.main.exit()
      end)
    end)
  end)
end
