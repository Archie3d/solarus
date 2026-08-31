local map = ...

-- music:get_pitch() and music:set_pitch(): a music object should default to
-- pitch 1.0, accept any value in the documented 0.5-2.0 range, keep that
-- value across play()/stop(), and reject a missing argument, without
-- actually requiring a real audio device or backing music file (tests run
-- with -no-audio, and "missing_music" is a resource declared in
-- project_db.dat on purpose without a backing file).

local function test_default_pitch()
  local music = sol.music.create("missing_music")
  assert_equal(music:get_pitch(), 1.0)
end

local function test_set_get_pitch()
  local music = sol.music.create("missing_music")

  music:set_pitch(1.5)
  assert_equal(music:get_pitch(), 1.5)

  music:set_pitch(0.5)
  assert_equal(music:get_pitch(), 0.5)

  music:set_pitch(2.0)
  assert_equal(music:get_pitch(), 2.0)
end

local function test_pitch_survives_play_stop()
  local music = sol.music.create("missing_music")

  music:set_pitch(1.25)
  music:play()
  assert_equal(music:get_pitch(), 1.25)

  music:stop()
  assert_equal(music:get_pitch(), 1.25)
end

local function test_set_pitch_requires_argument()
  local music = sol.music.create("missing_music")
  assert_error({music.set_pitch, music})
end

function map:on_opening_transition_finished()
  test_default_pitch()
  test_set_get_pitch()
  test_pitch_survives_play_stop()
  test_set_pitch_requires_argument()

  sol.main.exit()
end
