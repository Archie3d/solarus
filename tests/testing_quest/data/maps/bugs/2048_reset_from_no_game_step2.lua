-- Continuation of maps/bugs/2048_reset_from_no_game.lua (see #2048).
--
-- Run by sol.main:on_started() in the fresh Lua world created by the
-- first sol.main.reset() call. At this point there is no game running at
-- all, exactly like the title screen in the bug report.

-- Safety net: if the sol.main.reset() call below is silently ignored (the
-- bug), nothing will ever run again in this Lua world (no game, no map,
-- no further reset), so fail fast instead of idling forever.
sol.timer.start(sol.main, 2000, function()
  error("sol.main.reset() did not reinitialize Lua when called while no game was running (bug #2048)")
end)

-- Leave a marker so that sol.main:on_started() runs the final check next
-- time (only reachable if the reset below actually reinitializes Lua).
local marker = sol.file.open("after_reset_script.txt", "w")
marker:write("maps/bugs/2048_reset_from_no_game_step3")
marker:close()

-- Step 2: this is the actual regression: reset while no game is running.
sol.main.reset()
