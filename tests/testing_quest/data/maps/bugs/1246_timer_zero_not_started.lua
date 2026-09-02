local map = ...
local game = map:get_game()
local hero = map:get_hero()
local robyne = map:get_entity("robyne")

local results = {}
local pending = 0

local function log(name, ok)
  results[#results + 1] = name .. ": " .. (ok and "OK" or "FAIL")
end

local function finish_if_done()
  if pending > 0 then
    return
  end

  print("=== bug 1246 results ===")
  for _, r in ipairs(results) do
    print(r)
  end
  sol.main.exit()
end

function map:on_opening_transition_finished()

  -- Test 1: default context (sol.main), duration 0 must fire synchronously,
  -- i.e. before sol.timer.start() even returns.
  do
    local fired = false
    sol.timer.start(0, function() fired = true end)
    log("default_context_sync", fired)
  end

  -- Test 2: entity context, entity disabled, duration 0.
  do
    local fired = false
    robyne:set_enabled(false)
    sol.timer.start(robyne, 0, function() fired = true end)
    log("disabled_entity_sync", fired)
    robyne:set_enabled(true)
  end

  -- Test 3: map context while the game is suspended, duration 0.
  do
    local fired = false
    game:set_suspended(true)
    sol.timer.start(map, 0, function() fired = true end)
    log("game_suspended_sync", fired)
    game:set_suspended(false)
  end

  -- Test 4: map context while a dialog is enabled, duration 0.
  do
    local fired = false
    game:start_dialog("a", nil, function() end)
    sol.timer.start(map, 0, function() fired = true end)
    log("dialog_enabled_sync", fired)
    game:stop_dialog()
  end

  -- Test 5: state context, duration 0, while the game (and thus the state) is suspended.
  do
    local fired = false
    local state = sol.state.create()
    hero:start_state(state)
    game:set_suspended(true)
    sol.timer.start(state, 0, function() fired = true end)
    log("state_suspended_sync", fired)
    game:set_suspended(false)
    hero:unfreeze()
  end

  -- Test 6: repeating timer with a 0ms interval. A callback that keeps
  -- returning 0 used to recurse synchronously without end (since simulated
  -- time never advances within a single native call chain), crashing the
  -- engine with a stack overflow (see issue #1246). It must now advance
  -- once per update cycle instead, so reaching the target count takes
  -- several real frames, not zero.
  do
    pending = pending + 1
    local count = 0
    sol.timer.start(sol.main, 0, function()
      count = count + 1
      if count < 5 then
        return 0  -- ask to repeat immediately (0ms interval)
      end
      return false
    end)
    local immediate_count = count
    local polls = 0
    local function wait_for_count()
      polls = polls + 1
      if count < 5 and polls < 60 then
        later(wait_for_count)
        return
      end
      log("repeat_zero_interval_no_crash (immediate=" .. immediate_count ..
          ", final=" .. count .. ", polls=" .. polls .. ")", count == 5)
      pending = pending - 1
      finish_if_done()
    end
    later(wait_for_count)
  end

  -- Test 7: a 0ms timer started from *inside* another timer's callback
  -- (nested call, while update_timers() may still be iterating the map).
  do
    pending = pending + 1
    local fired = false
    sol.timer.start(sol.main, 50, function()
      sol.timer.start(sol.main, 0, function() fired = true end)
      log("nested_zero_from_timer_callback_sync", fired)
      pending = pending - 1
      finish_if_done()
    end)
  end

  -- Test 8: menu context.
  do
    local fired = false
    local menu = {}
    sol.menu.start(sol.main, menu)
    sol.timer.start(menu, 0, function() fired = true end)
    log("menu_context_sync", fired)
    sol.menu.stop(menu)
  end

  -- Test 9: item context.
  do
    local fired = false
    local sword = game:get_item("sword")
    sol.timer.start(sword, 0, function() fired = true end)
    log("item_context_sync", fired)
  end

  -- Test 10: item context, while the game is suspended.
  do
    local fired = false
    local sword = game:get_item("sword")
    game:set_suspended(true)
    sol.timer.start(sword, 0, function() fired = true end)
    log("item_context_suspended_sync", fired)
    game:set_suspended(false)
  end

  finish_if_done()
end
