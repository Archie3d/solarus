local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  -- Test 1: an NPC declared without width/height in the map data file
  -- still defaults to 16x16.
  local default_npc = map:get_entity("default_npc")
  local w, h = default_npc:get_size()
  assert_equal(w, 16)
  assert_equal(h, 16)

  -- Test 2: an NPC declared with width/height reports that size.
  local big_npc = map:get_entity("big_npc")
  w, h = big_npc:get_size()
  assert_equal(w, 32)
  assert_equal(h, 32)

  -- Test 2b: an NPC declared without origin_x/origin_y defaults to the
  -- usual 8,13 origin, and an explicit origin_x/origin_y is honored.
  local ox, oy = default_npc:get_origin()
  assert_equal(ox, 8)
  assert_equal(oy, 13)

  local npc_custom_origin = map:get_entity("npc_custom_origin")
  w, h = npc_custom_origin:get_size()
  assert_equal(w, 32)
  assert_equal(h, 32)
  ox, oy = npc_custom_origin:get_origin()
  assert_equal(ox, 20)
  assert_equal(oy, 25)

  -- Test 3: the hero is blocked by the whole resized bounding box of
  -- big_npc, not just a legacy hardcoded 16x16 corner of it.
  -- A hardcoded 16x16 box would only have covered the top-left 16x16
  -- corner of big_npc's bounding box. Move the hero so that its own
  -- bounding box lands exactly in the bottom-right quadrant of
  -- big_npc's bounding box, an area a hardcoded 16x16 box would never
  -- have covered.
  local bx, by, bw, bh = big_npc:get_bounding_box()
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
  assert(hero:test_obstacles(), "hero should be blocked by the resized npc")

  -- Sanity check: a point clearly outside the resized box is free.
  hero:set_position(200, 150)
  assert(not hero:test_obstacles(), "hero should not be blocked far from the npc")

  -- Test 4: a usual NPC resized on both dimensions can still be talked to
  -- from any direction, as long as the hero's facing point lands inside
  -- its resized bounding box.
  -- Compute where the hero's facing point currently is, then shift the
  -- hero by the delta needed to bring that facing point just inside
  -- npc_to_interact's resized bounding box.
  hero:set_direction(1)
  local fx, fy = hero:get_facing_position()
  local nbx, nby, nbw, nbh = npc_to_interact:get_bounding_box()
  local target_x = nbx + nbw / 2
  local target_y = nby + nbh - 2
  local px, py = hero:get_position()
  hero:set_position(px + (target_x - fx), py + (target_y - fy))

  local interacted = false
  function npc_to_interact:on_interaction(h)
    interacted = true
    assert_equal(h, hero)
  end

  game:simulate_command_pressed("action")

  sol.timer.start(map, 200, function()
    assert(interacted, "on_interaction was not called for npc_to_interact")
    game:simulate_command_released("action")

    -- Test 5: map:create_npc() accepts a width/height that is a
    -- multiple of 8, and rejects one that is not. It also accepts a
    -- custom origin_x/origin_y.
    local created_npc = map:create_npc({
      layer = 0,
      x = 250,
      y = 150,
      width = 24,
      height = 40,
      origin_x = 12,
      origin_y = 30,
      direction = 3,
      subtype = 1,
      sprite = "npc/sign",
    })
    local cw, ch = created_npc:get_size()
    assert_equal(cw, 24)
    assert_equal(ch, 40)
    local cox, coy = created_npc:get_origin()
    assert_equal(cox, 12)
    assert_equal(coy, 30)

    assert_error({map.create_npc, map, {
      layer = 0,
      x = 250,
      y = 200,
      width = 10,
      height = 16,
      direction = 3,
      subtype = 1,
      sprite = "npc/sign",
    }})

    sol.main.exit()
  end)
end
