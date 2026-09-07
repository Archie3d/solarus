local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  local bombs = game:get_item("bombs_assignable")
  local bomb = game:get_item("bomb")

  -- All 8 slots return nil by default.
  for slot = 1, 8 do
    assert_equal(game:get_item_assigned(slot), nil)
    assert_equal(hero:get_item_assigned(slot), nil)
  end

  -- Slot 0 and slot 9 are out of range (the valid range used to be 1-2,
  -- it is now 1-8).
  assert_error({game.get_item_assigned, game, 0})
  assert_error({game.get_item_assigned, game, 9})
  assert_error({game.set_item_assigned, game, 0, nil})
  assert_error({game.set_item_assigned, game, 9, nil})
  assert_error({hero.get_item_assigned, hero, 0})
  assert_error({hero.get_item_assigned, hero, 9})
  assert_error({hero.set_item_assigned, hero, 0, nil})
  assert_error({hero.set_item_assigned, hero, 9, nil})

  -- Error when assigning an item the player does not have.
  assert_error({game.set_item_assigned, game, 3, bombs})
  assert_error({hero.set_item_assigned, hero, 4, bomb})

  -- Give the player both items.
  bombs:set_variant(1)
  bomb:set_variant(1)

  -- Assign items to slots 3 to 8 (slots 1 and 2 are already covered by
  -- other tests) and check that every slot is independent.
  game:set_item_assigned(3, bombs)
  game:set_item_assigned(4, bomb)
  game:set_item_assigned(5, bombs)
  game:set_item_assigned(6, bomb)
  game:set_item_assigned(7, bombs)
  game:set_item_assigned(8, bomb)

  assert_equal(game:get_item_assigned(3), bombs)
  assert_equal(game:get_item_assigned(4), bomb)
  assert_equal(game:get_item_assigned(5), bombs)
  assert_equal(game:get_item_assigned(6), bomb)
  assert_equal(game:get_item_assigned(7), bombs)
  assert_equal(game:get_item_assigned(8), bomb)

  -- hero:get_item_assigned() reads the same equipment as game:.
  assert_equal(hero:get_item_assigned(3), bombs)
  assert_equal(hero:get_item_assigned(8), bomb)

  -- hero:set_item_assigned() writes to the same equipment as game:.
  hero:set_item_assigned(5, bomb)
  assert_equal(game:get_item_assigned(5), bomb)

  -- Clearing a slot does not affect the others.
  game:set_item_assigned(4, nil)
  assert_equal(game:get_item_assigned(4), nil)
  assert_equal(game:get_item_assigned(3), bombs)

  sol.main.exit()
end
