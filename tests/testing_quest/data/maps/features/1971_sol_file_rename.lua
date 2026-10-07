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

  -- We are done.
  sol.main.exit()
end
