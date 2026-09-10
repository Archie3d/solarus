local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  -- Test 1: a chest declared without width/height in the map data file
  -- still defaults to 16x16.
  local default_chest = map:get_entity("default_chest")
  local w, h = default_chest:get_size()
  assert_equal(w, 16)
  assert_equal(h, 16)

  -- Test 2: a chest declared with width/height reports that size.
  local big_chest = map:get_entity("big_chest")
  w, h = big_chest:get_size()
  assert_equal(w, 32)
  assert_equal(h, 32)

  -- Test 2b: a chest declared without origin_x/origin_y defaults to the
  -- usual 8,13 origin, and an explicit origin_x/origin_y is honored.
  local ox, oy = default_chest:get_origin()
  assert_equal(ox, 8)
  assert_equal(oy, 13)

  local chest_custom_origin = map:get_entity("chest_custom_origin")
  w, h = chest_custom_origin:get_size()
  assert_equal(w, 32)
  assert_equal(h, 32)
  ox, oy = chest_custom_origin:get_origin()
  assert_equal(ox, 20)
  assert_equal(oy, 25)

  -- Test 3: the hero is blocked by the whole resized bounding box of
  -- big_chest, not just a legacy hardcoded 16x16 corner of it.
  -- A hardcoded 16x16 box would only have covered the top-left 16x16
  -- corner of big_chest's bounding box. Move the hero so that its own
  -- bounding box lands exactly in the bottom-right quadrant of
  -- big_chest's bounding box, an area a hardcoded 16x16 box would never
  -- have covered.
  local bx, by, bw, bh = big_chest:get_bounding_box()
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
  assert(hero:test_obstacles(), "hero should be blocked by the resized chest")

  -- Sanity check: a point clearly outside the resized box is free.
  hero:set_position(200, 150)
  assert(not hero:test_obstacles(), "hero should not be blocked far from the chest")

  -- Test 4: a chest resized on both dimensions can still be opened by
  -- the hero from below (i.e. facing up towards it).
  -- Compute where the hero's facing point currently is, then shift the
  -- hero by the delta needed to bring that facing point just inside
  -- chest_to_open's resized bounding box.
  hero:set_direction(1)
  local fx, fy = hero:get_facing_position()
  local cbx, cby, cbw, cbh = chest_to_open:get_bounding_box()
  local target_x = cbx + cbw / 2
  local target_y = cby + cbh - 2
  local px, py = hero:get_position()
  hero:set_position(px + (target_x - fx), py + (target_y - fy))

  local opened = false
  function chest_to_open:on_opened(item, variant, savegame_var, h)
    opened = true
    assert(item ~= nil, "item should not be nil")
    assert_equal(item:get_name(), "bomb")
    assert_equal(h, hero)
    hero:unfreeze()
    return true
  end

  game:simulate_command_pressed("action")

  sol.timer.start(map, 500, function()
    assert(opened, "on_opened was not called for chest_to_open")

    -- Test 5: map:create_chest() accepts a width/height that is a
    -- multiple of 8, and rejects one that is not. It also accepts a
    -- custom origin_x/origin_y.
    local created_chest = map:create_chest({
      layer = 0,
      x = 250,
      y = 150,
      width = 24,
      height = 40,
      origin_x = 12,
      origin_y = 30,
      sprite = "entities/chest",
    })
    local cw, ch = created_chest:get_size()
    assert_equal(cw, 24)
    assert_equal(ch, 40)
    local cox, coy = created_chest:get_origin()
    assert_equal(cox, 12)
    assert_equal(coy, 30)

    assert_error({map.create_chest, map, {
      layer = 0,
      x = 250,
      y = 200,
      width = 10,
      height = 16,
      sprite = "entities/chest",
    }})

    sol.main.exit()
  end)
end
