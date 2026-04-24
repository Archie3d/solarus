local map = ...

function map:on_opening_transition_finished()

  local sprite = sol.sprite.create("no_image")
  sol.main.exit()
end
