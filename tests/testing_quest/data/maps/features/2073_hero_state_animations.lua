local map = ...
local game = map:get_game()
local hero = map:get_hero()

local function count(t)
  local n = 0
  for _ in pairs(t) do n = n + 1 end
  return n
end

function map:on_opening_transition_finished()

  hero:set_ability("shield", 0)

  -- Defaults.
  assert_equal(hero:get_state_animation("walking"), "walking")
  assert_equal(hero:get_state_animation("sword_loading_walking"), "sword_loading_walking")
  assert_equal(hero:get_state_animation("prepare_running"), "walking")
  assert_equal(hero:get_state_animation("running"), "sword_loading_walking")
  assert_equal(hero:get_state_animation("brandish"), "brandish")

  local animations = hero:get_state_animations()
  assert_equal(animations.stopped, "stopped")
  assert_equal(animations.running, "sword_loading_walking")
  local nb_states = count(animations)
  assert(nb_states > 20, "Missing states")

  -- Unknown states.
  assert_error({hero.get_state_animation, hero, "nonexistent"})
  assert_error({hero.set_state_animation, hero, "nonexistent", "walking"})
  assert_error({hero.set_state_animations, hero, { nonexistent = "walking" }})

  -- Running follows sword_loading_walking until it is overridden.
  hero:set_state_animation("sword_loading_walking", "walking")
  assert_equal(hero:get_state_animation("running"), "walking")
  hero:set_state_animation("running", "sword_running")
  assert_equal(hero:get_state_animation("running"), "sword_running")
  hero:set_state_animation("running", nil)
  hero:set_state_animation("sword_loading_walking", nil)
  assert_equal(hero:get_state_animation("running"), "sword_loading_walking")

  -- Several at once: partial update, and nothing changes if a key is invalid.
  hero:set_state_animations({ stopped = "walking", hurt = "stopped" })
  assert_equal(hero:get_state_animation("stopped"), "walking")
  assert_equal(hero:get_state_animation("hurt"), "stopped")
  assert_equal(hero:get_state_animation("walking"), "walking")
  assert_equal(count(hero:get_state_animations()), nb_states)
  assert_error({hero.set_state_animations, hero, { walking = "stopped", nonexistent = "walking" }})
  assert_equal(hero:get_state_animation("walking"), "walking")

  -- The animation is used when the hero enters the state.
  assert_equal(hero:get_animation(), "stopped")
  hero:freeze()
  assert_equal(hero:get_animation(), "walking")
  hero:unfreeze()

  -- Resetting.
  hero:set_state_animation("stopped", nil)
  hero:set_state_animation("hurt", nil)
  assert_equal(hero:get_state_animation("stopped"), "stopped")
  assert_equal(hero:get_state_animation("hurt"), "hurt")
  hero:freeze()
  assert_equal(hero:get_animation(), "stopped")
  hero:unfreeze()

  sol.main.exit()
end
