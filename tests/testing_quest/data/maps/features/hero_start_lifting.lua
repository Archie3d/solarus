local map = ...
local game = map:get_game()

function map:on_opening_transition_finished()

  game:set_ability("lift", 1)
  heavy_pot:set_weight(2)

  -- Entities that cannot be lifted.
  assert_equal(custom_entity:get_weight(), -1)
  assert_equal(hero:start_lifting(custom_entity), false)
  assert_equal(hero:get_state(), "free")
  assert_equal(hero:start_lifting(heavy_pot), false)
  assert_equal(hero:get_state(), "free")
  assert(heavy_pot:exists())

  -- Lift the facing entity.
  local lifted_pot = pot
  local lifting_called = false
  function pot:on_lifting(carrier, carried_object)
    assert_equal(carrier, hero)
    assert_equal(carried_object:get_type(), "carried_object")
    lifting_called = true
  end
  assert_equal(hero:get_carried_object(), nil)
  assert_equal(hero:start_lifting(), true)
  assert(lifting_called)
  assert_equal(hero:get_state(), "lifting")
  assert(hero:get_carried_object() ~= nil)
  assert_equal(map:get_entity("pot"), nil)

  -- Cannot lift a removed entity, nor another one while already lifting.
  assert_error({hero.start_lifting, hero, lifted_pot})
  assert_equal(hero:start_lifting(custom_entity), false)

  sol.timer.start(map, 1000, function()
    assert_equal(hero:get_state(), "carrying")
    assert_equal(hero:start_lifting(custom_entity), false)

    -- Throw the pot.
    game:simulate_command_pressed("action")
    game:simulate_command_released("action")
    sol.timer.start(map, 1000, function()
      assert_equal(hero:get_state(), "free")
      assert_equal(hero:get_carried_object(), nil)

      -- Lift an entity that is not in front of the hero.
      custom_entity:set_weight(0)
      local lifted_custom_entity = custom_entity
      assert_equal(hero:start_lifting(), false)  -- Nothing to lift in front.
      assert_equal(hero:start_lifting(custom_entity), true)
      assert_equal(hero:get_state(), "lifting")
      assert(hero:get_carried_object() ~= nil)
      assert(not lifted_custom_entity:exists())

      sol.timer.start(map, 1000, function()
        assert_equal(hero:get_state(), "carrying")
        sol.main.exit()
      end)
    end)
  end)
end
