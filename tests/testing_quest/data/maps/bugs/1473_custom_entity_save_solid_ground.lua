local map = ...

local function check_solid_ground(expected_x, expected_y, expected_layer)

  local x, y, layer = hero:get_solid_ground_position()
  assert_equal(x, expected_x)
  assert_equal(y, expected_y)
  assert_equal(layer, expected_layer)
end

function map:on_opening_transition_finished()

  local start_x, start_y, start_layer = hero:get_position()

  -- The solid ground position is the one of the entity.
  platform:save_solid_ground()
  check_solid_ground(platform:get_position())

  -- It follows the entity when it moves.
  platform:set_position(200, 80)
  check_solid_ground(200, 80, 0)

  -- The optional hero parameter is accepted.
  platform:save_solid_ground(hero)
  check_solid_ground(200, 80, 0)

  -- The hero goes back to the entity.
  hero:start_back_to_solid_ground(true, 0, false)
  sol.timer.start(map, 3000, function()
    local x, y = hero:get_position()
    assert_equal(x, 200)
    assert_equal(y, 80)
    assert_equal(hero:get_state(), "free")

    -- Falls back to the last automatic solid ground when the entity is removed.
    platform:remove()
    check_solid_ground(200, 80, 0)
    hero:reset_solid_ground()

    sol.main.exit()
  end)
end
