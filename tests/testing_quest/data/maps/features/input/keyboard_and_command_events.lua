-- Non-regression test of the dispatching of keyboard events and game
-- commands to sol.main, the game, the map and their menus.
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

local EVENTS = {
  "on_key_pressed",
  "on_key_released",
  "on_command_pressed",
  "on_command_released",
}

local function install_handlers(object, name)
  for _, event in ipairs(EVENTS) do
    object[event] = make_handler(name)
  end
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

-- Triggers an event, then checks which objects received it.
-- The event is triggered in one step and checked in the next one,
-- because simulated events are processed at the next cycle.
local function add_check(trigger, event, stop, check_args)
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
      assert(last_args[name] ~= nil, name .. " did not receive " .. event)
      check_args(name, last_args[name])
    end
  end)
end

local function check_key_args(expected_key, expect_modifiers)
  return function(name, args)
    assert_equal(args[1], expected_key)
    if expect_modifiers then
      -- The values of the modifiers of simulated keys are not reliable:
      -- only check the shape of the table.
      assert_equal(type(args[2]), "table")
      for _, modifier in ipairs({ "shift", "control", "alt" }) do
        local value = args[2][modifier]
        assert(value == nil or value == true, "invalid value for modifier " .. modifier)
      end
    else
      assert_equal(args[2], nil)
    end
  end
end

local function check_command_args(expected_command)
  return function(name, args)
    assert_equal(args[1], expected_command)
    assert_equal(sol.main.get_type(args[2]), "controls")
    assert(args[2] == game:get_controls(), name .. " got another controls object")
  end
end

function map:on_opening_transition_finished()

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

  -- No modifier is held down.
  local modifiers = sol.input.get_key_modifiers()
  assert_equal(type(modifiers), "table")
  assert_equal(next(modifiers), nil)

  -- Keys that are not bound to a game command ("f7" is unused).
  local key_cases = {
    { event = "on_key_pressed", trigger = function() sol.input.simulate_key_pressed("f7") end, modifiers = true },
    { event = "on_key_released", trigger = function() sol.input.simulate_key_released("f7") end, modifiers = false },
  }
  local command_cases = {
    { event = "on_command_pressed", trigger = function() game:simulate_command_pressed("action") end },
    { event = "on_command_released", trigger = function() game:simulate_command_released("action") end },
  }

  -- Everybody receives the event if nobody handles it,
  -- and propagation stops after the first object that handles it.
  local stops = { false, "main", "main_menu", "game", "game_menu", "map", "map_menu_child", "map_menu" }
  for _, stop in ipairs(stops) do
    for _, case in ipairs(key_cases) do
      add_check(case.trigger, case.event, stop or nil, check_key_args("f7", case.modifiers))
    end
    for _, case in ipairs(command_cases) do
      add_check(case.trigger, case.event, stop or nil, check_command_args("action"))
    end
  end

  run_next_step()
end
