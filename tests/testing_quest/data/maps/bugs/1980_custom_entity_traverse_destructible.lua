local map = ...

function map:on_opening_transition_finished()
  local entity = map:get_entity("my_entity")
  local destructible = map:get_entity("my_destructible")

  -- Place entity on top of the destructible (bypasses collision).
  entity:set_position(destructible:get_position())

  -- Without can_traverse, the destructible's ground=wall should block the entity.
  assert_equal(entity:test_obstacles(), true)

  -- With can_traverse("destructible", true), the entity should no longer be blocked.
  entity:set_can_traverse("destructible", true)
  assert_equal(entity:test_obstacles(), false)

  sol.main.exit()
end
