local map = ...

function map:on_opening_transition_finished()

  local enemy = map:get_entity("enemy")
  local custom_entity = map:get_entity("custom_entity")
  enemy:set_traversable(false)

  local enemy_x, enemy_y = enemy:get_position()
  local custom_x, custom_y = custom_entity:get_position()
  local dx = enemy_x - custom_x
  local dy = enemy_y - custom_y

  -- A non-traversable enemy is an obstacle by default.
  assert(custom_entity:test_obstacles(dx, dy), "the enemy should normally be an obstacle")

  -- The custom entity's own setting takes priority over the enemy's property.
  custom_entity:set_can_traverse("enemy", true)
  assert(not custom_entity:test_obstacles(dx, dy), "the custom entity should be able to traverse the enemy")

  custom_entity:set_can_traverse("enemy", false)
  assert(custom_entity:test_obstacles(dx, dy), "the custom entity should not be able to traverse the enemy")

  -- A function is also taken into account.
  custom_entity:set_can_traverse("enemy", function() return true end)
  assert(not custom_entity:test_obstacles(dx, dy), "the traversable function should allow traversing the enemy")

  -- Clearing the setting restores the default behavior.
  custom_entity:set_can_traverse("enemy", nil)
  assert(custom_entity:test_obstacles(dx, dy), "the enemy should be an obstacle again")

  -- Same with a traversable enemy.
  enemy:set_traversable(true)
  assert(not custom_entity:test_obstacles(dx, dy), "a traversable enemy should not be an obstacle")
  custom_entity:set_can_traverse("enemy", false)
  assert(custom_entity:test_obstacles(dx, dy), "the custom entity setting should make the enemy an obstacle")

  sol.main.exit()
end
