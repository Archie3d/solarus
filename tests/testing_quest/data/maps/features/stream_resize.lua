local map = ...

function map:on_opening_transition_finished()

  local wide_stream = map:get_entity("wide_stream")
  local tall_stream = map:get_entity("tall_stream")

  -- Verify that width/height are correctly deserialized for resized streams.
  local w, h = wide_stream:get_size()
  assert_equal(w, 48)
  assert_equal(h, 16)

  w, h = tall_stream:get_size()
  assert_equal(w, 16)
  assert_equal(h, 48)

  -- Place the hero inside the extended area of the wide stream:
  -- x=104 is 32px past the stream's left edge at x=72, well beyond
  -- where a classic 16×16 stream would end (x=88).
  local hero = map:get_hero()
  hero:set_position(104, 64, 0)

  local start_x = hero:get_position()
  sol.timer.start(map, 500, function()
    local x = hero:get_position()
    assert(x > start_x, "Hero should have been pushed right by the wide stream")
    sol.main.exit()
  end)
end
