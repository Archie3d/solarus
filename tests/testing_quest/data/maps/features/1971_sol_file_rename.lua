local map = ...
local game = map:get_game()

function map:on_started()

  -- Rename a file.
  assert(not sol.file.exists("1971_old"))
  local f = sol.file.open("1971_old", "w")
  f:write("hello")
  f:close()
  assert(sol.file.rename("1971_old", "1971_new"))
  assert(not sol.file.exists("1971_old"))
  assert(sol.file.exists("1971_new"))
  f = sol.file.open("1971_new")
  assert_equal(f:read("*a"), "hello")
  f:close()

  -- Replace an existing file.
  f = sol.file.open("1971_other", "w")
  f:write("other")
  f:close()
  assert(sol.file.rename("1971_new", "1971_other"))
  assert(not sol.file.exists("1971_new"))
  f = sol.file.open("1971_other")
  assert_equal(f:read("*a"), "hello")
  f:close()

  -- Move a file into a directory, and rename a directory.
  assert(sol.file.mkdir("1971_dir"))
  assert(sol.file.rename("1971_other", "1971_dir/1971_file"))
  assert(sol.file.exists("1971_dir/1971_file"))
  assert(sol.file.rename("1971_dir", "1971_dir2"))
  assert(not sol.file.exists("1971_dir"))
  assert(sol.file.is_dir("1971_dir2"))
  assert(sol.file.exists("1971_dir2/1971_file"))
  assert(sol.file.remove("1971_dir2/1971_file"))
  assert(sol.file.remove("1971_dir2"))

  -- Failures.
  local success, message = sol.file.rename("1971_does_not_exist", "1971_whatever")
  assert(success == nil)
  assert_equal(type(message), "string")
  assert(not sol.file.exists("1971_whatever"))

  f = sol.file.open("1971_escape", "w")
  f:close()
  assert(sol.file.rename("1971_escape", "../1971_escape") == nil)
  assert(sol.file.exists("1971_escape"))
  assert(sol.file.remove("1971_escape"))

  -- Non-ASCII file and directory names.
  local patterns = {
    "ΣΑΠΦΩ", "ñandú", "Максмраз"
  }
  for _, pattern in ipairs(patterns) do
    local old_path = "1971_old_" .. pattern
    local new_path = "1971_new_" .. pattern
    local dir_path = "1971_dir_" .. pattern
    local moved_path = dir_path .. "/" .. pattern

    assert(not sol.file.exists(old_path), "path already exists: " .. old_path)
    assert(not sol.file.exists(new_path), "path already exists: " .. new_path)

    -- Rename a file.
    f = sol.file.open(old_path, "w")
    assert(f, "could not open path for writing: " .. old_path)
    f:write("hello")
    f:close()
    local ok, err = sol.file.rename(old_path, new_path)
    assert(ok, "could not rename '" .. old_path .. "': " .. tostring(err))
    assert(not sol.file.exists(old_path), "old path still exists: " .. old_path)
    assert(sol.file.exists(new_path), "new path does not exist: " .. new_path)
    f = sol.file.open(new_path)
    assert(f, "could not open path for reading: " .. new_path)
    assert_equal(f:read("*a"), "hello")
    f:close()

    -- Move it into a directory with a non-ASCII name.
    assert(sol.file.mkdir(dir_path))
    ok, err = sol.file.rename(new_path, moved_path)
    assert(ok, "could not move '" .. new_path .. "': " .. tostring(err))
    assert(not sol.file.exists(new_path), "old path still exists: " .. new_path)
    assert(sol.file.exists(moved_path), "moved path does not exist: " .. moved_path)

    -- Rename the directory.
    ok, err = sol.file.rename(dir_path, old_path)
    assert(ok, "could not rename '" .. dir_path .. "': " .. tostring(err))
    assert(not sol.file.exists(dir_path), "old path still exists: " .. dir_path)
    assert(sol.file.is_dir(old_path), "path should be a directory: " .. old_path)
    assert(sol.file.exists(old_path .. "/" .. pattern))

    assert(sol.file.remove(old_path .. "/" .. pattern))
    assert(sol.file.remove(old_path))
    assert(not sol.file.exists(old_path), "path still exists after removing: " .. old_path)
  end

  -- We are done.
  sol.main.exit()
end
