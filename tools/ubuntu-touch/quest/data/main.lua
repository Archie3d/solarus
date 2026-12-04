local room = {}
local progress = sol.game.load("progress.dat")
local signals = progress:get_value("signals") or 0
local x, y = 95, 100
local beacon_x, beacon_y = 220, 86
local held_directions = {}
local directions = {
  up = { dx = 0, dy = -1, x = 33, y = 94, label = "^" },
  left = { dx = -1, dy = 0, x = 6, y = 120, label = "<" },
  down = { dx = 0, dy = 1, x = 33, y = 120, label = "v" },
  right = { dx = 1, dy = 0, x = 60, y = 120, label = ">" },
}
local signal_button = { x = 256, y = 108, width = 58, height = 36 }
local quit_button = { x = 269, y = 148, width = 45, height = 26 }

local function text(size)
  return sol.text_surface.create({
    font = "DejaVuSans",
    font_size = size,
    color = { 240, 239, 223 },
    vertical_alignment = "top",
  })
end

local title = text(17)
title:set_text("Signal Room")
local status = text(10)
local label = text(12)
local hint = text(10)
hint:set_text("Move to the beacon and tap Signal.")

local function show_progress()
  status:set_text("Signals saved: " .. signals)
end

local function signal()
  if math.abs(x - beacon_x) > 16 or math.abs(y - beacon_y) > 16 then
    hint:set_text("Move closer to the beacon.")
    return
  end
  signals = signals + 1
  progress:set_value("signals", signals)
  progress:save()
  sol.audio.play_sound("signal")
  x, y = 95, 100
  show_progress()
  hint:set_text("Signal sent. Progress saved.")
  print("Signal Room saved signals: " .. signals)
end

local function inside(px, py, button)
  return px >= button.x and px < button.x + (button.width or 25)
      and py >= button.y and py < button.y + (button.height or 25)
end

function room:on_finger_pressed(finger, px, py)
  if inside(px, py, signal_button) then
    signal()
  elseif inside(px, py, quit_button) then
    sol.main.exit()
  else
    for name, direction in pairs(directions) do
      if inside(px, py, direction) then
        held_directions[finger] = name
        break
      end
    end
  end
  return true
end

function room:on_finger_released(finger)
  held_directions[finger] = nil
  return true
end

function room:on_key_pressed(key)
  if key == "space" then
    signal()
  elseif key == "escape" then
    sol.main.exit()
  elseif directions[key] then
    held_directions[key] = key
  end
  return true
end

function room:on_key_released(key)
  held_directions[key] = nil
  return true
end

function room:on_started()
  show_progress()
  print("Signal Room loaded signals: " .. signals)
  sol.timer.start(self, 20, function()
    local horizontal, vertical = 0, 0
    for input, name in pairs(held_directions) do
      if type(input) == "string" or sol.input.is_finger_pressed(input) then
        horizontal = horizontal + directions[name].dx
        vertical = vertical + directions[name].dy
      else
        held_directions[input] = nil
      end
    end
    x = math.max(95, math.min(242, x + 2 * horizontal))
    y = math.max(60, math.min(135, y + 2 * vertical))
    return true
  end)
end

function room:on_draw(screen)
  screen:fill_color({ 17, 28, 43 })
  screen:fill_color({ 82, 113, 138 }, 88, 49, 162, 99)
  screen:fill_color({ 37, 60, 81 }, 90, 51, 158, 95)
  screen:fill_color({ 237, 202, 112 }, beacon_x - 5, beacon_y - 5, 11, 11)
  screen:fill_color({ 124, 218, 226 }, x - 4, y - 4, 9, 9)
  title:draw(screen, 9, 8)
  status:draw(screen, 10, 31)
  hint:draw(screen, 10, 158)
  for _, direction in pairs(directions) do
    screen:fill_color({ 53, 83, 106 }, direction.x, direction.y, 25, 25)
    label:set_text(direction.label)
    label:draw(screen, direction.x + 8, direction.y + 4)
  end
  screen:fill_color({ 74, 93, 81 }, signal_button.x, signal_button.y,
    signal_button.width, signal_button.height)
  label:set_text("Signal")
  label:draw(screen, 266, 118)
  screen:fill_color({ 53, 83, 106 }, quit_button.x, quit_button.y,
    quit_button.width, quit_button.height)
  label:set_text("Quit")
  label:draw(screen, 278, 153)
end

sol.menu.start(sol.main, room)
