local map = ...

-- sol.audio.create_context() and the audio_context type: creation limits
-- (name validity, uniqueness, the maximum of 4 custom contexts), the
-- effect API (add/set/remove/remove_all, capped at 4 effects per context),
-- explicit removal, and routing sol.sound/sol.music through a custom
-- context. Runs with -no-audio like all other tests, so none of this
-- requires a real audio device or backing sound/music file ("cursor" and
-- "missing_music" are only ever used for their id bookkeeping).

local function test_create_context_basic()
  local context = sol.audio.create_context("test_room")
  assert_equal(context:get_name(), "test_room")
  context:remove()
end

local function test_create_context_requires_name()
  assert_error({sol.audio.create_context})
end

local function test_create_context_invalid_names()
  assert_error({sol.audio.create_context, ""})
  assert_error({sol.audio.create_context, "main"})
  assert_error({sol.audio.create_context, "game"})
  assert_error({sol.audio.create_context, "map"})
end

local function test_create_context_duplicate_name()
  local context = sol.audio.create_context("dup")
  assert_error({sol.audio.create_context, "dup"})
  context:remove()

  -- The name is free again once the context has been removed.
  local context_2 = sol.audio.create_context("dup")
  assert_equal(context_2:get_name(), "dup")
  context_2:remove()
end

local function test_create_context_max_limit()
  local contexts = {}
  for i = 1, 4 do
    contexts[i] = sol.audio.create_context("slot_" .. i)
  end

  assert_error({sol.audio.create_context, "one_too_many"})

  -- Freeing one slot allows creating a new context again.
  contexts[1]:remove()
  local extra = sol.audio.create_context("one_too_many")
  assert_equal(extra:get_name(), "one_too_many")
  extra:remove()

  for i = 2, 4 do
    contexts[i]:remove()
  end
end

local function test_add_set_remove_effect()
  local context = sol.audio.create_context("effect_room")

  context:add_effect("reverb", "arena")
  -- Adding the same effect type again without removing it first is an error.
  assert_error({context.add_effect, context, "reverb", "cave"})
  -- Updating the existing effect in place is fine.
  context:set_effect("reverb", "cave")

  context:remove_effect("reverb")
  -- Now that it was removed, adding it again is allowed.
  context:add_effect("reverb", "arena")

  context:remove_all_effects()
  -- Now that all effects were removed, adding it again is allowed.
  context:add_effect("reverb", "arena")

  context:remove()
end

local function test_effect_cap()
  local context = sol.audio.create_context("cap_room")

  context:add_effect("reverb", "arena")
  context:add_effect("echo", "hall")
  context:add_effect("chorus", "standard")
  context:add_effect("low_pass", 1.0, 1.0)

  -- A 5th effect exceeds the maximum of 4 effects per context.
  assert_error({context.add_effect, context, "high_pass", 1.0, 1.0})

  context:remove()
end

local function test_removed_context_errors()
  local context = sol.audio.create_context("removed_room")
  context:remove()

  -- Removing an already-removed context is a harmless no-op.
  context:remove()

  assert_error({context.add_effect, context, "reverb", "arena"})
  assert_error({context.set_effect, context, "reverb", "arena"})
  assert_error({context.remove_effect, context, "reverb"})
  assert_error({context.remove_all_effects, context})

  -- The name is free again once the context has been removed.
  local reused = sol.audio.create_context("removed_room")
  assert_equal(reused:get_name(), "removed_room")
  reused:remove()
end

local function test_sound_routing()
  local context = sol.audio.create_context("sound_room")

  local sound = sol.sound.create(context, "cursor")
  sound:play()
  assert(sound:is_playing() ~= nil)  -- Just check the call is wired without error.
  sound:stop()

  sol.sound.stop_all(context)

  context:remove()

  -- A removed context can no longer be used as an audio context argument.
  assert_error({sol.sound.create, context, "cursor"})
end

local function test_music_routing()
  local context = sol.audio.create_context("music_room")

  local music = sol.music.create(context, "missing_music")
  music:play()
  assert_equal(music:get_pitch(), 1.0)
  music:stop()

  context:remove()

  -- A removed context can no longer be used as an audio context argument.
  assert_error({sol.music.create, context, "missing_music"})
end

function map:on_opening_transition_finished()
  test_create_context_basic()
  test_create_context_requires_name()
  test_create_context_invalid_names()
  test_create_context_duplicate_name()
  test_create_context_max_limit()
  test_add_set_remove_effect()
  test_effect_cap()
  test_removed_context_errors()
  test_sound_routing()
  test_music_routing()

  sol.main.exit()
end
