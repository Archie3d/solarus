-- Continuation of maps/bugs/2048_reset_from_no_game.lua (see #2048).
--
-- Reached only if the second sol.main.reset() call (made in step2, while
-- no game was running) actually reinitialized Lua as it should have:
-- this proves the bug is fixed.
sol.main.exit()
