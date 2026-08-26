local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  local bombs = game:get_item("bombs_assignable")
  local bomb = game:get_item("bomb")

  -- Both levels return nil by default.
  assert_equal(game:get_attack_item(), nil)
  assert_equal(hero:get_attack_item(), nil)

  -- Error when assigning an item the player does not have.
  assert_error({game.set_attack_item, game, bombs})
  assert_error({hero.set_attack_item, hero, bombs})

  -- Give the player both items.
  bombs:set_variant(1)
  bomb:set_variant(1)

  -- Game-level assignment.
  game:set_attack_item(bombs)
  assert_equal(game:get_attack_item(), bombs)

  -- hero:get_attack_item() falls back to game-level when no hero override is set.
  assert_equal(hero:get_attack_item(), bombs)

  -- Hero-level override takes priority over game-level.
  hero:set_attack_item(bomb)
  assert_equal(hero:get_attack_item(), bomb)
  assert_equal(game:get_attack_item(), bombs)  -- game-level is unchanged

  -- Clearing hero override falls back to game-level.
  hero:set_attack_item(nil)
  assert_equal(hero:get_attack_item(), bombs)

  -- Clearing game-level leaves both nil.
  game:set_attack_item(nil)
  assert_equal(game:get_attack_item(), nil)
  assert_equal(hero:get_attack_item(), nil)

  sol.main.exit()
end
