-- Solarus 2.1 to 2.2.
-- Changes in the sprite syntax:
-- - The animation "inactivated" of switch sprites is renamed "deactivated".

local converter = {}

local function read_sprite_file(quest_path, sprite_id)

  local file_name = quest_path .. "/data/sprites/" .. sprite_id .. ".dat"
  local file = io.open(file_name, "r")
  if file == nil then
    return nil, file_name
  end
  local text = file:read("*a")
  file:close()
  return text, file_name
end

-- Returns a pattern that matches the declaration of an animation.
local function animation_pattern(animation_name)
  return "(name%s*=%s*)([\"'])" .. animation_name .. "%2"
end

-- Returns whether a sprite has an animation called "inactivated".
function converter.has_inactivated_animation(quest_path, sprite_id)

  local text = read_sprite_file(quest_path, sprite_id)
  return text ~= nil and text:find(animation_pattern("inactivated")) ~= nil
end

-- Renames the animation "inactivated" of a sprite into "deactivated".
-- Returns "converted", "unchanged" or "conflict" (the sprite already has an
-- animation called "deactivated": nothing is changed in this case).
function converter.convert(quest_path, sprite_id)

  local text, file_name = read_sprite_file(quest_path, sprite_id)
  if text == nil then
    io.write("Cannot open sprite file ", file_name, "\n")
    io.flush()
    return "unchanged"
  end

  if not text:find(animation_pattern("inactivated")) then
    return "unchanged"
  end

  if text:find(animation_pattern("deactivated")) then
    return "conflict"
  end

  local new_text = text:gsub(animation_pattern("inactivated"), "%1%2deactivated%2")

  local output_file, error_message = io.open(file_name, "w")
  if output_file == nil then
    error("Cannot open new sprite file for writing: " .. error_message)
  end
  output_file:write(new_text)
  output_file:close()

  return "converted"
end

return converter
