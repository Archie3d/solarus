local map = ...

function map:on_opening_transition_finished()

  -- All layers are visible by default.
  assert(map:is_layer_visible(0), "layer 0 should be visible by default")
  assert(map:is_layer_visible(1), "layer 1 should be visible by default")
  assert(map:is_layer_visible(2), "layer 2 should be visible by default")

  -- Hiding a layer makes it invisible.
  map:set_layer_visible(1, false)
  assert(map:is_layer_visible(0), "layer 0 should still be visible")
  assert(not map:is_layer_visible(1), "layer 1 should be hidden")
  assert(map:is_layer_visible(2), "layer 2 should still be visible")

  -- Showing a hidden layer restores visibility.
  map:set_layer_visible(1, true)
  assert(map:is_layer_visible(1), "layer 1 should be visible again")

  -- Hiding and showing layer 0 and layer 2 also works.
  map:set_layer_visible(0, false)
  map:set_layer_visible(2, false)
  assert(not map:is_layer_visible(0))
  assert(not map:is_layer_visible(2))
  map:set_layer_visible(0, true)
  map:set_layer_visible(2, true)
  assert(map:is_layer_visible(0))
  assert(map:is_layer_visible(2))

  -- Invalid layer raises an error.
  assert_error({function()
    map:set_layer_visible(99, true)
  end})

  sol.main.exit()
end
