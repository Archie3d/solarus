-- Bug #737: custom_entity:set_can_traverse("dynamic_tile", ...) was ignored.
-- Only the traversable property of the tile pattern was taken into account.

local map = ...

function map:on_opening_transition_finished()
  local entity = map:get_entity("my_entity")
  local dynamic_tile = map:get_entity("my_dynamic_tile")

  -- Place entity on top of the dynamic tile (bypasses collision).
  entity:set_position(dynamic_tile:get_position())

  -- Without can_traverse, the dynamic tile's ground=wall should block the entity.
  assert_equal(entity:test_obstacles(), true)

  -- With can_traverse("dynamic_tile", true), the entity should no longer be blocked.
  entity:set_can_traverse("dynamic_tile", true)
  assert_equal(entity:test_obstacles(), false)

  -- With can_traverse("dynamic_tile", false), the entity should be blocked again.
  entity:set_can_traverse("dynamic_tile", false)
  assert_equal(entity:test_obstacles(), true)

  sol.main.exit()
end
