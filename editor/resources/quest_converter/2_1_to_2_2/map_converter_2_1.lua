-- Solarus 2.1 to 2.2.
-- Changes in the map syntax:
-- - The property inactivate_when_leaving of switches is renamed
--   deactivate_when_leaving. The new property is optional and its default
--   value is false, so it is not written when it is false.

local converter = {}

-- Converts a map data file.
-- Returns a table whose keys are the ids of the sprites used by the switches
-- of this map.
function converter.convert(quest_path, map_id)

  local switch_sprites = {}

  local input_file_name = quest_path .. "/data/maps/" .. map_id .. ".dat"
  local input_file, error_message = io.open(input_file_name, "r")
  if input_file == nil then
    io.write("Cannot open old map file for reading: ", error_message, "\n")
    io.flush()
    return switch_sprites
  end

  local text = input_file:read("*a")  -- Read the whole file.
  input_file:close()

  local new_text = text:gsub("(\nswitch%s*{)(.-)(\n})", function(prefix, body, suffix)

    -- Rename inactivate_when_leaving into deactivate_when_leaving.
    body = body:gsub("(\n%s*)inactivate_when_leaving%s*=%s*true%s*,",
        "%1deactivate_when_leaving = true,")
    -- The new property is optional and false is its default value.
    body = body:gsub("\n%s*inactivate_when_leaving%s*=%s*false%s*,", "")

    -- Remember the sprite used by this switch.
    local sprite_id = body:match("\n%s*sprite%s*=%s*\"([^\"]+)\"")
    if sprite_id ~= nil then
      switch_sprites[sprite_id] = true
    end

    return prefix .. body .. suffix
  end)

  if new_text ~= text then
    local output_file, error_message = io.open(input_file_name, "w")
    if output_file == nil then
      error("Cannot open new map file for writing: " .. error_message)
    end

    output_file:write(new_text)
    output_file:close()
  end

  return switch_sprites
end

return converter
