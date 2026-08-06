local map = ...

function map:on_opening_transition_finished()

  local unflipped_tile = map:get_entity("unflipped_tile")
  local flip_x_tile = map:get_entity("flip_x_tile")
  local flip_y_tile = map:get_entity("flip_y_tile")
  local flip_both_tile = map:get_entity("flip_both_tile")

  -- flip_x/flip_y declared in the map data file are loaded correctly.
  assert(not unflipped_tile:get_flip_x())
  assert(not unflipped_tile:get_flip_y())
  assert(flip_x_tile:get_flip_x())
  assert(not flip_x_tile:get_flip_y())
  assert(not flip_y_tile:get_flip_x())
  assert(flip_y_tile:get_flip_y())
  assert(flip_both_tile:get_flip_x())
  assert(flip_both_tile:get_flip_y())

  -- Pattern "83" has a diagonal "wall_top_right" ground: flipping it must
  -- mirror the ground the same way GroundInfo::get_flipped_ground() does.
  assert(unflipped_tile:get_modified_ground() == "wall_top_right")
  assert(flip_x_tile:get_modified_ground() == "wall_top_left")
  assert(flip_y_tile:get_modified_ground() == "wall_bottom_right")
  assert(flip_both_tile:get_modified_ground() == "wall_bottom_left")

  -- set_flip_x()/set_flip_y() work at runtime and the modified ground
  -- follows immediately.
  unflipped_tile:set_flip_x(true)
  assert(unflipped_tile:get_flip_x())
  assert(unflipped_tile:get_modified_ground() == "wall_top_left")
  unflipped_tile:set_flip_x(false)
  assert(not unflipped_tile:get_flip_x())
  assert(unflipped_tile:get_modified_ground() == "wall_top_right")

  unflipped_tile:set_flip_y(true)
  assert(unflipped_tile:get_flip_y())
  assert(unflipped_tile:get_modified_ground() == "wall_bottom_right")
  unflipped_tile:set_flip_y(false)
  assert(not unflipped_tile:get_flip_y())
  assert(unflipped_tile:get_modified_ground() == "wall_top_right")

  -- map:create_dynamic_tile() also accepts flip_x/flip_y.
  local created = map:create_dynamic_tile({
    layer = 0,
    x = 32,
    y = 128,
    width = 16,
    height = 16,
    pattern = "83",
    flip_x = true,
    flip_y = true,
  })
  assert(created:get_flip_x())
  assert(created:get_flip_y())
  assert(created:get_modified_ground() == "wall_bottom_left")

  sol.main.exit()
end
