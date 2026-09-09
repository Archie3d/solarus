local map = ...
local game = map:get_game()
local hero = map:get_hero()

local start_test_2, start_test_3

function map:on_opening_transition_finished()

  -- Test 1: a block declared without width/height in the map data file
  -- still defaults to 16x16, and can be pushed normally.
  local default_block = map:get_entity("default_block")
  local w, h = default_block:get_size()
  assert_equal(w, 16)
  assert_equal(h, 16)

  local big_block = map:get_entity("big_block")
  w, h = big_block:get_size()
  assert_equal(w, 32)
  assert_equal(h, 32)

  function default_block:on_moved()
    game:simulate_command_released("right")
    start_test_2()
  end

  game:simulate_command_pressed("right")
end

-- Test 2: a resized block can also be pushed by the hero, and keeps its
-- size after moving.
function start_test_2()

  hero:set_position(120, 93)
  local x_before, y_before = map:get_entity("big_block"):get_position()

  local big_block = map:get_entity("big_block")
  function big_block:on_moved()
    game:simulate_command_released("right")
    local x_after, y_after = big_block:get_position()
    assert(x_after ~= x_before or y_after ~= y_before, "big_block should have moved")

    local w, h = big_block:get_size()
    assert_equal(w, 32)
    assert_equal(h, 32)

    start_test_3()
  end

  game:simulate_command_pressed("right")
end

-- Test 3: map:create_block() accepts a width/height that is a multiple of 8,
-- and rejects one that is not.
function start_test_3()

  local created_block = map:create_block({
    layer = 0,
    x = 250,
    y = 29,
    width = 24,
    height = 40,
    sprite = "blocks/block_brown",
    pushable = true,
    pullable = false,
  })
  local w, h = created_block:get_size()
  assert_equal(w, 24)
  assert_equal(h, 40)

  assert_error({map.create_block, map, {
    layer = 0,
    x = 250,
    y = 100,
    width = 10,
    height = 16,
    sprite = "blocks/block_brown",
    pushable = true,
    pullable = false,
  }})

  sol.main.exit()
end
