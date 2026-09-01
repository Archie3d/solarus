-- #2055: jiggly camera using separator entities.
--
-- While the hero crosses a separator, the whole game is suspended
-- (Game::is_suspended_by_camera()), so the hero cannot move during the
-- crossing: only the camera's own scroll animation progresses, straight
-- from wherever it happened to be sitting (flush against the separator)
-- towards the crossed separator's own target position. That target
-- position only accounts for the *one* separator being crossed - it does
-- not know about any other separator that might also apply near there.
--
-- Once the crossing finishes, normal per-frame tracking resumes and
-- recomputes the camera position from scratch, directly from the hero's
-- real (unclamped, pre-crossing-adjacent) position - which can legitimately
-- be far enough from the crossed separator that some *other* separator
-- nearby (here, the extra vertical separator below "h_separator") no
-- longer applies at all.
--
-- If the crossing's own finishing position gets resolved against that
-- other separator (because it happens to be close to the *scroll's*
-- target), while the very next frame's hero-based position is not (because
-- it is close to the *hero's real, still far-off* position instead), the
-- camera visibly jumps between the two right when the crossing ends and
-- normal tracking takes over - the jiggle described in the bug report.
-- This does not depend on timing or scrolling speed at all: it is a
-- deterministic consequence of resolving the crossing's finishing position
-- against separators using the wrong reference point.

local map = ...
local game = map:get_game()
local hero = map:get_hero()
local camera = map:get_camera()

function map:on_opening_transition_finished()
  -- Walk straight down through "h_separator", exactly centered on x=552
  -- regardless of the hero's own hitbox size.
  local cx = hero:get_center_position()
  local hx, hy = hero:get_position()
  hero:set_position(hx + (552 - cx), hy)
  game:simulate_command_pressed("down")
end

local activated = false
local previous_x = nil

function h_separator:on_activated()
  game:simulate_command_released("down")
  activated = true
end

-- map:on_update() runs once per tick, right after all entities (including
-- the camera) have updated - so it sees the camera position exactly as it
-- will be rendered that frame, unlike reading it back from inside
-- on_activated() (too early: this tick's update is still in progress) or
-- from a timer (too late: by the time even a 0-duration timer fires, at
-- least one more regular tracking tick has already run and possibly
-- already hidden the jiggle).
function map:on_update()
  if not activated then
    return
  end

  local x = camera:get_position()
  if previous_x ~= nil then
    assert(math.abs(x - previous_x) <= 2,
        "camera jiggled after the separator crossing finished: x went from "
        .. previous_x .. " to " .. x .. " in a single frame")
  end
  previous_x = x
end

sol.timer.start(map, 5000, function()
  assert(activated, "the separator crossing never finished")
  sol.main.exit()
end)
