local map = ...
local game = map:get_game()

function map:on_opening_transition_finished()

  -- Default values set in the map data file.
  assert_equal(speaker:get_sound(), nil)
  assert_equal(speaker:get_inner_radius(), 80)
  assert_equal(speaker:get_outer_radius(), 200)
  assert_equal(speaker:get_gain(), 1.0)

  -- Getters and setters round-trip.
  speaker:set_inner_radius(50)
  assert_equal(speaker:get_inner_radius(), 50)
  speaker:set_outer_radius(150)
  assert_equal(speaker:get_outer_radius(), 150)

  speaker:set_sound("cursor")
  assert_equal(speaker:get_sound(), "cursor")
  speaker:set_sound(nil)
  assert_equal(speaker:get_sound(), nil)

  speaker:set_gain(0.5)
  assert_equal(speaker:get_gain(), 0.5)
  speaker:set_gain(0.0)
  assert_equal(speaker:get_gain(), 0.0)
  speaker:set_gain(1.0)
  assert_equal(speaker:get_gain(), 1.0)

  -- Invalid gain values must raise an error.
  assert_error({speaker.set_gain, speaker, -0.1})
  assert_error({speaker.set_gain, speaker, 1.1})

  -- A non-default gain set in the map data file is loaded correctly.
  assert_equal(speaker_gain:get_gain(), 0.5)

  -- Playback and the on_playback_finished event.
  local finished_sound_id = nil
  function speaker:on_playback_finished(sound_id)
    finished_sound_id = sound_id
  end

  speaker:set_sound("cursor")
  speaker:start()
  speaker:set_paused(true)
  speaker:set_paused(false)

  later(function()
    assert_equal(finished_sound_id, "cursor",
        "on_playback_finished was not called with the right sound id")

    -- Stopping the sound before it finishes must not fire the event.
    finished_sound_id = nil
    speaker:set_sound("cursor")
    speaker:start()
    speaker:stop()

    later(function()
      assert_equal(finished_sound_id, nil,
          "on_playback_finished should not be called after a manual stop()")
      sol.main.exit()
    end)
  end)
end
