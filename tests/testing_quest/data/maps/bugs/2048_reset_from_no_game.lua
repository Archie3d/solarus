local map = ...
local game = map:get_game()

-- Regression test for #2048: sol.main.reset() must reinitialize Lua (and
-- therefore re-run main.lua and everything it requires) even when it is
-- called while no game is running at all, e.g. from a title screen menu.
--
-- MainLoop::step() only actually tore Lua down and reinitialized it when
-- the "next game" pointer differed from the current one. That is true
-- when reset() is called from within a running game (the current game
-- differs from the "no game" it resets to), but false when there was
-- already no game running: both are already nullptr, so the whole
-- reinitialization was silently skipped.
--
-- Since a Lua-side variable cannot survive sol.main.reset() (the Lua
-- world is entirely destroyed and recreated), this test drives a small
-- state machine across the resets using marker files in the quest write
-- directory, picked up by the generic continuation hook in main.lua's
-- sol.main:on_started().

function map:on_opening_transition_finished()

  -- Step 1: reset once while this game is still running.
  -- This path already worked before the fix (the current game differs
  -- from the "no game" state being reset to): it is only used here to
  -- get back to a "no game" state, like a title screen.
  local marker = sol.file.open("after_reset_script.txt", "w")
  marker:write("maps/bugs/2048_reset_from_no_game_step2")
  marker:close()

  sol.main.reset()
end
