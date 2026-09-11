local map = ...
local game = map:get_game()
local hero = map:get_hero()

function map:on_opening_transition_finished()

  local hero_width, hero_height = hero:get_size()
  local hero_origin_x, hero_origin_y = hero:get_origin()

  -- Directions the hero must face to touch each side of an entity
  -- (a hero facing a direction touches the opposite side of what it faces).
  local directions = {
    top = 3,     -- Facing down, from above the chest.
    bottom = 1,  -- Facing up, from below the chest.
    left = 0,    -- Facing right, from the left of the chest.
    right = 2,   -- Facing left, from the right of the chest.
  }

  -- Moves the hero right next to the given side of the chest.
  local function move_hero_to_side(chest, side)
    local cx, cy, cw, ch = chest:get_bounding_box()
    local box_x, box_y
    if side == "top" then
      box_x, box_y = cx, cy - hero_height
    elseif side == "bottom" then
      box_x, box_y = cx, cy + ch
    elseif side == "left" then
      box_x, box_y = cx - hero_width, cy
    elseif side == "right" then
      box_x, box_y = cx + cw, cy
    end
    hero:set_position(box_x + hero_origin_x, box_y + hero_origin_y, chest:get_layer())
    hero:set_direction(directions[side])
  end

  local next_step
  local steps = {}
  local step_index = 0

  next_step = function()
    step_index = step_index + 1
    local step = steps[step_index]
    if step == nil then
      sol.main.exit()
      return
    end
    step()
  end

  -- Moves the hero next to a side of a chest, presses the action command
  -- and checks whether the chest opened as expected.
  local function try_open(chest, side, should_open, message)
    move_hero_to_side(chest, side)
    later(function()
      game:simulate_command_pressed("action")
      sol.timer.start(map, 400, function()
        assert(chest:is_open() == should_open, message)
        if should_open then
          -- Close it again so the chest can be tested from another side.
          chest:set_open(false)
        end
        -- Release the action command: if the chest did not open, the hero
        -- may have started grabbing it as a regular obstacle.
        game:simulate_command_released("action")
        later(function()
          hero:unfreeze()
          next_step()
        end)
      end)
    end)
  end

  steps = {

    -- chest_default_sides has no explicit "openable_from_*" fields: for
    -- backward compatibility, it must only be openable from the bottom.
    function() try_open(chest_default_sides, "top", false, "chest_default_sides should not open from the top") end,
    function() try_open(chest_default_sides, "left", false, "chest_default_sides should not open from the left") end,
    function() try_open(chest_default_sides, "right", false, "chest_default_sides should not open from the right") end,
    function() try_open(chest_default_sides, "bottom", true, "chest_default_sides should open from the bottom") end,

    -- chest_all_sides is explicitly openable from the top, left and right,
    -- and still openable from the bottom (default).
    function() try_open(chest_all_sides, "top", true, "chest_all_sides should open from the top") end,
    function() try_open(chest_all_sides, "left", true, "chest_all_sides should open from the left") end,
    function() try_open(chest_all_sides, "right", true, "chest_all_sides should open from the right") end,
    function() try_open(chest_all_sides, "bottom", true, "chest_all_sides should open from the bottom") end,

    -- chest_top_only explicitly disables the default bottom side and only
    -- enables the top side.
    function() try_open(chest_top_only, "top", true, "chest_top_only should open from the top") end,
    function() try_open(chest_top_only, "bottom", false, "chest_top_only should not open from the bottom") end,

    -- chest_scripted_sides is created with default sides (bottom only), then
    -- reconfigured at runtime with chest:set_openable_sides() to be openable
    -- from the left only.
    function()
      local top, left, right, bottom = chest_scripted_sides:get_openable_sides()
      assert_equal(top, false)
      assert_equal(left, false)
      assert_equal(right, false)
      assert_equal(bottom, true)

      chest_scripted_sides:set_openable_sides(false, true, false, false)

      top, left, right, bottom = chest_scripted_sides:get_openable_sides()
      assert_equal(top, false)
      assert_equal(left, true)
      assert_equal(right, false)
      assert_equal(bottom, false)

      next_step()
    end,
    function() try_open(chest_scripted_sides, "bottom", false, "chest_scripted_sides should not open from the bottom anymore") end,
    function() try_open(chest_scripted_sides, "left", true, "chest_scripted_sides should open from the left") end,
  }

  next_step()
end
