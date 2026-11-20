-- Non-regression test of the dispatching of mouse events to sol.main,
-- the game, the map and their menus, and of sol.input.simulate_mouse_*().
--
-- Events go first to sol.main (then its menus), then to the game (then its
-- menus), then to the map (then its menus). Inside a menu, children menus
-- get the event before the menu itself. As soon as an object returns true,
-- the event stops being propagated.
local map = ...
local game = map:get_game()

local calls = {}       -- Names of the objects that received the event.
local last_args = {}   -- Arguments received by each object.
local handler_name     -- Name of the object that handles the event, if any.

local function make_handler(name)
  return function(self, ...)
    calls[#calls + 1] = name
    last_args[name] = { ... }
    return handler_name == name
  end
end

local function install_handlers(object, name)
  object.on_mouse_pressed = make_handler(name)
  object.on_mouse_released = make_handler(name)
end

-- Order in which the objects are supposed to receive each event.
local ORDER = { "main", "main_menu", "game", "game_menu", "map", "map_menu_child", "map_menu" }

local function expected_until(stop)
  local expected = {}
  for _, name in ipairs(ORDER) do
    expected[#expected + 1] = name
    if name == stop then
      break
    end
  end
  return expected
end

local steps = {}

local function add_step(fn)
  steps[#steps + 1] = fn
end

local function run_next_step()
  local step = table.remove(steps, 1)
  if step == nil then
    sol.main.exit()
    return
  end
  step()
  later(run_next_step)
end

-- The window scaling may introduce a rounding error on the position.
local function assert_near(actual, expected)
  assert(type(actual) == "number" and math.abs(actual - expected) <= 2,
      "expected about " .. expected .. ", got " .. tostring(actual))
end

local function add_check(trigger, stop, button, x, y)
  add_step(function()
    calls = {}
    last_args = {}
    handler_name = stop
    trigger()
  end)
  add_step(function()
    local expected = expected_until(stop)
    assert_equal(table.concat(calls, ","), table.concat(expected, ","))
    for _, name in ipairs(expected) do
      local args = last_args[name]
      assert(args ~= nil, name .. " did not receive the mouse event")
      assert_equal(args[1], button)
      assert_near(args[2], x)
      assert_near(args[3], y)
    end
  end)
end

function map:on_opening_transition_finished()

  -- Invalid arguments.
  assert_error({sol.input.simulate_mouse_pressed, "", 10, 10})
  assert_error({sol.input.simulate_mouse_pressed, "not_a_button", 10, 10})
  assert_error({sol.input.simulate_mouse_pressed, "left", "x", 10})
  assert_error({sol.input.simulate_mouse_pressed, "left", 10})
  assert_error({sol.input.simulate_mouse_released, "", 10, 10})
  assert_error({sol.input.simulate_mouse_released, "not_a_button", 10, 10})
  assert_error({sol.input.simulate_mouse_released, "left", 10, "y"})
  assert_error({sol.input.simulate_mouse_released, nil, 10, 10})

  install_handlers(sol.main, "main")
  install_handlers(game, "game")
  install_handlers(map, "map")

  local main_menu = {}
  local game_menu = {}
  local map_menu = {}
  local map_menu_child = {}
  install_handlers(main_menu, "main_menu")
  install_handlers(game_menu, "game_menu")
  install_handlers(map_menu, "map_menu")
  install_handlers(map_menu_child, "map_menu_child")

  sol.menu.start(sol.main, main_menu)
  sol.menu.start(game, game_menu)
  sol.menu.start(map, map_menu)
  sol.menu.start(map_menu, map_menu_child)

  -- Everybody receives the event if nobody handles it,
  -- and propagation stops after the first object that handles it.
  local stops = { false, "main", "main_menu", "game", "game_menu", "map", "map_menu_child", "map_menu" }
  for _, stop in ipairs(stops) do
    add_check(function() sol.input.simulate_mouse_pressed("left", 100, 50) end,
        stop or nil, "left", 100, 50)
    add_check(function() sol.input.simulate_mouse_released("left", 100, 50) end,
        stop or nil, "left", 100, 50)
  end

  -- Other buttons.
  for _, button in ipairs({ "middle", "right", "x1", "x2" }) do
    add_check(function() sol.input.simulate_mouse_pressed(button, 200, 150) end,
        nil, button, 200, 150)
    add_check(function() sol.input.simulate_mouse_released(button, 200, 150) end,
        nil, button, 200, 150)
  end

  run_next_step()
end
