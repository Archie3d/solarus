local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  -- Test 1: a destructible object declared without width/height in the
  -- map data file still defaults to 16x16.
  local default_destructible = map:get_entity("default_destructible")
  local w, h = default_destructible:get_size()
  assert_equal(w, 16)
  assert_equal(h, 16)

  -- Test 2: a destructible object declared with width/height reports
  -- that size.
  local big_destructible = map:get_entity("big_destructible")
  w, h = big_destructible:get_size()
  assert_equal(w, 32)
  assert_equal(h, 32)

  -- Test 2b: a destructible object declared without origin_x/origin_y
  -- defaults to the usual 8,13 origin, and an explicit origin_x/origin_y
  -- is honored.
  local ox, oy = default_destructible:get_origin()
  assert_equal(ox, 8)
  assert_equal(oy, 13)

  local destructible_custom_origin = map:get_entity("destructible_custom_origin")
  w, h = destructible_custom_origin:get_size()
  assert_equal(w, 32)
  assert_equal(h, 32)
  ox, oy = destructible_custom_origin:get_origin()
  assert_equal(ox, 20)
  assert_equal(oy, 25)

  -- Test 3: the hero is blocked by the whole resized bounding box of
  -- big_destructible, not just a legacy hardcoded 16x16 corner of it.
  -- A hardcoded 16x16 box would only have covered the top-left 16x16
  -- corner of big_destructible's bounding box. Move the hero so that its
  -- own bounding box lands exactly in the bottom-right quadrant of
  -- big_destructible's bounding box, an area a hardcoded 16x16 box would
  -- never have covered.
  local bx, by, bw, bh = big_destructible:get_bounding_box()
  local quadrant_center_x = bx + 16 + (bw - 16) / 2
  local quadrant_center_y = by + 16 + (bh - 16) / 2

  local hx, hy = hero:get_position()
  local hbx, hby, hbw, hbh = hero:get_bounding_box()
  local origin_offset_x = hx - hbx
  local origin_offset_y = hy - hby

  hero:set_position(
      quadrant_center_x - hbw / 2 + origin_offset_x,
      quadrant_center_y - hbh / 2 + origin_offset_y
  )
  assert(hero:test_obstacles(), "hero should be blocked by the resized destructible")

  -- Sanity check: a point clearly outside the resized box is free.
  hero:set_position(200, 150)
  assert(not hero:test_obstacles(), "hero should not be blocked far from the destructible")

  -- Test 4: a destructible object resized on both dimensions can still be
  -- lifted by the hero from any direction, as long as the hero's facing
  -- point lands inside its resized bounding box. The carried object
  -- created when lifting must have the same size and origin as the
  -- destructible object it replaces.
  hero:set_direction(1)
  local fx, fy = hero:get_facing_position()
  local dbx, dby, dbw, dbh = destructible_to_lift:get_bounding_box()
  local dox, doy = destructible_to_lift:get_origin()
  local target_x = dbx + dbw / 2
  local target_y = dby + dbh - 2
  local px, py = hero:get_position()
  hero:set_position(px + (target_x - fx), py + (target_y - fy))

  local lifted = false
  function destructible_to_lift:on_lifting(carrier, carried_object)
    lifted = true
    assert_equal(carrier, hero)
    assert_equal(carried_object:get_type(), "carried_object")

    local cw, ch = carried_object:get_size()
    assert_equal(cw, dbw)
    assert_equal(ch, dbh)
    local cox, coy = carried_object:get_origin()
    assert_equal(cox, dox)
    assert_equal(coy, doy)

    -- The carried object's height offset above the hero must be adjusted
    -- for its own size/origin, so that it still appears at the same
    -- height above the hero as a default-shaped 16x16 destructible would.
    assert_equal(carried_object:get_object_height(), (ch - coy) - (16 - 13))
  end

  game:simulate_command_pressed("action")

  sol.timer.start(map, 200, function()
    assert(lifted, "on_lifting was not called for destructible_to_lift")
    assert(hero:get_carried_object() ~= nil)

    -- Test 5: map:create_destructible() accepts a width/height that is a
    -- multiple of 8, and rejects one that is not. It also accepts a
    -- custom origin_x/origin_y.
    local created_destructible = map:create_destructible({
      layer = 0,
      x = 250,
      y = 150,
      width = 24,
      height = 40,
      origin_x = 12,
      origin_y = 30,
      sprite = "destructibles/vase",
    })
    local cw, ch = created_destructible:get_size()
    assert_equal(cw, 24)
    assert_equal(ch, 40)
    local cox, coy = created_destructible:get_origin()
    assert_equal(cox, 12)
    assert_equal(coy, 30)

    assert_error({map.create_destructible, map, {
      layer = 0,
      x = 250,
      y = 200,
      width = 10,
      height = 16,
      sprite = "destructibles/vase",
    }})

    sol.main.exit()
  end)
end
