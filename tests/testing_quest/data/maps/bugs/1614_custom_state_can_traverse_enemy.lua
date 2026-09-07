local map = ...
local hero = map:get_hero()
local game = map:get_game()

function map:on_opening_transition_finished()

  local enemy = map:get_entity("enemy")
  enemy:set_traversable(false)

  local hero_x, hero_y = hero:get_position()
  local enemy_x, enemy_y = enemy:get_position()
  local dx = enemy_x - hero_x
  local dy = enemy_y - hero_y

  -- Without any state override, the non-traversable enemy is an obstacle.
  assert(hero:test_obstacles(dx, dy), "the enemy should normally be an obstacle")

  local state = sol.state.create()
  state:set_can_traverse("enemy", true)
  hero:start_state(state)

  -- The custom state explicitly allows traversing enemies: this must be
  -- respected even though the enemy itself is not traversable.
  assert(not hero:test_obstacles(dx, dy), "the custom state should allow traversing the enemy")

  sol.main.exit()
end
