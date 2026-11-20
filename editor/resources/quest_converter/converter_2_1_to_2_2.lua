-- This script updates all data files of a solarus 2.1 quest
-- into the format of solarus 2.2.
-- Usage: lua update_quest.lua path/to/your_quest
--   local converter = require("converter_2_1_to_2_2")
--   converter.convert(quest_path)

local converter = {}

local function write_info(message)

  io.write(message, "\n")
  io.flush()
end

function converter.convert(quest_path)

  assert(quest_path)

  write_info("Updating your quest " .. quest_path .. " from Solarus 2.1 to Solarus 2.2.")
  write_info("It is recommended to backup your quest files before.")

  -- Convert the quest properties file quest.dat.
  write_info("  Converting the quest properties file...")
  local quest_properties_converter = require("2_1_to_2_2/quest_properties_converter_2_1")
  quest_properties_converter.convert(quest_path)

  -- Read the resource list file project_db.dat.
  local quest_db_converter = require("2_1_to_2_2/quest_db_converter_2_1")
  local resources = quest_db_converter.convert(quest_path)

  -- Convert maps.
  write_info("  Converting maps...")
  local map_converter = require("2_1_to_2_2/map_converter_2_1")
  local switch_sprites = {}
  for _, resource in pairs(resources["map"]) do
    write_info("    Map " .. resource.id .. " (" .. resource.description .. ")")
    for sprite_id in pairs(map_converter.convert(quest_path, resource.id)) do
      switch_sprites[sprite_id] = true
    end
  end
  write_info("  All maps were converted.")

  -- Convert the sprites of switches.
  -- Other sprites are left untouched since they may use an animation
  -- named "inactivated" for another purpose.
  write_info("  Converting sprites of switches...")
  local sprite_converter = require("2_1_to_2_2/sprite_converter_2_1")
  local sprite_ids = {}
  for sprite_id in pairs(switch_sprites) do
    sprite_ids[#sprite_ids + 1] = sprite_id
  end
  table.sort(sprite_ids)
  for _, sprite_id in ipairs(sprite_ids) do
    local result = sprite_converter.convert(quest_path, sprite_id)
    if result == "converted" then
      write_info("    Sprite " .. sprite_id .. ": animation \"inactivated\" renamed \"deactivated\"")
    elseif result == "conflict" then
      write_info("    WARNING: sprite " .. sprite_id .. " has both animations \"inactivated\" and \"deactivated\", please fix it manually")
    end
  end
  write_info("  All sprites of switches were converted.")

  -- Other sprites may still need a manual check.
  local to_check = {}
  for _, resource in pairs(resources["sprite"]) do
    if not switch_sprites[resource.id] and
        sprite_converter.has_inactivated_animation(quest_path, resource.id) then
      to_check[#to_check + 1] = resource.id
    end
  end
  table.sort(to_check)
  if #to_check > 0 then
    write_info("  The following sprites have an animation \"inactivated\" but are not used by switches")
    write_info("  of your maps. If they are used by switches created from scripts, rename this animation")
    write_info("  \"deactivated\" manually:")
    for _, sprite_id in ipairs(to_check) do
      write_info("    " .. sprite_id)
    end
  end

  write_info("Update successful!")

end

return converter
