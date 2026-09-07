local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  local bombs = game:get_item("bombs_assignable")
  bombs:set_variant(1)

  local use_count = 0
  function bombs:on_using()
    use_count = use_count + 1
    self:set_finished()
  end

  -- Assign the same item to slots 3 to 8 and check that pressing each new
  -- command triggers it.
  for slot = 3, 8 do
    game:set_item_assigned(slot, bombs)
  end

  local commands = { "item_3", "item_4", "item_5", "item_6", "item_7", "item_8" }

  local function test_next_command(index)
    if index > #commands then
      assert_equal(use_count, #commands)
      sol.main.exit()
      return
    end

    local command = commands[index]
    game:simulate_command_pressed(command)
    game:simulate_command_released(command)
    assert_equal(use_count, index)

    later(function()
      assert_equal(hero:get_state(), "free")
      test_next_command(index + 1)
    end)
  end

  test_next_command(1)
end
