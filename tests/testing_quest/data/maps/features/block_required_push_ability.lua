local map = ...
local game = map:get_game()
local hero = map:get_hero()

local start_test_2, start_test_3, start_test_4, start_test_5

function map:on_opening_transition_finished()

  assert_equal(game:get_ability("push"), 1)
  assert_equal(block_default:get_required_push_ability(), 1)
  assert_equal(block_hard:get_required_push_ability(), 2)

  -- Test 1: a block with the default required push ability (1) can be
  -- pushed by the hero, who also has a "push" ability level of 1 by default.
  -- Releasing the command as soon as the block has moved (rather than after
  -- an arbitrary delay) avoids interrupting the push movement mid-flight.
  function block_default:on_moved()
    game:simulate_command_released("right")
    start_test_2()
  end

  game:simulate_command_pressed("right")
end

-- Test 2: a block requiring a higher push ability level cannot be pushed by
-- a hero who does not have this ability level yet.
function start_test_2()

  -- Teleport away from block_hard (not touching it yet) and walk into it,
  -- just like the hero did with block_default at the beginning of test 1.
  hero:set_position(8, 93)
  local x_before, y_before = block_hard:get_position()

  game:simulate_command_pressed("right")
  sol.timer.start(map, 1500, function()
    game:simulate_command_released("right")
    local x_after, y_after = block_hard:get_position()
    assert_equal(x_after, x_before)
    assert_equal(y_after, y_before)
    start_test_3()
  end)
end

-- Test 3: increasing the hero's push ability now allows him to push it.
function start_test_3()

  game:set_ability("push", 2)

  function block_hard:on_moved()
    game:simulate_command_released("right")
    start_test_4()
  end

  game:simulate_command_pressed("right")
end

-- Test 4: block:set_required_push_ability() takes effect immediately.
function start_test_4()

  block_hard:set_required_push_ability(5)
  assert_equal(block_hard:get_required_push_ability(), 5)
  game:set_ability("push", 1)

  function block_hard:on_moved()
    error("block_hard should not be pushable anymore with a higher required ability")
  end

  local x_before, y_before = block_hard:get_position()
  game:simulate_command_pressed("right")
  sol.timer.start(map, 1000, function()
    game:simulate_command_released("right")
    local x_after, y_after = block_hard:get_position()
    assert_equal(x_after, x_before)
    assert_equal(y_after, y_before)
    start_test_5()
  end)
end

-- Test 5: map:create_block() also honors the required_push_ability property.
function start_test_5()

  local created_block = map:create_block({
    layer = 0,
    x = 200,
    y = 29,
    sprite = "blocks/block_brown",
    pushable = true,
    pullable = false,
    required_push_ability = 3,
  })
  assert_equal(created_block:get_required_push_ability(), 3)

  sol.main.exit()
end
