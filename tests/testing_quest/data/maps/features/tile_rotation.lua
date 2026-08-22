local map = ...

function map:on_opening_transition_finished()

  local rot_0 = map:get_entity("rot_0")
  local rot_90 = map:get_entity("rot_90")
  local rot_180 = map:get_entity("rot_180")
  local rot_270 = map:get_entity("rot_270")
  local rot_flip_and_rotate = map:get_entity("rot_flip_and_rotate")
  local rot_nonsquare_0 = map:get_entity("rot_nonsquare_0")
  local rot_nonsquare_90 = map:get_entity("rot_nonsquare_90")
  local rot_repeated_nonsquare = map:get_entity("rot_repeated_nonsquare")
  local rot_runtime = map:get_entity("rot_runtime")

  -- rotation declared in the map data file is loaded and normalized correctly.
  assert_equal(rot_0:get_rotation(), 0)
  assert_equal(rot_90:get_rotation(), 90)
  assert_equal(rot_180:get_rotation(), 180)
  assert_equal(rot_270:get_rotation(), 270)
  assert_equal(rot_flip_and_rotate:get_rotation(), 90)

  -- Pattern "83" has a diagonal "wall_top_right" ground. Rotating cycles
  -- which corner is the obstacle, clockwise: top_right -> bottom_right ->
  -- bottom_left -> top_left -> top_right.
  assert_equal(rot_0:get_modified_ground(), "wall_top_right")
  assert_equal(rot_90:get_modified_ground(), "wall_bottom_right")
  assert_equal(rot_180:get_modified_ground(), "wall_bottom_left")
  assert_equal(rot_270:get_modified_ground(), "wall_top_left")

  -- Flip and rotation compose: flip is applied first, then rotation.
  -- flip_x(wall_top_right) = wall_top_left, then rotated 90 = wall_top_right.
  assert_equal(rot_flip_and_rotate:get_modified_ground(), "wall_top_right")

  -- A non-square pattern (8x32) declared at rotation 0 keeps its native
  -- size, and at rotation 90 the declared width/height are already the
  -- swapped effective footprint.
  local w0, h0 = rot_nonsquare_0:get_size()
  assert_equal(w0, 8)
  assert_equal(h0, 32)
  local w90, h90 = rot_nonsquare_90:get_size()
  assert_equal(w90, 32)
  assert_equal(h90, 8)

  -- A resized (repeated) tile combined with rotation loads without error
  -- and keeps the declared (already-swapped) footprint.
  local wr, hr = rot_repeated_nonsquare:get_size()
  assert_equal(wr, 64)
  assert_equal(hr, 8)

  -- The obstacle grid reflects the swapped footprint of the static
  -- (non-Lua-exposed) rotated non-square tile declared at x=64,y=64,
  -- width=32, height=8: every point inside should be a plain wall.
  assert_equal(map:get_ground(70, 66, 0), "wall")
  assert_equal(map:get_ground(94, 70, 0), "wall")

  -- set_rotation() works at runtime and the modified ground follows
  -- immediately.
  assert_equal(rot_runtime:get_rotation(), 0)
  assert_equal(rot_runtime:get_modified_ground(), "wall_top_right")
  rot_runtime:set_rotation(90)
  assert_equal(rot_runtime:get_rotation(), 90)
  assert_equal(rot_runtime:get_modified_ground(), "wall_bottom_right")

  -- 360 and -360 (a full turn) both collapse to 0.
  rot_runtime:set_rotation(360)
  assert_equal(rot_runtime:get_rotation(), 0)
  rot_runtime:set_rotation(-360)
  assert_equal(rot_runtime:get_rotation(), 0)
  rot_runtime:set_rotation(-90)
  assert_equal(rot_runtime:get_rotation(), 270)

  -- Values that are not a multiple of 90, or out of the [-360, 360] range,
  -- are rejected.
  assert_error({function() rot_runtime:set_rotation(45) end})
  assert_error({function() rot_runtime:set_rotation(361) end})
  assert_error({function() rot_runtime:set_rotation(450) end})
  assert_error({function() rot_runtime:set_rotation(-450) end})

  -- set_rotation() on a non-square tile swaps its own size so the
  -- collision box always matches what is drawn.
  rot_nonsquare_0:set_rotation(90)
  local w, h = rot_nonsquare_0:get_size()
  assert_equal(w, 32)
  assert_equal(h, 8)
  rot_nonsquare_0:set_rotation(0)
  w, h = rot_nonsquare_0:get_size()
  assert_equal(w, 8)
  assert_equal(h, 32)

  -- map:create_dynamic_tile() also accepts rotation, and rejects invalid
  -- values the same way.
  local created = map:create_dynamic_tile({
    layer = 0,
    x = 160,
    y = 96,
    width = 16,
    height = 16,
    pattern = "83",
    rotation = 180,
  })
  assert_equal(created:get_rotation(), 180)
  assert_equal(created:get_modified_ground(), "wall_bottom_left")

  assert_error({function()
    map:create_dynamic_tile({
      layer = 0,
      x = 160,
      y = 128,
      width = 16,
      height = 16,
      pattern = "83",
      rotation = 45,
    })
  end})

  sol.main.exit()
end
